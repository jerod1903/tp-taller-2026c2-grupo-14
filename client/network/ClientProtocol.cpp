#include "client/network/ClientProtocol.h"

#include <optional>
#include <stdexcept>
#include <string>
#include <utility>
#include <vector>

// Formato de los mensajes (enteros en big endian, strings con largo u16 adelante,
// apariencia = hairStyle u16, hairColor u8, shirt u16, pants u16, hat u16):
//
//   Login:           op, version u8, username                    -> status u8
//   ListWorlds:      op                                          -> count u16, (worldId, name)*
//   ListMyGames:     op                                          -> count u16, (gameId u32,
//                    gameName, worldId, worldName, characterName, apariencia,
//                    isMultiplayer u8)*
//   CheckInviteCode: op, inviteCode                              -> status u8
//   CreateGame:      op, worldId, gameName, characterName, apariencia -> status u8, gameId u32
//   JoinGame:        op, inviteCode, characterName, apariencia   -> status u8, gameId u32
//   LoadGame:        op, gameId u32                              -> status u8
//   EnableMultiplayer: op, gameId u32                            -> status u8, inviteCode
//   FarmState:     areaId, count u16, (x u16, y u16, soil u8, crop u8, stage u8, needsWater u8,
//                    readyToHarvest u8)*, count u16, (x u16, y u16, item u8)*,
//                    count u16, (x u16, y u16, item u8)*
//   CabinState:    areaId, count u16, (x u16, y u16, item u8)*
//
// Durante la partida:
//   Acciones del jugador: tag GameOp u8 y su payload, ver la tabla de GameOp en common/game_dto.h
//   Mensajes del servidor, con su tag GameMsg u8 adelante:
//     LocationData:  worldId, tickRate u16, maxPlayers u8, maxEnergy u16, maxHealth u16
//     Snapshot:      tick u32, day u16, minuteOfDay u16,
//                    count u16, (playerId u32, areaId, x u32, y u32, dirX u8, dirY u8,
//                    health u16, energy u16, gold u32, unconscious u8, inBed u8, heldItem u8)*,
//                    count u16, (entityId u32, type u8, areaId, x u32, y u32, dirX u8, dirY u8,
//                    emote u8, action u8)*
//     GameEnded:     reason u8
//     PlayerInfo:    playerId u32, characterName, apariencia
//     InventoryState: selectedSlot u8, count u16, (item u8, quantity u8, quality u8)*
//     ChestState:    open u8, count u16, (item u8, quantity u8, quality u8)*
//     GameCompleted: sin payload
//
// Es el mismo que ServerProtocol. Las respuestas mandan todos los campos aunque el status no sea
// Ok, asi el largo no depende del status.

namespace {
// Las operaciones de BaseProtocol devuelven false o std::nullopt si se corto la conexion: aca se
// convierte en excepcion, asi cada metodo se lee como la secuencia del mensaje.
void ensure(bool sent) {
    if (!sent) {
        throw LobbyConnectionError("no se pudo enviar al servidor");
    }
}

template <typename T>
T ensure(std::optional<T> received) {
    if (!received) {
        throw LobbyConnectionError("el servidor cerro la conexion");
    }
    return std::move(*received);
}
}  // namespace

ClientProtocol::ClientProtocol(Socket&& socket): baseProtocol(std::move(socket)) {}

LobbyStatus ClientProtocol::login(const std::string& username) {
    ensure(sendOperation(LobbyOp::Login) && baseProtocol.send_u8(PROTOCOL_VERSION) &&
           baseProtocol.send_string(username));
    return recvStatus();
}

std::vector<WorldInfo> ClientProtocol::listWorlds() {
    ensure(sendOperation(LobbyOp::ListWorlds));
    std::vector<WorldInfo> worlds(ensure(baseProtocol.recv_u16()));
    for (WorldInfo& world: worlds) {
        world.worldId = ensure(baseProtocol.recv_string());
        world.name = ensure(baseProtocol.recv_string());
    }
    return worlds;
}

std::vector<SavedGameInfo> ClientProtocol::listMyGames() {
    ensure(sendOperation(LobbyOp::ListMyGames));
    std::vector<SavedGameInfo> games(ensure(baseProtocol.recv_u16()));
    for (SavedGameInfo& game: games) {
        game.gameId = ensure(baseProtocol.recv_u32());
        game.gameName = ensure(baseProtocol.recv_string());
        game.worldId = ensure(baseProtocol.recv_string());
        game.worldName = ensure(baseProtocol.recv_string());
        game.characterName = ensure(baseProtocol.recv_string());
        game.appearance = recvAppearance();
        game.isMultiplayer = ensure(baseProtocol.recv_u8()) != 0;
    }
    return games;
}

