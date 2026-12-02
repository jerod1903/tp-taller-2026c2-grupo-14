#ifndef GAME_DTO_H
#define GAME_DTO_H

#include <cstddef>
#include <cstdint>
#include <map>
#include <string>
#include <vector>

#include "common/farm_dto.h"
#include "common/lobby_dto.h"

// Lo que manda el cliente durante la partida: el GameOp y después su payload, si tiene.
enum class GameOp : uint8_t {
    Move = 0x01,
    LeaveGame = 0x02,  // sin payload
    SelectSlot = 0x03,
    Chat = 0x04,         // payload: string con el texto tal cual lo escribio el jugador
    Interact = 0x05,     // sin payload: el servidor decide con que interactua (ordeñar, cosechar)
    Typing = 0x06,       // payload: u8, 1 si abrio el chat y 0 si lo cerro
    EnterPortal = 0x07,  // sin payload: cruza la puerta que el jugador tiene al alcance
    Click = 0x08,        // payload: u16 x, u16 y, la celda clickeada; ahí usa el ítem elegido
    Invite = 0x09,       // sin payload: pide el código de invitación; llega por el chat
    DayReady = 0x0A,     // sin payload: dio el Ok para pasar al día siguiente
    ChestTransfer = 0x0B,     // payload: u8 side (ChestSide), u8 slot: pasa esa pila entera al otro
    CloseChest = 0x0C,        // sin payload: cerró el panel del cofre
    ChestSplit = 0x0D,        // payload: u8 side, u8 slot: pasa la mitad al primer slot vacío
    PlaceDecoration = 0x0E,   // payload: u16 x, u16 y: pone ahí el mueble del slot elegido
    RemoveDecoration = 0x0F,  // payload: u16 x, u16 y: levanta el mueble de esa celda
};

// -1, 0 o 1 en cada eje; (0, 0) frena.
struct MoveRequest {
    int8_t dirX;
    int8_t dirY;

    bool operator==(const MoveRequest&) const = default;
};


// Mensajes del servidor durante la partida: cada uno va precedido por su tag.
enum class GameMsg : uint8_t {
    LocationData,
    Snapshot,
    GameEnded,
    PlayerInfo,
    InventoryState,
    ChatMessage,
    FarmState,
    CabinState,
    DungeonState,
    DayEnded,
    ChestState,
    GameCompleted,
    CommunityState,
    InteractionSpots,
    RewardParcelState,
};

// El mundo de la partida, cuántos Snapshots por segundo manda el servidor, el máximo de jugadores
// (el ala este de la cabaña tiene una cama por jugador) y la energía y la vida máximas de un
// jugador (para las barras del HUD). Se manda al entrar.
struct LocationData {
    std::string worldId;
    uint16_t tickRate;
    uint8_t maxPlayers;
    uint16_t maxEnergy;
    uint16_t maxHealth;
};

// Las posiciones van en milésimas de celda: x = 14500 es el centro de la columna 14.
constexpr uint32_t POSITION_SCALE = 1000;

// Caja de colisión de un personaje, centrada en (x, y), en celdas. Tiene el ancho del sprite (10 de
// sus 16 píxeles) y el cliente dibuja los pies en su borde de abajo, así lo que se ve choca justo
// con las paredes. Son exactas en float: quedar pegado a una pared no la hace pisar por redondeo.
constexpr float CHARACTER_HALF_WIDTH = 0.3125f;
constexpr float CHARACTER_HALF_HEIGHT = 0.25f;

// Un jugador en un tick. (x, y) es su centro dentro del área areaId; (dirX, dirY) es hacia dónde
// camina, en -1, 0 o 1 como en un MoveRequest: (0, 0) si está quieto.
struct PlayerState {
    uint32_t playerId;
    std::string areaId;
    uint32_t x;
    uint32_t y;
    int8_t dirX;
    int8_t dirY;
    uint16_t health;
    uint16_t energy;
    uint32_t gold;
    bool unconscious = false;  // sin energía o sin vida: tirado donde cayó hasta el día siguiente
    bool inBed = false;  // parado en su propia cama: si sigue ahí a las 2:00, se recupera entero
    ItemType heldItem = ItemType::Empty;  // lo que tiene elegido en el inventario

