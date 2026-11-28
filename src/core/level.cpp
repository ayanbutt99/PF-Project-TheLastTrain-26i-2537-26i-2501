#include "level.h"
#include "util.h"
#include<fstream>
#include <string>
using namespace std;

// Modular implementation using primitive arrays for map parsing and verification
bool loadBuildingMap(const char* filename,
                     char horizontalConn[NUM_FLOORS][ROOMS_PER_FLOOR - 1],
                     char roomEntities[NUM_FLOORS][ROOMS_PER_FLOOR][MAX_ENTITIES_PER_ROOM],
                     int entityCounts[NUM_FLOORS][ROOMS_PER_FLOOR]) {
                     
  //Initializing entitycount 
  for (int f = 0; f < NUM_FLOORS; f++) {
    for (int r = 0; r < ROOMS_PER_FLOOR; r++) {
        entityCounts[f][r] = 0;
    }
}
// Initializing roomEntities
for (int f = 0; f < NUM_FLOORS; f++) {
    for (int r = 0; r < ROOMS_PER_FLOOR; r++) {
        for (int e = 0; e < MAX_ENTITIES_PER_ROOM; e++) {
            roomEntities[f][r][e] = '\0';
        }
    }
}
// Initializing horizontal connections
for (int f = 0; f < NUM_FLOORS; f++) {
    for (int c = 0; c < ROOMS_PER_FLOOR - 1; c++) {
        horizontalConn[f][c] = CONN_NONE;
    }
}
//file opening
ifstream file(filename);

if (!file.is_open()) {
    return false;
}

string line;

while (getline(file, line)) {

    int floorIndex = -1;

    if (line.find("F5-R1") != string::npos)
        floorIndex = 4;
    else if (line.find("F4-R1") != string::npos)
        floorIndex = 3;
    else if (line.find("F3-R1") != string::npos)
        floorIndex = 2;
    else if (line.find("F2-R1") != string::npos)
        floorIndex = 1;
    else if (line.find("F1-R1") != string::npos)
        floorIndex = 0;

    if (floorIndex == -1)
        continue;

    for (int r = 0; r < ROOMS_PER_FLOOR - 1; r++) {

    string room1 = "F" + to_string(floorIndex + 1)
                 + "-R" + to_string(r + 1);

    string room2 = "F" + to_string(floorIndex + 1)
                 + "-R" + to_string(r + 2);

    size_t pos1 = line.find(room1);
    size_t pos2 = line.find(room2);

    if (pos1 == string::npos || pos2 == string::npos)
        continue;

    for (size_t i = pos1 + room1.length(); i < pos2; i++) {

        char ch = line[i];

        if (ch == 'D' || ch == 'W' || ch == 'L' || ch == '#') {

            // Ignore L1 and L2 lift labels
            if (ch == 'L' && i + 1 < pos2 &&
                (line[i + 1] == '1' || line[i + 1] == '2')) {
                continue;
            }

            horizontalConn[floorIndex][r] = ch;
            break;
        }
    }
}
// Read the entity row below the floor labels
string entityLine;

if (!getline(file, entityLine))
    continue;

// Extract entities room by room
for (int r = 0; r < ROOMS_PER_FLOOR; r++) {

    string roomLabel = "F" + to_string(floorIndex + 1)
                     + "-R" + to_string(r + 1);

    size_t start = line.find(roomLabel);

    if (start == string::npos)
        continue;

    size_t end;

    if (r < ROOMS_PER_FLOOR - 1) {
        string nextRoom = "F" + to_string(floorIndex + 1)
                        + "-R" + to_string(r + 2);

        end = line.find(nextRoom);
    }
    else {
        end = entityLine.length();
    }

    if (end == string::npos)
        continue;

    // Scan the entity row for valid symbols
    for (size_t i = start; i < end && i < entityLine.length(); i++) {

        char ch = entityLine[i];

        if (ch == '<' || ch == ')' || ch == '\\' ||
            ch == '4' || ch == '*' || ch == '~' ||
            ch == ';' || ch == '(' || ch == '!' ||
            ch == '%' || ch == '$' || ch == '2' ||
            ch == '7' || ch == '^' || ch == '@' ||
            ch == '&') {

            if (entityCounts[floorIndex][r] < MAX_ENTITIES_PER_ROOM) {

                roomEntities[floorIndex][r]
                    [entityCounts[floorIndex][r]] = ch;

                entityCounts[floorIndex][r]++;
            }
        }
    }
}
}

file.close();
return true;
}
 

//Working on loadinitialstate()


