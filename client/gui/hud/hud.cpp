#include "client/gui/hud/hud.h"

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <string>

#include "client/constants.h"
#include "client/gui/hud/marco.h"
#include "client/gui/rutas.h"

namespace {
constexpr int MINUTOS_POR_HORA = 60;
constexpr int HORAS_POR_DIA = 24;

const SDL_Color& color_barra(int porcentaje) {
    if (porcentaje <= PORCENTAJE_BARRA_BAJA) {
        return COLOR_BARRA_BAJA;
    }
    if (porcentaje <= PORCENTAJE_BARRA_MEDIA) {
        return COLOR_BARRA_MEDIA;
    }
    return COLOR_BARRA_ALTA;
}

int en_pixeles(int medida, float escala) {
    return static_cast<int>(std::lround(static_cast<float>(medida) * escala));
}

SDL2pp::Rect en_cartel(SDL2pp::Texture& icono, int x, int y, float escala) {
    int ancho = en_pixeles(icono.GetWidth(), escala);
    int alto = en_pixeles(icono.GetHeight(), escala);
    return SDL2pp::Rect(x, y + (en_pixeles(ALTO_CARA_CARTEL, escala) - alto) / 2, ancho, alto);
}
}  // namespace

int escala_del_hud(int escala_mundo) { return std::max(1, escala_mundo / 2); }

std::string texto_hora(uint16_t minuto_del_dia) {
    int minutos = minuto_del_dia / PASO_MINUTOS_RELOJ * PASO_MINUTOS_RELOJ;
    int hora = (HORA_INICIO_DIA + minutos / MINUTOS_POR_HORA) % HORAS_POR_DIA;
    char texto[] = "00:00";
    std::snprintf(texto, sizeof(texto), "%02d:%02d", hora, minutos % MINUTOS_POR_HORA);
    return texto;
}

Hud::Hud(SDL2pp::Renderer& renderer):
        fuente(RUTA_FUENTE, TAMANO_FUENTE_HUD),
        carteles(renderer, RUTA_CARTELES_HUD),
        marco(renderer, RUTA_MARCO_HUD),
        icono_reloj(renderer, RUTA_ICONO_RELOJ),
        icono_oro(renderer, RUTA_ICONO_ORO) {}

void Hud::dibujar(SDL2pp::Renderer& renderer, const EstadoJuego& estado, const PlayerState& propio,
                int escala) {
    if (estado.dia == 0 || estado.energia_maxima <= 0 || estado.vida_maxima <= 0) {
        return;
    }
    int escala_hud = escala_del_hud(escala);
    SDL2pp::Point ventana = renderer.GetOutputSize();
    int margen = MARGEN_HUD * escala_hud;
    float escala_carteles = static_cast<float>(escala_hud) * AGRANDADO_CARTELES_HUD;
    SDL2pp::Point carteles_en(ventana.x - margen - en_pixeles(ANCHO_CARTEL, escala_carteles),
                              margen);
    dibujar_carteles(renderer, estado.dia, estado.minuto_del_dia, carteles_en, escala_carteles);
    int alto_carteles = en_pixeles(PASO_CARTELES * (CANTIDAD_CARTELES - 1) + ALTO_CARTEL,
                                   escala_carteles);
    int separacion_oro = en_pixeles(SEPARACION_CARTEL_ORO, escala_carteles);
    dibujar_oro(renderer, propio.gold,
                SDL2pp::Point(carteles_en.x, carteles_en.y + alto_carteles + separacion_oro),
                escala_carteles);
    SDL2pp::Point energia_en(ventana.x - margen - ANCHO_BARRA_HUD * escala_hud,
                             ventana.y - margen - ALTO_BARRA_HUD * escala_hud);
    dibujar_barra(renderer, propio.energy, estado.energia_maxima, ETIQUETA_ENERGIA, energia_en,
                  escala_hud);
    SDL2pp::Point vida_en(energia_en.x - (ANCHO_BARRA_HUD + SEPARACION_BARRAS) * escala_hud,
                          energia_en.y);
    dibujar_barra(renderer, propio.health, estado.vida_maxima, ETIQUETA_VIDA, vida_en, escala_hud);
}