    bool operator==(const PlayerState&) const = default;
};

enum class EntityType : uint8_t {
    Player,
    Cow,
    Chicken,
    Bed,  // la de cada jugador, con su playerId como entityId; aparece cuando entra a la partida
    Skeleton,
    Vampire,
    Vampiress,
    Orc,
    Skull,
    GreenSkull,
    Flame,
    GreenFlame,
    Spikes,
    FlamethrowerDown,
    FlamethrowerLeft,
    FlamethrowerRight,
};

// Lo que se muestra arriba de la cabeza de una entidad.
enum class Emote : uint8_t {
    None,
    CowMilkReady,  // una vaca lista para ordeñar
    Typing,        // un jugador con el chat abierto
};

// Lo que está haciendo una entidad, además de caminar. Dura mientras el servidor lo siga mandando:
// el cliente lo anima a su ritmo.
enum class EntityAction : uint8_t {
    None,
    Attacking,
    Hurt,
    Dead,  // tirado: un esqueleto hasta que revive
};

// Algo que se dibuja y se mueve, en un tick. entityId es único dentro de su tipo (una vaca puede
// tener el mismo id que un jugador); si es un Player, es su playerId. Posición y dirección como en
// PlayerState.
struct EntityState {
    uint32_t entityId;
    EntityType type;
    std::string areaId;
    uint32_t x;
    uint32_t y;
    int8_t dirX;
    int8_t dirY;
    Emote emote = Emote::None;                 // en el cable va al final, como u8
    EntityAction action = EntityAction::None;  // en el cable después del emote, como u8

    bool operator==(const EntityState&) const = default;
};

// Estado de la partida en un tick: todos los jugadores conectados y todo lo que se mueve, en
// cualquier área.
struct Snapshot {
    uint32_t tick;
    uint16_t day;          // día 1, 2, ...
    uint16_t minuteOfDay;  // minutos de juego desde las 6:00 (0..1199)
    std::vector<PlayerState> players;
    std::vector<EntityState> entities;
};

// Lo que no cambia de un jugador mientras está en la partida. Al entrar recibe el de cada jugador
// conectado, incluido él, y los demás reciben el suyo. Al salir no se avisa: deja de aparecer en
// los snapshots.
struct PlayerInfo {
    uint32_t playerId;
    std::string characterName;
    CharacterAppearance appearance;

    bool operator==(const PlayerInfo&) const = default;
};

enum class EndReason : uint8_t {
    Left,  // el jugador pidió LeaveGame: la conexión vuelve al lobby
};

// Terminó el día `day` y se está votando para pasar al siguiente: el mundo queda congelado hasta
// que todos los conectados den el Ok (DayReady). Llega al terminar el día, cada vez que alguien
// vota o entra o sale, y al que entra mientras se vota. `slept`: si este jugador estaba en su
// cama cuando terminó el día (si no, despierta con la mitad de vida y energía). Cuando empieza el
// día siguiente no se avisa: los snapshots pasan a traer day + 1.
// En el cable: tag GameMsg::DayEnded, u16 day, u8 slept, u8 ready, u8 total.
struct DayEnded {
    uint16_t day;
    bool slept;
    uint8_t ready;  // cuántos ya dieron el Ok
    uint8_t total;  // cuántos tienen que darlo

    bool operator==(const DayEnded&) const = default;
};

// Se completó el centro comunitario: el juego está terminado. Les llega a los conectados en ese
// momento, que ven la pantalla de felicitación; la partida sigue como siempre. No trae datos: el
// cliente ya sabe el día y quiénes juegan.
// En el cable: tag GameMsg::GameCompleted, sin payload.
struct GameCompleted {
    bool operator==(const GameCompleted&) const = default;
};

