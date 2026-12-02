#include "interfaz.h"

#include <algorithm>
#include <map>
#include <set>
#include <string>
#include <utility>
#include <vector>

#include <SDL_image.h>

#include "client/config/client_config.h"
#include "client/constants.h"
#include "client/gui/mapa/noche.h"
#include "client/gui/rutas.h"
#include "client/gui/sprites/constantes_herramienta_en_mano.h"
#include "client/gui/sprites/golpe_herramienta.h"
#include "client/gui/sprites/herramienta_en_mano.h"
#include "client/mapa-general/grilla_mapa.h"
#include "client/mapa-general/mundo.h"
#include "common/decoration.h"
#include "common/map/CabinInterior.h"

Interfaz::Interfaz():
        sdl(SDL_INIT_VIDEO),
        sdl_image(IMG_INIT_PNG),
        ventana("Jueguito", SDL_WINDOWPOS_CENTERED, SDL_WINDOWPOS_CENTERED,
                client_config().ventana.ancho, client_config().ventana.alto,
                SDL_WINDOW_SHOWN | SDL_WINDOW_RESIZABLE),
        renderer(ventana, -1,
                 SDL_RENDERER_ACCELERATED | SDL_RENDERER_PRESENTVSYNC | SDL_RENDERER_TARGETTEXTURE),
        constructor_capas(renderer),
        hoja_vaca(renderer, RUTA_HOJA_VACA),
        hoja_gallina(renderer, RUTA_HOJA_GALLINA),
        hoja_cultivos(renderer, RUTA_HOJA_CULTIVOS),
        hoja_minerales(renderer, RUTA_HOJA_MINERALES),
        cofre_abandonado(renderer, RUTA_COFRE_ABANDONADO),
        icono_regadera(renderer, RUTA_ICONO_REGADERA),
        textura_paquete(renderer, RUTA_PAQUETE_RECOMPENSA),
        aspectos{{EntityType::Player, {&FORMATO_PERSONAJE, {}}},
                 {EntityType::Cow, {&FORMATO_VACA, {capa_animal(hoja_vaca, FORMATO_VACA)}}},
                 {EntityType::Chicken,
                  {&FORMATO_GALLINA, {capa_animal(hoja_gallina, FORMATO_GALLINA)}}}},
        barra(renderer),
        panel_cofre(renderer, barra),
        fuente(RUTA_FUENTE, TAMANO_FUENTE_CHAT),
        fuente_titulo(RUTA_FUENTE, TAMANO_FUENTE_TITULO),
        controlador_nombres(renderer),
        controlador_indicadores(renderer),
        panel_chat(fuente),
        menu_pausa(renderer, fuente, fuente_titulo),
        pantalla_fin_del_dia(renderer, fuente, fuente_titulo),
        pantalla_juego_completado(renderer, fuente, fuente_titulo),
        panel_comunidad(renderer, fuente, fuente_titulo),
        hud(renderer),
        lector(ventana, renderer, controlador_sonidos, menu_pausa, pantalla_fin_del_dia,
               pantalla_juego_completado, panel_cofre, panel_comunidad, mapa_general),
        dibujador_globos(renderer),
        transicion(DURACION_TRANSICION) {
    for (const auto& [item, ruta]: RUTAS_ICONOS) {
        objetos_piso.try_emplace(item, renderer, ruta);
    }
    for (const auto& [tipo, hojas]: HOJAS_POR_POSE) {
        for (const auto& [pose, hoja]: hojas) {
            SDL2pp::Texture& textura =
                    hojas_por_pose.try_emplace(hoja.ruta, renderer, hoja.ruta).first->second;
            Capa capa = capa_animal(textura, hoja.formato);
            capa.desplazamiento = SDL2pp::Point(hoja.corrimiento_x, hoja.corrimiento_y);
            if (TINTES.contains(tipo)) {
                capa.tinte = TINTES.at(tipo);
            }
            aspectos_por_pose[tipo].emplace(pose, Aspecto{&hoja.formato, {capa}});
        }
    }
}

