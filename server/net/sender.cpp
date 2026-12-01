#include "server/net/sender.h"

#include <memory>
#include <stdexcept>
#include <utility>
#include <variant>

#include "common/logger.h"
#include "common/net/liberror.h"

Sender::Sender(ServerProtocol& protocol, std::shared_ptr<Outbox> outbox):
        protocol(protocol), outbox(std::move(outbox)) {}

void Sender::start() {
    Thread::start();
    started = true;
}

void Sender::run() {
    try {
        while (should_keep_running() && send(outbox->pop())) {}
    } catch (const ClosedQueue&) {
    } catch (const LibError& e) {
        Logger::debug("envío cortado: {}", e.what());
    }
}

bool Sender::send(const GameMessage& message) {
    if (const LocationData* location = std::get_if<LocationData>(&message)) {
        return protocol.send_location_data(*location);
    }
    if (const PlayerInfo* info = std::get_if<PlayerInfo>(&message)) {
        return protocol.send_player_info(*info);
    }
    if (const InventoryState* inventory = std::get_if<InventoryState>(&message)) {
        return protocol.send_inventory_state(*inventory);
    }
    if (const ChatMessage* chat = std::get_if<ChatMessage>(&message)) {
        return protocol.send_chat_message(*chat);
    }
    if (const FarmState* farm = std::get_if<FarmState>(&message)) {
        return protocol.send_farm_state(*farm);
    }
    if (const CabinState* cabin = std::get_if<CabinState>(&message)) {
        return protocol.send_cabin_state(*cabin);
    }
    if (const DungeonState* dungeon = std::get_if<DungeonState>(&message)) {
        return protocol.send_dungeon_state(*dungeon);
    }
    if (const DayEnded* day = std::get_if<DayEnded>(&message)) {
        return protocol.send_day_ended(*day);
    }
    if (const ChestState* chest = std::get_if<ChestState>(&message)) {
        return protocol.send_chest_state(*chest);
    }
    if (std::holds_alternative<GameCompleted>(message)) {
        return protocol.send_game_completed();
    }
    if (const CommunityState* community = std::get_if<CommunityState>(&message)) {
        return protocol.send_community_state(*community);
    }
    if (const InteractionSpots* spots = std::get_if<InteractionSpots>(&message)) {
        return protocol.send_interaction_spots(*spots);
    }
    if (const RewardParcelState* parcel = std::get_if<RewardParcelState>(&message)) {
        return protocol.send_reward_parcel(*parcel);
    }
    return protocol.send_snapshot(std::get<Snapshot>(message));
}

void Sender::join() {
    Thread::join();
    started = false;  // El destructor no lo vuelve a joinear.
}

Sender::~Sender() {
    stop();
    try {
        outbox->close();
    } catch (const std::runtime_error&) {}
    if (started) {
        Sender::join();
    }
}
