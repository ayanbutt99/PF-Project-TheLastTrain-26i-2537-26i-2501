
// File persistence for savegame.txt and game_summary.txt
// using primitive variables

#include "logger.h"
#include "util.h"

#include <fstream>
using namespace std;


// Save the current game state into a file.
bool saveGameStateToFile(const char* filename,
                         int playerFloor, int playerRoom,
                         int energy, int time, int score,
                         const char inventory[MAX_INVENTORY_CAPACITY],
                         int inventoryCount,
                         const bool objectives[NUM_OBJECTIVES],
                         int emergencyTripsLeft,
                         const char roomEntities[NUM_FLOORS][ROOMS_PER_FLOOR][MAX_ENTITIES_PER_ROOM],
                         const int entityCounts[NUM_FLOORS][ROOMS_PER_FLOOR])
{
    ofstream file(filename);

    // Check whether the file opened successfully.
    if (!file.is_open())
        return false;

    // Save player information.
    file << playerFloor << '\n';
    file << playerRoom << '\n';
    file << energy << '\n';
    file << time << '\n';
    file << score << '\n';

    // Save inventory.
    file << inventoryCount << '\n';

    for (int i = 0; i < inventoryCount; i++)
        file << inventory[i] << '\n';

    // Save remaining emergency trips.
    file << emergencyTripsLeft << '\n';

    // Save all objective statuses.
    for (int i = 0; i < NUM_OBJECTIVES; i++)
        file << objectives[i] << '\n';

    // Save entities in every room.
    for (int f = 0; f < NUM_FLOORS; f++)
    {
        for (int r = 0; r < ROOMS_PER_FLOOR; r++)
        {
            file << entityCounts[f][r] << '\n';

            for (int e = 0; e < entityCounts[f][r]; e++)
                file << roomEntities[f][r][e] << '\n';
        }
    }

    file.close();

    return !file.fail();
}


// Load a previously saved game.
bool loadGameStateFromFile(const char* filename,
                           int& playerFloor, int& playerRoom,
                           int& energy, int& time, int& score,
                           char inventory[MAX_INVENTORY_CAPACITY],
                           int& inventoryCount,
                           bool objectives[NUM_OBJECTIVES],
                           int& emergencyTripsLeft,
                           char roomEntities[NUM_FLOORS][ROOMS_PER_FLOOR][MAX_ENTITIES_PER_ROOM],
                           int entityCounts[NUM_FLOORS][ROOMS_PER_FLOOR])
{
    ifstream file(filename);

    // Check whether the save file exists.
    if (!file.is_open())
        return false;

    // Temporary player information.
    int tempFloor, tempRoom;
    int tempEnergy, tempTime, tempScore;
    int tempInventoryCount;
    int tempEmergencyTrips;

    // Read player information.
    if (!(file >> tempFloor >> tempRoom
              >> tempEnergy >> tempTime >> tempScore))
        return false;

    // Validate player information.
    if (tempFloor < 1 || tempFloor > NUM_FLOORS ||
        tempRoom < 1 || tempRoom > ROOMS_PER_FLOOR ||
        tempEnergy < 0 || tempEnergy > MAX_ENERGY ||
        tempTime < 0 || tempTime > MAX_TIME ||
        tempScore < 0)
    {
        return false;
    }

    // Read and validate inventory count.
    if (!(file >> tempInventoryCount))
        return false;

    if (tempInventoryCount < 0 ||
        tempInventoryCount > MAX_INVENTORY_CAPACITY)
        return false;

    // Temporary inventory.
    char tempInventory[MAX_INVENTORY_CAPACITY] = {};

    for (int i = 0; i < tempInventoryCount; i++)
    {
        if (!(file >> tempInventory[i]))
            return false;
    }

    // Read and validate emergency trips.
    if (!(file >> tempEmergencyTrips))
        return false;

    if (tempEmergencyTrips < 0 || tempEmergencyTrips > 3)
        return false;

    // Temporary objectives.
    bool tempObjectives[NUM_OBJECTIVES] = {};

    // Read objective statuses.
    for (int i = 0; i < NUM_OBJECTIVES; i++)
    {
        int status;

        if (!(file >> status) ||
            (status != 0 && status != 1))
            return false;

        tempObjectives[i] = (status == 1);
    }

    // Temporary room entities and counts.
    char tempRoomEntities[NUM_FLOORS]
                         [ROOMS_PER_FLOOR]
                         [MAX_ENTITIES_PER_ROOM] = {};

    int tempEntityCounts[NUM_FLOORS][ROOMS_PER_FLOOR] = {};

    // Read entities in every room.
    for (int f = 0; f < NUM_FLOORS; f++)
    {
        for (int r = 0; r < ROOMS_PER_FLOOR; r++)
        {
            if (!(file >> tempEntityCounts[f][r]))
                return false;

            if (tempEntityCounts[f][r] < 0 ||
                tempEntityCounts[f][r] > MAX_ENTITIES_PER_ROOM)
                return false;

            for (int e = 0; e < tempEntityCounts[f][r]; e++)
            {
                if (!(file >> tempRoomEntities[f][r][e]))
                    return false;
            }
        }
    }

    // Reject unexpected extra data.
    file >> ws;

    if (!file.eof())
        return false;

    // All data is valid.
    // Now update the actual game state.

    playerFloor = tempFloor;
    playerRoom = tempRoom;
    energy = tempEnergy;
    time = tempTime;
    score = tempScore;
    inventoryCount = tempInventoryCount;
    emergencyTripsLeft = tempEmergencyTrips;

    for (int i = 0; i < MAX_INVENTORY_CAPACITY; i++)
        inventory[i] = tempInventory[i];

    for (int i = 0; i < NUM_OBJECTIVES; i++)
        objectives[i] = tempObjectives[i];

    for (int f = 0; f < NUM_FLOORS; f++)
    {
        for (int r = 0; r < ROOMS_PER_FLOOR; r++)
        {
            entityCounts[f][r] = tempEntityCounts[f][r];

            for (int e = 0; e < MAX_ENTITIES_PER_ROOM; e++)
            {
                roomEntities[f][r][e] = tempRoomEntities[f][r][e];
            }
        }
    }

    return true;
}