Capa Interfaz::capa_animal(SDL2pp::Texture& hoja, const FormatoAnimacion& formato) {
    SDL2pp::Point cuadro(formato.ancho_cuadro, formato.alto_cuadro);
    return Capa{&hoja, TipoCapa::PorCuadro, SDL2pp::Point(0, 0), cuadro, SDL2pp::Point(0, 0)};
}

namespace {
const PlayerState* buscar_jugador(const EstadoJuego& estado, uint32_t player_id) {
    for (const PlayerState& jugador: estado.jugadores) {
        if (jugador.playerId == player_id) {
            return &jugador;
        }
    }
    return nullptr;
}

bool inconsciente(const EstadoJuego& estado, uint32_t player_id) {
    const PlayerState* jugador = buscar_jugador(estado, player_id);
    return jugador != nullptr && jugador->unconscious;
}

std::optional<ItemType> item_en_mano(const EstadoJuego& estado, uint32_t player_id) {
    const PlayerState* jugador = buscar_jugador(estado, player_id);
    if (!jugador || jugador->heldItem == ItemType::Empty) {
        return std::nullopt;
    }
    return jugador->heldItem;
}

bool esta_mas_atras(const Sprite& a, const Sprite& b) { return a.base() < b.base(); }
}  // namespace

Entrada Interfaz::leer_entrada() {
    Vista vista{
            escala,       escala_interfaz, camara, fin_del_dia_abierto, juego_completado_abierto,
            cofre_abierto};
    return lector.leer(vista);
}

bool Interfaz::mapa_general_abierto() const { return mapa_general && mapa_general->abierto(); }

void Interfaz::actualizar_mapa(const EstadoJuego& estado) {
    if (estado.mundo && (!mapa || *estado.mundo != mundo_del_mapa)) {
        // Se lee una sola vez: lo usan el área que se ve y el mapa general
        const stardew::maps::MapDefinition mundo = cargar_mundo(*estado.mundo);
        mapa.emplace(renderer, mundo, estado.max_jugadores);
        GrillaMapa grilla = grilla_del_mapa(mundo);
        minimapa.emplace(renderer, grilla);
        mapa_general.emplace(renderer, std::move(grilla));
        mundo_del_mapa = *estado.mundo;
    }
}

void Interfaz::actualizar_entidades(const EstadoJuego& estado,
                                    std::chrono::steady_clock::time_point ahora) {
    std::set<std::pair<EntityType, uint32_t>> presentes;
    for (const EntityState& entidad: estado.entidades) {
        auto aspecto = aspectos.find(entidad.type);
        auto por_pose = aspectos_por_pose.find(entidad.type);
        if (aspecto == aspectos.end() && por_pose == aspectos_por_pose.end()) {
            continue;
        }
        std::pair<EntityType, uint32_t> clave(entidad.type, entidad.entityId);
        presentes.insert(clave);
        std::pair<decltype(entidades)::iterator, bool> resultado;
        if (por_pose != aspectos_por_pose.end()) {
            resultado = entidades.try_emplace(clave, por_pose->second);
        } else {
            resultado =
                    entidades.try_emplace(clave, *aspecto->second.formato, aspecto->second.capas);
        }
        auto [it, nueva] = resultado;
        if (entidad.type == EntityType::Player) {
            vestir(it->second, entidad.entityId, estado, nueva);
            it->second.tirar(inconsciente(estado, entidad.entityId));
            it->second.sostener(item_en_mano(estado, entidad.entityId));
        }
        it->second.actualizar(entidad, estado.tick, estado.duracion_tick, ahora);
    }
    for (auto it = entidades.begin(); it != entidades.end();) {
        if (presentes.contains(it->first)) {
            ++it;
            continue;
        }
        if (it->first.first == EntityType::Player) {
            vestidos.erase(it->first.second);
            constructor_capas.olvidar(it->first.second);
        }
        it = entidades.erase(it);
    }
}