LobbyStatus ClientProtocol::checkInviteCode(const std::string& code) {
    ensure(sendOperation(LobbyOp::CheckInviteCode) && baseProtocol.send_string(code));
    return recvStatus();
}

GameEnteredResponse ClientProtocol::createGame(const CreateGameRequest& request) {
    ensure(sendOperation(LobbyOp::CreateGame) && baseProtocol.send_string(request.worldId) &&
           baseProtocol.send_string(request.gameName) &&
           baseProtocol.send_string(request.characterName) && sendAppearance(request.appearance));
    return recvGameEntered();
}

GameEnteredResponse ClientProtocol::joinGame(const JoinGameRequest& request) {
    ensure(sendOperation(LobbyOp::JoinGame) && baseProtocol.send_string(request.inviteCode) &&
           baseProtocol.send_string(request.characterName) && sendAppearance(request.appearance));
    return recvGameEntered();
}

GameEnteredResponse ClientProtocol::loadGame(uint32_t gameId) {
    ensure(sendOperation(LobbyOp::LoadGame) && baseProtocol.send_u32(gameId));
    return recvGameEntered();
}

EnableMultiplayerResponse ClientProtocol::enableMultiplayer(uint32_t gameId) {
    ensure(sendOperation(LobbyOp::EnableMultiplayer) && baseProtocol.send_u32(gameId));
    EnableMultiplayerResponse response{};
    response.status = recvStatus();
    response.inviteCode = ensure(baseProtocol.recv_string());
    return response;
}

// Los ids van siempre, también con un status de error (en 0).
GameEnteredResponse ClientProtocol::recvGameEntered() {
    GameEnteredResponse response{};
    response.status = recvStatus();
    response.gameId = ensure(baseProtocol.recv_u32());
    response.playerId = ensure(baseProtocol.recv_u32());
    return response;
}

void ClientProtocol::sendMove(int8_t dir_x, int8_t dir_y) {
    ensure(sendGameOp(GameOp::Move) && baseProtocol.send_u8(static_cast<uint8_t>(dir_x)) &&
           baseProtocol.send_u8(static_cast<uint8_t>(dir_y)));
}

void ClientProtocol::sendLeaveGame() { ensure(sendGameOp(GameOp::LeaveGame)); }

void ClientProtocol::sendEnterPortal() { ensure(sendGameOp(GameOp::EnterPortal)); }

void ClientProtocol::sendInvite() { ensure(sendGameOp(GameOp::Invite)); }

void ClientProtocol::sendDayReady() { ensure(sendGameOp(GameOp::DayReady)); }

void ClientProtocol::sendChestTransfer(ChestSide side, uint8_t slot) {
    ensure(sendGameOp(GameOp::ChestTransfer) && baseProtocol.send_u8(static_cast<uint8_t>(side)) &&
           baseProtocol.send_u8(slot));
}

void ClientProtocol::sendChestSplit(ChestSide side, uint8_t slot) {
    ensure(sendGameOp(GameOp::ChestSplit) && baseProtocol.send_u8(static_cast<uint8_t>(side)) &&
           baseProtocol.send_u8(slot));
}

void ClientProtocol::sendCloseChest() { ensure(sendGameOp(GameOp::CloseChest)); }

void ClientProtocol::sendSelectSlot(uint8_t slot) {
    ensure(sendGameOp(GameOp::SelectSlot) && baseProtocol.send_u8(slot));
}

ServerGameMessage ClientProtocol::recvGameMessage() {
    auto msg = static_cast<GameMsg>(ensure(baseProtocol.recv_u8()));
    switch (msg) {
        case GameMsg::LocationData:
            return recvLocationData();
        case GameMsg::Snapshot:
            return recvSnapshot();
        case GameMsg::GameEnded:
            return GameEnded{static_cast<EndReason>(ensure(baseProtocol.recv_u8()))};
        case GameMsg::PlayerInfo:
            return recvPlayerInfo();
        case GameMsg::InventoryState:
            return recvInventoryState();
        case GameMsg::ChatMessage:
            return recvChatMessage();
        case GameMsg::FarmState:
            return recvFarmState();
        case GameMsg::CabinState:
            return recvCabinState();
        case GameMsg::DungeonState:
            return recvDungeonState();
        case GameMsg::DayEnded:
            return recvDayEnded();
        case GameMsg::ChestState:
            return recvChestState();
        case GameMsg::GameCompleted:
            return GameCompleted{};
        case GameMsg::CommunityState:
            return recvCommunityState();
        case GameMsg::InteractionSpots:
            return recvInteractionSpots();
        case GameMsg::RewardParcelState:
            return recvRewardParcelState();
    }
    throw std::runtime_error("mensaje de partida desconocido");
}

