#include "level.h"
#include "physics.h"
#include "util.h"

#include <fstream>
#include <string>

using namespace std;


// turn the text into a number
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

// check if this is a valid entity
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


// load the map from the file
bool loadBuildingMap(
    const char* filename,
    char horizontalConn[NUM_FLOORS][ROOMS_PER_FLOOR - 1],
    char roomEntities[NUM_FLOORS][ROOMS_PER_FLOOR][MAX_ENTITIES_PER_ROOM],
    int entityCounts[NUM_FLOORS][ROOMS_PER_FLOOR])
{
    
    // reset the entity counts
    for (int f = 0; f < NUM_FLOORS; f++)
    {
        for (int r = 0; r < ROOMS_PER_FLOOR; r++)
        {
            entityCounts[f][r] = 0;
        }
    }

    // clear the room entities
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

    // clear the connections
    for (int f = 0; f < NUM_FLOORS; f++)
    {
        for (int c = 0; c < ROOMS_PER_FLOOR - 1; c++)
        {
            horizontalConn[f][c] = CONN_NONE;
        }
    }

    // open the map file
   if (filename == nullptr)
        return false;

    ifstream file(filename);
    if (!file.is_open())
        return false;

    string line, entityLine;
    int floorsLoaded = 0;

    while (getline(file, line))
       {
        // get the positions of the room labels
        int pos[ROOMS_PER_FLOOR];
        int count = 0;
        int floorNum = 0;

        for (int i = 0; i + 3 < (int)line.length(); i++)
        {
            if (line[i] == 'F' && line[i + 2] == '-' && line[i + 3] == 'R'
                && count < ROOMS_PER_FLOOR)
            {
                floorNum = line[i + 1] - '0';
                pos[count++] = i;
            }
        }

        // ignore lines that are not floor data
        if (count != ROOMS_PER_FLOOR || floorNum < 1 || floorNum > NUM_FLOORS)
            continue;

        int f = floorNum - 1;

        // get the connection between each pair of rooms
        for (int r = 0; r < ROOMS_PER_FLOOR - 1; r++)
        {
            for (int i = pos[r] + 5; i < pos[r + 1]; i++)
            {
                char ch = line[i];
                bool isLiftLabel = (ch == 'L' && (line[i + 1] == '1' || line[i + 1] == '2'));

                if ((ch == 'D' || ch == 'W' || ch == 'L' || ch == '#') && !isLiftLabel)
                {
                    horizontalConn[f][r] = ch;
                    break;
                }
            }
        }

        // the entities are listed on the next line
        if (!getline(file, entityLine))
            break;

        floorsLoaded++;

        int room = 0;
        for (int i = pos[0]; i < (int)entityLine.length(); i++)
        {
            // move to the next room when its label starts
            while (room < ROOMS_PER_FLOOR - 1 && i >= pos[room + 1])
                room++;

            if (isValidEntity(entityLine[i]) && entityCounts[f][room] < MAX_ENTITIES_PER_ROOM)
            {
                roomEntities[f][room][entityCounts[f][room]++] = entityLine[i];
            }
        }
    }

    // add the second energy pack if the file only has one
    int packs = 0;
    for (int i = 0; i < entityCounts[0][3]; i++)
        if (roomEntities[0][3][i] == ENT_ENERGY_PACK)
            packs++;

    if (packs == 1 && entityCounts[0][3] < MAX_ENTITIES_PER_ROOM)
        roomEntities[0][3][entityCounts[0][3]++] = ENT_ENERGY_PACK;

    return floorsLoaded == NUM_FLOORS;
}