void Hud::dibujar_carteles(SDL2pp::Renderer& renderer, uint16_t dia, uint16_t minuto_del_dia,
                           const SDL2pp::Point& esquina, float escala) {
    int alto = PASO_CARTELES * (CANTIDAD_CARTELES - 1) + ALTO_CARTEL;
    int ancho_pantalla = en_pixeles(ANCHO_CARTEL, escala);
    renderer.Copy(carteles, SDL2pp::Rect(0, 0, ANCHO_CARTEL, alto),
                  SDL2pp::Rect(esquina.x, esquina.y, ancho_pantalla, en_pixeles(alto, escala)));
    escribir_centrado(renderer, PREFIJO_DIA + std::to_string(dia),
                      SDL2pp::Rect(esquina.x, esquina.y, ancho_pantalla,
                                   en_pixeles(ALTO_CARA_CARTEL, escala)));
    SDL2pp::Point cartel_hora(esquina.x, esquina.y + en_pixeles(PASO_CARTELES, escala));
    escribir_con_icono(renderer, icono_reloj, texto_hora(minuto_del_dia), cartel_hora, escala);
}

void Hud::dibujar_oro(SDL2pp::Renderer& renderer, uint32_t oro, const SDL2pp::Point& esquina,
                      float escala) {
    renderer.Copy(carteles, SDL2pp::Rect(0, 0, ANCHO_CARTEL, ALTO_CARTEL),
                  SDL2pp::Rect(esquina.x, esquina.y, en_pixeles(ANCHO_CARTEL, escala),
                               en_pixeles(ALTO_CARTEL, escala)));
    escribir_con_icono(renderer, icono_oro, std::to_string(oro), esquina, escala);
}

void Hud::escribir_con_icono(SDL2pp::Renderer& renderer, SDL2pp::Texture& icono,
                             const std::string& texto, const SDL2pp::Point& cartel, float escala) {
    renderer.Copy(icono, SDL2pp::NullOpt,
                  en_cartel(icono, cartel.x + en_pixeles(RELLENO_CARTEL, escala), cartel.y,
                            escala));
    escribir(renderer, texto, cartel.x + en_pixeles(ANCHO_CARTEL - RELLENO_CARTEL, escala),
             cartel.y + en_pixeles(ALTO_CARA_CARTEL, escala) / 2, true);
}

void Hud::dibujar_barra(SDL2pp::Renderer& renderer, uint16_t valor, int maximo,
                        const char* etiqueta, const SDL2pp::Point& esquina, int escala) {
    SDL2pp::Rect caja(esquina.x, esquina.y, ANCHO_BARRA_HUD * escala, ALTO_BARRA_HUD * escala);
    dibujar_marco(renderer, marco, caja, escala);
    int borde = BORDE_MARCO * escala;
    SDL2pp::Rect interior(caja.x + borde, caja.y + borde, caja.w - 2 * borde, caja.h - 2 * borde);
    int porcentaje = std::clamp(valor * 100 / maximo, 0, 100);
    int alto = interior.h * porcentaje / 100;
    const SDL_Color& color = color_barra(porcentaje);
    renderer.SetDrawColor(color.r, color.g, color.b, color.a);
    renderer.FillRect(SDL2pp::Rect(interior.x, interior.y + interior.h - alto, interior.w, alto));
    escribir_centrado(
            renderer, etiqueta,
            SDL2pp::Rect(caja.x, caja.y - fuente.alto_linea(), caja.w, fuente.alto_linea()));
}

void Hud::escribir(SDL2pp::Renderer& renderer, const std::string& texto, int x, int centro_y,
                   bool a_la_derecha) {
    SDL2pp::Texture sombra = fuente.renderizar(renderer, texto, COLOR_SOMBRA_HUD);
    SDL2pp::Texture frente = fuente.renderizar(renderer, texto, COLOR_TEXTO_HUD);
    SDL2pp::Point tamano = frente.GetSize();
    int izquierda = x;
    if (a_la_derecha) {
        izquierda = x - tamano.x;
    }
    SDL2pp::Point esquina(izquierda, centro_y - tamano.y / 2);
    renderer.Copy(sombra, SDL2pp::NullOpt, SDL2pp::Rect(esquina + SDL2pp::Point(1, 1), tamano));
    renderer.Copy(frente, SDL2pp::NullOpt, SDL2pp::Rect(esquina, tamano));
}

void Hud::escribir_centrado(SDL2pp::Renderer& renderer, const std::string& texto,
                            const SDL2pp::Rect& caja) {
    escribir(renderer, texto, caja.x + (caja.w + fuente.ancho(texto)) / 2, caja.y + caja.h / 2,
             true);
}
