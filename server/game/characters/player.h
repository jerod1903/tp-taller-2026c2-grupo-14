#ifndef PLAYER_H
#define PLAYER_H

#include <cstdint>
#include <map>
#include <optional>
#include <string>

#include "common/game_dto.h"
#include "server/consts.h"
#include "server/game/characters/creature.h"
#include "server/game/storage/inventory.h"
#include "server/game/world/spawn_point.h"
#include "server/persistence/saved_game.h"

class Enemy;

class Player: public Creature {
public:
    Player(uint32_t id, const Position& pos, Location& location, std::string name, int health,
           float base_speed, int gold, int energy);

    const std::string& get_name() const;
    int get_gold() const;
    int get_energy() const;
    int get_max_health() const;
    int get_max_energy() const;

    // Sube la vida y la energía máximas en esa fracción (0.25 -> +25%) y suma esa mejora a
    // las actuales.
    void boost_max_stats(float fraction);
    void set_health(int amount);
    void set_energy(int amount);

    // Le suma oro (un cheat; más adelante, vender).
    void add_gold(int amount);

    // Le resta energía, sin bajar de 0: la última acción se hace aunque no le alcance.
    void spend_energy(int amount);
    // Sin energía o sin vida cae inconsciente: no hace nada más hasta el día siguiente.
    bool is_unconscious() const;
    // Despierta en su cama: descansa (rest) y queda acostado en ella (lie_in).
    void wake_up(const SpawnPoint& bed, bool slept_in_bed);
    // Recupera toda su vida y energía si durmió en su cama, si no una fracción
    // (bad_night_recovery).
    void rest(bool slept_in_bed);
    // Queda acostado en su cama, quieto.
    void lie_in(const SpawnPoint& bed);
    // A mitad de velocidad cuando está cansado (tired_energy).
    float speed() const override;
    // Gasta lo que tiene en el slot elegido (una semilla al plantar).
    void remove_selected(uint8_t quantity);
    // Lo que tiene en el slot elegido del inventario.
    ItemType selected_item() const;
    // Lo que tiene en ese slot (ItemType::Empty si está vacío o fuera de rango).
    ItemType item_at(uint8_t slot) const;

    // Con weak_health de su vida o menos: pega menos y, cerca de un vampiro muerto, lo revive.
    bool is_badly_hurt() const override;

    // Le pega con la espada si ya pasó el tiempo desde el último golpe. Si le pegó, las monedas que
    // soltó el enemigo con ese golpe (0 si no lo mató); vacío si todavía no podía pegar.
    std::optional<int> strike(Enemy& target);
    // Se lo ve usando lo que tiene en la mano attack_time segundos (la espada o una herramienta)
    void show_action();

    // Recibe el golpe y queda herido hurt_time segundos, si sigue con vida.
    void take_damage(int amount) override;
    // Lo que está haciendo, para el snapshot: atacando attack_time segundos después de cada golpe o
    // de usar una herramienta, y herido hurt_time segundos después de recibir uno. Inconsciente no
    // hace nada.
    EntityAction action() const;

    // Cuenta el tiempo entre golpes y camina.
    void update(float dt) override;

    void select_inventory_slot(uint8_t slot);
    InventoryState get_inventory_state() const;
    // Lo que se guarda de él: oro, vida, energía e inventario.
    SavedPlayer saved() const;
    void restore(const SavedPlayer& saved);
    // Si tiene el chat abierto: los demas le ven el globito de "escribiendo".
    void set_typing(bool typing);
    bool is_typing() const;
    // Agrega objetos a su inventario. Devuelve cuantos no entraron (0 si entraron todos).
    uint8_t receive(ItemType item, uint8_t quantity, ItemQuality quality = ItemQuality::Base);
    // Cuántos tiene de ese objeto, de cualquier calidad.
    int count(ItemType item) const;
    // Cuántos más de ese objeto, con calidad base, le entran en el inventario.
    int room_for(ItemType item) const;
    // Saca esa cantidad, de cualquier calidad, y devuelve cuántos sacó de cada una. Lanza
    // std::invalid_argument si no tiene tantos.
    std::map<ItemQuality, int> take(ItemType item, int quantity);
    // Pasa la pila de ese slot de su inventario a `target`. Devuelve cuántos pasaron.
    uint8_t give_slot(uint8_t slot, Inventory& target);
    // Pasa la pila de ese slot de `source` a su inventario. Devuelve cuántos pasaron.
    uint8_t take_slot(Inventory& source, uint8_t slot);
    // Pasa la pila de ese slot de su inventario al de `other`. Devuelve cuántos pasaron.
    uint8_t give_slot_to(uint8_t slot, Player& other);
    // Parte la pila de ese slot de su inventario: la mitad va al primer slot vacío.
    bool split_slot(uint8_t slot);

    // Le resta oro. false (y no cambia nada) si amount no es positivo o no le alcanza.
    bool spend_gold(int amount);

    // Cuántos tiene de ese objeto con esa calidad exacta.
    int count(ItemType item, ItemQuality quality) const;
    // Saca esa cantidad de esa calidad. Lanza std::invalid_argument si no tiene tantos.
    void take(ItemType item, ItemQuality quality, int quantity);

    // Premio: lo que no entra en el inventario queda en el paquete de la granja.
    void receive_or_reward_pack(ItemType item, uint8_t quantity);
    Inventory& reward_pack();
    const Inventory& reward_pack() const;

    // Premios de sets que todavía no cobró: una máscara de bits, uno por BundleId.
    void add_pending(uint32_t mask);
    // Devuelve la máscara y la deja en 0.
    uint32_t take_pending();
    bool has_pending() const;

    // Cuántas veces recibió daño desde que empezó la partida; la pelea lo compara.
    uint32_t hurt_count() const;


protected:
    // Gravemente herido pega menos (weak_damage de su daño).
    int attack_damage() const override;

private:
    std::string name;
    int gold;
    int energy;
    int max_health;
    int max_energy;
    Inventory inventory;
    bool typing = false;
    float attack_cooldown_left = 0;
    float attacking_left = 0;  // segundos que le quedan de verse atacando
    float hurt_left = 0;       // segundos que le quedan de verse herido

    Inventory reward_pack_inventory{ServerConstants::REWARD_PACK};
    uint32_t pending = 0;
    uint32_t hurt_total = 0;
};

#endif  // PLAYER_H
