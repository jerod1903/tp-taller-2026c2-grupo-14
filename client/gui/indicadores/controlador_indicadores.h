#ifndef CONTROLADOR_INDICADORES_H
#define CONTROLADOR_INDICADORES_H

#include <map>
#include <optional>
#include <string>
#include <vector>

#include <SDL2pp/SDL2pp.hh>

#include "client/game/estado_juego.h"
#include "client/gui/chat/fuente.h"
#include "client/gui/sprites/cartel_nombre.h"
#include "common/game_dto.h"

struct Interactuable {
    InteractionKind tipo;
    SDL2pp::Point casilla;
};

class ControladorIndicadores {
public:
    explicit ControladorIndicadores(SDL2pp::Renderer& renderer);
    void dibujar(const EstadoJuego& estado, const std::vector<EntityState>& camas,
                 const std::string& area, const SDL2pp::Rect& camara, int escala,
                 int escala_interfaz);

private:
    struct TextoIndicador {
        std::optional<CartelNombre> tecla;
        std::optional<CartelNombre> resto;
    };
    std::vector<Interactuable> interactuables_del_area(const EstadoJuego& estado,
                                                       const std::vector<EntityState>& camas,
                                                       const std::string& area) const;
    void ajustar_tamano(int escala_interfaz);
    TextoIndicador& texto_de(InteractionKind tipo);
    TextoIndicador& texto_en_la_cama();
    TextoIndicador& texto_dormir_solo();
    bool esta_en_su_cama(const EstadoJuego& estado) const;
    std::optional<CartelNombre> crear_cartel(const std::string& texto, const SDL_Color& color);
    void dibujar_texto(TextoIndicador& texto, int centro_x, int abajo);
    SDL2pp::Renderer& renderer;
    std::optional<Fuente> fuente;
    int escala_de_la_fuente = 0;
    std::map<InteractionKind, TextoIndicador> textos;
    std::optional<TextoIndicador> en_la_cama;
    std::optional<TextoIndicador> dormir_solo;
};

#endif
