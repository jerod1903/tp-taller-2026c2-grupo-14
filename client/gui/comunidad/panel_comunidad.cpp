#include "client/gui/comunidad/panel_comunidad.h"

#include <algorithm>
#include <map>
#include <sstream>
#include <string>
#include <utility>
#include <vector>

#include "client/constants.h"
#include "client/gui/fondo/oscurecer_ventana.h"
#include "client/gui/hud/marco.h"
#include "client/gui/rutas.h"

namespace {

constexpr int ANCHO_PANEL = 560;
constexpr int MARGEN_INTERNO = 28;
constexpr int LADO_CASILLA = 14;
constexpr int SEPARACION_CASILLA = 10;
constexpr int SEPARACION_SUBLINEA = 4;
constexpr int SEPARACION_SET = 12;

std::string nombre_item(ItemType item) {
    static const std::map<ItemType, std::string> nombres = {
            {ItemType::Milk, "leche"},
            {ItemType::Egg, "huevo"},
            {ItemType::Strawberry, "frutilla"},
            {ItemType::Scallion, "cebolla de verdeo"},
            {ItemType::Potato, "papa"},
            {ItemType::Pumpkin, "calabaza"},
            {ItemType::Coal, "carbón"},
            {ItemType::Lapis, "lapislázuli"},
            {ItemType::Silver, "plata"},
            {ItemType::GoldOre, "oro"},
    };
    auto it = nombres.find(item);
    return it != nombres.end() ? it->second : "objeto";
}

std::string titulo_set(BundleId id) {
    switch (id) {
        case BundleId::Crops:
            return "Cultivos (calidad increíble o perfecta)";
        case BundleId::Metals:
            return "Metales";
        case BundleId::Animals:
            return "Productos animales";
        case BundleId::Money:
            return "Dinero";
        case BundleId::Combat:
            return "Combate";
    }
    return "";
}

std::string resumen_items(const std::vector<BundleRequirement>& items) {
    std::ostringstream out;
    for (std::size_t i = 0; i < items.size(); ++i) {
        if (i > 0) {
            out << ", ";
        }
        out << items[i].quantity << " " << nombre_item(items[i].item);
    }
    return out.str();
}

void dibujar_texto(SDL2pp::Renderer& renderer, Fuente& f, const std::string& texto,
                   const SDL_Color& color, int x, int y) {
    if (texto.empty()) {
        return;
    }
    SDL2pp::Texture tex = f.renderizar(renderer, texto, color);
    renderer.Copy(tex, SDL2pp::NullOpt, SDL2pp::Rect(x, y, tex.GetWidth(), tex.GetHeight()));
}

void dibujar_casilla(SDL2pp::Renderer& renderer, int x, int y, bool tildada) {
    SDL2pp::Rect caja(x, y, LADO_CASILLA, LADO_CASILLA);
    renderer.SetDrawColor(COLOR_FONDO_CASILLERO.r, COLOR_FONDO_CASILLERO.g, COLOR_FONDO_CASILLERO.b,
                          255);
    renderer.FillRect(caja);
    SDL_Color borde = tildada ? COLOR_BARRA_ALTA : COLOR_BORDE_CASILLERO;
    renderer.SetDrawColor(borde.r, borde.g, borde.b, 255);
    renderer.DrawRect(caja);
    if (tildada) {
        renderer.SetDrawColor(COLOR_BARRA_ALTA.r, COLOR_BARRA_ALTA.g, COLOR_BARRA_ALTA.b, 255);
        renderer.DrawLine(x + 3, y + LADO_CASILLA / 2, x + LADO_CASILLA / 2 - 1,
                          y + LADO_CASILLA - 4);
        renderer.DrawLine(x + LADO_CASILLA / 2 - 1, y + LADO_CASILLA - 4, x + LADO_CASILLA - 3,
                          y + 3);
    }
}

}  // namespace

PanelComunidad::PanelComunidad(SDL2pp::Renderer& renderer, Fuente& fuente, Fuente& fuente_titulo):
        marco(renderer, RUTA_MARCO_HUD), fuente(fuente), fuente_titulo(fuente_titulo) {}

void PanelComunidad::abrir() { visible = true; }

void PanelComunidad::cerrar() { visible = false; }

bool PanelComunidad::abierto() const { return visible; }

void PanelComunidad::leer(const SDL_Event& evento) {
    if (evento.type == SDL_KEYDOWN && !evento.key.repeat) {
        SDL_Keycode tecla = evento.key.keysym.sym;
        if (tecla == SDLK_c || tecla == SDLK_ESCAPE) {
            visible = false;
        }
    }
}