bool loadInitialState(const char* filename,
                      int& playerFloor, int& playerRoom,
                      int& energy, int& time, int& score,
                      char inventory[MAX_INVENTORY_CAPACITY],
                      int& inventoryCount,
                      bool objectives[NUM_OBJECTIVES],
                      int& emergencyTripsLeft) {

    // Open the initial state file
    ifstream file(filename);

    if (!file.is_open()) {
        return false;
    }

    // Set default game values
    playerFloor = 1;
    playerRoom = 1;
    energy = INITIAL_ENERGY;
    time = INITIAL_TIME;
    score = INITIAL_SCORE;
    inventoryCount = 0;
    emergencyTripsLeft = 0;

    // Initialize inventory array
    for (int i = 0; i < MAX_INVENTORY_CAPACITY; i++) {
        inventory[i] = '\0';
    }

    // Set all objectives to false
    for (int i = 0; i < NUM_OBJECTIVES; i++) {
        objectives[i] = false;
    }

    string line;

    // Read the file one line at a time
    while (getline(file, line)) {

        // Find the colon separating key and value
        size_t colon = line.find(':');

        if (colon == string::npos)
            continue;

        // Separate the setting name and its value
        string key = line.substr(0, colon);
        string value = line.substr(colon + 1);

        // Remove extra spaces
        size_t first = key.find_first_not_of(" \t\r\n");
        size_t last = key.find_last_not_of(" \t\r\n");

        if (first == string::npos)
            continue;

        key = key.substr(first, last - first + 1);

        first = value.find_first_not_of(" \t\r\n");

        if (first == string::npos)
            value = "";
        else {
            last = value.find_last_not_of(" \t\r\n");
            value = value.substr(first, last - first + 1);
        }

        // Read energy, time and score
        if (key == "INITIAL_ENERGY")
            energy = stoi(value);

        else if (key == "INITIAL_TIME")
            time = stoi(value);

        else if (key == "INITIAL_SCORE")
            score = stoi(value);

        // Read starting room
        else if (key == "START_ROOM") {
            if (value == "PLAYER_SELECTS") {
                playerFloor = 1;
                playerRoom = 1;
            }
        }

        // Read initial inventory
        else if (key == "INITIAL_INVENTORY") {

            if (value != "NONE") {

                for (int i = 0; i < (int)value.length(); i++) {

                    if (value[i] != ' ' && value[i] != ',' &&
                        inventoryCount < MAX_INVENTORY_CAPACITY) {

                        inventory[inventoryCount] = value[i];
                        inventoryCount++;
                    }
                }
            }
        }

        // Read passenger rescue status
        else if (key == "PASSENGER_RESCUED")
            objectives[OBJ_PASSENGER_RESCUED] = (value == "YES");

        // Read cat rescue status
        else if (key == "CAT_RESCUED")
            objectives[OBJ_CAT_SECURED] = (value == "YES");

        // Read collected clues
        else if (key == "CLUES_COLLECTED") {
            objectives[OBJ_CLUE_4] = (value.find('4') != string::npos);
            objectives[OBJ_CLUE_2] = (value.find('2') != string::npos);
            objectives[OBJ_CLUE_7] = (value.find('7') != string::npos);
        }

        // Read cabinet status
        else if (key == "CABINET_UNLOCKED")
            objectives[OBJ_CABINET_UNLOCKED] = (value == "YES");

        // Read train key status
        else if (key == "TRAIN_KEY_COLLECTED")
            objectives[OBJ_TRAIN_KEY] = (value == "YES");

        // Read fuse status
        else if (key == "FUSE_INSTALLED") {

            objectives[OBJ_FUSE_INSTALLED] = (value == "YES");

            if (value == "YES")
                objectives[OBJ_FUSE_COLLECTED] = true;
        }

        // Read lift pass status
        else if (key == "LIFT_PASS_COLLECTED")
            objectives[OBJ_LIFT_PASS] = (value == "YES");

        // Read train preparation status
        else if (key == "TRAIN_PREPARED")
            objectives[OBJ_TRAIN_PREPARED] = (value == "YES");
    }

    // Close the file
    file.close();

    return true;
}

bool validateStartingRoom(int startFloor, int startRoom,
                          const char horizontalConn[NUM_FLOORS][ROOMS_PER_FLOOR - 1]) {

    (void)horizontalConn;

    // Check whether the floor number is valid
    if (startFloor < 1 || startFloor > NUM_FLOORS) {
        return false;
    }

    // Check whether the room number is valid
    if (startRoom < 1 || startRoom > ROOMS_PER_FLOOR) {
        return false;
    }

    return true;
}

const char* getEntityName(char entitySymbol) {

    switch (entitySymbol) {

        case ENT_MASTER_KEY:
            return "Master Key";

        case ENT_ENERGY_PACK:
            return "Energy Pack";

        case ENT_EMERGENCY_TOOLKIT:
            return "Emergency Toolkit";

        case ENT_CLUE_4:
            return "Clue 4";

        case ENT_FUSE:
            return "Fuse";

        case ENT_CAT:
            return "Cat";

        case ENT_CONTROL_PANEL:
            return "Control Panel";

        case ENT_LIFT_PASS:
            return "Lift Pass";

        case ENT_PASSENGER:
            return "Passenger";

        case ENT_MEDICAL_KIT:
            return "Medical Kit";

        case ENT_EMERGENCY_CARD:
            return "Emergency Access Card";

        case ENT_CLUE_2:
            return "Clue 2";

        case ENT_CLUE_7:
            return "Clue 7";

        case ENT_CABINET_TRAIN_KEY:
            return "Cabinet Train Key";

        case ENT_CAT_CARRIER:
            return "Cat Carrier";

        case ENT_OBSERVATION_TOKEN:
            return "Observation Token";

        default:
            return "Unknown Entity";
    }
}