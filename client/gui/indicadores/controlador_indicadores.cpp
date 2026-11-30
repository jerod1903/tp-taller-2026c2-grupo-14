#include "client/gui/indicadores/controlador_indicadores.h"

#include <algorithm>
#include <map>
#include <optional>
#include <string>
#include <utility>
#include <vector>

#include "client/constants.h"
#include "client/gui/rutas.h"

namespace {
void agregar_cofres(const std::vector<PlacedDecoration>& muebles,
                    std::vector<Interactuable>& interactuables) {
    for (const PlacedDecoration& mueble: muebles) {
        if (mueble.item == ItemType::Chest) {
            interactuables.push_back(
                    Interactuable{InteractionKind::Chest, SDL2pp::Point(mueble.x, mueble.y)});
        }
    }
}

int ancho_de(const std::optional<CartelNombre>& cartel) {
    if (!cartel) {
        return 0;
    }
    return cartel->letras.GetWidth();
}

int alto_de(const std::optional<CartelNombre>& cartel) {
    if (!cartel) {
        return 0;
    }
    return cartel->letras.GetHeight();
}
}  // namespace

ControladorIndicadores::ControladorIndicadores(SDL2pp::Renderer& renderer): renderer(renderer) {}

void ControladorIndicadores::dibujar(const EstadoJuego& estado,
                                     const std::vector<EntityState>& camas,
                                     const std::string& area, const SDL2pp::Rect& camara,
                                     int escala, int escala_interfaz) {
    ajustar_tamano(escala_interfaz);
    bool en_su_cama = esta_en_su_cama(estado);
    for (const Interactuable& interactuable: interactuables_del_area(estado, camas, area)) {
        if (!INDICADORES.contains(interactuable.tipo)) {
            continue;
        }
        const Indicador& indicador = INDICADORES.at(interactuable.tipo);
        int centro_x = (interactuable.casilla.x * TAMANO_TILE + TAMANO_TILE / 2 - camara.x) * escala;
        int abajo =
                ((interactuable.casilla.y + 1 - indicador.alto_casillas) * TAMANO_TILE - camara.y) *
                escala;
        if (interactuable.tipo == InteractionKind::Bed && en_su_cama) {
            if (estado.jugadores.size() == 1) {
                dibujar_texto(texto_dormir_solo(), centro_x, abajo);
            } else {
                dibujar_texto(texto_en_la_cama(), centro_x, abajo);
            }
        } else {
            dibujar_texto(texto_de(interactuable.tipo), centro_x, abajo);
        }
    }
}

std::vector<Interactuable> ControladorIndicadores::interactuables_del_area(
        const EstadoJuego& estado, const std::vector<EntityState>& camas,
        const std::string& area) const {
    std::vector<Interactuable> interactuables;
    for (const InteractionSpot& lugar: estado.lugares_interactivos.spots) {
        if (lugar.areaId == area) {
            interactuables.push_back(Interactuable{lugar.kind, SDL2pp::Point(lugar.x, lugar.y)});
        }
    }
    for (const EntityState& cama: camas) {
        if (cama.areaId == area && cama.entityId == estado.id_propio) {
            SDL2pp::Point casilla(static_cast<int>(cama.x / POSITION_SCALE),
                                  static_cast<int>(cama.y / POSITION_SCALE));
            interactuables.push_back(Interactuable{InteractionKind::Bed, casilla});
        }
    }
    if (area == estado.granja.areaId) {
        agregar_cofres(estado.granja.decorations, interactuables);
    }
    if (area == estado.cabana.areaId) {
        agregar_cofres(estado.cabana.decorations, interactuables);
    }
    if (estado.paquete_recompensa.present && estado.paquete_recompensa.areaId == area) {
        interactuables.push_back(Interactuable{
                InteractionKind::RewardParcel,
                SDL2pp::Point(estado.paquete_recompensa.x, estado.paquete_recompensa.y)});
    }
    return interactuables;
}

void ControladorIndicadores::ajustar_tamano(int escala_interfaz) {
    if (escala_interfaz == escala_de_la_fuente) {
        return;
    }
    escala_de_la_fuente = escala_interfaz;
    fuente.emplace(RUTA_FUENTE, TAMANO_FUENTE_INDICADOR_POR_ESCALA * escala_interfaz);
    textos.clear();
    en_la_cama.reset();
    dormir_solo.reset();
}

ControladorIndicadores::TextoIndicador& ControladorIndicadores::texto_de(InteractionKind tipo) {
    if (!textos.contains(tipo)) {
        const Indicador& indicador = INDICADORES.at(tipo);
        std::string resto = indicador.accion;
        if (!resto.empty() && !std::string(indicador.tecla).empty()) {
            resto = " para " + resto;
        }
        TextoIndicador texto{crear_cartel(indicador.tecla, COLOR_TECLA_INDICADOR),
                             crear_cartel(resto, COLOR_NOMBRE)};
        textos.emplace(tipo, std::move(texto));
    }
    return textos.at(tipo);
}

ControladorIndicadores::TextoIndicador& ControladorIndicadores::texto_en_la_cama() {
    if (!en_la_cama) {
        en_la_cama = TextoIndicador{crear_cartel(TEXTO_EN_LA_CAMA, COLOR_TECLA_INDICADOR),
                                    std::nullopt};
    }
    return *en_la_cama;
}

ControladorIndicadores::TextoIndicador& ControladorIndicadores::texto_dormir_solo() {
    if (!dormir_solo) {
        std::string resto = std::string(" para ") + INDICADOR_DORMIR_SOLO.accion;
        dormir_solo = TextoIndicador{
                crear_cartel(INDICADOR_DORMIR_SOLO.tecla, COLOR_TECLA_INDICADOR),
                crear_cartel(resto, COLOR_NOMBRE)};
    }
    return *dormir_solo;
}

bool ControladorIndicadores::esta_en_su_cama(const EstadoJuego& estado) const {
    for (const PlayerState& jugador: estado.jugadores) {
        if (jugador.playerId == estado.id_propio) {
            return jugador.inBed;
        }
    }
    return false;
}

std::optional<CartelNombre> ControladorIndicadores::crear_cartel(const std::string& texto,
                                                                const SDL_Color& color) {
    if (texto.empty()) {
        return std::nullopt;
    }
    SDL2pp::Texture letras = fuente->renderizar(renderer, texto, color);
    SDL2pp::Texture sombra = fuente->renderizar(renderer, texto, COLOR_SOMBRA_NOMBRE);
    return CartelNombre{texto, std::move(letras), std::move(sombra)};
}

void ControladorIndicadores::dibujar_texto(TextoIndicador& texto, int centro_x, int abajo) {
    int ancho_tecla = ancho_de(texto.tecla);
    int ancho_total = ancho_tecla + ancho_de(texto.resto);
    int arriba = abajo - std::max(alto_de(texto.tecla), alto_de(texto.resto));
    int izquierda = centro_x - ancho_total / 2;
    if (texto.tecla) {
        dibujar_cartel(renderer, *texto.tecla, izquierda + ancho_tecla / 2, arriba);
    }
    if (texto.resto) {
        dibujar_cartel(renderer, *texto.resto,
                       izquierda + ancho_tecla + ancho_de(texto.resto) / 2, arriba);
    }
}
