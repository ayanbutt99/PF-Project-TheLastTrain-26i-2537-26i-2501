
#include "level.h"
#include "physics.h"
#include "util.h"

#include <fstream>
#include <string>

using namespace std;


// Convert a string into an integer safely.
bool parseInteger(const string& text, int& number)
{
    if (text.empty())
        return false;

    size_t i = 0;
    bool negative = false;

    if (text[0] == '-')
    {
        negative = true;
        i++;
    }

    if (i == text.length())
        return false;

    number = 0;

    for (; i < text.length(); i++)
    {
        if (text[i] < '0' || text[i] > '9')
            return false;

        int digit = text[i] - '0';

        if (number > (2147483647 - digit) / 10)
            return false;

        number = number * 10 + digit;
    }

    if (negative)
        number = -number;

    return true;
}

// Check whether an entity symbol is valid.
bool isValidEntity(char ch)
{
    if (ch == ENT_MASTER_KEY ||
        ch == ENT_ENERGY_PACK ||
        ch == ENT_EMERGENCY_TOOLKIT ||
        ch == ENT_CLUE_4 ||
        ch == ENT_FUSE ||
        ch == ENT_CAT ||
        ch == ENT_CONTROL_PANEL ||
        ch == ENT_LIFT_PASS ||
        ch == ENT_PASSENGER ||
        ch == ENT_MEDICAL_KIT ||
        ch == ENT_EMERGENCY_CARD ||
        ch == ENT_CLUE_2 ||
        ch == ENT_CLUE_7 ||
        ch == ENT_CABINET_TRAIN_KEY ||
        ch == ENT_CAT_CARRIER ||
        ch == ENT_OBSERVATION_TOKEN)
    {
        return true;
    }

    return false;
}


// Load the building map and its entities.
bool loadBuildingMap(
    const char* filename,
    char horizontalConn[NUM_FLOORS][ROOMS_PER_FLOOR - 1],
    char roomEntities[NUM_FLOORS][ROOMS_PER_FLOOR][MAX_ENTITIES_PER_ROOM],
    int entityCounts[NUM_FLOORS][ROOMS_PER_FLOOR])
{
    bool loadedFloors[NUM_FLOORS] = {false};

    // Initialize entity counts.
    for (int f = 0; f < NUM_FLOORS; f++)
    {
        for (int r = 0; r < ROOMS_PER_FLOOR; r++)
        {
            entityCounts[f][r] = 0;
        }
    }

    // Initialize room entities.
    for (int f = 0; f < NUM_FLOORS; f++)
    {
        for (int r = 0; r < ROOMS_PER_FLOOR; r++)
        {
            for (int e = 0; e < MAX_ENTITIES_PER_ROOM; e++)
            {
                roomEntities[f][r][e] = ENT_NONE;
            }
        }
    }

    // Initialize horizontal connections.
    for (int f = 0; f < NUM_FLOORS; f++)
    {
        for (int c = 0; c < ROOMS_PER_FLOOR - 1; c++)
        {
            horizontalConn[f][c] = CONN_NONE;
        }
    }

    // Open building file.
    if (filename == nullptr)
        return false;

    ifstream file(filename);

    if (!file.is_open())
        return false;

    string line;

    while (getline(file, line))
    {
        int floorIndex = -1;

        // Identify the floor.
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

        // Require the fourth room label to skip legend lines.
        string fourthRoom = "F" + to_string(floorIndex + 1) + "-R4";

        if (line.find(fourthRoom) == string::npos)
            continue;

        // Read connections between adjacent rooms.
        for (int r = 0; r < ROOMS_PER_FLOOR - 1; r++)
        {
            string room1 = "F" + to_string(floorIndex + 1)
                         + "-R" + to_string(r + 1);

            string room2 = "F" + to_string(floorIndex + 1)
                         + "-R" + to_string(r + 2);

            size_t pos1 = line.find(room1);
            size_t pos2 = line.find(room2);

            if (pos1 == string::npos || pos2 == string::npos)
                continue;

            for (size_t i = pos1 + room1.length(); i < pos2; i++)
            {
                char ch = line[i];

                if (ch == 'D' || ch == 'W' ||
                    ch == 'L' || ch == '#')
                {
                    // Ignore Lift 1 and Lift 2 labels.
                    if (ch == 'L' && i + 1 < pos2 &&
                        (line[i + 1] == '1' || line[i + 1] == '2'))
                    {
                        continue;
                    }

                    horizontalConn[floorIndex][r] = ch;
                    break;
                }
            }
        }

        // Read the entity row below the floor labels.
        string entityLine;

        if (!getline(file, entityLine))
            continue;

        loadedFloors[floorIndex] = true;

        // Extract entities room by room.
        for (int r = 0; r < ROOMS_PER_FLOOR; r++)
        {
            string roomLabel = "F" + to_string(floorIndex + 1)
                             + "-R" + to_string(r + 1);

            size_t start = line.find(roomLabel);

            if (start == string::npos)
                continue;

            size_t end;

            if (r < ROOMS_PER_FLOOR - 1)
            {
                string nextRoom = "F" + to_string(floorIndex + 1)
                                + "-R" + to_string(r + 2);

                end = line.find(nextRoom);
            }
            else
            {
                end = entityLine.length();
            }

            if (end == string::npos)
                continue;

            // Scan the entity row for valid symbols.
            for (size_t i = start;
                 i < end && i < entityLine.length(); i++)
            {
                char ch = entityLine[i];

                if (isValidEntity(ch))
                {
                    if (entityCounts[floorIndex][r] <
                        MAX_ENTITIES_PER_ROOM)
                    {
                        roomEntities[floorIndex][r]
                            [entityCounts[floorIndex][r]] = ch;

                        entityCounts[floorIndex][r]++;
                    }
                }
            }
        }

        // Add the second Energy Pack in F1-R4 if only one was found.
        if (floorIndex == 0)
        {
            int energyPackCount = 0;

            for (int i = 0; i < entityCounts[0][3]; i++)
            {
                if (roomEntities[0][3][i] == ENT_ENERGY_PACK)
                    energyPackCount++;
            }

            if (energyPackCount == 1 &&
                entityCounts[0][3] < MAX_ENTITIES_PER_ROOM)
            {
                roomEntities[0][3]
                    [entityCounts[0][3]] = ENT_ENERGY_PACK;

                entityCounts[0][3]++;
            }
        }
    }

    file.close();

    // All five floors must be loaded.
    for (int f = 0; f < NUM_FLOORS; f++)
    {
        if (!loadedFloors[f])
            return false;
    }

    return true;
}