void Interfaz::vestir(EntidadGrafica& jugador, uint32_t player_id, const EstadoJuego& estado,
                      bool recien_creado) {
    bool tiene_apariencia = estado.info_jugadores.contains(player_id);
    if (!recien_creado && (!tiene_apariencia || vestidos.contains(player_id))) {
        return;
    }
    std::optional<CharacterAppearance> apariencia_elegida;
    if (tiene_apariencia) {
        apariencia_elegida = estado.info_jugadores.at(player_id).appearance;
        vestidos.insert(player_id);
    }
    jugador.vestir(constructor_capas.capas(player_id, apariencia_elegida));
}

void Interfaz::ajustar_lienzo(int ancho_area, int alto_area) {
    SDL2pp::Point salida = renderer.GetOutputSize();
    escala_interfaz = std::max(1, salida.y / client_config().ventana.alto_mundo_visible);
    escala = escala_interfaz;
    if (ancho_area > 0 && alto_area > 0) {
        escala = std::max({escala, (salida.x + ancho_area - 1) / ancho_area,
                           (salida.y + alto_area - 1) / alto_area});
    }
    int ancho = std::max(1, (salida.x + escala - 1) / escala);
    int alto = std::max(1, (salida.y + escala - 1) / escala);
    if (!lienzo || lienzo->GetWidth() != ancho || lienzo->GetHeight() != alto) {
        lienzo.emplace(renderer, SDL_PIXELFORMAT_ARGB8888, SDL_TEXTUREACCESS_TARGET, ancho, alto);
        calculador_camara.ajustar_vista(ancho, alto);
    }
}

void Interfaz::dibujar(const EstadoJuego& estado) {
    auto ahora = std::chrono::steady_clock::now();
    const PlayerState* jugador_propio = buscar_jugador(estado, estado.id_propio);
    actualizar_mapa(estado);
    actualizar_entidades(estado, ahora);
    controlador_nombres.actualizar(estado);
    camas.clear();
    for (const EntityState& entidad: estado.entidades) {
        if (entidad.type == EntityType::Bed) {
            camas.push_back(entidad);
        }
    }
    if (jugador_propio) {
        std::optional<stardew::maps::AreaType> tipo_area;
        if (mapa) {
            tipo_area = mapa->tipo_de(jugador_propio->areaId);
        }
        controlador_sonidos.actualizar(estado, *jugador_propio, tipo_area, ahora);
    }
    auto it_jugador = entidades.find({EntityType::Player, estado.id_propio});
    if (it_jugador != entidades.end() && it_jugador->second.area() != area_anterior) {
        if (!area_anterior.empty()) {
            congelar_lienzo(ahora);
        }
        area_anterior = it_jugador->second.area();
    }
    if (estado.dia != dia_anterior) {
        if (dia_anterior != 0) {
            congelar_lienzo(ahora);
        }
        dia_anterior = estado.dia;
    }
    bool hay_area = mapa && it_jugador != entidades.end();
    int ancho_area = 0;
    int alto_area = 0;
    if (hay_area) {
        mapa->elegir_area(it_jugador->second.area());
        ancho_area = mapa->ancho_px();
        alto_area = mapa->alto_px();
    }
    ajustar_lienzo(ancho_area, alto_area);
    renderer.SetTarget(*lienzo);
    renderer.SetDrawColor(0, 0, 0, 255);
    renderer.Clear();
    if (it_jugador != entidades.end()) {
        if (transicion.oscureciendo(ahora) && congelado) {
            renderer.Copy(*congelado);
        } else {
            dibujar_area(estado, it_jugador->second, ahora);
        }
        oscurecer(transicion.opacidad(ahora));
    }
    renderer.SetTarget();
    renderer.Clear();
    renderer.Copy(*lienzo, SDL2pp::NullOpt,
                  SDL2pp::Rect(0, 0, lienzo->GetWidth() * escala, lienzo->GetHeight() * escala));
    if (it_jugador != entidades.end()) {
        if (camara && !transicion.activa(ahora)) {
            controlador_nombres.dibujar(entidades, it_jugador->second.area(), *camara, escala);
            controlador_indicadores.dibujar(estado, camas, it_jugador->second.area(), *camara,
                                            escala, escala_interfaz);
        }
        dibujar_inventario(estado);
    }
    fin_del_dia_abierto = estado.fin_del_dia.has_value();
    juego_completado_abierto = estado.juego_completado;
    cofre_abierto = estado.cofre.has_value();
    // con el mapa general abierto el fin del día y la felicitación van encima del mapa
    if (!mapa_general_abierto()) {
        dibujar_pantallas(estado);
    }
    std::string nombre_propio;
    if (estado.info_jugadores.contains(estado.id_propio)) {
        nombre_propio = estado.info_jugadores.at(estado.id_propio).characterName;
    }
    const std::optional<std::string>& borrador = lector.borrador_chat();
    SDL2pp::Point tamano_ventana = renderer.GetOutputSize();
    panel_chat.dibujar(renderer, estado.chat, borrador, tamano_ventana, nombre_propio, ahora);
    if (jugador_propio) {
        hud.dibujar(renderer, estado, *jugador_propio, escala_interfaz);
    }
    if (minimapa && jugador_propio) {
        minimapa->dibujar(renderer, estado, *jugador_propio, constructor_capas,
                          escala_del_hud(escala_interfaz));
    }
    if (mapa_general_abierto()) {
        mapa_general->dibujar(renderer, renderer.GetOutputSize(), estado, constructor_capas,
                              controlador_nombres.carteles());
        dibujar_pantallas(estado);
    }
    if (menu_pausa.abierto()) {
        menu_pausa.dibujar(renderer, renderer.GetOutputSize(),
                           controlador_sonidos.musica_apagada());
    }
    renderer.Present();
}