// Write the final game report.
void writeGameSummaryReport(const char* filename,
                            int score, int remainingEnergy, int remainingTime,
                            const bool objectives[NUM_OBJECTIVES],
                            bool victory)
{
    ofstream file(filename);

    if (!file.is_open())
        return;

    const char* objectiveNames[NUM_OBJECTIVES] =
    {
        "Master Key Collected",
        "Clue 4 Found",
        "Clue 2 Found",
        "Clue 7 Found",
        "Cabinet Unlocked",
        "Train Key Collected",
        "Fuse Collected",
        "Fuse Installed",
        "Lift Pass Collected",
        "Lift 2 Activated",
        "Passenger Rescued",
        "Cat Carrier Collected",
        "Cat Secured",
        "Train Prepared",
        "Mission Won",
        "Mission Failed"
    };

    // Print report heading.
    file << "========== THE LAST TRAIN ==========\n\n";

    // Print final result.
    if (victory)
        file << "Result: VICTORY\n";
    else
        file << "Result: DEFEAT\n";

    // Print final resources.
    file << "Final Score: " << score << '\n';
    file << "Remaining Energy: " << remainingEnergy << '\n';
    file << "Remaining Time: " << remainingTime << "\n\n";

    // Print completed objectives.
    file << "OBJECTIVE CHECKLIST\n";

    for (int i = 0; i < NUM_OBJECTIVES; i++)
    {
        file << objectiveNames[i] << ": ";

        if (objectives[i])
            file << "Completed\n";
        else
            file << "Not Completed\n";
    }

    // Print session audit.
    file << "\nSESSION AUDIT\n";

    if (victory)
        file << "Ending Reason: Victory\n";
    else if (remainingEnergy <= 0)
        file << "Ending Reason: Out of energy\n";
    else if (remainingTime <= 0)
        file << "Ending Reason: Out of time\n";
    else
        file << "Ending Reason: Quit\n";

    file << "\n========== END OF REPORT ==========\n";

    file.close();
}
