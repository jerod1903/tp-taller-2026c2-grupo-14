#ifndef INTERFAZ_H
#define INTERFAZ_H

#include <chrono>
#include <cstdint>
#include <map>
#include <optional>
#include <set>
#include <string>
#include <utility>
#include <vector>

#include <SDL2pp/SDL2pp.hh>

#include "client/audio/reproductor_sonidos.h"
#include "client/game/entrada.h"
#include "client/game/estado_juego.h"
#include "client/gui/calculadores/calculador_camara.h"
#include "client/gui/chat/fuente.h"
#include "client/gui/chat/panel_chat.h"
#include "client/gui/fin-del-dia/pantalla_fin_del_dia.h"
#include "client/gui/hud/hud.h"
#include "client/gui/inventario/barra_inventario.h"
#include "client/gui/inventario/panel_cofre.h"
#include "client/gui/juego-completado/pantalla_juego_completado.h"
#include "client/gui/mapa-general/mapa_general.h"
#include "client/gui/mapa-general/minimapa.h"
#include "client/gui/mapa/mapa.h"
#include "client/gui/mapa/transicion_area.h"
#include "client/gui/menu-pausa/menu_pausa.h"
#include "client/gui/sprites/capa.h"
#include "client/gui/sprites/cartel_nombre.h"
#include "client/gui/sprites/constructor_capas.h"
#include "client/gui/sprites/entidad_grafica.h"
#include "client/gui/sprites/globo.h"
#include "client/gui/sprites/pose.h"
#include "common/game_dto.h"

