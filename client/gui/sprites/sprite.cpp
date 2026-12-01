#include "client/gui/sprites/sprite.h"

int Sprite::base() const {
    if (apoyo) {
        return *apoyo;
    }
    return destino.y + destino.h;
}

void Sprite::dibujar(SDL2pp::Renderer& renderer, const SDL2pp::Rect& camara) const {
    if (!destino.Intersects(camara)) {
        return;
    }
    SDL_RendererFlip volteo = SDL_FLIP_NONE;
    if (espejado) {
        volteo = SDL_FLIP_HORIZONTAL;
    }
    textura->SetColorMod(tinte.r, tinte.g, tinte.b);
    renderer.Copy(*textura, origen,
                  SDL2pp::Rect(destino.x - camara.x, destino.y - camara.y, destino.w, destino.h),
                  angulo, pivote, volteo);
}
