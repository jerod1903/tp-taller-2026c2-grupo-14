#include "client/gui/sprites/golpe_herramienta.h"

#include <gtest/gtest.h>

namespace {
const Golpe& espada() { return GOLPES.at(ItemType::Sword); }
const Golpe& pico() { return GOLPES.at(ItemType::Pickaxe); }
}  // namespace

TEST(GolpeHerramientaTest, EnLaMitadApuntaAlMedioDelBarrido) {
    GolpeHerramienta golpe = golpe_de(espada(), Orientacion::Derecha, 0.5f);
    EXPECT_DOUBLE_EQ(golpe.angulo, espada().posiciones.at(Orientacion::Derecha).angulo_medio);
}

TEST(GolpeHerramientaTest, BarreDeUnLadoAlOtro) {
    double medio = espada().posiciones.at(Orientacion::Abajo).angulo_medio;
    EXPECT_DOUBLE_EQ(golpe_de(espada(), Orientacion::Abajo, 0.0f).angulo,
                     medio - espada().barrido / 2);
    EXPECT_DOUBLE_EQ(golpe_de(espada(), Orientacion::Abajo, 1.0f).angulo,
                     medio + espada().barrido / 2);
}

TEST(GolpeHerramientaTest, MirandoArribaQuedaDetras) {
    EXPECT_TRUE(golpe_de(espada(), Orientacion::Arriba, 0.5f).detras);
    EXPECT_FALSE(golpe_de(espada(), Orientacion::Abajo, 0.5f).detras);
    EXPECT_TRUE(golpe_de(pico(), Orientacion::Arriba, 0.5f).detras);
}

TEST(GolpeHerramientaTest, IzquierdaEsElEspejoDeDerecha) {
    GolpeHerramienta derecha = golpe_de(espada(), Orientacion::Derecha, 0.5f);
    GolpeHerramienta izquierda = golpe_de(espada(), Orientacion::Izquierda, 0.5f);
    EXPECT_EQ(izquierda.dx, -derecha.dx);
    EXPECT_EQ(izquierda.dy, derecha.dy);
}

TEST(GolpeHerramientaTest, ElPicoAIzquierdaGiraAlReves) {
    double inicio = golpe_de(pico(), Orientacion::Izquierda, 0.0f).angulo;
    double fin = golpe_de(pico(), Orientacion::Izquierda, 1.0f).angulo;
    EXPECT_GT(inicio, fin);
}

TEST(GolpeHerramientaTest, SoloTienenGolpeLasHerramientasDeLaTabla) {
    EXPECT_TRUE(GOLPES.contains(ItemType::Pickaxe));
    EXPECT_FALSE(GOLPES.contains(ItemType::Milk));
}
