#include "server/game/commerce/merchant.h"

#include <algorithm>
#include <string>
#include <utility>
#include <vector>

#include "server/consts.h"

namespace {

constexpr const char* COMMANDS = "Comandos: /consultar_catalogo, /comprar <producto> <cantidad>, "
                                 "/vender <producto> <cantidad>";
constexpr const char* NOTHING = "nada por ahora";
constexpr const char* SALE_HEADER = "¡Hoy en oferta! ";
constexpr char PLURAL = 's';

const Offer* find_exact(const std::vector<Offer>& offers, const std::string& name) {
    for (const Offer& offer: offers) {
        if (offer.name == name) {
            return &offer;
        }
    }
    return nullptr;
}

// Tal cual y, si no está, sin la "s" del final: "vacas" -> "vaca".
const Offer* find(const std::vector<Offer>& offers, const std::string& name) {
    const Offer* found = find_exact(offers, name);
    if (found == nullptr && !name.empty() && name.back() == PLURAL) {
        found = find_exact(offers, name.substr(0, name.size() - 1));
    }
    return found;
}

// "vaca (80), gallina (20)", o NOTHING si no hay ninguna.
std::string list(const std::vector<Offer>& offers, int multiplier, int divisor) {
    if (offers.empty()) {
        return NOTHING;
    }
    std::string text;
    for (const Offer& offer: offers) {
        const int price = offer.price * multiplier / divisor;
        text += (text.empty() ? "" : ", ") + offer.name + " (" + std::to_string(price) + ")";
    }
    return text;
}

}  // namespace

Merchant::Merchant(std::string name, const Position& pos, std::vector<Offer> sells,
                   std::vector<Offer> buys, std::size_t daily_offers):
        name(std::move(name)),
        pos(pos),
        sells(std::move(sells)),
        buys(std::move(buys)),
        daily_offers(daily_offers) {
    if (this->daily_offers > 0) {
        stock = std::move(this->sells);
        fill_catalog();
    }
}

void Merchant::restock() {
    if (daily_offers == 0 || stock.empty()) {
        return;
    }
    catalog_start = (catalog_start + 1) % stock.size();
    fill_catalog();
}

std::size_t Merchant::get_catalog_start() const { return catalog_start; }

void Merchant::restore_catalog(std::size_t start) {
    if (daily_offers == 0 || stock.empty()) {
        return;
    }
    catalog_start = start % stock.size();
    fill_catalog();
}

void Merchant::fill_catalog() {
    const std::size_t count = std::min(daily_offers, stock.size());
    sells.clear();
    for (std::size_t i = 0; i < count; ++i) {
        sells.push_back(stock[(catalog_start + i) % stock.size()]);
    }
}

const std::string& Merchant::get_name() const { return name; }

const Position& Merchant::get_position() const { return pos; }

bool Merchant::occupies(const Position& cell) const {
    return cell.x == pos.x && (cell.y == pos.y || cell.y == pos.y - 1);
}

const Offer* Merchant::find_sold(const std::string& name) const { return find(sells, name); }

const Offer* Merchant::find_bought(const std::string& name) const { return find(buys, name); }

std::string Merchant::greeting() const { return "¡Hola! Soy " + name + ". " + COMMANDS; }

std::string Merchant::catalog(bool sale) const {
    const int sell_divisor = sale ? ServerConstants::SALE_BUY_DIVISOR : 1;
    const int buy_multiplier = sale ? ServerConstants::SALE_SELL_MULTIPLIER : 1;
    return std::string(sale ? SALE_HEADER : "") + "Vendo: " + list(sells, 1, sell_divisor) +
           ". Compro: " + list(buys, buy_multiplier, 1) + ".";
}