// Último mensaje de la partida: lo que llegue después es del lobby.
struct GameEnded {
    EndReason reason;
};

// Slot del inventario que el jugador elige: 0 a slots.size() - 1. El servidor valida el rango.
struct SelectSlotRequest {
    uint8_t slot;

    bool operator==(const SelectSlotRequest&) const = default;
};


// Si el jugador tiene el chat abierto. El cliente lo manda solo cuando cambia; los demas le ven
// el globito de "escribiendo" (Emote::Typing).
struct TypingRequest {
    bool typing;

    bool operator==(const TypingRequest&) const = default;
};

// Largo maximo de un mensaje de chat, en bytes. El servidor corta lo que sobra.
constexpr std::size_t MAX_CHAT_LENGTH = 80;

// Lo que escribio el jugador en el chat. El servidor decide a quien le llega: "@nombre texto" es
// privado para ese personaje; cualquier otro texto es publico.
struct ChatRequest {
    std::string text;

    bool operator==(const ChatRequest&) const = default;
};

struct CellRequest {
    uint16_t x;
    uint16_t y;

    bool operator==(const CellRequest&) const = default;
};

enum class ChatKind : uint8_t {
    Public,    // a todos los jugadores de la partida
    Private,   // solo al destinatario, con una copia para el que lo mando
    System,    // un aviso del servidor (por ejemplo, que el destinatario no esta conectado)
    Merchant,  // un comerciante le habla al jugador, from es su nombre
};

// Un mensaje de chat. En el cable: tag GameMsg::ChatMessage, u8 kind, from, text y to como
// strings. En System, from va vacio.
struct ChatMessage {
    ChatKind kind;
    std::string from;  // nombre del personaje que lo escribio
    std::string text;
    std::string to = "";  // destinatario de un Private; vacío en los demás

    bool operator==(const ChatMessage&) const = default;
};


struct InventorySlot {
    ItemType item;
    uint8_t quantity;
    ItemQuality quality = ItemQuality::Base;

    bool operator==(const InventorySlot&) const = default;
};


// Inventario de un jugador. Se manda al entrar y cada vez que cambia, no en cada tick.
// En el cable: tag GameMsg::InventoryState, u8 selectedSlot, u16 cantidad de slots y, por cada
// slot, u8 item, u8 quantity y u8 quality. Con selectedSlot de 0 a slots.size() - 1.
struct InventoryState {
    uint8_t selectedSlot = 0;
    std::vector<InventorySlot> slots = {};

    bool operator==(const InventoryState&) const = default;
};

// De qué inventario es un slot del panel del cofre.
enum class ChestSide : uint8_t {
    Player = 0,
    Chest = 1,
};

// Un slot del panel del cofre: de qué inventario y cuál. Lo usan ChestTransfer y ChestSplit.
struct ChestSlotRequest {
    ChestSide side;
    uint8_t slot;

    bool operator==(const ChestSlotRequest&) const = default;
};

// El cofre que el jugador tiene abierto. Llega al abrirlo, cada vez que alguien lo cambia, y con
// open = false cuando el servidor lo cierra (se alejó, cambió de área).
// En el cable: tag GameMsg::ChestState, u8 open, u16 cantidad de slots y, por cada slot, u8 item,
// u8 quantity y u8 quality.
struct ChestState {
    bool open = false;
    std::vector<InventorySlot> slots = {};

    bool operator==(const ChestState&) const = default;
};

struct OreDeposit {
    uint16_t x;
    uint16_t y;
    ItemType ore;           // Coal, Lapis, Silver, GoldOre
    uint8_t hitsTaken = 0;  // golpes de pico que ya recibió

    bool operator==(const OreDeposit&) const = default;
};

