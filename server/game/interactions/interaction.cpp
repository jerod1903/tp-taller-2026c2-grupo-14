#include "server/game/interactions/interaction.h"

#include <vector>

#include "server/game/interactions/donate_to_bundle.h"
#include "server/game/interactions/go_to_sleep.h"
#include "server/game/interactions/harvest.h"
#include "server/game/interactions/milk.h"
#include "server/game/interactions/open_nearby_chest.h"
#include "server/game/interactions/pick_up.h"
#include "server/game/interactions/pick_up_parcel.h"

const std::vector<const Interaction*>& interactions() {
    static const GoToSleep go_to_sleep;
    static const OpenNearbyChest open_nearby_chest;
    static const PickUpParcel pick_up_parcel;
    static const Milk milk;
    static const Harvest harvest;
    static const PickUp pick_up;
    static const DonateToBundle donate_to_bundle;
    static const std::vector<const Interaction*> all = {&go_to_sleep,   &open_nearby_chest,
                                                        &pick_up_parcel, &milk,
                                                        &harvest,        &pick_up,
                                                        &donate_to_bundle};
    return all;
}