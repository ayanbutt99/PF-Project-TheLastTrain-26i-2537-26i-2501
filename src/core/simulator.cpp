
// Modular simulation loop using primitive variables

#include "simulator.h"
#include "physics.h"
#include "switches.h"
#include "logger.h"
#include "viewer_iface.h"
#include "util.h"
#include "level.h"

#include <iostream>
#include <limits>
#include <iomanip>

using namespace std;


// Remove an item from a room after collecting it.
void removeRoomEntity(
    char roomEntities[NUM_FLOORS][ROOMS_PER_FLOOR][MAX_ENTITIES_PER_ROOM],
    int& entityCount, int floor, int room, char symbol)
{
    int f = floor - 1;
    int r = room - 1;

    for (int i = 0; i < entityCount; i++)
    {
        if (roomEntities[f][r][i] == symbol)
        {
            for (int j = i; j < entityCount - 1; j++)
            {
                roomEntities[f][r][j] = roomEntities[f][r][j + 1];
            }

            entityCount--;
            roomEntities[f][r][entityCount] = ENT_NONE;
            return;
        }
    }
}


// Move the player to another room.
bool handleMoveCommand(
    int targetFloor, int targetRoom,
    int& currentFloor, int& currentRoom,
    int& energy, int& time,
    const char horizontalConn[NUM_FLOORS][ROOMS_PER_FLOOR - 1],
    const char inventory[MAX_INVENTORY_CAPACITY],
    int inventoryCount, int& emergencyTripsLeft,
    bool lift2Operational)
{
    // Check destination.
    if (targetFloor < 1 || targetFloor > NUM_FLOORS ||
        targetRoom < 1 || targetRoom > ROOMS_PER_FLOOR)
    {
        cout << "Invalid destination.\n";
        return false;
    }

    char connectionType;

    // Check whether rooms are connected.
    if (!isDirectlyConnected(currentFloor, currentRoom,
        targetFloor, targetRoom, horizontalConn, connectionType))
    {
        cout << "No direct connection.\n";
        return false;
    }

    // Check whether the player can use the connection.
    if (!canTraverse(targetFloor, targetRoom, connectionType,
        inventory, inventoryCount, emergencyTripsLeft,
        lift2Operational))
    {
        cout << "You cannot use this connection.\n";
        return false;
    }

    // Set movement cost.
    int energyCost = COST_MOVE_ORDINARY_ENERGY;
    int timeCost = COST_MOVE_ORDINARY_TIME;

    if (connectionType == CONN_WINDOW)
    {
        energyCost = COST_MOVE_WINDOW_ENERGY;
        timeCost = COST_MOVE_WINDOW_TIME;
    }
    else if (connectionType == CONN_LIFT1 ||
             connectionType == CONN_LIFT2)
    {
        energyCost = COST_MOVE_LIFT_ENERGY;
        timeCost = COST_MOVE_LIFT_TIME;
    }
    else if (connectionType == CONN_STAIRS)
    {
        energyCost = COST_MOVE_ORDINARY_ENERGY;
        timeCost = COST_MOVE_ORDINARY_TIME;
    }

    // Reduce emergency trips when using Lift 2.
    if (connectionType == CONN_LIFT2 && !lift2Operational)
    {
        emergencyTripsLeft--;
    }

    applyResourceDelta(energy, time, energyCost, timeCost);

    // Update player position.
    currentFloor = targetFloor;
    currentRoom = targetRoom;

    cout << "Movement successful.\n";
    return true;
}


