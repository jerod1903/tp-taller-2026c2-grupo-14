#include "client/gui/mapa/mapa.h"

#include <algorithm>
#include <map>
#include <string>
#include <utility>
#include <vector>

#include "client/constants.h"
#include "client/gui/rutas.h"
#include "common/map/CabinInterior.h"
#include "common/map/CommunityCenterInterior.h"
#include "common/map/MapSprites.h"
#include "common/map/MarketInterior.h"

using stardew::maps::ELEMENT_SPRITES;
using stardew::maps::ElementType;
using stardew::maps::TILE_SPRITES;
using stardew::maps::TileType;

namespace {
void cargar_hoja(std::map<std::string, SDL2pp::Texture>& cargadas, SDL2pp::Renderer& renderer,
                 const char* hoja) {
    if (!cargadas.contains(hoja)) {
        cargadas.try_emplace(hoja, renderer, std::string(CARPETA_ASSETS) + hoja);
    }
}
}  // namespace

Mapa::Mapa(SDL2pp::Renderer& renderer, const stardew::maps::MapDefinition& mundo,
           int max_jugadores):
        hojas(cargar_hojas(renderer)),
        graficos(armar_graficos()),
        graficos_elementos(armar_graficos_elementos()),
        areas(cargar_areas(mundo, max_jugadores)) {}

std::map<std::string, SDL2pp::Texture> Mapa::cargar_hojas(SDL2pp::Renderer& renderer) {
    std::map<std::string, SDL2pp::Texture> cargadas;
    for (const auto& [tipo, sprite]: TILE_SPRITES) {
        cargar_hoja(cargadas, renderer, sprite.sheet);
    }
    for (const auto& [tipo, sprite]: ELEMENT_SPRITES) {
        cargar_hoja(cargadas, renderer, sprite.sheet);
    }
    return cargadas;
}

std::map<TileType, TileGrafico> Mapa::armar_graficos() {
    std::map<TileType, TileGrafico> armados;
    for (const auto& [tipo, sprite]: TILE_SPRITES) {
        SDL2pp::Rect origen(sprite.column * TAMANO_TILE + sprite.offsetX, sprite.row * TAMANO_TILE,
                            TAMANO_TILE, sprite.height);
        armados.emplace(tipo,
                        TileGrafico{hojas.at(sprite.sheet), origen, sprite.under, sprite.flipped});
    }
    return armados;
}

std::map<ElementType, ElementoGrafico> Mapa::armar_graficos_elementos() {
    std::map<ElementType, ElementoGrafico> armados;
    for (const auto& [tipo, sprite]: ELEMENT_SPRITES) {
        SDL2pp::Rect origen(sprite.rect.x, sprite.rect.y, sprite.rect.width, sprite.rect.height);
        armados.emplace(tipo, ElementoGrafico{hojas.at(sprite.sheet), origen, sprite.ground,
                                              sprite.flipped});
    }
    return armados;
}

std::map<std::string, Mapa::Area> Mapa::cargar_areas(const stardew::maps::MapDefinition& mundo,
                                                     int max_jugadores) const {
    std::map<std::string, Area> cargadas;
    agregar_areas(mundo, cargadas);
    agregar_areas(stardew::maps::loadCabinInterior(max_jugadores), cargadas);
    agregar_areas(stardew::maps::loadMarketInterior(), cargadas);
    agregar_areas(stardew::maps::loadCommunityCenterInterior(), cargadas);
    return cargadas;
}

void Mapa::agregar_areas(stardew::maps::MapDefinition definicion,
                         std::map<std::string, Area>& cargadas) const {
    for (stardew::maps::MapArea& area: definicion.areas) {
        cargadas[area.id].tipo = area.type;
        cargadas[area.id].tiles = std::move(area.tiles);
    }
    for (const stardew::maps::MapElement& elemento: definicion.elements) {
        if (!elemento.type || elemento.type == stardew::maps::ElementType::Chest ||
            !cargadas.contains(elemento.areaId)) {
            continue;
        }
        std::optional<Sprite> sprite = sprite_elemento(*elemento.type, elemento.x, elemento.y,
                                                       elemento.width, elemento.height);
        if (!sprite) {
            continue;
        }
        Area& area = cargadas.at(elemento.areaId);
        if (graficos_elementos.at(*elemento.type).es_suelo) {
            area.suelo.push_back(*sprite);
        } else {
            area.elementos.push_back(*sprite);
        }
    }
}

