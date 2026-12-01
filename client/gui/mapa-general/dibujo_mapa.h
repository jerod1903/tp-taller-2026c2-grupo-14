#ifndef DIBUJO_MAPA_H
#define DIBUJO_MAPA_H

#include <cstdint>
#include <map>
#include <optional>
#include <vector>

#include <SDL2/SDL.h>
#include <SDL2pp/SDL2pp.hh>

#include "client/gui/sprites/constructor_capas.h"
#include "client/mapa-general/grilla_mapa.h"
#include "common/game_dto.h"

// Lo que comparten el mapa general (M) y el minimapa del HUD.

// La grilla como textura: una casilla, un píxel, para estirarla al dibujar. Con la grilla vacía (un
// mapa sin áreas), un píxel negro.
SDL2pp::Texture textura_de_grilla(SDL2pp::Renderer& renderer, const GrillaMapa& grilla);

// El centro del jugador en casillas de la grilla (su área corrida a su lugar), o vacío si su área
// no está en el mapa general: está en un interior
std::optional<SDL_FPoint> jugador_en_grilla(const GrillaMapa& grilla, const PlayerState& jugador);

// Los jugadores en el orden en que se dibujan: el propio al final, para que quede encima
std::vector<const PlayerState*> en_orden_de_dibujo(const std::vector<PlayerState>& jugadores,
                                                   uint32_t id_propio);

// Un jugador centrado ahí: su cara, de ese lado en píxeles. Si todavía no llegó su apariencia
// (PlayerInfo), un punto blanco con borde negro, de un cuarto de ese lado de radio.
void dibujar_jugador_en_mapa(SDL2pp::Renderer& renderer, ConstructorCapas& caras,
                             const std::map<uint32_t, PlayerInfo>& info_jugadores,
                             uint32_t player_id, const SDL_FPoint& centro, int lado);

#endif