std::vector<std::string> Interfaz::nombres_jugadores(const EstadoJuego& estado) const {
    std::vector<std::string> nombres;
    for (const auto& [id, info]: estado.info_jugadores) {
        if (!info.characterName.empty()) {
            nombres.push_back(info.characterName);
        }
    }
    return nombres;
}

void Interfaz::dibujar_pantallas(const EstadoJuego& estado) {
    if (panel_comunidad.abierto()) {
        panel_comunidad.dibujar(renderer, renderer.GetOutputSize(), estado.comunidad,
                                escala_interfaz);
    }
    if (estado.fin_del_dia) {
        pantalla_fin_del_dia.dibujar(renderer, renderer.GetOutputSize(), *estado.fin_del_dia,
                                     estado.listo_para_manana);
    }
    if (estado.juego_completado) {
        pantalla_juego_completado.dibujar(renderer, renderer.GetOutputSize(), estado.dia,
                                          nombres_jugadores(estado));
    }
}

void Interfaz::dibujar_inventario(const EstadoJuego& estado) {
    SDL2pp::Point salida = renderer.GetOutputSize();
    SDL2pp::Point lugar(salida.x / escala_interfaz, salida.y / escala_interfaz);
    renderer.SetScale(escala_interfaz, escala_interfaz);
    if (estado.cofre) {
        panel_cofre.dibujar(renderer, *estado.cofre, estado.inventario, lugar);
    } else {
        barra.dibujar(renderer, estado.inventario, lugar);
    }
    renderer.SetScale(1, 1);
}

void Interfaz::congelar_lienzo(std::chrono::steady_clock::time_point ahora) {
    if (!lienzo) {
        return;
    }
    congelado.emplace(renderer, SDL_PIXELFORMAT_ARGB8888, SDL_TEXTUREACCESS_TARGET,
                      lienzo->GetWidth(), lienzo->GetHeight());
    renderer.SetTarget(*congelado);
    renderer.Copy(*lienzo);
    renderer.SetTarget();
    transicion.empezar(ahora);
}