// Inspect the current room.
bool handleInspectCommand(
    int currentFloor, int currentRoom,
    int& energy, int& time,
    const char roomEntities[NUM_FLOORS][ROOMS_PER_FLOOR][MAX_ENTITIES_PER_ROOM],
    int entityCount, bool objectives[NUM_OBJECTIVES],
    int& score)
{
    if (currentFloor < 1 || currentFloor > NUM_FLOORS ||
        currentRoom < 1 || currentRoom > ROOMS_PER_FLOOR)
        return false;

    // Inspection costs resources.
    applyResourceDelta(energy, time,
        COST_INSPECT_ENERGY, COST_INSPECT_TIME);

    cout << "\nRoom contents:\n";

    if (entityCount == 0)
        cout << "Room is empty.\n";

    // Display all objects in the room.
    for (int i = 0; i < entityCount; i++)
    {
        char symbol = roomEntities[currentFloor - 1][currentRoom - 1][i];

        cout << getEntityName(symbol) << endl;

        // Discover clues during inspection.
        int clue = -1;

        if (symbol == ENT_CLUE_4)
            clue = OBJ_CLUE_4;
        else if (symbol == ENT_CLUE_2)
            clue = OBJ_CLUE_2;
        else if (symbol == ENT_CLUE_7)
            clue = OBJ_CLUE_7;

        if (clue != -1 && !objectives[clue])
        {
            objectives[clue] = true;
            applyScoreDelta(score, SCORE_CLUE_FOUND);
            cout << "Clue discovered! +10 points\n";
        }
    }

    return true;
}


// Collect an item from the current room.
bool handleCollectCommand(
    char itemSymbol, int currentFloor, int currentRoom,
    int& energy, int& time, int& score,
    char roomEntities[NUM_FLOORS][ROOMS_PER_FLOOR][MAX_ENTITIES_PER_ROOM],
    int& entityCount,
    char inventory[MAX_INVENTORY_CAPACITY],
    int& inventoryCount,
    bool objectives[NUM_OBJECTIVES])
{
    if (currentFloor < 1 || currentFloor > NUM_FLOORS ||
        currentRoom < 1 || currentRoom > ROOMS_PER_FLOOR)
        return false;

    int f = currentFloor - 1;
    int r = currentRoom - 1;

    // Check whether the item is in this room.
    bool found = false;

    for (int i = 0; i < entityCount; i++)
    {
        if (roomEntities[f][r][i] == itemSymbol)
            found = true;
    }

    if (!found)
    {
        cout << "Item not found.\n";
        return false;
    }

    // These objects cannot be collected directly.
    if (itemSymbol == ENT_CAT || itemSymbol == ENT_PASSENGER ||
        itemSymbol == ENT_CLUE_4 || itemSymbol == ENT_CLUE_2 ||
        itemSymbol == ENT_CLUE_7 || itemSymbol == ENT_CONTROL_PANEL)
    {
        cout << "This object cannot be collected directly.\n";
        return false;
    }

    // Cabinet must be unlocked before collecting its key.
    if (itemSymbol == ENT_CABINET_TRAIN_KEY &&
        !objectives[OBJ_CABINET_UNLOCKED])
    {
        cout << "Unlock the cabinet first.\n";
        return false;
    }

    // Energy Pack, Toolkit and Observation Token
    // give automatic bonuses and do not use inventory slots.
    bool automaticReward =
        itemSymbol == ENT_ENERGY_PACK ||
        itemSymbol == ENT_EMERGENCY_TOOLKIT ||
        itemSymbol == ENT_OBSERVATION_TOKEN;

    // Add ordinary items to inventory.
    if (!automaticReward)
    {
        if (inventoryCount >= MAX_INVENTORY_CAPACITY)
        {
            cout << "Inventory is full.\n";
            return false;
        }

        if (!addItem(inventory, inventoryCount, itemSymbol))
            return false;
    }

    // Remove item from room.
    removeRoomEntity(roomEntities, entityCount,
        currentFloor, currentRoom, itemSymbol);

    // Apply pickup cost.
    applyResourceDelta(energy, time,
        COST_ITEM_PICKUP_ENERGY, COST_ITEM_PICKUP_TIME);

    // Give rewards for collected items.
    if (itemSymbol == ENT_MASTER_KEY)
    {
        objectives[OBJ_MASTER_KEY] = true;
        applyScoreDelta(score, SCORE_KEY_COLLECT);
    }
    else if (itemSymbol == ENT_FUSE)
    {
        objectives[OBJ_FUSE_COLLECTED] = true;
    }
    else if (itemSymbol == ENT_LIFT_PASS)
    {
        objectives[OBJ_LIFT_PASS] = true;
        applyScoreDelta(score, SCORE_LIFT_PASS);

        // Activate Lift 2 if the Fuse is already installed.
        if (objectives[OBJ_FUSE_INSTALLED])
            objectives[OBJ_LIFT2_ACTIVE] = true;
    }
    else if (itemSymbol == ENT_CAT_CARRIER)
    {
        objectives[OBJ_CAT_CARRIER] = true;
    }
    else if (itemSymbol == ENT_CABINET_TRAIN_KEY)
    {
        objectives[OBJ_TRAIN_KEY] = true;
        applyScoreDelta(score, SCORE_TRAIN_KEY);
    }
    else if (itemSymbol == ENT_ENERGY_PACK)
    {
        applyResourceDelta(energy, time, BONUS_ENERGY_PACK, 0);
    }
    else if (itemSymbol == ENT_EMERGENCY_TOOLKIT)
    {
        applyResourceDelta(energy, time, BONUS_EMERGENCY_TOOLKIT, 0);
    }
    else if (itemSymbol == ENT_OBSERVATION_TOKEN)
    {
        applyResourceDelta(energy, time, 0, BONUS_OBSERVATION_TOKEN);
    }

    cout << "Item collected successfully.\n";
    return true;
}


