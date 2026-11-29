# The Last Train - Programming Fundamentals Project (Procedural / No Structs)

CS-1002: Programming Fundamentals (AI & DS)

## Architecture Overview
This project strictly follows primitive procedural programming concepts:
- **No Structs / No OOP**: All variables, game statuses, inventory, and building rooms are stored in primitive types (`int`, `char`, `bool`) and multi-dimensional parallel arrays.
- `include/`: Modular C++ header definitions (`config.h`, `state.h`, `level.h`, `simulator.h`, `physics.h`, `switches.h`, `logger.h`, `util.h`, `viewer_iface.h`).
- `src/core/`: Modular implementation files.
- `data/`: Building map (`building.txt`) and configuration (`initial-state.txt`).
- `out/`: Runtime save states (`savegame.txt`) and session summary reports (`game_summary.txt`).
- `docs/`: Blueprint diagrams (`Project_Diagram.jpg`) and documentation.

## Build Instructions (g++ C++17)
```bash
g++ -std=c++17 -Wall -Wextra -Iinclude src/core/*.cpp -o last_train
./last_train
```
The Last Train
A C++17 console rescue game for CS-1002 Programming Fundamentals. Explore five floors, rescue the passenger and the cat, and use the Train Key in F5-R2 to board the last train. Movement and other actions spend energy and time. If either reaches zero before you board, the mission ends in defeat.
Build and play
1.Extract the project ZIP. In VS Code, select File → Open Folder and open the folder containing `src`, `include`, and `data`. Make sure it also contains a folder named `out` so the game can write its files.
2.On Windows with MinGW g++ installed, select Terminal → New Terminal and use PowerShell. Compile the game with this command on one line.
`g++ -std=c++17 -Wall -Wextra -Iinclude src/core/*.cpp -o last_train.exe`
3.When the compiler finishes, enter `.\last_train.exe` in the same terminal. The game will ask for your starting floor.
4.Enter a starting floor (1–5) and room (1–4). The game checks the room, then displays your position, resources, and action menu.
5.Use 1 to move (enter the destination floor and room), 2 to inspect the room, 3 to collect an item by symbol, 4 to use an item, or 5 to enter the cabinet code. Use 6 for the map and 7 for your objectives.
6.Use 8 to write a checkpoint to `out/savegame.txt`, 9 to reload it, or 0 to quit. At the end of the session, open `out/game_summary.txt` for the result, final resources, and objective checklist.
>How to complete the mission
1.The supplied building has four rooms on each of its five floors. For example, F3-R4 means floor 3, room 4. You start with 100 energy, 50 time, and 0 points. Each move must follow a connection on the map. The Master Key (`<`) in F1-R2 opens the locked floor 3 door.
2.Objective	What to do in the supplied map
3.Find the clues	Choose 2 · Inspect in F3-R2, F4-R3, and F5-R1 to register the digits 4, 2, and 7. All three must be recorded before the cabinet will open.
4.Get the Train Key	In F5-R1, choose 5 · Unlock cabinet and enter `427`. Then choose 3 · Collect and enter `^` to take the key.
5.Rescue the passenger	Collect the Medical Kit (`%`) in F4-R2. Go to the passenger in F4-R1 and choose 4 · Use with `%`.
6.Secure the cat	Collect the Cat Carrier (`@`) in F5-R3. Return to the cat in F3-R3 and use `@`.
7.Board the train	Once both rescues are complete, go to F5-R2 and use the Train Key (`^`). This completes the mission.
8.The rescue tasks can be completed in either order. Choose 7 · View objectives to see which ones you have finished.
9.Verify deterministic output
10.You can check determinism by playing the same short session twice and comparing the two sets of output files in VS Code. Each run overwrites the previous save and summary, so copy any files you want to keep before starting.
>Step	What to enter	                                 What happens
1	    Starting floor 1, then room 1	       You start in F1-R1 with 100 energy and 50 time.
2	    Choose 1 (Move), then floor 1 and room 2	You cross the window into F1-R2.
3	    Choose 2 (Inspect)	                    The game shows the Master Key in the room.
4	    Choose 3 (Collect), then type `<`	    The Master Key enters your inventory.
5	    Choose 8 (Save), then 0 (Quit)	    The game writes your checkpoint and final summary.
.After the first run, use File Explorer to copy `out/savegame.txt` and `out/game_summary.txt` into a separate folder named `first-run` inside the project.
.Start the game again with `.\last_train.exe`. Repeat the five steps above using the same map and initial state.
.In the VS Code Explorer, right-click `first-run/savegame.txt` and choose Select for Compare. Right-click `out/savegame.txt` and choose Compare with Selected. Repeat this for the two copies of `game_summary.txt`. Both comparisons should show identical contents.
.Expected result. The summary records 10 points, 95 energy, 46 time, and a completed Master Key objective. Crossing the window costs 3 energy and 2 time. Inspecting and collecting each cost another 1 energy and 1 time. Because you deliberately quit, the report shows Result: DEFEAT and Ending Reason: Quit.
>How the code fits together
The game stores room connections and item symbols in arrays indexed by floor and room. A separate set of true/false values tracks objectives such as rescuing the passenger. For example, collecting the Master Key removes its symbol from the room, adds it to the inventory, and marks the objective complete. Saving records all three changes so they are restored together when you load.
Location	                                           Purpose
`data/building.txt`, `data/initial-state.txt`	The ASCII building layout and starting game values.
`src/core/main_core.cpp`, `level.cpp`	        Load the inputs, set up the building arrays,                                         and check the selected starting room.
`src/core/simulator.cpp`	                     Run the menu and handle movement, items,  objectives, and end conditions.
`src/core/physics.cpp`, `switches.cpp`, `util.cpp`	Apply resource costs and access rules, and provide shared helper functions.
`src/core/viewer_iface_core.cpp`, `logger.cpp`	Display the game, save and load checkpoints, and write the final summary.
`include/`                                    	Header files shared across the modules.
`docs/Flowchart.png`	                      Game flow from startup to the final summary.
