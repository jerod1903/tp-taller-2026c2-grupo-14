#include "server/game/cell_actions/cell_action.h"

#include <vector>

#include "server/game/cell_actions/give_gift.h"
#include "server/game/cell_actions/place_decoration.h"
#include "server/game/cell_actions/remove_decoration.h"
#include "server/game/cell_actions/talk_to_merchant.h"
#include "server/game/cell_actions/use_tool.h"

// Va última: lo que haya en la celda (un comerciante, otro jugador) gana sobre la herramienta.
const std::vector<const CellAction*>& cell_actions() {
    static const TalkToMerchant talk_to_merchant;
    static const GiveGift give_gift;
    static const PlaceDecoration place_decoration;
    static const RemoveDecoration remove_decoration;
    static const UseTool use_tool;
    static const std::vector<const CellAction*> all = {
            &talk_to_merchant, &give_gift, &remove_decoration, &place_decoration, &use_tool};
    return all;
}