// Use an item from inventory.
bool handleUseCommand(
    char itemSymbol, int currentFloor, int currentRoom,
    int& energy, int& time, int& score,
    char inventory[MAX_INVENTORY_CAPACITY],
    int& inventoryCount,
    bool objectives[NUM_OBJECTIVES])
{
    // Check inventory.
    if (!hasItem(inventory, inventoryCount, itemSymbol))
    {
        cout << "You do not have this item.\n";
        return false;
    }

    // Install Fuse at control panel.
    if (itemSymbol == ENT_FUSE)
    {
        if (currentFloor != 3 || currentRoom != 4)
        {
            cout << "Go to the control panel in F3-R4.\n";
            return false;
        }

        if (!installFuseControlPanel(
            inventory, inventoryCount, objectives, score))
            return false;
    }

    // Rescue passenger using Medical Kit.
    else if (itemSymbol == ENT_MEDICAL_KIT)
    {
        if (currentFloor != 4 || currentRoom != 1 ||
            objectives[OBJ_PASSENGER_RESCUED])
        {
            cout << "Use the Medical Kit at F4-R1.\n";
            return false;
        }

        removeItem(inventory, inventoryCount, itemSymbol);
        objectives[OBJ_PASSENGER_RESCUED] = true;
        applyScoreDelta(score, SCORE_RESCUE_PASSENGER);
    }

    // Secure cat using Cat Carrier.
    else if (itemSymbol == ENT_CAT_CARRIER)
    {
        if (currentFloor != 3 || currentRoom != 3 ||
            objectives[OBJ_CAT_SECURED])
        {
            cout << "Use the Cat Carrier at F3-R3.\n";
            return false;
        }

        removeItem(inventory, inventoryCount, itemSymbol);
        objectives[OBJ_CAT_SECURED] = true;
        applyScoreDelta(score, SCORE_SECURE_CAT);
    }

    // Prepare and board the train using Train Key.
    else if (itemSymbol == ENT_CABINET_TRAIN_KEY)
    {
        if (currentFloor != 5 || currentRoom != 2 ||
            !objectives[OBJ_TRAIN_KEY] ||
            !objectives[OBJ_PASSENGER_RESCUED] ||
            !objectives[OBJ_CAT_SECURED])
        {
            cout << "Complete the rescue objectives and reach F5-R2.\n";
            return false;
        }

        removeItem(inventory, inventoryCount, itemSymbol);

        objectives[OBJ_TRAIN_PREPARED] = true;
        objectives[OBJ_MISSION_WON] = true;

        applyScoreDelta(score, SCORE_PREPARE_TRAIN);
        applyScoreDelta(score, SCORE_MISSION_VICTORY);
    }
    else
    {
        cout << "This item cannot be used here.\n";
        return false;
    }

    // Using an item costs resources.
    applyResourceDelta(energy, time,
        COST_ITEM_USE_ENERGY, COST_ITEM_USE_TIME);

    cout << "Item used successfully.\n";
    return true;
}