// Load the initial game state.
bool loadInitialState(
    const char* filename,
    int& playerFloor, int& playerRoom,
    int& energy, int& time, int& score,
    char inventory[MAX_INVENTORY_CAPACITY],
    int& inventoryCount,
    bool objectives[NUM_OBJECTIVES],
    int& emergencyTripsLeft)
{
    if (filename == nullptr)
        return false;

    // Open the initial state file.
    ifstream file(filename);

    if (!file.is_open())
        return false;

    // Set default game values.
    playerFloor = 1;
    playerRoom = 1;
    energy = INITIAL_ENERGY;
    time = INITIAL_TIME;
    score = INITIAL_SCORE;
    inventoryCount = 0;
    emergencyTripsLeft = 0;

    // Initialize inventory.
    for (int i = 0; i < MAX_INVENTORY_CAPACITY; i++)
    {
        inventory[i] = ENT_NONE;
    }

    // Initialize objectives.
    for (int i = 0; i < NUM_OBJECTIVES; i++)
    {
        objectives[i] = false;
    }

    string line;

    // Read the file one line at a time.
    while (getline(file, line))
    {
        // Find the colon separating key and value.
        size_t colon = line.find(':');

        if (colon == string::npos)
            continue;

        // Separate setting name and value.
        string key = line.substr(0, colon);
        string value = line.substr(colon + 1);

        // Remove whitespace from the key.
        size_t first = key.find_first_not_of(" \t\r\n");
        size_t last = key.find_last_not_of(" \t\r\n");

        if (first == string::npos)
            continue;

        key = key.substr(first, last - first + 1);

        // Remove whitespace from the value.
        first = value.find_first_not_of(" \t\r\n");

        if (first == string::npos)
        {
            value = "";
        }
        else
        {
            last = value.find_last_not_of(" \t\r\n");
            value = value.substr(first, last - first + 1);
        }

        int number;

        // Read energy.
        if (key == "INITIAL_ENERGY")
        {
            if (!parseInteger(value, number))
                return false;

            energy = clampInt(number, 0, MAX_ENERGY);
        }

        // Read time.
        else if (key == "INITIAL_TIME")
        {
            if (!parseInteger(value, number))
                return false;

            time = clampInt(number, 0, MAX_TIME);
        }

        // Read score.
        else if (key == "INITIAL_SCORE")
        {
            if (!parseInteger(value, number))
                return false;

            if (number < 0)
                return false;

            score = number;
        }

        // Read starting room.
        else if (key == "START_ROOM")
        {
            if (value == "PLAYER_SELECTS")
            {
                playerFloor = 1;
                playerRoom = 1;
            }
        }

        // Read initial inventory.
        else if (key == "INITIAL_INVENTORY")
        {
            if (value != "NONE")
            {
                for (int i = 0; i < (int)value.length(); i++)
                {
                    char item = value[i];

                    if (item == ' ' || item == ',')
                        continue;

                    // Validate and add the item.
                    if (!addItem(inventory, inventoryCount, item))
                        return false;
                }
            }
        }

        // Read passenger rescue status.
        else if (key == "PASSENGER_RESCUED")
        {
            objectives[OBJ_PASSENGER_RESCUED] = (value == "YES");
        }

        // Read cat rescue status.
        else if (key == "CAT_RESCUED")
        {
            objectives[OBJ_CAT_SECURED] = (value == "YES");
        }

        // Read collected clues.
        else if (key == "CLUES_COLLECTED")
        {
            objectives[OBJ_CLUE_4] =
                (value.find('4') != string::npos);

            objectives[OBJ_CLUE_2] =
                (value.find('2') != string::npos);

            objectives[OBJ_CLUE_7] =
                (value.find('7') != string::npos);
        }

        // Read cabinet status.
        else if (key == "CABINET_UNLOCKED")
        {
            objectives[OBJ_CABINET_UNLOCKED] = (value == "YES");
        }

        // Read train key status.
        else if (key == "TRAIN_KEY_COLLECTED")
        {
            objectives[OBJ_TRAIN_KEY] = (value == "YES");
        }

        // Read Fuse status.
        else if (key == "FUSE_INSTALLED")
        {
            objectives[OBJ_FUSE_INSTALLED] = (value == "YES");

            if (value == "YES")
                objectives[OBJ_FUSE_COLLECTED] = true;
        }

        // Read Lift Pass status.
        else if (key == "LIFT_PASS_COLLECTED")
        {
            objectives[OBJ_LIFT_PASS] = (value == "YES");
        }

        // Read train preparation status.
        else if (key == "TRAIN_PREPARED")
        {
            objectives[OBJ_TRAIN_PREPARED] = (value == "YES");
        }
    }

    file.close();

    // Lift 2 becomes active when the Fuse is installed.
    // canTraverse() separately checks for the Lift Pass.
    objectives[OBJ_LIFT2_ACTIVE] =
        objectives[OBJ_FUSE_INSTALLED];

    return true;
}


