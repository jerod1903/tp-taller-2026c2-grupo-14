#ifndef PLAYER_DAY_H
#define PLAYER_DAY_H

#include <cstdint>

class Player;

// El fin del día: cada jugador da el Ok para pasar al siguiente. Lo usan DayReadyCommand, el
// cheat $sleep y la interacción GoToSleep.
class PlayerDay {
public:
    // Si no se está votando, o ya lo había dado, no hace nada.
    virtual void ready_for_next_day(uint32_t player_id) = 0;
    // Termina el día ya, como si fueran las 2:00 (cheat). Si ya terminó, no hace nada.
    virtual void end_day() = 0;
    // Si está solo en la partida y sobre su cama, termina el día ya, como $sleep. true si se
    // durmió.
    virtual bool go_to_sleep(const Player& player) = 0;

    virtual ~PlayerDay() = default;
};

#endif  // PLAYER_DAY_H
