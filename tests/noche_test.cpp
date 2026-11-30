#include "client/gui/mapa/noche.h"

#include <gtest/gtest.h>

#include "client/gui/mapa/constantes_noche.h"

namespace {
uint16_t minuto_de(int hora) { return static_cast<uint16_t>((hora - HORA_INICIO_DIA) * 60); }
}  // namespace

TEST(NocheTest, DeDiaNoOscurece) {
    EXPECT_EQ(opacidad_noche(0), 0);
    EXPECT_EQ(opacidad_noche(minuto_de(HORA_EMPIEZA_NOCHE)), 0);
}

TEST(NocheTest, SeOscureceDeAPocoHastaLaNocheCerrada) {
    uint8_t temprano = opacidad_noche(minuto_de(HORA_EMPIEZA_NOCHE) + 30);
    uint8_t tarde = opacidad_noche(minuto_de(HORA_NOCHE_CERRADA) - 30);
    EXPECT_GT(temprano, 0);
    EXPECT_GT(tarde, temprano);
    EXPECT_LT(tarde, OPACIDAD_NOCHE);
}

TEST(NocheTest, ConLaNocheCerradaQuedaAlMaximo) {
    EXPECT_EQ(opacidad_noche(minuto_de(HORA_NOCHE_CERRADA)), OPACIDAD_NOCHE);
    EXPECT_EQ(opacidad_noche(minuto_de(HORA_NOCHE_CERRADA) + 120), OPACIDAD_NOCHE);
}