void PanelComunidad::dibujar(SDL2pp::Renderer& renderer, const SDL2pp::Point& tamano_ventana,
                             const CommunityState& comunidad, int escala) {
    oscurecer_ventana(renderer, tamano_ventana);

    const int alto_linea = fuente.alto_linea();
    const int alto_titulo = fuente_titulo.alto_linea();
    const int alto_contenido =
            alto_titulo + MARGEN_INTERNO +
            static_cast<int>(comunidad.bundles.size()) * (2 * alto_linea + SEPARACION_SET) +
            4 * (alto_linea + SEPARACION_SUBLINEA) + alto_linea + 2 * MARGEN_INTERNO;
    const int ancho = std::min(ANCHO_PANEL, tamano_ventana.x - 2 * MARGEN_INTERNO);
    const int alto = std::min(alto_contenido, tamano_ventana.y - 2 * MARGEN_INTERNO);
    const SDL2pp::Rect cuadro((tamano_ventana.x - ancho) / 2, (tamano_ventana.y - alto) / 2, ancho,
                              alto);

    dibujar_marco(renderer, marco, cuadro, std::max(1, escala));

    const int x_izq = cuadro.x + MARGEN_INTERNO;
    int y = cuadro.y + MARGEN_INTERNO;

    fuente_titulo.dibujar_centrado(renderer, "Centro comunitario", COLOR_TITULO_PAUSA,
                                   SDL2pp::Point(cuadro.x + cuadro.w / 2, y + alto_titulo / 2));
    y += alto_titulo + SEPARACION_SET;

    if (comunidad.bundles.empty()) {
        fuente.dibujar_centrado(renderer, "Cargando estado...", COLOR_TEXTO_BOTON,
                                SDL2pp::Point(cuadro.x + cuadro.w / 2, cuadro.y + cuadro.h / 2));
    }

    for (const BundleState& bundle: comunidad.bundles) {
        dibujar_casilla(renderer, x_izq, y + (alto_linea - LADO_CASILLA) / 2, bundle.completed);
        SDL_Color color_titulo = bundle.completed ? COLOR_BARRA_ALTA : COLOR_TITULO_PAUSA;
        dibujar_texto(renderer, fuente, titulo_set(bundle.id), color_titulo,
                      x_izq + LADO_CASILLA + SEPARACION_CASILLA, y);
        y += alto_linea + SEPARACION_SUBLINEA;

        const int x_detalle = x_izq + LADO_CASILLA + SEPARACION_CASILLA;
        if (bundle.id == BundleId::Combat) {
            const CombatProgress& c = comunidad.combat;
            const std::vector<std::pair<bool, std::string>> hitos = {
                    {bundle.completed || c.skeletonStreak >= c.skeletonTarget,
                     "3 esqueletos en salas seguidas (" + std::to_string(c.skeletonStreak) + "/" +
                             std::to_string(c.skeletonTarget) + ")"},
                    {bundle.completed || c.vampirePair, "2 vampiros de una pareja"},
                    {bundle.completed || c.orcGroup, "4 orcos de un grupo"},
                    {bundle.completed || c.skullSurvived, "Sobrevivir a calavera sin daño"},
            };
            for (const auto& [hecho, texto]: hitos) {
                dibujar_casilla(renderer, x_detalle, y + (alto_linea - LADO_CASILLA) / 2, hecho);
                dibujar_texto(renderer, fuente, texto,
                              hecho ? COLOR_BARRA_ALTA : COLOR_TEXTO_BOTON,
                              x_detalle + LADO_CASILLA + SEPARACION_CASILLA, y);
                y += alto_linea + SEPARACION_SUBLINEA;
            }
        } else if (bundle.id == BundleId::Money) {
            dibujar_texto(renderer, fuente,
                          "Más de " + std::to_string(bundle.minGold) + " monedas de oro",
                          COLOR_TEXTO_BOTON, x_detalle, y);
            y += alto_linea;
        } else {
            dibujar_texto(renderer, fuente, resumen_items(bundle.items), COLOR_TEXTO_BOTON,
                          x_detalle, y);
            y += alto_linea;
        }
        y += SEPARACION_SET;
    }

    fuente.dibujar_centrado(
            renderer, "Presioná C o Esc para cerrar", COLORES_CHAT.at(ChatKind::System),
            SDL2pp::Point(cuadro.x + cuadro.w / 2, cuadro.y + cuadro.h - MARGEN_INTERNO / 2));
}
