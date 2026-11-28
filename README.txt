MARS ROVER  (DSA project)
=========================
A rover drives over a Martian map (random terrain or a maze), collects numbered
science samples, and every data structure of the course stores / shows them.

LANGUAGE AND LIBRARIES
  C++11. Data structures and algorithms use only <iostream>, <string>, <cmath>
  and are all written by hand. raylib is used ONLY to open the window and draw.

HOW TO BUILD
  Windows (raylib installer, easiest):  double-click build.bat
  Dev-C++ (TDM-GCC):
      1. File > New > Project > Console Application > C++
      2. Add ALL files from the src folder (Project > Add to project)
      3. Project > Project Options > Parameters:
           C++ compiler : -std=c++11
           Linker       : -lraylib -lopengl32 -lgdi32 -lwinmm
         Directories > Include : <raylib>\src      Library : <raylib>\src
  Linux / macOS:  make        (needs raylib; set RAYLIB=/path if not /usr/local)

HOW TO TEST WITHOUT ANY WINDOW (no raylib needed)
  make test        -> runs the data-structure checks and the algorithm checks

CONTROLS
  Enter               START the mission (the rover drives by itself)
  Space               STOP (pause)         R   restart the mission
  +  -                speed up / slow down the rover
  1 2 3 4             BFS / DFS / Dijkstra / Backtracking (route used for each trip)
  G  P  K             new random terrain / Prim maze / Kruskal maze
  X  N                max / min sample (heaps)
  F                   find a sample by number (hash table)
  E                   process next sample (priority queue)
  Tab                 change the view on the right
  Right click on map  rock on / off
  (The same Start / Stop / Slower / Faster buttons are shown under the map.)
  There is no click-to-drive: the rover only drives on its own mission.

ENERGY
  The rover has a battery of 400 energy (sand costs 1, crater 5 per cell), shown as a bar
  under the map. Before every trip it checks that the battery is enough for the trip to the
  sample, the trip home and a small reserve. When the energy falls to the red line (20 %), or no
  sample is affordable any more, the rover drives home along the CHEAPEST route (Dijkstra),
  recharges at the base (2 seconds) and continues the mission.

FONT
  Helvetica. Put your own Helvetica.ttf in the "fonts" folder (see fonts/README.txt); without it
  the bundled Liberation Sans (same letter widths as Helvetica) is used.
  Keep the "fonts" folder next to MarsRover.exe or run the program from the project folder.

FILES (src folder)
  Common.h         shared sizes (ROWS, COLS ...) and helper functions
  Stack.h          Stack         (DFS)
  Queue.h          Queue         (BFS)
  Heap.h           Heap          (min / max heap: Dijkstra, Prim, Kruskal, samples)
  TreeNode.h       TreeNode      (node shared by BST and AVL)
  BST.h            BST           (collected sample numbers)
  AVL.h            AVL           (balanced copy of the BST)
  ExpiryQueue.h    ExpiryQueue   (priority queue on a linked list, by expiry date)
  HashTable.h      HashTable     (sample number -> sample, chaining)
  DisjointSet.h    DisjointSet   (union-find, Kruskal)
  Structures.h     includes all the structure headers above
  Terrain.h        map, random terrain, Prim and Kruskal mazes
  Algorithms.h     BFS, DFS, Dijkstra, Backtracking, merge sort, quick sort
  Gfx.h / Gfx.cpp  the font (Helvetica) for the raylib window
  main.cpp         raylib GUI
  fonts/           Helvetica.ttf goes here (Liberation Sans is the bundled fallback)
  tests/           console tests
