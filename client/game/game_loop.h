#ifndef GAME_LOOP_H
#define GAME_LOOP_H

#include <chrono>
#include <cstdint>
#include <optional>

#include "client/game/entrada.h"
#include "client/game/estado_juego.h"
#include "client/gui/interfaz.h"
#include "client/network/enviador.h"
#include "client/network/recibidor.h"
#include "common/game_dto.h"

class GameLoop {
public:
    GameLoop(Enviador& enviador, Recibidor& recibidor, Interfaz& interfaz, uint32_t id_propio);
    std::optional<EndReason> ejecutar();

private:
    // Manda Move solo si cambio la direccion, EnterPortal con la X, lo del inventario, el chat y la
    // E, y LeaveGame si el usuario sale. Despues de salir ya no manda nada: solo se espera el
    // GameEnded, para que la conexion vuelva al lobby
    void procesar_entrada(const Entrada& entrada);
    void procesar_mensajes();
    void aplicar_ubicacion(const ServerGameMessage& mensaje);
    void aplicar_snapshot(const ServerGameMessage& mensaje);
    void aplicar_info_jugador(const ServerGameMessage& mensaje);
    void aplicar_inventario(const ServerGameMessage& mensaje);
    void aplicar_chat(const ServerGameMessage& mensaje);
    void aplicar_granja(const ServerGameMessage& mensaje);
    void aplicar_cabana(const ServerGameMessage& mensaje);
    void aplicar_mina(const ServerGameMessage& mensaje);
    void aplicar_fin_del_dia(const ServerGameMessage& mensaje);
    void aplicar_cofre(const ServerGameMessage& mensaje);
    void aplicar_juego_completado(const ServerGameMessage& mensaje);
    void aplicar_comunidad(const ServerGameMessage& mensaje);
    void aplicar_lugares_interactivos(const ServerGameMessage& mensaje);
    void aplicar_paquete_recompensa(const ServerGameMessage& mensaje);
    void aplicar_fin_partida(const ServerGameMessage& mensaje);
    Enviador& enviador;
    Recibidor& recibidor;
    Interfaz& interfaz;
    EstadoJuego estado;
    int8_t ultima_dir_x = 0;
    int8_t ultima_dir_y = 0;
    bool corriendo = true;
    std::optional<std::chrono::steady_clock::time_point> limite_salida;
    std::optional<EndReason> fin;
};

#endif
