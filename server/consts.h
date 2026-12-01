#ifndef SERVER_CONSTANTS_H
#define SERVER_CONSTANTS_H

#include <cstddef>
#include <cstdint>
#include <map>

#include "common/farm_dto.h"

class ServerConstants {
public:
    static constexpr int EXIT_OK = 0;
    static constexpr int EXIT_ERROR = 1;

    static constexpr int EXPECTED_ARGC = 2;
    static constexpr int ARG_PROGRAM_NAME = 0;
    static constexpr int ARG_SERVICENAME = 1;
    static constexpr const char* USAGE_PREFIX = "Uso: ";
    static constexpr const char* USAGE_ARGS = " <servicename>\n";
    static constexpr const char* ERROR_PREFIX = "Error: ";
    static constexpr const char* UNKNOWN_ERROR = "Error desconocido";

    static constexpr const char* EXIT_COMMAND = "q";

    static constexpr std::size_t MAX_NAME_LEN = 20;
    static constexpr std::size_t MAX_LOGGED_LEN = 2 * MAX_NAME_LEN;

    // Cantidad de slots del inventario de un jugador.
    static constexpr uint8_t PLAYER_INVENTORY_SIZE = 9;

    // Cantidad de slots del inventario de un cofre.
    static constexpr uint8_t CHEST_SIZE = 30;

    // Cantidad de semillas que se entrega el centro comunitario
    static constexpr uint8_t REWARD_PACK = 4;

    static constexpr const char* MAP_REQUIREMENTS = TALLER_MAPS_DIR "/config/map_requirements.toml";

    // Chat: "@nombre texto" es un mensaje privado para ese personaje.
    static constexpr char PRIVATE_CHAT_PREFIX = '@';
    // Chat: "$nombre [payload]" activa ese cheat; no le llega a nadie más.
    static constexpr char CHEAT_PREFIX = '$';
    // Aviso al que escribió un cheat que no existe: "Cheat desconocido: <nombre>".
    static constexpr const char* UNKNOWN_CHEAT = "Cheat desconocido: ";
    // Aviso al que mando un privado a alguien que no esta: "<nombre> no está conectado".
    static constexpr const char* NOT_CONNECTED = " no está conectado";
    // Chat: "/comando ..." es para el comerciante con el que habla el jugador.
    static constexpr char MERCHANT_COMMAND_PREFIX = '/';
    // Regalos: el receptor contesta por el chat; los avisos van como mensajes de sistema.
    static constexpr const char* ACCEPT_GIFT = "/aceptar";
    static constexpr const char* REJECT_GIFT = "/rechazar";
    static constexpr const char* GIFT_HOW_TO_ANSWER = "Escribí /aceptar o /rechazar";
    static constexpr const char* GIFT_NOTHING_SELECTED = "Elegí en la barra lo que querés regalar";
    static constexpr const char* GIFT_NOT_GIFTABLE = "Las herramientas no se regalan";
    static constexpr const char* GIFT_NONE_PENDING = "No tenés ningún regalo para contestar";
    static constexpr const char* GIFT_GONE = "El regalo ya no está";
    static constexpr const char* GIFT_NO_ROOM = "No te entra en el inventario";
    static constexpr const char* DECORATION_NOT_SELECTED =
            "Elegí en la barra el mueble que querés poner";
    static constexpr const char* DECORATION_WRONG_AREA = "Los muebles van en la granja o la cabaña";
    static constexpr const char* DECORATION_TOO_FAR = "Tiene que estar a 2 casillas o menos de vos";
    static constexpr int DECORATION_REACH = 2;
    static constexpr const char* DECORATION_CELL_TAKEN = "Ahí no se puede poner";
    static constexpr const char* DECORATION_NOTHING_HERE = "Ahí no hay ningún mueble";
    static constexpr const char* DECORATION_CHEST_IN_USE = "Alguien está usando ese cofre";
    static constexpr const char* DECORATION_CHEST_NOT_EMPTY = "Vaciá el cofre antes de levantarlo";
    static constexpr const char* DECORATION_NO_ROOM = "No te entra en el inventario";
    static constexpr const char* REWARD_PARCEL_NO_ROOM = "No te entra en el inventario";
    static constexpr const char* REWARD_PARCEL_PARTIAL =
            "Recogiste parte del paquete; queda resto por falta de espacio";
    static constexpr const char* MONEY_SALE_DAY =
            "¡Hoy el mercado tiene 50% de descuento y paga el doble por lo que vendas!";
    // Hasta dónde se indica que se puede usar una puerta y una cama, en décimas de casilla de
    // centro a centro. La puerta: la celda del jugador o una de las 4 de al lado
    // (Movement::enter_portal).
    static constexpr uint8_t DOOR_REACH_TENTHS = 10;
    static constexpr uint8_t BED_REACH_TENTHS = 15;
    // Respuestas a GameOp::Invite, por el chat como mensaje de sistema.
    static constexpr const char* INVITE_CODE = "Código para invitar: ";
    static constexpr const char* INVITE_NOT_OWNER = "Solo quien creó la partida puede invitar";
    static constexpr const char* INVITE_FAILED = "No se pudo generar el código de invitación";

    // Multiplicador del precio de venta según la calidad (enunciado, "Cuidados y calidad")
    static inline const std::map<ItemQuality, float> QUALITY_PRICE_MULTIPLIER = {
            {ItemQuality::Base, 1.0f},       {ItemQuality::Good, 1.25f},
            {ItemQuality::Excellent, 2.0f},  {ItemQuality::Incredible, 4.0f},
            {ItemQuality::Perfect, 8.0f},
    };
    static constexpr int SALE_BUY_DIVISOR = 2;
    static constexpr int SALE_SELL_MULTIPLIER = 2;
};

#endif  // SERVER_CONSTANTS_H