void Interfaz::oscurecer(uint8_t opacidad) { cubrir(SDL_Color{0, 0, 0, 255}, opacidad); }

void Interfaz::cubrir(const SDL_Color& color, uint8_t opacidad) {
    if (opacidad == 0) {
        return;
    }
    renderer.SetDrawBlendMode(SDL_BLENDMODE_BLEND);
    renderer.SetDrawColor(color.r, color.g, color.b, opacidad);
    renderer.FillRect(SDL2pp::Rect(0, 0, lienzo->GetWidth(), lienzo->GetHeight()));
}

void Interfaz::dibujar_noche(const EstadoJuego& estado, const std::string& area) {
    if (!mapa) {
        return;
    }
    std::optional<stardew::maps::AreaType> tipo = mapa->tipo_de(area);
    if (!tipo || !AREAS_CON_NOCHE.contains(*tipo)) {
        return;
    }
    cubrir(COLOR_NOCHE, opacidad_noche(estado.minuto_del_dia));
}

std::optional<Sprite> Interfaz::sprite_golpe(const EntidadGrafica& entidad,
                                             std::chrono::steady_clock::time_point ahora) {
    std::optional<ItemType> item = entidad.en_mano();
    if (!item || !GOLPES.contains(*item) || !objetos_piso.contains(*item)) {
        return std::nullopt;
    }
    const Golpe& datos = GOLPES.at(*item);
    std::optional<float> avance = entidad.avance_ataque(ahora, datos.duracion);
    if (!avance) {
        return std::nullopt;
    }
    GolpeHerramienta golpe = golpe_de(datos, entidad.mirando(), *avance);
    SDL2pp::Texture& textura = objetos_piso.at(*item);
    const auto& [agarre_x, agarre_y] = EMPUNADURAS.at(*item);
    SDL2pp::Point pies = entidad.pies();
    SDL2pp::Point tamano = textura.GetSize();
    SDL2pp::Point mano(pies.x + golpe.dx, pies.y + golpe.dy);
    Sprite sprite{&textura, SDL2pp::Rect(SDL2pp::Point(0, 0), tamano),
                  SDL2pp::Rect(mano.x - agarre_x, mano.y - agarre_y, tamano.x, tamano.y)};
    sprite.angulo = golpe.angulo;
    sprite.pivote = SDL2pp::Point(agarre_x, agarre_y);
    if (golpe.detras) {
        sprite.apoyo = pies.y - 1;
    } else {
        sprite.apoyo = pies.y + 1;
    }
    return sprite;
}

std::optional<Sprite> Interfaz::sprite_en_mano(const EntidadGrafica& entidad,
                                               std::chrono::steady_clock::time_point ahora) {
    if (std::optional<Sprite> golpe = sprite_golpe(entidad, ahora)) {
        return golpe;
    }
    std::optional<ItemType> item = entidad.en_mano();
    if (!item) {
        return std::nullopt;
    }
    if (!objetos_piso.contains(*item)) {
        return std::nullopt;
    }
    SDL2pp::Texture& textura = objetos_piso.at(*item);
    SDL2pp::Point tamano = textura.GetSize();
    int ancho = static_cast<int>(tamano.x * ESCALA_HERRAMIENTA);
    int alto = static_cast<int>(tamano.y * ESCALA_HERRAMIENTA);
    std::optional<HerramientaEnMano> herramienta =
            herramienta_en_mano_de(*item, entidad.mirando(), ancho, ESCALA_HERRAMIENTA);
    if (!herramienta) {
        return std::nullopt;
    }
    SDL2pp::Point pies = entidad.pies();
    Sprite sprite{&textura, SDL2pp::Rect(SDL2pp::Point(0, 0), tamano),
                  SDL2pp::Rect(pies.x + herramienta->dx, pies.y + herramienta->dy, ancho, alto),
                  herramienta->espejada};
    if (herramienta->detras) {
        sprite.apoyo = pies.y - 1;
    } else {
        sprite.apoyo = pies.y + 1;
    }
    return sprite;
}