void ClientProtocol::shutdown() { baseProtocol.shutdown(); }

bool ClientProtocol::sendOperation(LobbyOp op) {
    return baseProtocol.send_u8(static_cast<uint8_t>(op));
}

bool ClientProtocol::sendGameOp(GameOp op) {
    return baseProtocol.send_u8(static_cast<uint8_t>(op));
}

bool ClientProtocol::sendAppearance(const CharacterAppearance& appearance) {
    return baseProtocol.send_u16(appearance.hairStyle) &&
           baseProtocol.send_u8(appearance.hairColor) && baseProtocol.send_u16(appearance.shirt) &&
           baseProtocol.send_u16(appearance.pants) && baseProtocol.send_u16(appearance.hat);
}

void ClientProtocol::sendClick(uint16_t x, uint16_t y) {
    ensure(sendGameOp(GameOp::Click) && baseProtocol.send_u16(x) && baseProtocol.send_u16(y));
}

LobbyStatus ClientProtocol::recvStatus() {
    return static_cast<LobbyStatus>(ensure(baseProtocol.recv_u8()));
}

CharacterAppearance ClientProtocol::recvAppearance() {
    CharacterAppearance appearance{};
    appearance.hairStyle = ensure(baseProtocol.recv_u16());
    appearance.hairColor = ensure(baseProtocol.recv_u8());
    appearance.shirt = ensure(baseProtocol.recv_u16());
    appearance.pants = ensure(baseProtocol.recv_u16());
    appearance.hat = ensure(baseProtocol.recv_u16());
    return appearance;
}

LocationData ClientProtocol::recvLocationData() {
    std::string worldId = ensure(baseProtocol.recv_string());
    uint16_t tickRate = ensure(baseProtocol.recv_u16());
    uint8_t maxPlayers = ensure(baseProtocol.recv_u8());
    uint16_t maxEnergy = ensure(baseProtocol.recv_u16());
    return LocationData{std::move(worldId), tickRate, maxPlayers, maxEnergy,
                        ensure(baseProtocol.recv_u16())};
}

Snapshot ClientProtocol::recvSnapshot() {
    Snapshot snapshot{};
    snapshot.tick = ensure(baseProtocol.recv_u32());
    snapshot.day = ensure(baseProtocol.recv_u16());
    snapshot.minuteOfDay = ensure(baseProtocol.recv_u16());
    uint16_t count = ensure(baseProtocol.recv_u16());
    for (uint16_t i = 0; i < count; ++i) {
        snapshot.players.push_back(recvPlayerState());
    }
    uint16_t entity_count = ensure(baseProtocol.recv_u16());
    for (uint16_t i = 0; i < entity_count; ++i) {
        snapshot.entities.push_back(recvEntityState());
    }
    return snapshot;
}

PlayerState ClientProtocol::recvPlayerState() {
    PlayerState player{};
    player.playerId = ensure(baseProtocol.recv_u32());
    player.areaId = ensure(baseProtocol.recv_string());
    player.x = ensure(baseProtocol.recv_u32());
    player.y = ensure(baseProtocol.recv_u32());
    player.dirX = static_cast<int8_t>(ensure(baseProtocol.recv_u8()));
    player.dirY = static_cast<int8_t>(ensure(baseProtocol.recv_u8()));
    player.health = ensure(baseProtocol.recv_u16());
    player.energy = ensure(baseProtocol.recv_u16());
    player.gold = ensure(baseProtocol.recv_u32());
    player.unconscious = ensure(baseProtocol.recv_u8()) != 0;
    player.inBed = ensure(baseProtocol.recv_u8()) != 0;
    player.heldItem = static_cast<ItemType>(ensure(baseProtocol.recv_u8()));
    return player;
}

EntityState ClientProtocol::recvEntityState() {
    EntityState entity{};
    entity.entityId = ensure(baseProtocol.recv_u32());
    entity.type = static_cast<EntityType>(ensure(baseProtocol.recv_u8()));
    entity.areaId = ensure(baseProtocol.recv_string());
    entity.x = ensure(baseProtocol.recv_u32());
    entity.y = ensure(baseProtocol.recv_u32());
    entity.dirX = static_cast<int8_t>(ensure(baseProtocol.recv_u8()));
    entity.dirY = static_cast<int8_t>(ensure(baseProtocol.recv_u8()));
    entity.emote = static_cast<Emote>(ensure(baseProtocol.recv_u8()));
    entity.action = static_cast<EntityAction>(ensure(baseProtocol.recv_u8()));
    return entity;
}

