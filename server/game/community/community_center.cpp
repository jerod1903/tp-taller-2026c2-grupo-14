#include "server/game/community/community_center.h"

#include <algorithm>
#include <array>
#include <cmath>
#include <limits>
#include <map>
#include <sstream>
#include <string>
#include <utility>
#include <vector>

#include "common/farm_dto.h"
#include "common/game_dto.h"
#include "server/config/server_config.h"
#include "server/game/characters/animals/animal_kind.h"
#include "server/game/characters/player.h"
#include "server/game/commands/game_context.h"
#include "server/game/storage/item_names.h"

namespace {

constexpr float CELL_CENTER = 0.5f;
constexpr int REWARD_COWS = 1;
constexpr int REWARD_CHICKENS = 2;
constexpr float COMBAT_STAT_BOOST = 0.25f;

constexpr std::array<ItemType, 4> BUNDLE_CROPS = {
        ItemType::Strawberry,
        ItemType::Scallion,
        ItemType::Potato,
        ItemType::Pumpkin,
};

constexpr std::array<ItemType, 4> REWARD_SEEDS = {
        ItemType::StrawberrySeeds,
        ItemType::ScallionSeeds,
        ItemType::PotatoSeeds,
        ItemType::PumpkinSeeds,
};

const char* bundle_name(BundleId id) {
    switch (id) {
        case BundleId::Crops:
            return "cultivos";
        case BundleId::Metals:
            return "metales";
        case BundleId::Animals:
            return "productos animales";
        case BundleId::Money:
            return "dinero";
        case BundleId::Combat:
            return "combate";
    }
    return "";
}

std::string join_missing(const std::vector<std::string>& parts) {
    std::ostringstream out;
    out << "Falta: ";
    for (std::size_t i = 0; i < parts.size(); ++i) {
        if (i > 0) {
            out << ", ";
        }
        out << parts[i];
    }
    return out.str();
}

// Aviso por chat del sistema sin gastar energía ni tocar el inventario.
class SystemNoticeOutcome: public Outcome {
public:
    explicit SystemNoticeOutcome(std::string text): text(std::move(text)) {}

    bool apply(Player& player, GameContext& context, int) const override {
        context.sessions().send_to(player.get_id(), ChatMessage{ChatKind::System, "", text});
        return true;
    }

private:
    std::string text;
};

const Outcome& already_completed_outcome() {
    static const SystemNoticeOutcome outcome("Este set ya está completado");
    return outcome;
}

float min_distance_to_station(const Player& player, const BundleStation& station) {
    float best = std::numeric_limits<float>::max();
    for (const Position& cell: station.cells) {
        float dx = player.get_x() - (static_cast<float>(cell.x) + CELL_CENTER);
        float dy = player.get_y() - (static_cast<float>(cell.y) + CELL_CENTER);
        best = std::min(best, std::hypot(dx, dy));
    }
    return best;
}

bool pack_has_items(const Inventory& pack) {
    const std::vector<InventorySlot>& slots = pack.get_state().slots;
    return std::any_of(slots.begin(), slots.end(), [](const InventorySlot& slot) {
        return slot.item != ItemType::Empty && slot.quantity > 0;
    });
}

}  // namespace

CommunityCenter::CommunityCenter(World& world, Market& market, PlayerSessions& sessions,
                                 std::vector<BundleStation> stations):
        world(world), market(market), sessions(sessions), stations(std::move(stations)) {}

const Outcome& CommunityCenter::donate(Player& player) {
    const BundleStation* station = station_near(player);
    if (station == nullptr) {
        return Outcome::not_here();
    }
    if (is_completed(station->id)) {
        return already_completed_outcome();
    }
    std::string missing = try_fulfill(player, station->id);
    if (!missing.empty()) {
        sessions.send_to(player.get_id(), ChatMessage{ChatKind::System, "", missing});
        return Outcome::done();
    }
    mark_completed(player, station->id);
    return Outcome::done();
}

void CommunityCenter::claim_pending(Player& player) {
    uint32_t mask = player.take_pending();
    if (mask == 0) {
        return;
    }
    for (BundleId id: ALL_BUNDLES) {
        if ((mask & bundle_bit(id)) != 0) {
            apply_reward(player, id);
        }
    }
    sessions.send_to(player.get_id(), player.get_inventory_state());
    send_parcel_state(player);
}

void CommunityCenter::complete_combat(Player& player) { complete_bundle(player, BundleId::Combat); }

bool CommunityCenter::complete_bundle(Player& player, BundleId id) {
    if (is_completed(id)) {
        return false;
    }
    mark_completed(player, id);
    return true;
}

bool CommunityCenter::is_completed(BundleId id) const {
    return (completed_mask & bundle_bit(id)) != 0;
}

bool CommunityCenter::is_all_completed() const {
    return (completed_mask & ALL_BUNDLES_MASK) == ALL_BUNDLES_MASK;
}

uint32_t CommunityCenter::completed_bundles() const { return completed_mask; }

void CommunityCenter::restore_completed(uint32_t mask) { completed_mask = mask; }