std::optional<Sprite> Interfaz::sprite_objeto(const GroundItem& objeto) {
    if (ICONOS_MINERALES.contains(objeto.item)) {
        const SDL2pp::Rect& origen = ICONOS_MINERALES.at(objeto.item);
        SDL2pp::Point esquina(objeto.x * TAMANO_TILE + (TAMANO_TILE - origen.w) / 2,
                              objeto.y * TAMANO_TILE + (TAMANO_TILE - origen.h) / 2);
        Sprite sprite{&hoja_minerales, origen, SDL2pp::Rect(esquina, origen.GetSize())};
        sprite.apoyo = objeto.y * TAMANO_TILE;
        return sprite;
    }
    if (!objetos_piso.contains(objeto.item)) {
        return std::nullopt;
    }
    SDL2pp::Texture& textura = objetos_piso.at(objeto.item);
    SDL2pp::Point tamano = textura.GetSize();
    SDL2pp::Point esquina(objeto.x * TAMANO_TILE + (TAMANO_TILE - tamano.x) / 2,
                          objeto.y * TAMANO_TILE + (TAMANO_TILE - tamano.y) / 2);
    return Sprite{&textura, SDL2pp::Rect(SDL2pp::Point(0, 0), tamano),
                  SDL2pp::Rect(esquina, tamano)};
}

Sprite Interfaz::sprite_veta(const OreDeposit& veta) {
    const std::vector<SDL2pp::Rect>& etapas = ETAPAS_VETAS.at(veta.ore);
    int ultima = static_cast<int>(etapas.size()) - 1;
    int etapa = std::min(static_cast<int>(veta.hitsTaken), ultima);
    const SDL2pp::Rect& origen = etapas.at(etapa);
    SDL2pp::Rect destino(veta.x * TAMANO_TILE + (TAMANO_TILE - origen.w) / 2,
                         (veta.y + 1) * TAMANO_TILE - origen.h, origen.w, origen.h);
    Sprite sprite{&hoja_minerales, origen, destino};
    if (veta.ore == ItemType::Silver) {
        sprite.tinte = {210, 235, 255, 255};
    }
    return sprite;
}

Sprite Interfaz::sprite_cultivo(const FarmTile& celda) {
    SDL2pp::Rect origen(celda.stage * TAMANO_CUADRO_CULTIVO,
                        FILAS_CULTIVOS.at(celda.crop) * TAMANO_CUADRO_CULTIVO,
                        TAMANO_CUADRO_CULTIVO, TAMANO_CUADRO_CULTIVO);
    SDL2pp::Rect destino(celda.x * TAMANO_TILE, celda.y * TAMANO_TILE, TAMANO_TILE, TAMANO_TILE);
    return Sprite{&hoja_cultivos, origen, destino};
}

void Interfaz::dibujar_aviso(const FarmTile& celda, const SDL2pp::Rect& camara) {
    SDL2pp::Point arriba(celda.x * TAMANO_TILE + TAMANO_TILE / 2, celda.y * TAMANO_TILE);
    if (celda.readyToHarvest) {
        SDL2pp::Rect producto(COLUMNAS_CALIDAD.at(ItemQuality::Base) * TAMANO_CUADRO_CULTIVO,
                              FILAS_CULTIVOS.at(celda.crop) * TAMANO_CUADRO_CULTIVO,
                              TAMANO_CUADRO_CULTIVO, TAMANO_CUADRO_CULTIVO);
        dibujador_globos.dibujar_icono(renderer, hoja_cultivos, producto, arriba, camara);
    } else if (celda.needsWater) {
        dibujador_globos.dibujar_icono(renderer, icono_regadera,
                                       SDL2pp::Rect(SDL2pp::Point(0, 0), icono_regadera.GetSize()),
                                       arriba, camara);
    }
}