class Interfaz {
public:
    Interfaz();
    Entrada leer_entrada();
    void dibujar(const EstadoJuego& estado);

private:
    void actualizar_mapa(const EstadoJuego& estado);
    void actualizar_entidades(const EstadoJuego& estado,
                              std::chrono::steady_clock::time_point ahora);
    void vestir(EntidadGrafica& jugador, uint32_t player_id, const EstadoJuego& estado,
                bool recien_creado);
    void ajustar_lienzo(int ancho_area, int alto_area);
    void leer_chat(const SDL_Event& evento, Entrada& entrada);
    void leer_pausa(const SDL_Event& evento, Entrada& entrada);
    // Con la pantalla de fin de día: el Ok, la pausa, el chat y pantalla completa
    void leer_fin_del_dia(const SDL_Event& evento, Entrada& entrada);
    // Con la felicitación: Seguir jugando, la pausa, el chat y pantalla completa
    void leer_juego_completado(const SDL_Event& evento, Entrada& entrada);
    // Con un aviso abierto (fin del día, felicitación): la pausa, el chat y pantalla completa
    void leer_teclas_de_aviso(const SDL_Event& evento, Entrada& entrada);
    // Los nombres de los jugadores de la partida, para la felicitación
    std::vector<std::string> nombres_jugadores(const EstadoJuego& estado) const;
    // El fin del día y la felicitación, si están abiertos (la felicitación encima)
    void dibujar_avisos(const EstadoJuego& estado);
    // Con el mapa general abierto: el zoom, el arrastre, cerrarlo y pantalla completa
    void leer_mapa_general(const SDL_Event& evento);
    // Con el panel del cofre abierto: los clicks en sus casilleros, cerrarlo y pantalla completa
    void leer_cofre(const SDL_Event& evento, Entrada& entrada);
    bool mapa_general_abierto() const;
    CellRequest casilla_clickeada(int x, int y) const;
    void alternar_pantalla_completa();
    static Capa capa_animal(SDL2pp::Texture& hoja, const FormatoAnimacion& formato);
    void dibujar_area(const EntidadGrafica& propio, const FarmState& granja,
                      const CabinState& cabana, const std::map<std::string, DungeonState>& mina,
                      std::chrono::steady_clock::time_point ahora);
    std::optional<Sprite> sprite_golpe_espada(const EntidadGrafica& entidad,
                                              std::chrono::steady_clock::time_point ahora);
    std::optional<Sprite> sprite_en_mano(const EntidadGrafica& entidad,
                                         std::chrono::steady_clock::time_point ahora);
    void dibujar_tierra(const FarmState& granja, const SDL2pp::Rect& camara);
    std::optional<Sprite> sprite_objeto(const GroundItem& objeto);
    Sprite sprite_veta(const OreDeposit& veta);
    Sprite sprite_cultivo(const FarmTile& celda);
    void dibujar_aviso(const FarmTile& celda, const SDL2pp::Rect& camara);
    void dibujar_inventario(const EstadoJuego& estado);
    void actualizar_nombres(const EstadoJuego& estado);
    void dibujar_nombres(const std::string& area, std::chrono::steady_clock::time_point ahora);
    int alto_nombre() const;
    void congelar_lienzo(std::chrono::steady_clock::time_point ahora);
    void oscurecer(uint8_t opacidad);
    void actualizar_sonidos(const EstadoJuego& estado, std::chrono::steady_clock::time_point ahora);
    void sonar_granja(const FarmState& granja, const std::string& area_propia);
    SDL2pp::SDL sdl;
    ReproductorSonidos reproductor;
    SDL2pp::SDLImage sdl_image;
    SDL2pp::Window ventana;
    SDL2pp::Renderer renderer;
    ConstructorCapas constructor_capas;
    SDL2pp::Texture hoja_vaca;
    SDL2pp::Texture hoja_gallina;
    SDL2pp::Texture hoja_cultivos;
    SDL2pp::Texture hoja_minerales;
    SDL2pp::Texture icono_regadera;
    std::map<EntityType, Aspecto> aspectos;
    // Las que tienen una hoja por pose (HOJAS_POR_POSE): se dibujan con la de lo que estén
    // haciendo. Las texturas van por ruta.
    std::map<std::string, SDL2pp::Texture> hojas_por_pose;
    std::map<EntityType, std::map<Pose, Aspecto>> aspectos_por_pose;
    CalculadorCamara calculador_camara;
    std::optional<SDL2pp::Texture> lienzo;
    std::optional<SDL2pp::Rect> camara;
    int escala = 1;
    int escala_interfaz = 1;
    bool pantalla_completa = false;
    std::optional<Mapa> mapa;
    // Se arma junto con el mapa, con el mismo mundo
    std::optional<MapaGeneral> mapa_general;
    std::optional<Minimapa> minimapa;
    std::string mundo_del_mapa;
    std::map<std::pair<EntityType, uint32_t>, EntidadGrafica> entidades;
    std::vector<EntityState> camas;
    BarraInventario barra;
    PanelCofre panel_cofre;  // después de barra: dibuja con sus casilleros
    // Si se está mostrando (se decide al dibujar, con el estado)
    bool cofre_abierto = false;
    Fuente fuente;
    Fuente fuente_titulo;
    Fuente fuente_nombres;
    std::map<uint32_t, CartelNombre> nombres;
    PanelChat panel_chat;
    MenuPausa menu_pausa;
    PantallaFinDelDia pantalla_fin_del_dia;
    // Si se está mostrando (se decide al dibujar, con el estado)
    bool fin_del_dia_abierto = false;
    PantallaJuegoCompletado pantalla_juego_completado;
    // Si se está mostrando (se decide al dibujar, con el estado)
    bool juego_completado_abierto = false;
    Hud hud;
    std::optional<std::string> borrador;
    Globo globo;
    TransicionArea transicion;
    std::optional<SDL2pp::Texture> congelado;
    std::string area_anterior;
    std::map<ItemType, SDL2pp::Texture> objetos_piso;
    std::set<uint32_t> vestidos;
    std::optional<uint32_t> tick_escuchado;
    std::optional<PlayerState> propio_anterior;
    bool caminando = false;
    std::chrono::steady_clock::time_point proximo_paso;
    std::map<ItemType, int> cantidades_anteriores;
    std::optional<FarmState> granja_anterior;
};

#endif
