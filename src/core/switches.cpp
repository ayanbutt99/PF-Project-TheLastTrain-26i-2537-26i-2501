#include "switches.h"
#include "util.h"

// Door lock mechanics, lifts, and cabinet verification without structures

// Check whether Lift 1 can be used
// Lift 1 connects Floor 1 and Floor 2
bool canUseLift1(int fromFloor, int toFloor)
{
    if (fromFloor == 1 && toFloor == 2)
        return true;

    if (fromFloor == 2 && toFloor == 1)
        return true;

    return false;
}


// Check whether Lift 2 can be used
// Lift 2 connects Floors 2, 4 and 5
bool canUseLift2(int fromFloor, int toFloor,
                 bool lift2Operational, int emergencyTripsLeft)
{
    // Check whether both floors are connected to Lift 2
    bool validFloors =
        (fromFloor == 2 || fromFloor == 4 || fromFloor == 5) &&
        (toFloor == 2 || toFloor == 4 || toFloor == 5);

    // Same floor or invalid floor
    if (!validFloors || fromFloor == toFloor)
        return false;

    // Lift works normally after repair
    if (lift2Operational)
        return true;

    // Otherwise, emergency trips must be available
    return emergencyTripsLeft > 0;
}


// Check whether the player has the Master Key
// The key is required to unlock the Floor 3 door
bool unlockFloor3Door(const char inventory[MAX_INVENTORY_CAPACITY],
                      int inventoryCount)
{
    for (int i = 0; i < inventoryCount; i++)
    {
        if (inventory[i] == ENT_MASTER_KEY)
            return true;
    }

    return false;
}


// Install the Fuse into the Control Panel
bool installFuseControlPanel(char inventory[MAX_INVENTORY_CAPACITY],
                             int& inventoryCount,
                             bool objectives[NUM_OBJECTIVES],
                             int& score)
{
    // Check if Fuse is already installed
    if (objectives[OBJ_FUSE_INSTALLED])
        return false;

    // Find the Fuse in inventory
    int fuseIndex = -1;

    for (int i = 0; i < inventoryCount; i++)
    {
        if (inventory[i] == ENT_FUSE)
        {
            fuseIndex = i;
            break;
        }
    }

    // Player does not have the Fuse
    if (fuseIndex == -1)
        return false;

    // Remove Fuse from inventory
    for (int i = fuseIndex; i < inventoryCount - 1; i++)
    {
        inventory[i] = inventory[i + 1];
    }

    inventoryCount--;

    // Update objectives
    objectives[OBJ_FUSE_INSTALLED] = true;
    objectives[OBJ_LIFT2_ACTIVE] = true;

    // Add installation score
    score += SCORE_INSTALL_FUSE;

    return true;
}


// Check whether the cabinet code is correct
// The required code is 427
// Check whether the cabinet code is correct
// The required code is 427
bool verifyCabinetCode(const char* enteredCode,
                       const bool objectives[NUM_OBJECTIVES])
{
    // Check whether all three clues have been found
    if (!objectives[OBJ_CLUE_4] ||
        !objectives[OBJ_CLUE_2] ||
        !objectives[OBJ_CLUE_7])
        return false;

    // Check whether the entered code is correct
    if (enteredCode == nullptr)
        return false;

    return stringEquals(enteredCode, "427");
}