void Interfaz::dibujar_tierra(const FarmState& granja, const SDL2pp::Rect& camara) {
    for (const FarmTile& celda: granja.tiles) {
        mapa->dibujar_tile(renderer, TILES_SUELO.at(celda.soil), celda.x, celda.y, camara);
    }
}

void Interfaz::dibujar_area(const EstadoJuego& estado, const EntidadGrafica& propio,
                            std::chrono::steady_clock::time_point ahora) {
    const std::string& area = propio.area();
    bool es_granja = estado.granja.areaId == area;
    bool es_mina = estado.mina.contains(area);
    SDL2pp::Rect camara_area = calcular_camara(propio);
    std::vector<Sprite> sprites;
    if (mapa) {
        mapa->dibujar_suelo(renderer, camara_area);
        if (es_granja) {
            dibujar_tierra(estado.granja, camara_area);
        }
        sprites = mapa->elementos();
        agregar_camas(area, sprites);
        if (es_granja) {
            agregar_muebles(estado.granja.decorations, sprites);
        }
        if (estado.cabana.areaId == area) {
            agregar_muebles(estado.cabana.decorations, sprites);
        }
    }
    if (es_granja) {
        agregar_granja(estado.granja, sprites);
    }
    if (estado.paquete_recompensa.present && estado.paquete_recompensa.areaId == area) {
        agregar_paquete_recompensa(estado.paquete_recompensa, sprites);
    }
    if (es_mina) {
        agregar_mina(estado.mina.at(area), sprites);
    }
    agregar_entidades(area, ahora, sprites);
    dibujar_ordenados(sprites, camara_area);
    dibujar_globos(area, camara_area);
    if (es_granja) {
        dibujar_avisos(estado.granja, camara_area);
    }
    dibujar_noche(estado, area);
}

SDL2pp::Rect Interfaz::calcular_camara(const EntidadGrafica& propio) {
    int ancho_mapa = 0;
    int alto_mapa = 0;
    if (mapa) {
        ancho_mapa = mapa->ancho_px();
        alto_mapa = mapa->alto_px();
    }
    SDL2pp::Rect calculada = calculador_camara.calcular(propio.centro(), ancho_mapa, alto_mapa);
    camara = calculada;
    return calculada;
}

void Interfaz::agregar_muebles(const std::vector<PlacedDecoration>& muebles,
                               std::vector<Sprite>& sprites) {
    for (const PlacedDecoration& mueble: muebles) {
        std::optional<DecorationSpec> spec = decoration_spec(mueble.item);
        if (!spec) {
            continue;
        }
        std::optional<Sprite> sprite =
                mapa->sprite_elemento(spec->sprite, mueble.x, mueble.y, spec->width, spec->height);
        if (sprite) {
            sprites.push_back(*sprite);
        }
    }
}

void Interfaz::agregar_camas(const std::string& area, std::vector<Sprite>& sprites) {
    namespace maps = stardew::maps;
    for (const EntityState& cama: camas) {
        if (cama.areaId != area) {
            continue;
        }
        int x = static_cast<int>(cama.x / POSITION_SCALE);
        int y = static_cast<int>(cama.y / POSITION_SCALE);
        int alto_frazada = maps::BED_HEIGHT - maps::BED_HEAD_HEIGHT;
        for (std::optional<Sprite> parte:
             {mapa->sprite_elemento(maps::ElementType::Bed, x, y, maps::BED_WIDTH,
                                    maps::BED_HEAD_HEIGHT),
              mapa->sprite_elemento(maps::ElementType::BedBlanket, x, y + maps::BED_HEAD_HEIGHT,
                                    maps::BED_WIDTH, alto_frazada)}) {
            if (parte) {
                sprites.push_back(*parte);
            }
        }
    }
}

