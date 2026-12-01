#include "client/gui/mapa-general/minimapa.h"

#include <algorithm>
#include <cmath>
#include <optional>
#include <utility>
#include <vector>

#include "client/constants.h"
#include "client/gui/hud/marco.h"
#include "client/gui/mapa-general/dibujo_mapa.h"
#include "client/gui/rutas.h"

Minimapa::Minimapa(SDL2pp::Renderer& renderer, GrillaMapa grilla):
        grilla(std::move(grilla)),
        textura(textura_de_grilla(renderer, this->grilla)),
        marco(renderer, RUTA_MARCO_HUD) {}

void Minimapa::dibujar(SDL2pp::Renderer& renderer, const EstadoJuego& estado,
                       const PlayerState& propio, ConstructorCapas& caras, int escala_hud) {
    if (!grilla.areas.contains(propio.areaId)) {
        return;
    }
    const LugarArea& area = grilla.areas.at(propio.areaId);
    // Píxeles por casilla: el área entra entera en el tamaño máximo sin deformarse
    const float escala = std::min(
            static_cast<float>(ANCHO_MAXIMO_MINIMAPA * escala_hud) / static_cast<float>(area.ancho),
            static_cast<float>(ALTO_MAXIMO_MINIMAPA * escala_hud) / static_cast<float>(area.alto));
    const int borde = BORDE_MARCO * escala_hud;
    const int margen = MARGEN_HUD * escala_hud;
    const SDL2pp::Rect adentro(margen + borde, margen + borde,
                               static_cast<int>(std::lround(area.ancho * escala)),
                               static_cast<int>(std::lround(area.alto * escala)));
    dibujar_marco(renderer, marco,
                  SDL2pp::Rect(margen, margen, adentro.w + 2 * borde, adentro.h + 2 * borde),
                  escala_hud);
    renderer.Copy(textura, SDL2pp::Rect(area.x, area.y, area.ancho, area.alto), adentro);
    // Una cara en el borde del área no se sale del marco
    renderer.SetClipRect(adentro);
    for (const PlayerState* jugador: en_orden_de_dibujo(estado.jugadores, propio.playerId)) {
        std::optional<SDL_FPoint> casilla = jugador_en_grilla(grilla, *jugador);
        if (jugador->areaId != propio.areaId || !casilla) {
            continue;
        }
        int lado = LADO_CARA_MINIMAPA * escala_hud;
        if (jugador->playerId == propio.playerId) {
            lado = LADO_CARA_PROPIA_MINIMAPA * escala_hud;
        }
        SDL_FPoint centro{adentro.x + (casilla->x - area.x) * escala,
                          adentro.y + (casilla->y - area.y) * escala};
        dibujar_jugador_en_mapa(renderer, caras, estado.info_jugadores, jugador->playerId, centro,
                                lado);
    }
    renderer.SetClipRect();
}