std::optional<Sprite> Mapa::sprite_elemento(ElementType tipo, int x, int y, int ancho,
                                            int alto) const {
    if (!graficos_elementos.contains(tipo)) {
        return std::nullopt;
    }
    const ElementoGrafico& grafico = graficos_elementos.at(tipo);
    const SDL2pp::Rect& origen = grafico.origen;
    int ancho_destino = ancho * TAMANO_TILE;
    int alto_destino = origen.h * ancho_destino / origen.w;
    SDL2pp::Rect destino(x * TAMANO_TILE, (y + alto) * TAMANO_TILE - alto_destino, ancho_destino,
                         alto_destino);
    return Sprite{&grafico.textura, origen, destino, grafico.espejado};
}

void Mapa::elegir_area(const std::string& area_id) {
    area_actual = nullptr;
    if (areas.contains(area_id)) {
        area_actual = &areas.at(area_id);
    }
}

std::optional<stardew::maps::AreaType> Mapa::tipo_de(const std::string& area_id) const {
    if (!areas.contains(area_id)) {
        return std::nullopt;
    }
    return areas.at(area_id).tipo;
}

void Mapa::dibujar_tile(SDL2pp::Renderer& renderer, TileType tipo, int columna, int fila,
                        const SDL2pp::Rect& camara) {
    if (!graficos.contains(tipo)) {
        return;
    }
    TileGrafico& grafico = graficos.at(tipo);
    if (grafico.debajo) {
        dibujar_tile(renderer, *grafico.debajo, columna, fila, camara);
    }
    const SDL2pp::Rect& origen = grafico.origen;
    SDL2pp::Rect destino(columna * TAMANO_TILE - camara.x, fila * TAMANO_TILE - camara.y,
                         TAMANO_TILE, origen.h);
    SDL_RendererFlip volteo = SDL_FLIP_NONE;
    if (grafico.espejado) {
        volteo = SDL_FLIP_HORIZONTAL;
    }
    renderer.Copy(grafico.textura, origen, destino, 0.0, SDL2pp::NullOpt, volteo);
}

void Mapa::dibujar_suelo(SDL2pp::Renderer& renderer, const SDL2pp::Rect& camara) {
    if (!area_actual) {
        return;
    }
    const Tiles& tiles = area_actual->tiles;
    int primera_fila = std::max(0, camara.y / TAMANO_TILE);
    int ultima_fila =
            std::min(static_cast<int>(tiles.size()) - 1, (camara.y + camara.h - 1) / TAMANO_TILE);
    for (int fila = primera_fila; fila <= ultima_fila; ++fila) {
        int primera_columna = std::max(0, camara.x / TAMANO_TILE);
        int ultima_columna = std::min(static_cast<int>(tiles[fila].size()) - 1,
                                      (camara.x + camara.w - 1) / TAMANO_TILE);
        for (int columna = primera_columna; columna <= ultima_columna; ++columna) {
            dibujar_tile(renderer, tiles[fila][columna], columna, fila, camara);
        }
    }
    for (const Sprite& sprite: area_actual->suelo) {
        sprite.dibujar(renderer, camara);
    }
}

const std::vector<Sprite>& Mapa::elementos() const {
    static const std::vector<Sprite> ninguno;
    if (!area_actual) {
        return ninguno;
    }
    return area_actual->elementos;
}

int Mapa::ancho_px() const {
    if (!area_actual || area_actual->tiles.empty()) {
        return 0;
    }
    return static_cast<int>(area_actual->tiles.front().size()) * TAMANO_TILE;
}

int Mapa::alto_px() const {
    if (!area_actual) {
        return 0;
    }
    return static_cast<int>(area_actual->tiles.size()) * TAMANO_TILE;
}
