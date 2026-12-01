#include "client/gui/chat/fuente.h"

#include <string>

Fuente::Fuente(const char* ruta, int tamano): fuente(ruta, tamano) {}

SDL2pp::Texture Fuente::renderizar(SDL2pp::Renderer& renderer, const std::string& texto,
                                   const SDL_Color& color) {
    return SDL2pp::Texture(renderer, fuente.RenderUTF8_Solid(texto, color));
}

void Fuente::dibujar_centrado(SDL2pp::Renderer& renderer, const std::string& texto,
                              const SDL_Color& color, const SDL2pp::Point& centro) {
    SDL2pp::Texture textura = renderizar(renderer, texto, color);
    SDL2pp::Point tamano = textura.GetSize();
    renderer.Copy(
            textura, SDL2pp::NullOpt,
            SDL2pp::Rect(centro.x - tamano.x / 2, centro.y - tamano.y / 2, tamano.x, tamano.y));
}

int Fuente::ancho(const std::string& texto) const { return fuente.GetSizeUTF8(texto).x; }

int Fuente::alto_linea() const { return fuente.GetLineSkip(); }
