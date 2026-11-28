
#include "physics.h"
#include "util.h"

// Special connection types
const char CONN_STAIRS = 'S';
const char CONN_LIFT1 = '1';
const char CONN_LIFT2 = '2';


// Check whether two rooms are directly connected.
bool isDirectlyConnected(
    int fromF, int fromR, int toF, int toR,
    const char horizontalConn[NUM_FLOORS][ROOMS_PER_FLOOR - 1],
    char& outConnType)
{
    // Set default connection type.
    outConnType = CONN_NONE;

    // Check floor and room boundaries.
    if (fromF < 1 || fromF > NUM_FLOORS ||
        toF < 1 || toF > NUM_FLOORS ||
        fromR < 1 || fromR > ROOMS_PER_FLOOR ||
        toR < 1 || toR > ROOMS_PER_FLOOR)
        return false;

    // Connections between rooms on the same floor.
    if (fromF == toF)
    {
        if (fromR - toR != 1 && toR - fromR != 1)
            return false;

        int index = (fromR < toR) ? fromR - 1 : toR - 1;

        outConnType = horizontalConn[fromF - 1][index];

        return outConnType != CONN_NONE &&
               outConnType != CONN_SOLID_WALL;
    }

    // Stairs between Room 1 of connected floors.
    if (fromR == 1 && toR == 1 &&
        ((fromF == 1 && toF == 2) ||
         (fromF == 2 && toF == 1) ||
         (fromF == 2 && toF == 3) ||
         (fromF == 3 && toF == 2) ||
         (fromF == 4 && toF == 5) ||
         (fromF == 5 && toF == 4)))
    {
        outConnType = CONN_STAIRS;
        return true;
    }

    // Lift 1: Rooms 2 and 3, Floors 1 and 2.
    if ((fromF == 1 && toF == 2) ||
        (fromF == 2 && toF == 1))
    {
        if (fromR == toR && (fromR == 2 || fromR == 3))
        {
            outConnType = CONN_LIFT1;
            return true;
        }
    }

    // Lift 2: Room 4, Floors 2, 4 and 5.
    if (fromR == 4 && toR == 4 &&
        (fromF == 2 || fromF == 4 || fromF == 5) &&
        (toF == 2 || toF == 4 || toF == 5))
    {
        outConnType = CONN_LIFT2;
        return true;
    }

    return false;
}


// Check whether the player can use a connection.
bool canTraverse(
    int targetFloor, int targetRoom, char connType,
    const char inventory[MAX_INVENTORY_CAPACITY],
    int inventoryCount, int emergencyTripsLeft,
    bool lift2Operational)
{
    // Check target boundaries.
    if (targetFloor < 1 || targetFloor > NUM_FLOORS ||
        targetRoom < 1 || targetRoom > ROOMS_PER_FLOOR)
        return false;

    // Ordinary doors, windows, stairs and Lift 1.
    if (connType == CONN_DOOR ||
        connType == CONN_WINDOW ||
        connType == CONN_STAIRS ||
        connType == CONN_LIFT1)
        return true;

    // Locked door requires Master Key.
    if (connType == CONN_LOCKED_DOOR)
        return hasItem(inventory, inventoryCount, ENT_MASTER_KEY);

    // Lift 2 requires proper access.
    if (connType == CONN_LIFT2)
    {
        if (targetRoom != 4 ||
            (targetFloor != 2 &&
             targetFloor != 4 &&
             targetFloor != 5))
            return false;

        // Normal operation requires Lift Pass.
        if (lift2Operational)
            return hasItem(inventory, inventoryCount, ENT_LIFT_PASS);

        // Emergency operation requires Emergency Access Card.
        return emergencyTripsLeft > 0 &&
               hasItem(inventory, inventoryCount, ENT_EMERGENCY_CARD);
    }

    return false;
}


// Update energy and time, keeping them between 0 and 100.
void applyResourceDelta(int& energy, int& time,
                        int deltaEnergy, int deltaTime)
{
    energy = clampInt(energy + deltaEnergy, 0, 100);
    time = clampInt(time + deltaTime, 0, 100);
}


// Update score.
void applyScoreDelta(int& score, int deltaScore)
{
    score += deltaScore;

    if (score < 0)
        score = 0;
}


// Check whether an item is in inventory.
bool hasItem(const char inventory[MAX_INVENTORY_CAPACITY],
             int inventoryCount, char itemSymbol)
{
    if (inventory == nullptr ||
        inventoryCount < 0 ||
        inventoryCount > MAX_INVENTORY_CAPACITY)
        return false;

    for (int i = 0; i < inventoryCount; i++)
    {
        if (inventory[i] == itemSymbol)
            return true;
    }

    return false;
}


// Add an item to inventory.
bool addItem(char inventory[MAX_INVENTORY_CAPACITY],
             int& inventoryCount, char itemSymbol)
{
    // Check inventory capacity.
    if (inventoryCount < 0 ||
        inventoryCount >= MAX_INVENTORY_CAPACITY)
        return false;

    // Check whether the symbol is a valid inventory item.
    if (itemSymbol != ENT_MASTER_KEY &&
        itemSymbol != ENT_ENERGY_PACK &&
        itemSymbol != ENT_EMERGENCY_TOOLKIT &&
        itemSymbol != ENT_FUSE &&
        itemSymbol != ENT_LIFT_PASS &&
        itemSymbol != ENT_MEDICAL_KIT &&
        itemSymbol != ENT_EMERGENCY_CARD &&
        itemSymbol != ENT_CABINET_TRAIN_KEY &&
        itemSymbol != ENT_CAT_CARRIER &&
        itemSymbol != ENT_OBSERVATION_TOKEN)
        return false;

    // Allow multiple Energy Packs, but not duplicate unique items.
    if (itemSymbol != ENT_ENERGY_PACK &&
        hasItem(inventory, inventoryCount, itemSymbol))
        return false;

    inventory[inventoryCount] = itemSymbol;
    inventoryCount++;

    return true;
}


// Remove an item from inventory.
bool removeItem(char inventory[MAX_INVENTORY_CAPACITY],
                int& inventoryCount, char itemSymbol)
{
    if (inventory == nullptr ||
        inventoryCount < 0 ||
        inventoryCount > MAX_INVENTORY_CAPACITY)
        return false;

    for (int i = 0; i < inventoryCount; i++)
    {
        if (inventory[i] == itemSymbol)
        {
            for (int j = i; j < inventoryCount - 1; j++)
                inventory[j] = inventory[j + 1];

            inventoryCount--;
            inventory[inventoryCount] = ENT_NONE;

            return true;
        }
    }

    return false;
}
