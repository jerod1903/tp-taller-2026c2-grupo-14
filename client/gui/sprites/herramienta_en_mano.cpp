#include "client/gui/sprites/herramienta_en_mano.h"

#include "client/gui/sprites/constantes_herramienta_en_mano.h"

std::optional<HerramientaEnMano> herramienta_en_mano_de(ItemType item, Orientacion mirando,
                                                        int ancho_icono, float escala) {
    auto empunadura = EMPUNADURAS.find(item);
    if (empunadura == EMPUNADURAS.end()) {
        return std::nullopt;
    }
    const auto& [mano_x, mano_y, espejada, detras] = POSICIONES_EN_MANO.at(mirando);
    int agarre_x = static_cast<int>(empunadura->second.first * escala);
    int agarre_y = static_cast<int>(empunadura->second.second * escala);
    if (espejada) {
        agarre_x = ancho_icono - 1 - agarre_x;
    }
    return HerramientaEnMano{mano_x - agarre_x, mano_y - agarre_y, espejada, detras};
}
