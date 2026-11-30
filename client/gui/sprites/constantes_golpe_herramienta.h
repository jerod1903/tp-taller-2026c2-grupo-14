#ifndef CONSTANTES_GOLPE_HERRAMIENTA_H
#define CONSTANTES_GOLPE_HERRAMIENTA_H

#include <chrono>
#include <map>

#include "client/gui/sprites/animador_sprites.h"
#include "common/farm_dto.h"

struct PosicionGolpe {
    double angulo_medio;
    int dx;
    int dy;
    int sentido;
};

struct Golpe {
    double barrido;
    std::chrono::duration<float> duracion;
    std::map<Orientacion, PosicionGolpe> posiciones;
};

inline const std::map<ItemType, Golpe> GOLPES = {
        {ItemType::Sword,
         {120.0,
          std::chrono::duration<float>(0.25f),
          {{Orientacion::Derecha, {45.0, 3, -12, 1}},
           {Orientacion::Izquierda, {-135.0, -3, -12, 1}},
           {Orientacion::Abajo, {135.0, 3, -11, 1}},
           {Orientacion::Arriba, {-45.0, -3, -13, 1}}}}},
        {ItemType::Pickaxe,
         {135.0,
          std::chrono::duration<float>(0.3f),
          {{Orientacion::Derecha, {22.5, 3, -12, 1}},
           {Orientacion::Izquierda, {-112.5, -3, -12, -1}},
           {Orientacion::Abajo, {90.0, 3, -11, 1}},
           {Orientacion::Arriba, {-45.0, -3, -13, 1}}}}},
        {ItemType::Shovel,
         {90.0,
          std::chrono::duration<float>(0.3f),
          {{Orientacion::Derecha, {60.0, 3, -10, 1}},
           {Orientacion::Izquierda, {-150.0, -3, -10, -1}},
           {Orientacion::Abajo, {110.0, 3, -10, 1}},
           {Orientacion::Arriba, {-45.0, -3, -13, 1}}}}},
};

#endif
