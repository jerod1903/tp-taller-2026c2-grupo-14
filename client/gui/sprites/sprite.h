#ifndef SPRITE_H
#define SPRITE_H

#include <optional>

#include <SDL2/SDL.h>
#include <SDL2pp/SDL2pp.hh>

struct Sprite {
    SDL2pp::Texture* textura;
    SDL2pp::Rect origen;
    SDL2pp::Rect destino;
    bool espejado = false;
    SDL_Color tinte = {255, 255, 255, 255};
    std::optional<int> apoyo = std::nullopt;
    // Girado en grados, en el sentido del reloj, alrededor de `pivote` (relativo a la esquina de
    // `destino`)
    double angulo = 0.0;
    SDL2pp::Point pivote = SDL2pp::Point(0, 0);

    int base() const;
    void dibujar(SDL2pp::Renderer& renderer, const SDL2pp::Rect& camara) const;
};

#endif