// Unlock the cabinet using code 427.
bool handleUnlockCabinetCommand(
    const char* code, int currentFloor, int currentRoom,
    bool objectives[NUM_OBJECTIVES],
    int& score,
    char roomEntities[NUM_FLOORS][ROOMS_PER_FLOOR][MAX_ENTITIES_PER_ROOM],
    int& entityCount)
{
    // Cabinet is in F5-R1.
    if (currentFloor != 5 || currentRoom != 1)
    {
        cout << "Go to F5-R1 to unlock the cabinet.\n";
        return false;
    }

    if (objectives[OBJ_CABINET_UNLOCKED])
    {
        cout << "Cabinet is already unlocked.\n";
        return false;
    }

    // Check that cabinet exists.
    bool found = false;

    for (int i = 0; i < entityCount; i++)
    {
        if (roomEntities[4][0][i] == ENT_CABINET_TRAIN_KEY)
            found = true;
    }

    if (!found || !verifyCabinetCode(code, objectives))
    {
        cout << "Wrong code or missing clues.\n";
        return false;
    }

    objectives[OBJ_CABINET_UNLOCKED] = true;
    applyScoreDelta(score, SCORE_CABINET_UNLOCK);

    cout << "Cabinet unlocked! +30 points\n";
    return true;
}


// Check whether the game has ended.
bool checkEndConditions(
    int energy, int time,
    const bool objectives[NUM_OBJECTIVES])
{
    // Victory takes priority over resource failure.
    if (objectives[OBJ_MISSION_WON])
        return true;

    if (energy <= 0 || time <= 0)
        return true;

    return false;
}