const BundleStation* CommunityCenter::station_near(const Player& player) const {
    if (&player.get_location() != &world.get_town().get_community_center()) {
        return nullptr;
    }
    const float max_reach = server_config().community.reach;
    const BundleStation* nearest = nullptr;
    float nearest_dist = max_reach;
    for (const BundleStation& station: stations) {
        float dist = min_distance_to_station(player, station);
        if (dist <= nearest_dist) {
            nearest_dist = dist;
            nearest = &station;
        }
    }
    return nearest;
}

std::string CommunityCenter::try_fulfill(Player& player, BundleId id) const {
    const ServerConfig::Community& cfg = server_config().community;
    switch (id) {
        case BundleId::Crops: {
            const int req = cfg.crops_required;
            std::vector<std::string> missing;
            for (ItemType crop: BUNDLE_CROPS) {
                int have = player.count(crop, ItemQuality::Incredible) +
                           player.count(crop, ItemQuality::Perfect);
                if (have < req) {
                    missing.push_back(std::to_string(req - have) + " " + item_name(crop) +
                                      " (increíble o perfecta)");
                }
            }
            if (!missing.empty()) {
                return join_missing(missing);
            }
            for (ItemType crop: BUNDLE_CROPS) {
                int from_incredible = std::min(req, player.count(crop, ItemQuality::Incredible));
                if (from_incredible > 0) {
                    player.take(crop, ItemQuality::Incredible, from_incredible);
                }
                int from_perfect = req - from_incredible;
                if (from_perfect > 0) {
                    player.take(crop, ItemQuality::Perfect, from_perfect);
                }
            }
            return "";
        }
        case BundleId::Metals: {
            const std::array<std::pair<ItemType, int>, 4> reqs = {{
                    {ItemType::Coal, cfg.coal},
                    {ItemType::Lapis, cfg.lapis},
                    {ItemType::Silver, cfg.silver},
                    {ItemType::GoldOre, cfg.gold_ore},
            }};
            std::vector<std::string> missing;
            for (const auto& [ore, req]: reqs) {
                int have = player.count(ore);
                if (have < req) {
                    missing.push_back(std::to_string(req - have) + " " + item_name(ore));
                }
            }
            if (!missing.empty()) {
                return join_missing(missing);
            }
            for (const auto& [ore, req]: reqs) {
                player.take(ore, req);
            }
            return "";
        }
        case BundleId::Animals: {
            std::vector<std::string> missing;
            int have_milk = player.count(ItemType::Milk);
            if (have_milk < cfg.milk) {
                missing.push_back(std::to_string(cfg.milk - have_milk) + " " +
                                  item_name(ItemType::Milk));
            }
            int have_eggs = player.count(ItemType::Egg);
            if (have_eggs < cfg.eggs) {
                missing.push_back(std::to_string(cfg.eggs - have_eggs) + " " +
                                  item_name(ItemType::Egg));
            }
            if (!missing.empty()) {
                return join_missing(missing);
            }
            player.take(ItemType::Milk, cfg.milk);
            player.take(ItemType::Egg, cfg.eggs);
            return "";
        }
        case BundleId::Money: {
            if (player.get_gold() < cfg.money) {
                int needed = cfg.money - player.get_gold();
                return "Falta: " + std::to_string(needed) + " monedas de oro";
            }
            player.spend_gold(cfg.money);
            return "";
        }
        case BundleId::Combat:
            return "El set de combate se completa en la mazmorra";
    }
    return "";
}

void CommunityCenter::mark_completed(const Player& player, BundleId id) {
    const bool was_all_completed = is_all_completed();
    const uint32_t bit = bundle_bit(id);
    completed_mask |= bit;
    if (id == BundleId::Money) {
        market.schedule_sale();
    }
    world.add_pending_reward(bit);
    for (const auto& [player_id, connected_player]: world.get_players()) {
        claim_pending(*connected_player);
        send_state(player_id);
    }
    sessions.broadcast(
            ChatMessage{ChatKind::System, "",
                        "¡" + player.get_name() + " completó el set de " + bundle_name(id) + "!"});
    if (!was_all_completed && is_all_completed()) {
        sessions.broadcast(GameCompleted{});
    }
}

void CommunityCenter::apply_reward(Player& player, BundleId id) {
    const ServerConfig::Community& cfg = server_config().community;
    switch (id) {
        case BundleId::Crops: {
            const uint8_t qty = static_cast<uint8_t>(cfg.seeds_reward);
            for (ItemType seed: REWARD_SEEDS) {
                player.receive_or_reward_pack(seed, qty);
            }
            break;
        }
        case BundleId::Metals:
            player.add_gold(cfg.metals_gold);
            break;
        case BundleId::Animals:
            for (int i = 0; i < REWARD_COWS; ++i) {
                market.grant_animal(player, AnimalKind::Cow);
            }
            for (int i = 0; i < REWARD_CHICKENS; ++i) {
                market.grant_animal(player, AnimalKind::Chicken);
            }
            break;
        case BundleId::Money:
            break;
        case BundleId::Combat:
            player.boost_max_stats(COMBAT_STAT_BOOST);
            sessions.send_location_data(player.get_id());
            break;
    }
}