// Un cofre abandonado en la mina, sin abrir: al abrirlo con la E da oro y desaparece.
struct AbandonedChest {
    uint16_t x;
    uint16_t y;

    bool operator==(const AbandonedChest&) const = default;
};

struct DungeonState {
    std::string areaId;
    std::vector<OreDeposit> ores = {};
    std::vector<GroundItem> items = {};
    std::vector<AbandonedChest> chests = {};

    bool operator==(const DungeonState&) const = default;
};

// Cada uno de los 5 sets del centro comunitario.
enum class BundleId : uint8_t {
    Crops = 0,
    Metals = 1,
    Animals = 2,
    Money = 3,
    Combat = 4,
};

// Un ítem pedido por un set (por ej. 10 carbón o 3 frutillas).
struct BundleRequirement {
    ItemType item;
    uint16_t quantity;

    bool operator==(const BundleRequirement&) const = default;
};

// Estado de un set para el panel: en los sets de entrega trae `items` o `minGold`; el progreso
// individual de Combat viaja en CommunityState::combat.
struct BundleState {
    BundleId id;
    bool completed = false;
    std::vector<BundleRequirement> items = {};
    uint32_t minGold = 0;  // > 0 solo en Money: hay que tener más de esto para donar

    bool operator==(const BundleState&) const = default;
};

// Progreso individual del jugador en los 4 logros del set de combate.
struct CombatProgress {
    uint8_t skeletonStreak = 0;  // salas consecutivas matando al menos un esqueleto
    uint8_t skeletonTarget = 3;
    bool vampirePair = false;
    bool orcGroup = false;
    bool skullSurvived = false;

    bool operator==(const CombatProgress&) const = default;
};

// Estado del centro comunitario para un jugador: los 5 sets y su progreso propio en combate.
// Se manda completo al entrar y cada vez que cambia algo.
// En el cable: tag GameMsg::CommunityState, u16 cantidad de sets y, por cada set, u8 id,
// u8 completed, u16 cantidad de items (u8 item, u16 quantity) y u32 minGold; después
// CombatProgress: u8 skeletonStreak, u8 skeletonTarget, u8 vampirePair, u8 orcGroup,
// u8 skullSurvived.
struct CommunityState {
    std::vector<BundleState> bundles = {};
    CombatProgress combat{};

    bool operator==(const CommunityState&) const = default;
};

// Paquete de recompensas del centro comunitario en la granja para este jugador (cuando no le
// entraron todas en el inventario). Llega al entrar y cada vez que aparece, cambia o se vacía.
// En el cable: tag GameMsg::RewardParcelState, u8 present, areaId, u16 x, u16 y.
struct RewardParcelState {
    bool present = false;
    std::string areaId = "";
    uint16_t x = 0;
    uint16_t y = 0;

    bool operator==(const RewardParcelState&) const = default;
};

// Con qué puede interactuar el jugador: una puerta (se cruza con la X), un comerciante (se le habla
// con un click), un cofre (se abre con la E) o una cama (se duerme en ella).
enum class InteractionKind : uint8_t { Door, Merchant, Chest, Bed, RewardParcel };

struct InteractionSpot {
    std::string areaId;
    uint16_t x;
    uint16_t y;
    InteractionKind kind;

    bool operator==(const InteractionSpot&) const = default;
};

// Se manda una vez al entrar: las puertas y los comerciantes, y hasta dónde llega el jugador para
// cada tipo, en décimas de casilla de centro a centro. Los cofres y las camas los saca el cliente
// del estado.
// En el cable: tag GameMsg::InteractionSpots, u16 cantidad y, por cada lugar, areaId, u16 x, u16 y,
// u8 kind; después u8 cantidad y, por cada tipo, u8 kind y u8 alcance.
struct InteractionSpots {
    std::vector<InteractionSpot> spots = {};
    std::map<InteractionKind, uint8_t> reachTenths = {};

    bool operator==(const InteractionSpots&) const = default;
};

#endif  // GAME_DTO_H