// Main game loop.
void runSimulation(
    int& playerFloor, int& playerRoom,
    int& energy, int& time, int& score,
    char inventory[MAX_INVENTORY_CAPACITY],
    int& inventoryCount,
    bool objectives[NUM_OBJECTIVES],
    int& emergencyTripsLeft,
    char horizontalConn[NUM_FLOORS][ROOMS_PER_FLOOR - 1],
    char roomEntities[NUM_FLOORS][ROOMS_PER_FLOOR][MAX_ENTITIES_PER_ROOM],
    int entityCounts[NUM_FLOORS][ROOMS_PER_FLOOR])
{
    // Ask player to select starting room.
    cout << "Choose starting floor (1-5): ";
    cin >> playerFloor;

    if (cin.fail())
    {
        if (cin.eof())
        {
            writeGameSummaryReport("out/game_summary.txt",
                score, energy, time, objectives, false);
            return;
        }

        cin.clear();
        cin.ignore(numeric_limits<streamsize>::max(), '\n');
        cout << "Invalid starting floor.\n";

        writeGameSummaryReport("out/game_summary.txt",
            score, energy, time, objectives, false);
        return;
    }

    cout << "Choose starting room (1-4): ";
    cin >> playerRoom;

    if (cin.fail())
    {
        if (cin.eof())
        {
            writeGameSummaryReport("out/game_summary.txt",
                score, energy, time, objectives, false);
            return;
        }

        cin.clear();
        cin.ignore(numeric_limits<streamsize>::max(), '\n');
        cout << "Invalid starting room.\n";

        writeGameSummaryReport("out/game_summary.txt",
            score, energy, time, objectives, false);
        return;
    }

    if (!validateStartingRoom(playerFloor, playerRoom, horizontalConn))
    {
        cout << "Invalid starting room.\n";

        writeGameSummaryReport("out/game_summary.txt",
            score, energy, time, objectives, false);
        return;
    }

    bool running = true;

    // Continue until the mission ends or player quits.
    while (running && !checkEndConditions(energy, time, objectives))
    {
        cout << "\n========== THE LAST TRAIN ==========\n";

        renderDashboard(playerFloor, playerRoom,
            energy, time, score,
            inventory, inventoryCount, emergencyTripsLeft);

        cout << "\n1. Move";
        cout << "\n2. Inspect";
        cout << "\n3. Collect item";
        cout << "\n4. Use item";
        cout << "\n5. Unlock cabinet";
        cout << "\n6. View map";
        cout << "\n7. View objectives";
        cout << "\n8. Save game";
        cout << "\n9. Load game";
        cout << "\n0. Quit";
        cout << "\nEnter choice: ";

        int choice;
        cin >> choice;

        if (cin.fail())
        {
            if (cin.eof())
                break;

            cin.clear();
            cin.ignore(numeric_limits<streamsize>::max(), '\n');
            cout << "Invalid input.\n";
            continue;
        }

        // Move command.
        if (choice == 1)
        {
            int floor, room;

            cout << "Enter floor and room: ";
            cin >> floor >> room;

            if (cin.fail())
            {
                if (cin.eof())
                    break;

                cin.clear();
                cin.ignore(numeric_limits<streamsize>::max(), '\n');
                cout << "Invalid destination input.\n";
                continue;
            }

            handleMoveCommand(floor, room,
                playerFloor, playerRoom,
                energy, time, horizontalConn,
                inventory, inventoryCount,
                emergencyTripsLeft,
                objectives[OBJ_LIFT2_ACTIVE]);
        }

        // Inspect command.
        else if (choice == 2)
        {
            handleInspectCommand(playerFloor, playerRoom,
                energy, time, roomEntities,
                entityCounts[playerFloor - 1][playerRoom - 1],
                objectives, score);
        }

        // Collect command.
        else if (choice == 3)
        {
            char symbol;

            cout << "Enter item symbol: ";
            cin >> symbol;

            if (cin.fail())
            {
                if (cin.eof())
                    break;

                cin.clear();
                cin.ignore(numeric_limits<streamsize>::max(), '\n');
                cout << "Invalid item input.\n";
                continue;
            }

            bool collected = handleCollectCommand(symbol,
                playerFloor, playerRoom,
                energy, time, score,
                roomEntities,
                entityCounts[playerFloor - 1][playerRoom - 1],
                inventory, inventoryCount, objectives);

            // Give three emergency trips when the card is collected.
            if (collected && symbol == ENT_EMERGENCY_CARD)
            {
                emergencyTripsLeft = 3;
            }
        }

        // Use item command.
        else if (choice == 4)
        {
            char symbol;

            cout << "Enter item symbol: ";
            cin >> symbol;

            if (cin.fail())
            {
                if (cin.eof())
                    break;

                cin.clear();
                cin.ignore(numeric_limits<streamsize>::max(), '\n');
                cout << "Invalid item input.\n";
                continue;
            }

            handleUseCommand(symbol,
                playerFloor, playerRoom,
                energy, time, score,
                inventory, inventoryCount, objectives);
        }

        // Unlock cabinet command.
        else if (choice == 5)
        {
            char code[20];

            cout << "Enter cabinet code: ";
            cin >> setw(20) >> code;

            if (cin.fail())
            {
                if (cin.eof())
                    break;

                cin.clear();
                cin.ignore(numeric_limits<streamsize>::max(), '\n');
                cout << "Invalid cabinet code input.\n";
                continue;
            }

            handleUnlockCabinetCommand(code,
                playerFloor, playerRoom,
                objectives, score,
                roomEntities, entityCounts[4][0]);
        }

        // Display building map.
        else if (choice == 6)
        {
            renderAsciiBuilding(playerFloor, playerRoom);
        }

        // Display objectives.
        else if (choice == 7)
        {
            renderObjectivesChecklist(objectives);
        }

        // Save game.
        else if (choice == 8)
        {
            if (saveGameStateToFile("out/savegame.txt",
                playerFloor, playerRoom, energy, time, score,
                inventory, inventoryCount, objectives,
                emergencyTripsLeft, roomEntities, entityCounts))
                cout << "Game saved.\n";
            else
                cout << "Save failed.\n";
        }

        // Load game.
        else if (choice == 9)
        {
            if (loadGameStateFromFile("out/savegame.txt",
                playerFloor, playerRoom, energy, time, score,
                inventory, inventoryCount, objectives,
                emergencyTripsLeft, roomEntities, entityCounts))
                cout << "Game loaded.\n";
            else
                cout << "Load failed.\n";
        }

        // Quit game.
        else if (choice == 0)
        {
            running = false;
        }
        else
        {
            cout << "Invalid choice.\n";
        }

        // Check whether resources have reached zero.
        // Do not mark failure if the mission has already been won.
        if ((energy <= 0 || time <= 0) &&
            !objectives[OBJ_MISSION_WON])
        {
            objectives[OBJ_MISSION_FAILED] = true;
            cout << "\nMission failed.\n";
        }
    }

    // Save final game summary.
    bool victory = objectives[OBJ_MISSION_WON];

    if (victory)
        cout << "\nCongratulations! You completed the mission.\n";

    writeGameSummaryReport("out/game_summary.txt",
        score, energy, time, objectives, victory);
}
