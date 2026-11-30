#include "client/gui/sprites/golpe_herramienta.h"

GolpeHerramienta golpe_de(const Golpe& golpe, Orientacion mirando, float avance) {
    const PosicionGolpe& posicion = golpe.posiciones.at(mirando);
    double angulo = posicion.angulo_medio + posicion.sentido * (avance - 0.5) * golpe.barrido;
    bool detras = mirando == Orientacion::Arriba;
    return GolpeHerramienta{angulo, posicion.dx, posicion.dy, detras};
}
