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

    // open the state file
    ifstream file(filename);

    if (!file.is_open())
        return false;

    // set the default values first
    playerFloor = 1;
    playerRoom = 1;
    energy = INITIAL_ENERGY;
    time = INITIAL_TIME;
    score = INITIAL_SCORE;
    inventoryCount = 0;
    emergencyTripsLeft = 0;

    // clear the inventory
    for (int i = 0; i < MAX_INVENTORY_CAPACITY; i++)
    {
        inventory[i] = ENT_NONE;
    }

    // reset all objectives
    for (int i = 0; i < NUM_OBJECTIVES; i++)
    {
        objectives[i] = false;
    }

    string line;

    // go through the file line by line
    while (getline(file, line))
    {
        // find where the key and value are split
        size_t colon = line.find(':');

        if (colon == string::npos)
            continue;

        // get the key and its value
        string key = line.substr(0, colon);
        string value = line.substr(colon + 1);

        // clean up the key
        size_t first = key.find_first_not_of(" \t\r\n");
        size_t last = key.find_last_not_of(" \t\r\n");

        if (first == string::npos)
            continue;

        key = key.substr(first, last - first + 1);

        // clean up the value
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

        // get the starting energy
        if (key == "INITIAL_ENERGY")
        {
            if (!parseInteger(value, number))
                return false;

            energy = clampInt(number, 0, MAX_ENERGY);
        }

        // get the starting time
        else if (key == "INITIAL_TIME")
        {
            if (!parseInteger(value, number))
                return false;

            time = clampInt(number, 0, MAX_TIME);
        }

        // get the starting score
        else if (key == "INITIAL_SCORE")
        {
            if (!parseInteger(value, number))
                return false;

            if (number < 0)
                return false;

            score = number;
        }

        // check the starting room setting
        else if (key == "START_ROOM")
        {
            if (value == "PLAYER_SELECTS")
            {
                playerFloor = 1;
                playerRoom = 1;
            }
        }

        // load the starting inventory
        else if (key == "INITIAL_INVENTORY")
        {
            if (value != "NONE")
            {
                for (int i = 0; i < (int)value.length(); i++)
                {
                    char item = value[i];

                    if (item == ' ' || item == ',')
                        continue;

                    // check the item before adding it
                    if (!addItem(inventory, inventoryCount, item))
                        return false;
                }
            }
        }

        // check if the passenger was rescued
        else if (key == "PASSENGER_RESCUED")
        {
            objectives[OBJ_PASSENGER_RESCUED] = (value == "YES");
        }

        // check if the cat was rescued
        else if (key == "CAT_RESCUED")
        {
            objectives[OBJ_CAT_SECURED] = (value == "YES");
        }

        // load the collected clues
        else if (key == "CLUES_COLLECTED")
        {
            objectives[OBJ_CLUE_4] =
                (value.find('4') != string::npos);

            objectives[OBJ_CLUE_2] =
                (value.find('2') != string::npos);

            objectives[OBJ_CLUE_7] =
                (value.find('7') != string::npos);
        }

        // check the cabinet status
        else if (key == "CABINET_UNLOCKED")
        {
            objectives[OBJ_CABINET_UNLOCKED] = (value == "YES");
        }

        // check whether the train key was collected
        else if (key == "TRAIN_KEY_COLLECTED")
        {
            objectives[OBJ_TRAIN_KEY] = (value == "YES");
        }

        // check the fuse status
        else if (key == "FUSE_INSTALLED")
        {
            objectives[OBJ_FUSE_INSTALLED] = (value == "YES");

            if (value == "YES")
                objectives[OBJ_FUSE_COLLECTED] = true;
        }

        // check the lift pass
        else if (key == "LIFT_PASS_COLLECTED")
        {
            objectives[OBJ_LIFT_PASS] = (value == "YES");
        }

        // check if the train is ready
        else if (key == "TRAIN_PREPARED")
        {
            objectives[OBJ_TRAIN_PREPARED] = (value == "YES");
        }
    }

    file.close();

    // lift 2 is available after installing the fuse
    // the lift pass is checked inside canTraverse()
    objectives[OBJ_LIFT2_ACTIVE] =
        objectives[OBJ_FUSE_INSTALLED];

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