void CommunityCenter::send_state(uint32_t player_id) {
    if (Player* player = world.find_player(player_id)) {
        if (pack_has_items(player->reward_pack())) {
            send_parcel_state(*player);
        }
    }
    sessions.send_to(player_id, state_for(player_id));
}

const Outcome& CommunityCenter::pick_up_parcel(Player& player) {
    Farm& farm = world.get_farm();
    if (&player.get_location() != &farm) {
        return Outcome::not_here();
    }
    Inventory& pack = player.reward_pack();
    if (!pack_has_items(pack)) {
        return Outcome::not_here();
    }
    Position cell = farm.reward_parcel_cell();
    float dx = player.get_x() - (static_cast<float>(cell.x) + CELL_CENTER);
    float dy = player.get_y() - (static_cast<float>(cell.y) + CELL_CENTER);
    if (std::hypot(dx, dy) > server_config().community.reward_pack_reach) {
        return Outcome::not_here();
    }

    const uint8_t slot_count = static_cast<uint8_t>(pack.get_state().slots.size());
    uint8_t moved_total = 0;
    for (uint8_t slot = 0; slot < slot_count; ++slot) {
        moved_total = static_cast<uint8_t>(moved_total + player.take_slot(pack, slot));
    }

    if (moved_total == 0) {
        sessions.send_to(player.get_id(),
                         ChatMessage{ChatKind::System, "", ServerConstants::REWARD_PARCEL_NO_ROOM});
        return Outcome::done();
    }

    sessions.send_to(player.get_id(), player.get_inventory_state());
    send_parcel_state(player);
    if (pack_has_items(pack)) {
        sessions.send_to(player.get_id(),
                         ChatMessage{ChatKind::System, "", ServerConstants::REWARD_PARCEL_PARTIAL});
    }
    return Outcome::done();
}

RewardParcelState CommunityCenter::parcel_state_for(const Player& player) const {
    if (!pack_has_items(player.reward_pack())) {
        return RewardParcelState{};
    }
    const Farm& farm = world.get_farm();
    Position cell = farm.reward_parcel_cell();
    return RewardParcelState{true, farm.get_name(), static_cast<uint16_t>(cell.x),
                             static_cast<uint16_t>(cell.y)};
}

void CommunityCenter::send_parcel_state(const Player& player) const {
    sessions.send_to(player.get_id(), parcel_state_for(player));
}

CommunityState CommunityCenter::state_for(uint32_t player_id) const {
    const ServerConfig::Community& cfg = server_config().community;
    const uint16_t crops = static_cast<uint16_t>(cfg.crops_required);
    return CommunityState{
            {
                    BundleState{BundleId::Crops,
                                is_completed(BundleId::Crops),
                                {{ItemType::Strawberry, crops},
                                 {ItemType::Scallion, crops},
                                 {ItemType::Potato, crops},
                                 {ItemType::Pumpkin, crops}},
                                0},
                    BundleState{BundleId::Metals,
                                is_completed(BundleId::Metals),
                                {{ItemType::Coal, static_cast<uint16_t>(cfg.coal)},
                                 {ItemType::Lapis, static_cast<uint16_t>(cfg.lapis)},
                                 {ItemType::Silver, static_cast<uint16_t>(cfg.silver)},
                                 {ItemType::GoldOre, static_cast<uint16_t>(cfg.gold_ore)}},
                                0},
                    BundleState{BundleId::Animals,
                                is_completed(BundleId::Animals),
                                {{ItemType::Milk, static_cast<uint16_t>(cfg.milk)},
                                 {ItemType::Egg, static_cast<uint16_t>(cfg.eggs)}},
                                0},
                    BundleState{BundleId::Money,
                                is_completed(BundleId::Money),
                                {},
                                static_cast<uint32_t>(cfg.money)},
                    BundleState{BundleId::Combat, is_completed(BundleId::Combat), {}, 0},
            },
            combat.progress_for(player_id),
    };
}

void CommunityCenter::on_enemy_killed(const World::EnemyKill& kill) {
    Player* player = world.find_player(kill.killer_id);
    if (player == nullptr) {
        return;
    }
    if (!combat.on_kill(*player, kill, world.get_dungeon())) {
        return;
    }
    if (!is_completed(BundleId::Combat) && combat.is_done()) {
        complete_combat(*player);
        return;
    }
    for (const auto& entry: world.get_players()) {
        send_state(entry.first);
    }
}

void CommunityCenter::update_combat() {
    for (const auto& [player_id, player]: world.get_players()) {
        if (!combat.update_player(*player, world.get_dungeon())) {
            continue;
        }
        if (!is_completed(BundleId::Combat) && combat.is_done()) {
            complete_combat(*player);
            return;
        }
        for (const auto& entry: world.get_players()) {
            send_state(entry.first);
        }
    }
}

std::map<uint32_t, SavedCombat> CommunityCenter::saved_combat() const { return combat.saved(); }

void CommunityCenter::restore_combat(const std::map<uint32_t, SavedCombat>& saved) {
    combat.restore(saved);
}
