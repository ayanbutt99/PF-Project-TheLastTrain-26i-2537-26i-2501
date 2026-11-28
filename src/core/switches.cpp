
#include "switches.h"
#include "physics.h"
#include "util.h"

// Check whether Lift 1 can be used.
// Lift 1 connects Floors 1 and 2.
bool canUseLift1(int fromFloor, int toFloor)
{
    if (fromFloor == 1 && toFloor == 2)
    {
        return true;
    }

    if (fromFloor == 2 && toFloor == 1)
    {
        return true;
    }

    return false;
}


// Check whether Lift 2 connects the selected floors.
// This checks the connection only.
// Access requirements are checked by canTraverse().
bool canUseLift2(int fromFloor, int toFloor,
                 bool lift2Operational, int emergencyTripsLeft)
{
    bool validFloors =
        (fromFloor == 2 || fromFloor == 4 || fromFloor == 5) &&
        (toFloor == 2 || toFloor == 4 || toFloor == 5);

    if (!validFloors || fromFloor == toFloor)
        return false;

    if (lift2Operational)
        return true;

    return emergencyTripsLeft > 0;
}


// Check whether the player has the Master Key.
bool unlockFloor3Door(const char inventory[MAX_INVENTORY_CAPACITY],
                      int inventoryCount)
{
    if (inventory == nullptr)
        return false;

    return hasItem(inventory, inventoryCount, ENT_MASTER_KEY);
}


// Install the Fuse at the Control Panel.
bool installFuseControlPanel(char inventory[MAX_INVENTORY_CAPACITY],
                             int& inventoryCount,
                             bool objectives[NUM_OBJECTIVES],
                             int& score)
{
    if (objectives[OBJ_FUSE_INSTALLED])
        return false;

    // Check whether the player has the Fuse.
    if (!hasItem(inventory, inventoryCount, ENT_FUSE))
        return false;

    // Remove the Fuse from inventory.
    if (!removeItem(inventory, inventoryCount, ENT_FUSE))
        return false;

    // Update objectives.
    objectives[OBJ_FUSE_INSTALLED] = true;
    objectives[OBJ_LIFT2_ACTIVE] = true;

    // Award points for installing the Fuse.
    applyScoreDelta(score, SCORE_INSTALL_FUSE);

    return true;
}


// Check whether the cabinet code is correct.
bool verifyCabinetCode(const char* enteredCode,
                       const bool objectives[NUM_OBJECTIVES])
{
    if (enteredCode == nullptr)
        return false;

    if (!objectives[OBJ_CLUE_4] ||
        !objectives[OBJ_CLUE_2] ||
        !objectives[OBJ_CLUE_7])
        return false;

    return stringEquals(enteredCode, "427");
}
