#ifndef PANEL_COMUNIDAD_H
#define PANEL_COMUNIDAD_H

#include <SDL2/SDL.h>
#include <SDL2pp/SDL2pp.hh>

#include "client/gui/chat/fuente.h"
#include "common/game_dto.h"

// El panel del centro comunitario (tecla C): muestra los 5 sets, cuáles están completos y el
// progreso individual en el set de combate.
class PanelComunidad {
public:
    PanelComunidad(SDL2pp::Renderer& renderer, Fuente& fuente, Fuente& fuente_titulo);

    void abrir();
    void cerrar();
    bool abierto() const;
    void leer(const SDL_Event& evento);
    void dibujar(SDL2pp::Renderer& renderer, const SDL2pp::Point& tamano_ventana,
                 const CommunityState& comunidad, int escala);

private:
    SDL2pp::Texture marco;
    Fuente& fuente;
    Fuente& fuente_titulo;
    bool visible = false;
};

#endif
