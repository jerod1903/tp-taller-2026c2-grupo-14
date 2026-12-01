#include "client/audio/musica.h"

#include <string>

#include "client/audio/constantes_musica.h"

std::string musica_de(std::optional<stardew::maps::AreaType> tipo) {
    if (tipo && MUSICA_DE_AREAS.contains(*tipo)) {
        return MUSICA_DE_AREAS.at(*tipo);
    }
    return MUSICA_POR_DEFECTO;
}