PlayerInfo ClientProtocol::recvPlayerInfo() {
    PlayerInfo info{};
    info.playerId = ensure(baseProtocol.recv_u32());
    info.characterName = ensure(baseProtocol.recv_string());
    info.appearance = recvAppearance();
    return info;
}


void ClientProtocol::sendInteract() { ensure(sendGameOp(GameOp::Interact)); }

void ClientProtocol::sendTyping(bool escribiendo) {
    ensure(sendGameOp(GameOp::Typing) && baseProtocol.send_u8(static_cast<uint8_t>(escribiendo)));
}

void ClientProtocol::sendChat(const std::string& texto) {
    ensure(sendGameOp(GameOp::Chat) && baseProtocol.send_string(texto));
}

ChatMessage ClientProtocol::recvChatMessage() {
    ChatMessage mensaje{};
    mensaje.kind = static_cast<ChatKind>(ensure(baseProtocol.recv_u8()));
    mensaje.from = ensure(baseProtocol.recv_string());
    mensaje.text = ensure(baseProtocol.recv_string());
    mensaje.to = ensure(baseProtocol.recv_string());
    return mensaje;
}

DayEnded ClientProtocol::recvDayEnded() {
    uint16_t day = ensure(baseProtocol.recv_u16());
    bool slept = ensure(baseProtocol.recv_u8()) != 0;
    uint8_t ready = ensure(baseProtocol.recv_u8());
    uint8_t total = ensure(baseProtocol.recv_u8());
    return DayEnded{day, slept, ready, total};
}

FarmState ClientProtocol::recvFarmState() {
    FarmState farm{};
    farm.areaId = ensure(baseProtocol.recv_string());
    uint16_t count = ensure(baseProtocol.recv_u16());
    for (uint16_t i = 0; i < count; ++i) {
        FarmTile tile{};
        tile.x = ensure(baseProtocol.recv_u16());
        tile.y = ensure(baseProtocol.recv_u16());
        tile.soil = static_cast<SoilType>(ensure(baseProtocol.recv_u8()));
        tile.crop = static_cast<CropType>(ensure(baseProtocol.recv_u8()));
        tile.stage = ensure(baseProtocol.recv_u8());
        tile.needsWater = ensure(baseProtocol.recv_u8()) != 0;
        tile.readyToHarvest = ensure(baseProtocol.recv_u8()) != 0;
        farm.tiles.push_back(tile);
    }
    uint16_t item_count = ensure(baseProtocol.recv_u16());
    for (uint16_t i = 0; i < item_count; ++i) {
        GroundItem item{};
        item.x = ensure(baseProtocol.recv_u16());
        item.y = ensure(baseProtocol.recv_u16());
        item.item = static_cast<ItemType>(ensure(baseProtocol.recv_u8()));
        farm.items.push_back(item);
    }
    farm.decorations = recvDecorations();
    return farm;
}

CabinState ClientProtocol::recvCabinState() {
    CabinState cabin{};
    cabin.areaId = ensure(baseProtocol.recv_string());
    cabin.decorations = recvDecorations();
    return cabin;
}

InteractionSpots ClientProtocol::recvInteractionSpots() {
    InteractionSpots spots{};
    uint16_t spot_count = ensure(baseProtocol.recv_u16());
    for (uint16_t i = 0; i < spot_count; ++i) {
        InteractionSpot spot{};
        spot.areaId = ensure(baseProtocol.recv_string());
        spot.x = ensure(baseProtocol.recv_u16());
        spot.y = ensure(baseProtocol.recv_u16());
        spot.kind = static_cast<InteractionKind>(ensure(baseProtocol.recv_u8()));
        spots.spots.push_back(spot);
    }
    uint8_t reach_count = ensure(baseProtocol.recv_u8());
    for (uint8_t i = 0; i < reach_count; ++i) {
        InteractionKind kind = static_cast<InteractionKind>(ensure(baseProtocol.recv_u8()));
        spots.reachTenths[kind] = ensure(baseProtocol.recv_u8());
    }
    return spots;
}

