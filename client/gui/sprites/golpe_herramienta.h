#ifndef GOLPE_HERRAMIENTA_H
#define GOLPE_HERRAMIENTA_H

#include "client/gui/sprites/animador_sprites.h"
#include "client/gui/sprites/constantes_golpe_herramienta.h"

struct GolpeHerramienta {
    double angulo;
    int dx;
    int dy;
    bool detras;
};

GolpeHerramienta golpe_de(const Golpe& golpe, Orientacion mirando, float avance);

#endif
