#include "controlador_sonidos.h"

#include <string>

#include "client/audio/musica.h"
#include "client/audio/sonidos_combate.h"
#include "client/audio/sonidos_granja.h"
#include "client/config/client_config.h"
#include "client/constants.h"

void ControladorSonidos::actualizar(const EstadoJuego& estado, const PlayerState& propio,
                                    std::optional<stardew::maps::AreaType> tipo_area,
                                    std::chrono::steady_clock::time_point ahora) {
    sonar_recibidos(estado.inventario);
    sonar_granja(estado.granja, propio.areaId);
    sonar_combate(estado, propio);
    reproductor.poner_musica(musica_de(tipo_area));
    sonar_movimiento(propio, estado.tick, ahora);
}

void ControladorSonidos::alternar_musica() { reproductor.alternar_musica(); }

bool ControladorSonidos::musica_apagada() const { return reproductor.musica_apagada(); }

void ControladorSonidos::sonar_recibidos(const InventoryState& inventario) {
    for (const auto& [item, sonido]: SONIDOS_AL_RECIBIR) {
        int cantidad = 0;
        for (const InventorySlot& slot: inventario.slots) {
            if (slot.item == item) {
                cantidad += slot.quantity;
            }
        }
        if (cantidades_anteriores.contains(item) && cantidad > cantidades_anteriores.at(item)) {
            reproductor.reproducir(sonido);
        }
        cantidades_anteriores[item] = cantidad;
    }
}

void ControladorSonidos::sonar_granja(const FarmState& granja, const std::string& area_propia) {
    if (granja_anterior == granja) {
        return;
    }
    if (granja_anterior && granja.areaId == area_propia) {
        for (Sonido sonido: sonidos_granja(*granja_anterior, granja)) {
            reproductor.reproducir(sonido);
        }
    }
    granja_anterior = granja;
}

void ControladorSonidos::sonar_combate(const EstadoJuego& estado, const PlayerState& propio) {
    bool misma_area = area_anterior == propio.areaId;
    if (misma_area) {
        ItemType en_mano = ItemType::Empty;
        const InventoryState& inventario = estado.inventario;
        if (inventario.selectedSlot < inventario.slots.size()) {
            en_mano = inventario.slots[inventario.selectedSlot].item;
        }
        for (Sonido sonido: sonidos_combate(entidades_anteriores, estado.entidades, propio.areaId,
                                            propio.playerId, en_mano)) {
            reproductor.reproducir(sonido);
        }
    }
    if (estado.mina.contains(propio.areaId)) {
        const DungeonState& mina = estado.mina.at(propio.areaId);
        if (misma_area && mina_anterior && se_rompio_una_veta(*mina_anterior, mina)) {
            reproductor.reproducir(Sonido::VetaRota);
        }
        mina_anterior = mina;
    } else {
        mina_anterior.reset();
    }
    entidades_anteriores = estado.entidades;
    area_anterior = propio.areaId;
}

void ControladorSonidos::sonar_movimiento(const PlayerState& propio, uint32_t tick,
                                          std::chrono::steady_clock::time_point ahora) {
    if (tick != tick_escuchado) {
        if (propio_anterior) {
            bool tiene_direccion = propio.dirX != 0 || propio.dirY != 0;
            bool se_movio = propio.x != propio_anterior->x || propio.y != propio_anterior->y;
            caminando = tiene_direccion && se_movio;
            if (propio.gold > propio_anterior->gold) {
                reproductor.reproducir(Sonido::Moneda);
            }
            if (propio.unconscious && !propio_anterior->unconscious) {
                reproductor.reproducir(Sonido::Desmayo);
            }
        }
        propio_anterior = propio;
        tick_escuchado = tick;
    }
    if (caminando && ahora >= proximo_paso) {
        reproductor.reproducir(Sonido::Paso);
        proximo_paso = ahora + client_config().audio.intervalo_paso;
    }
}
