#include "server/game/sessions.h"

#include <memory>
#include <stdexcept>
#include <string>
#include <utility>

#include "common/logger.h"
#include "server/config/server_config.h"
#include "server/game/snapshot_builder.h"

Sessions::Sessions(std::string world_id, World& world, InteractionSpots spots):
        world_id(std::move(world_id)), world(world), spots(std::move(spots)) {}

void Sessions::add_player(uint32_t player_id, const GameMember& member,
                          std::shared_ptr<Outbox> outbox) {
    remove(player_id);
    world.spawn_player(player_id, member.characterName);
    send(*outbox, build_location_data(player_id));

    PlayerInfo info{player_id, member.characterName, member.appearance};
    for (const auto& [other_id, other]: players) {
        send(*outbox, other.info);
        send(*other.outbox, info);
    }
    send(*outbox, info);
    if (const Player* character = world.find_player(player_id)) {
        send(*outbox, character->get_inventory_state());
    }
    send(*outbox, SnapshotBuilder::farm_state(world.get_farm()));
    send(*outbox, SnapshotBuilder::cabin_state(world.get_cabin()));

    const Dungeon& dungeon = world.get_dungeon();
    for (int depth = 0; depth < Dungeon::LEVEL_COUNT; ++depth) {
        send(*outbox, SnapshotBuilder::dungeon_state(dungeon.level(depth)));
    }
    send(*outbox, spots);

    players.emplace(player_id, ConnectedPlayer{std::move(outbox), std::move(info)});
}

void Sessions::remove_player(uint32_t player_id) {
    auto player = players.find(player_id);
    if (player == players.end()) {
        return;
    }
    try {
        player->second.outbox->close();
    } catch (const std::runtime_error&) {}
    remove(player_id);
}

void Sessions::send_to(uint32_t player_id, const GameMessage& message) {
    auto player = players.find(player_id);
    if (player != players.end()) {
        send(*player->second.outbox, message);
    }
}

void Sessions::broadcast(const GameMessage& message) {
    for (const auto& [player_id, player]: players) {
        send(*player.outbox, message);
    }
}

std::optional<uint32_t> Sessions::find_player_by_name(const std::string& character_name) {
    for (const auto& [player_id, player]: players) {
        if (player.info.characterName == character_name) {
            return player_id;
        }
    }
    return std::nullopt;
}

void Sessions::remove(uint32_t player_id) {
    auto player = players.find(player_id);
    if (player != players.end()) {
        world.remove_player(player_id);
        players.erase(player);
    }
}

void Sessions::send(Outbox& outbox, const GameMessage& message) {
    try {
        if (!outbox.try_push(message)) {
            Logger::debug("outbox llena: se descarta un mensaje");
        }
    } catch (const ClosedQueue&) {}
}

LocationData Sessions::build_location_data(uint32_t player_id) const {
    const Player* character = const_cast<World&>(world).find_player(player_id);
    const uint16_t max_energy = static_cast<uint16_t>(character ? character->get_max_energy() :
                                                                  server_config().player.energy);
    const uint16_t max_health = static_cast<uint16_t>(character ? character->get_max_health() :
                                                                  server_config().player.health);
    return LocationData{world_id, static_cast<uint16_t>(server_config().game.tick_rate),
                        server_config().game.max_players, max_energy, max_health};
}

void Sessions::send_location_data(uint32_t player_id) {
    send_to(player_id, build_location_data(player_id));
}