std::vector<PlacedDecoration> ClientProtocol::recvDecorations() {
    std::vector<PlacedDecoration> decorations;
    uint16_t count = ensure(baseProtocol.recv_u16());
    for (uint16_t i = 0; i < count; ++i) {
        PlacedDecoration decoration{};
        decoration.x = ensure(baseProtocol.recv_u16());
        decoration.y = ensure(baseProtocol.recv_u16());
        decoration.item = static_cast<ItemType>(ensure(baseProtocol.recv_u8()));
        decorations.push_back(decoration);
    }
    return decorations;
}

DungeonState ClientProtocol::recvDungeonState() {
    DungeonState dungeon{};
    dungeon.areaId = ensure(baseProtocol.recv_string());
    uint16_t ore_count = ensure(baseProtocol.recv_u16());
    for (uint16_t i = 0; i < ore_count; ++i) {
        OreDeposit ore{};
        ore.x = ensure(baseProtocol.recv_u16());
        ore.y = ensure(baseProtocol.recv_u16());
        ore.ore = static_cast<ItemType>(ensure(baseProtocol.recv_u8()));
        ore.hitsTaken = ensure(baseProtocol.recv_u8());
        dungeon.ores.push_back(ore);
    }
    uint16_t item_count = ensure(baseProtocol.recv_u16());
    for (uint16_t i = 0; i < item_count; ++i) {
        GroundItem item{};
        item.x = ensure(baseProtocol.recv_u16());
        item.y = ensure(baseProtocol.recv_u16());
        item.item = static_cast<ItemType>(ensure(baseProtocol.recv_u8()));
        dungeon.items.push_back(item);
    }
    uint16_t chest_count = ensure(baseProtocol.recv_u16());
    for (uint16_t i = 0; i < chest_count; ++i) {
        AbandonedChest cofre{};
        cofre.x = ensure(baseProtocol.recv_u16());
        cofre.y = ensure(baseProtocol.recv_u16());
        dungeon.chests.push_back(cofre);
    }
    return dungeon;
}

std::vector<InventorySlot> ClientProtocol::recvSlots() {
    std::vector<InventorySlot> slots;
    uint16_t count = ensure(baseProtocol.recv_u16());
    for (uint16_t i = 0; i < count; ++i) {
        InventorySlot slot{};
        slot.item = static_cast<ItemType>(ensure(baseProtocol.recv_u8()));
        slot.quantity = ensure(baseProtocol.recv_u8());
        slot.quality = static_cast<ItemQuality>(ensure(baseProtocol.recv_u8()));
        slots.push_back(slot);
    }
    return slots;
}

InventoryState ClientProtocol::recvInventoryState() {
    InventoryState inventory{};
    inventory.selectedSlot = ensure(baseProtocol.recv_u8());
    inventory.slots = recvSlots();
    return inventory;
}

ChestState ClientProtocol::recvChestState() {
    ChestState chest{};
    chest.open = ensure(baseProtocol.recv_u8()) != 0;
    chest.slots = recvSlots();
    return chest;
}

CommunityState ClientProtocol::recvCommunityState() {
    CommunityState state{};
    uint16_t bundle_count = ensure(baseProtocol.recv_u16());
    for (uint16_t i = 0; i < bundle_count; ++i) {
        BundleState bundle{};
        bundle.id = static_cast<BundleId>(ensure(baseProtocol.recv_u8()));
        bundle.completed = ensure(baseProtocol.recv_u8()) != 0;
        uint16_t item_count = ensure(baseProtocol.recv_u16());
        for (uint16_t j = 0; j < item_count; ++j) {
            BundleRequirement req{};
            req.item = static_cast<ItemType>(ensure(baseProtocol.recv_u8()));
            req.quantity = ensure(baseProtocol.recv_u16());
            bundle.items.push_back(req);
        }
        bundle.minGold = ensure(baseProtocol.recv_u32());
        state.bundles.push_back(std::move(bundle));
    }
    state.combat.skeletonStreak = ensure(baseProtocol.recv_u8());
    state.combat.skeletonTarget = ensure(baseProtocol.recv_u8());
    state.combat.vampirePair = ensure(baseProtocol.recv_u8()) != 0;
    state.combat.orcGroup = ensure(baseProtocol.recv_u8()) != 0;
    state.combat.skullSurvived = ensure(baseProtocol.recv_u8()) != 0;
    return state;
}

RewardParcelState ClientProtocol::recvRewardParcelState() {
    RewardParcelState parcel{};
    parcel.present = ensure(baseProtocol.recv_u8()) != 0;
    parcel.areaId = ensure(baseProtocol.recv_string());
    parcel.x = ensure(baseProtocol.recv_u16());
    parcel.y = ensure(baseProtocol.recv_u16());
    return parcel;
}
