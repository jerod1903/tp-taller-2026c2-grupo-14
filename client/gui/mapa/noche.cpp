#include "client/gui/mapa/noche.h"

#include "client/gui/mapa/constantes_noche.h"

namespace {
constexpr int MINUTOS_POR_HORA = 60;

int minuto_de_la_hora(int hora) { return (hora - HORA_INICIO_DIA) * MINUTOS_POR_HORA; }
}  // namespace

uint8_t opacidad_noche(uint16_t minuto_del_dia) {
    int empieza = minuto_de_la_hora(HORA_EMPIEZA_NOCHE);
    int cerrada = minuto_de_la_hora(HORA_NOCHE_CERRADA);
    if (minuto_del_dia <= empieza) {
        return 0;
    }
    if (minuto_del_dia >= cerrada) {
        return OPACIDAD_NOCHE;
    }
    return static_cast<uint8_t>(OPACIDAD_NOCHE * (minuto_del_dia - empieza) / (cerrada - empieza));
}
