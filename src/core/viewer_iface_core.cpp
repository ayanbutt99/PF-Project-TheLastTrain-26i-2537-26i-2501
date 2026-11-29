// Terminal UI and dashboard rendering using primitive parameters

#include "viewer_iface.h"
#include "util.h"
#include "level.h"

#include <iostream>

using namespace std;


// Display player information and inventory.
void renderDashboard(int playerFloor, int playerRoom, int energy, int time,
                     int score,
                     const char inventory[MAX_INVENTORY_CAPACITY],
                     int inventoryCount, int emergencyTripsLeft)
{
    cout << "\n========== PLAYER DASHBOARD ==========\n";

    cout << "Current Floor: " << playerFloor << '\n';
    cout << "Current Room: F" << playerFloor
         << "-R" << playerRoom << '\n';
    cout << "Energy: " << energy << '\n';
    cout << "Remaining Time: " << time << '\n';
    cout << "Score: " << score << '\n';
    cout << "Emergency Trips Left: " << emergencyTripsLeft << '\n';

    cout << "\nInventory: ";

    if (inventoryCount == 0)
    {
        cout << "Empty";
    }
    else
    {
        for (int i = 0; i < inventoryCount &&
             i < MAX_INVENTORY_CAPACITY; i++)
        {
            cout << getEntityName(inventory[i]) << " ";
        }
    }

    cout << "\n======================================\n";
}


// Display entities present in a particular room.
void renderRoomDetails(int floor, int room,
                       const char roomEntities[NUM_FLOORS][ROOMS_PER_FLOOR][MAX_ENTITIES_PER_ROOM],
                       int entityCount)
{
    cout << "\n========== ROOM DETAILS ==========\n";

    // Validate floor and room numbers.
    if (floor < 1 || floor > NUM_FLOORS ||
        room < 1 || room > ROOMS_PER_FLOOR)
    {
        cout << "Invalid room location.\n";
        return;
    }

    // Validate entity count.
    if (entityCount < 0 || entityCount > MAX_ENTITIES_PER_ROOM)
    {
        cout << "Invalid entity count.\n";
        return;
    }

    cout << "Location: F" << floor << "-R" << room << '\n';

    if (entityCount == 0)
    {
        cout << "No entities in this room.\n";
    }
    else
    {
        cout << "Entities:\n";

        for (int i = 0; i < entityCount; i++)
        {
            char symbol = roomEntities[floor - 1][room - 1][i];

            cout << "- " << getEntityName(symbol) << '\n';
        }
    }

    cout << "==================================\n";
}


// Display an ASCII representation of the building.
void renderAsciiBuilding(int playerFloor, int playerRoom)
{
    // Connector table:
    // Each row represents one floor.
    // Each column represents the connection between
    // R1-R2, R2-R3 and R3-R4.

    const char* connectors[NUM_FLOORS][ROOMS_PER_FLOOR - 1] =
    {
        {"W", "L1", "D"},  // Floor 1
        {"D", "L1", "D"},  // Floor 2
        {"L", "W", "D"},   // Floor 3
        {"W", "#", "D"},   // Floor 4
        {"D", "D", "W"}    // Floor 5
    };

    cout << "\n========== BUILDING MAP ==========\n";

    // Display floors from Floor 5 to Floor 1.
    for (int f = NUM_FLOORS; f >= 1; f--)
    {
        cout << "Floor " << f << ": ";

        for (int r = 1; r <= ROOMS_PER_FLOOR; r++)
        {
            // Display the room label.
            cout << "[F" << f << "-R" << r;

            // Mark the player's current location.
            if (f == playerFloor && r == playerRoom)
                cout << "*";

            cout << "]";

            // Display the actual connection.
            if (r < ROOMS_PER_FLOOR)
            {
                cout << " --"
                     << connectors[f - 1][r - 1]
                     << "-- ";
            }
        }

        cout << '\n';
    }

    // Display connection legend.
    cout << "\nLegend: D = Door | W = Window | L = Locked Door"
         << " | # = Solid Wall | L1 = Lift 1\n";

    cout << "Stairs: S1 (F1-R1 to F2-R1), "
         << "S2 (F2-R1 to F3-R1), "
         << "S3 (F4-R1 to F5-R1)\n";

    cout << "Lift 2: F2-R4, F4-R4 and F5-R4\n";

    cout << "* = Player's Current Location\n";

    cout << "==================================\n";
}


// Display the objectives checklist.
void renderObjectivesChecklist(const bool objectives[NUM_OBJECTIVES])
{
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

    cout << "\n========== OBJECTIVES CHECKLIST ==========\n";

    for (int i = 0; i < NUM_OBJECTIVES; i++)
    {
        cout << i + 1 << ". " << objectiveNames[i] << " : ";

        if (objectives[i])
            cout << "Completed";
        else
            cout << "Not Completed";

        cout << '\n';
    }

    cout << "==========================================\n";
}