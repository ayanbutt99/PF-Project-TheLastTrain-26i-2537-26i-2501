
#include "viewer_iface.h"
#include "util.h"
#include "level.h"

#include <iostream>

using namespace std;


// Show the player's current status and inventory.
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


// Show the items available in the selected room.
void renderRoomDetails(int floor, int room,
                       const char roomEntities[NUM_FLOORS][ROOMS_PER_FLOOR][MAX_ENTITIES_PER_ROOM],
                       int entityCount)
{
    cout << "\n========== ROOM DETAILS ==========\n";

    // Check if the entered floor and room are valid.
    if (floor < 1 || floor > NUM_FLOORS ||
        room < 1 || room > ROOMS_PER_FLOOR)
    {
        cout << "Invalid room location.\n";
        return;
    }

    // Make sure the entity count is within the limit.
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


// Draw the building using simple ASCII characters.
void renderAsciiBuilding(int playerFloor, int playerRoom)
{
    cout << "\nASCII Building Representation:\n";

    // Start from the top floor and move down.
    for (int f = NUM_FLOORS; f >= 1; f--)
    {
        cout << "Floor " << f << ": ";

        for (int r = 1; r <= ROOMS_PER_FLOOR; r++)
        {
            // Mark the room where the player is standing.
            if (f == playerFloor && r == playerRoom)
            {
                cout << "[P]";
            }
            else
            {
                cout << "[ ]";
            }

            // Leave a gap between each room.
            if (r < ROOMS_PER_FLOOR)
            {
                cout << " ";
            }
        }

        cout << '\n';
    }
}


// Show which objectives have been completed.
void renderObjectivesChecklist(const bool objectives[NUM_OBJECTIVES])
{
    const char* objectiveNames[NUM_OBJECTIVES] =
    {
        "Master Key",
        "Clue 4",
        "Clue 2",
        "Clue 7",
        "Cabinet Unlocked",
        "Train Key",
        "Fuse Collected",
        "Fuse Installed",
        "Lift Pass",
        "Lift 2 Operational",
        "Passenger Rescued",
        "Cat Carrier",
        "Cat Secured",
        "Train Prepared",
        "Mission Victory",
        "Mission Failed"
    };

    cout << "Objectives Checklist:\n";

    for (int i = 0; i < NUM_OBJECTIVES; i++)
    {
        if (objectives[i])
        {
            cout << "[X] ";
        }
        else
        {
            cout << "[ ] ";
        }

        cout << objectiveNames[i] << '\n';
    }
}