void Interfaz::agregar_granja(const FarmState& granja, std::vector<Sprite>& sprites) {
    for (const FarmTile& celda: granja.tiles) {
        if (celda.crop != CropType::None) {
            sprites.push_back(sprite_cultivo(celda));
        }
    }
    for (const GroundItem& objeto: granja.items) {
        if (std::optional<Sprite> sprite = sprite_objeto(objeto)) {
            sprites.push_back(*sprite);
        }
    }
}

void Interfaz::agregar_mina(const DungeonState& nivel, std::vector<Sprite>& sprites) {
    for (const OreDeposit& veta: nivel.ores) {
        sprites.push_back(sprite_veta(veta));
    }
    for (const GroundItem& objeto: nivel.items) {
        if (std::optional<Sprite> sprite = sprite_objeto(objeto)) {
            sprites.push_back(*sprite);
        }
    }
    for (const AbandonedChest& cofre: nivel.chests) {
        SDL2pp::Rect destino(cofre.x * TAMANO_TILE, cofre.y * TAMANO_TILE, TAMANO_TILE,
                             TAMANO_TILE);
        sprites.push_back(Sprite{&cofre_abandonado,
                                 SDL2pp::Rect(SDL2pp::Point(0, 0), cofre_abandonado.GetSize()),
                                 destino});
    }
}

void Interfaz::agregar_entidades(const std::string& area,
                                 std::chrono::steady_clock::time_point ahora,
                                 std::vector<Sprite>& sprites) {
    for (const auto& [clave, entidad]: entidades) {
        if (entidad.area() != area) {
            continue;
        }
        std::vector<Sprite> capas = entidad.sprites();
        if (EN_EL_PISO.contains(clave.first)) {
            // Debajo de cualquiera que esté parado en su celda
            for (Sprite& capa: capas) {
                capa.apoyo = capa.destino.y;
            }
        }
        sprites.insert(sprites.end(), capas.begin(), capas.end());
        if (clave.first == EntityType::Player) {
            if (std::optional<Sprite> mano = sprite_en_mano(entidad, ahora)) {
                sprites.push_back(*mano);
            }
        }
    }
}

void Interfaz::dibujar_ordenados(std::vector<Sprite>& sprites, const SDL2pp::Rect& camara) {
    std::stable_sort(sprites.begin(), sprites.end(), esta_mas_atras);
    for (const Sprite& sprite: sprites) {
        sprite.dibujar(renderer, camara);
    }
}

void Interfaz::dibujar_globos(const std::string& area, const SDL2pp::Rect& camara) {
    for (const auto& [clave, entidad]: entidades) {
        if (entidad.area() != area || entidad.emote() == Emote::None) {
            continue;
        }
        SDL2pp::Point cabeza = entidad.cabeza();
        if (clave.first == EntityType::Player && controlador_nombres.tiene_nombre(clave.second)) {
            cabeza.y -= controlador_nombres.alto(escala);
        }
        dibujador_globos.dibujar(renderer, entidad.emote(), cabeza, camara);
    }
}

void Interfaz::dibujar_avisos(const FarmState& granja, const SDL2pp::Rect& camara) {
    for (const FarmTile& celda: granja.tiles) {
        dibujar_aviso(celda, camara);
    }
}

void Interfaz::agregar_paquete_recompensa(const RewardParcelState& paquete,
                                          std::vector<Sprite>& sprites) {
    if (!paquete.present) {
        return;
    }
    SDL2pp::Point tamano = textura_paquete.GetSize();
    SDL2pp::Point esquina(paquete.x * TAMANO_TILE + (TAMANO_TILE - tamano.x) / 2,
                          paquete.y * TAMANO_TILE + (TAMANO_TILE - tamano.y) / 2);
    sprites.push_back(Sprite{&textura_paquete, SDL2pp::Rect(SDL2pp::Point(0, 0), tamano),
                             SDL2pp::Rect(esquina, tamano)});
}