// load the saved starting values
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

    ifstream file(filename);

    if (!file.is_open())
        return false;

    // Set default values.
    playerFloor = 1;
    playerRoom = 1;
    energy = INITIAL_ENERGY;
    time = INITIAL_TIME;
    score = INITIAL_SCORE;
    inventoryCount = 0;
    emergencyTripsLeft = 0;

    // Clear inventory.
    for (int i = 0; i < MAX_INVENTORY_CAPACITY; i++)
        inventory[i] = ENT_NONE;

    // Reset objectives.
    for (int i = 0; i < NUM_OBJECTIVES; i++)
        objectives[i] = false;

    string line;

    while (getline(file, line))
    {
        int colon = -1;

        // Find the colon.
        for (int i = 0; i < (int)line.length(); i++)
        {
            if (line[i] == ':')
            {
                colon = i;
                break;
            }
        }

        if (colon == -1)
            continue;

        // Read key and value.
        string key = line.substr(0, colon);
        string value = line.substr(colon + 1);

        // Remove spaces from the beginning of key.
        while (key.length() > 0 && key[0] == ' ')
            key.erase(0, 1);

        // Remove spaces from the beginning of value.
        while (value.length() > 0 && value[0] == ' ')
            value.erase(0, 1);

        int number;

        if (key == "INITIAL_ENERGY")
        {
            if (!parseInteger(value, number))
                return false;

            energy = clampInt(number, 0, MAX_ENERGY);
        }
        else if (key == "INITIAL_TIME")
        {
            if (!parseInteger(value, number))
                return false;

            time = clampInt(number, 0, MAX_TIME);
        }
        else if (key == "INITIAL_SCORE")
        {
            if (!parseInteger(value, number) || number < 0)
                return false;

            score = number;
        }
        else if (key == "START_ROOM")
        {
            playerFloor = 1;
            playerRoom = 1;
        }
        else if (key == "INITIAL_INVENTORY")
        {
            if (value != "NONE")
            {
                for (int i = 0; i < (int)value.length(); i++)
                {
                    char item = value[i];

                    if (item != ' ' && item != ',')
                    {
                        if (!addItem(inventory, inventoryCount, item))
                            return false;
                    }
                }
            }
        }
        else if (key == "PASSENGER_RESCUED")
        {
            if (value == "YES")
                objectives[OBJ_PASSENGER_RESCUED] = true;
        }
        else if (key == "CAT_RESCUED")
        {
            if (value == "YES")
                objectives[OBJ_CAT_SECURED] = true;
        }
        else if (key == "CLUES_COLLECTED")
        {
            for (int i = 0; i < (int)value.length(); i++)
            {
                if (value[i] == '4')
                    objectives[OBJ_CLUE_4] = true;

                else if (value[i] == '2')
                    objectives[OBJ_CLUE_2] = true;

                else if (value[i] == '7')
                    objectives[OBJ_CLUE_7] = true;
            }
        }
        else if (key == "CABINET_UNLOCKED")
        {
            if (value == "YES")
                objectives[OBJ_CABINET_UNLOCKED] = true;
        }
        else if (key == "TRAIN_KEY_COLLECTED")
        {
            if (value == "YES")
                objectives[OBJ_TRAIN_KEY] = true;
        }
        else if (key == "FUSE_INSTALLED")
        {
            if (value == "YES")
            {
                objectives[OBJ_FUSE_INSTALLED] = true;
                objectives[OBJ_FUSE_COLLECTED] = true;
            }
        }
        else if (key == "LIFT_PASS_COLLECTED")
        {
            if (value == "YES")
                objectives[OBJ_LIFT_PASS] = true;
        }
        else if (key == "TRAIN_PREPARED")
        {
            if (value == "YES")
                objectives[OBJ_TRAIN_PREPARED] = true;
        }
    }

    file.close();

    // Activate Lift 2 after installing the fuse.
    if (objectives[OBJ_FUSE_INSTALLED])
        objectives[OBJ_LIFT2_ACTIVE] = true;

    return true;
}

// make sure the chosen room can be reached
bool validateStartingRoom(
    int startFloor, int startRoom,
    const char horizontalConn[NUM_FLOORS][ROOMS_PER_FLOOR - 1])
{
    // make sure the floor and room numbers are valid
    if (startFloor < 1 || startFloor > NUM_FLOORS ||
        startRoom < 1 || startRoom > ROOMS_PER_FLOOR)
    {
        return false;
    }

    bool visited[NUM_FLOORS][ROOMS_PER_FLOOR] = {};

    // these arrays are used for the BFS queue
    int queueFloor[TOTAL_ROOMS];
    int queueRoom[TOTAL_ROOMS];

    int front = 0;
    int rear = 0;
    int reachedRooms = 1;

    // start from the selected room
    queueFloor[rear] = startFloor;
    queueRoom[rear] = startRoom;
    rear++;

    visited[startFloor - 1][startRoom - 1] = true;

    // visit the rooms connected to this one
    while (front < rear)
    {
        int currentFloor = queueFloor[front];
        int currentRoom = queueRoom[front];

        front++;

        // check each room on every floor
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

    // the map is valid only if every room can be reached
    return reachedRooms == TOTAL_ROOMS;
}


// get the display name for this entity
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