
#include "level.h"
#include <iostream>
using namespace std;

int main() {

    char horizontalConn[NUM_FLOORS][ROOMS_PER_FLOOR - 1];
    char roomEntities[NUM_FLOORS][ROOMS_PER_FLOOR][MAX_ENTITIES_PER_ROOM];
    int entityCounts[NUM_FLOORS][ROOMS_PER_FLOOR] = {0};

    int playerFloor, playerRoom;
    int energy, time, score;
    char inventory[MAX_INVENTORY_CAPACITY];
    int inventoryCount;
    bool objectives[NUM_OBJECTIVES];
    int emergencyTripsLeft;

    // Test building map
    bool mapLoaded = loadBuildingMap(
        "data/building.txt",
        horizontalConn,
        roomEntities,
        entityCounts
    );

    // Test initial state
    bool stateLoaded = loadInitialState(
        "data/initial-state.txt",
        playerFloor, playerRoom,
        energy, time, score,
        inventory, inventoryCount,
        objectives, emergencyTripsLeft
    );

    cout << "Map loaded: " << mapLoaded << endl;
    cout << "Initial state loaded: " << stateLoaded << endl;

    cout << "\nPlayer Floor: " << playerFloor << endl;
    cout << "Player Room: " << playerRoom << endl;
    cout << "Energy: " << energy << endl;
    cout << "Time: " << time << endl;
    cout << "Score: " << score << endl;
    cout << "Inventory count: " << inventoryCount << endl;

    cout << "\nEntity counts:\n";

    for (int f = 0; f < NUM_FLOORS; f++) {
        for (int r = 0; r < ROOMS_PER_FLOOR; r++) {
            cout << "F" << f + 1 << "-R" << r + 1
                 << ": " << entityCounts[f][r] << endl;
        }
    }
cout << "\nEntity symbols:\n";

for (int f = 0; f < NUM_FLOORS; f++) {
    for (int r = 0; r < ROOMS_PER_FLOOR; r++) {

        cout << "F" << f + 1 << "-R" << r + 1 << ": ";

        for (int e = 0; e < entityCounts[f][r]; e++) {
            cout << roomEntities[f][r][e] << " ";
        }

        cout << endl;
    }
}
cout << "\nStarting Room Tests:\n";

cout << validateStartingRoom(1, 1, horizontalConn) << endl;
cout << validateStartingRoom(5, 4, horizontalConn) << endl;
cout << validateStartingRoom(6, 2, horizontalConn) << endl;
cout << validateStartingRoom(2, 5, horizontalConn) << endl;

cout << "\nEntity Name Tests:\n";
cout << getEntityName(ENT_MASTER_KEY) << endl;
cout << getEntityName(ENT_CAT) << endl;
cout << getEntityName(ENT_FUSE) << endl;
cout << getEntityName('?') << endl;
   return 0;
}

