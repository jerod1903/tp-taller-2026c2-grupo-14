#include "client/gui/fin-del-dia/pantalla_fin_del_dia.h"

#include <string>

#include "client/constants.h"
#include "client/gui/fondo/oscurecer_ventana.h"
#include "client/gui/rutas.h"

PantallaFinDelDia::PantallaFinDelDia(SDL2pp::Renderer& renderer, Fuente& fuente,
                                     Fuente& fuente_titulo):
        textura_boton(renderer, RUTA_BOTON_MENU), fuente(fuente), fuente_titulo(fuente_titulo) {}

bool PantallaFinDelDia::leer(const SDL_Event& evento, const SDL2pp::Point& tamano_ventana) const {
    if (evento.type == SDL_MOUSEBUTTONDOWN && evento.button.button == SDL_BUTTON_LEFT) {
        return boton(tamano_ventana).Contains(SDL2pp::Point(evento.button.x, evento.button.y));
    }
    return evento.type == SDL_KEYDOWN && !evento.key.repeat && evento.key.keysym.sym == SDLK_SPACE;
}

void PantallaFinDelDia::dibujar(SDL2pp::Renderer& renderer, const SDL2pp::Point& tamano_ventana,
                                const DayEnded& fin, bool listo) {
    oscurecer_ventana(renderer, tamano_ventana);
    SDL2pp::Rect rect = boton(tamano_ventana);
    int centro_x = tamano_ventana.x / 2;
    fuente_titulo.dibujar_centrado(
            renderer, TITULO_FIN_DEL_DIA + std::to_string(fin.day), COLOR_TITULO_PAUSA,
            SDL2pp::Point(centro_x, rect.y - 2 * SEPARACION_TEXTOS_FIN_DEL_DIA));
    const char* como_durmio = TEXTO_NO_DURMIO;
    if (fin.slept) {
        como_durmio = TEXTO_DURMIO;
    }
    fuente.dibujar_centrado(renderer, como_durmio, COLOR_TEXTO_BOTON,
                            SDL2pp::Point(centro_x, rect.y - SEPARACION_TEXTOS_FIN_DEL_DIA));
    SDL2pp::Point centro_boton(centro_x, rect.y + rect.h / 2);
    if (listo) {
        fuente.dibujar_centrado(renderer,
                                TEXTO_ESPERANDO + std::string(" (") + std::to_string(fin.ready) +
                                        "/" + std::to_string(fin.total) + ")",
                                COLOR_TEXTO_BOTON, centro_boton);
        return;
    }
    renderer.Copy(textura_boton, SDL2pp::NullOpt, rect);
    fuente.dibujar_centrado(renderer, TEXTO_OK, COLOR_TEXTO_BOTON, centro_boton);
}

SDL2pp::Rect PantallaFinDelDia::boton(const SDL2pp::Point& tamano_ventana) const {
    int ancho = textura_boton.GetWidth();
    int alto = textura_boton.GetHeight();
    return SDL2pp::Rect((tamano_ventana.x - ancho) / 2, (tamano_ventana.y - alto) / 2, ancho, alto);
}