// Validate starting room using reachability.
bool validateStartingRoom(
    int startFloor, int startRoom,
    const char horizontalConn[NUM_FLOORS][ROOMS_PER_FLOOR - 1])
{
    // Check starting floor and room boundaries.
    if (startFloor < 1 || startFloor > NUM_FLOORS ||
        startRoom < 1 || startRoom > ROOMS_PER_FLOOR)
    {
        return false;
    }

    bool visited[NUM_FLOORS][ROOMS_PER_FLOOR] = {};

    // Queue for exploring connected rooms.
    int queueFloor[TOTAL_ROOMS];
    int queueRoom[TOTAL_ROOMS];

    int front = 0;
    int rear = 0;
    int reachedRooms = 1;

    // Add starting room.
    queueFloor[rear] = startFloor;
    queueRoom[rear] = startRoom;
    rear++;

    visited[startFloor - 1][startRoom - 1] = true;

    // Explore connected rooms.
    while (front < rear)
    {
        int currentFloor = queueFloor[front];
        int currentRoom = queueRoom[front];

        front++;

        // Check all 20 rooms.
        for (int f = 1; f <= NUM_FLOORS; f++)
        {
            for (int r = 1; r <= ROOMS_PER_FLOOR; r++)
            {
                if (visited[f - 1][r - 1])
                    continue;

                char connectionType;

                if (isDirectlyConnected(
                        currentFloor, currentRoom,
                        f, r, horizontalConn, connectionType))
                {
                    visited[f - 1][r - 1] = true;

                    queueFloor[rear] = f;
                    queueRoom[rear] = r;
                    rear++;

                    reachedRooms++;
                }
            }
        }
    }

    // All 20 rooms must be reachable.
    return reachedRooms == TOTAL_ROOMS;
}


// Return the name of an entity.
const char* getEntityName(char entitySymbol)
{
    switch (entitySymbol)
    {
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
