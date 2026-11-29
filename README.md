
# 🚀 MARS ROVER
### DSA Semester Final Project | C++11 & Raylib

---

## 🎥 Project Demonstration

<!-- Add your YouTube video link or thumbnail here -->

<div align="center">

[![Mars Rover Demonstration](https://img.youtube.com/vi/YOUR_VIDEO_ID_HERE/maxresdefault.jpg)]([https://www.youtube.com/watch?v=YOUR_VIDEO_ID_HERE](https://youtu.be/odEDL4jvIig?si=YipcqJ-UnZnChs4p))

**▶ Watch the Full Project Demonstration**

</div>

---

## 📌 Project Overview

A rover drives across a Martian map (random terrain or a maze), collecting numbered science samples. Every data structure covered in the course is used to store, organize, process, or display the collected samples.

The project demonstrates the practical implementation of data structures and algorithms through an interactive Mars Rover simulation.

## 🛠️ Language & Libraries

- **Language:** C++11
- **Graphics Library:** Raylib
- **Data Structures & Algorithms:** Implemented from scratch.
- **Allowed Standard Libraries:** `<iostream>`, `<string>`, `<cmath>`
- **Raylib Usage:** Exclusively for opening the window and drawing graphics.

---

## ⚙️ How to Build

### Windows (Recommended — Raylib Installer)

1. Double-click `build.bat`.
2. The project will build and launch.

### Dev-C++ (TDM-GCC)

1. Go to **File → New → Project → Console Application → C++**.
2. Add ALL files from the `src` folder:
   - Project → Add to Project
3. Open **Project → Project Options → Parameters**.

**C++ Compiler:**
```bash
-std=c++11
```

**Linker:**
```bash
-lraylib -lopengl32 -lgdi32 -lwinmm
```

4. Under **Directories**:
   - Include: `<raylib>\src`
   - Library: `<raylib>\src`

### Linux / macOS

Run:

```bash
make
```

Requires Raylib. Set `RAYLIB=/path` if Raylib is not installed in `/usr/local`.

---

## 🧪 Testing Without a Window

The data structures and algorithms can be tested independently without Raylib.

Run:

```bash
make test
```

This executes:
- Data structure checks
- Algorithm checks

---

## 🎮 Controls

| Key | Action |
|---|---|
| `Enter` | Start the mission (rover drives automatically) |
| `Space` | Stop / Pause |
| `R` | Restart the mission |
| `+` / `-` | Increase / Decrease rover speed |
| `1` | BFS — Breadth-First Search |
| `2` | DFS — Depth-First Search |
| `3` | Dijkstra's Algorithm |
| `4` | Backtracking |
| `G` | Generate new random terrain |
| `P` | Generate Prim maze |
| `K` | Generate Kruskal maze |
| `X` | Select maximum sample (Max Heap) |
| `N` | Select minimum sample (Min Heap) |
| `F` | Find a sample by number (Hash Table) |
| `E` | Process the next sample (Priority Queue) |
| `Tab` | Change the view on the right |
| Right Click | Toggle a rock on/off on the map |

**Note:** The Start, Stop, Slower, and Faster buttons are also available below the map.

The rover drives autonomously during a mission. There is no click-to-drive functionality.

---

## 🔋 Energy Management System

The rover operates with a battery capacity of **400 energy units**.

| Terrain | Energy Cost |
|---|---|
| Sand | 1 energy per cell |
| Crater | 5 energy per cell |

### Battery & Return Mechanism

- The remaining battery level is displayed as an energy bar beneath the map.
- Before every trip, the rover checks whether it has enough energy for:
  - Travelling to the sample.
  - Returning to the base.
  - Maintaining a small energy reserve.
- When the battery reaches the red line (**20%**) or no remaining sample is affordable, the rover automatically returns home.
- It uses **Dijkstra's Algorithm** to calculate the cheapest route back.
- The rover recharges at the base for **2 seconds** before continuing the mission.

---

## 🧠 Data Structures & Algorithms

All data structures and algorithms are implemented manually using C++11.

### Data Structures

| File | Data Structure | Application |
|---|---|---|
| `Stack.h` | Stack | DFS |
| `Queue.h` | Queue | BFS |
| `Heap.h` | Min / Max Heap | Dijkstra, Prim, Kruskal, Sample Selection |
| `TreeNode.h` | Tree Node | Shared node for BST and AVL |
| `BST.h` | Binary Search Tree | Stores collected sample numbers |
| `AVL.h` | AVL Tree | Balanced copy of the BST |
| `ExpiryQueue.h` | Priority Queue (Linked List) | Processes samples by expiry date |
| `HashTable.h` | Hash Table (Chaining) | Maps sample number to sample |
| `DisjointSet.h` | Disjoint Set / Union-Find | Kruskal's Algorithm |

### Algorithms

| Algorithm | Application |
|---|---|
| BFS | Finds the route with the fewest steps |
| DFS | Finds a path using a stack |
| Dijkstra | Finds the cheapest path considering terrain costs |
| Backtracking | Explores possible routes |
| Prim's Algorithm | Generates a maze |
| Kruskal's Algorithm | Generates a maze using Disjoint Set |
| Merge Sort | Sorting |
| Quick Sort | Sorting |

---

## 📁 Project Structure

```text
Mars-Rover-Simulation/
│
├── Makefile
├── README.md
├── build.bat
│
├── fonts/
│   ├── LiberationSans-LICENSE.txt
│   └── README.txt
│
├── src/
│   ├── DSA Concepts/
│   │   ├── AVL.h
│   │   ├── Algorithms.h
│   │   ├── BST.h
│   │   ├── DisjointSet.h
│   │   ├── ExpiryQueue.h
│   │   ├── HashTable.h
│   │   ├── Heap.h
│   │   ├── Queue.h
│   │   ├── Stack.h
│   │   └── TreeNode.h
│   │
│   ├── Raylib Features/
│   │   ├── Common.h
│   │   ├── Gfx.cpp
│   │   ├── Gfx.h
│   │   └── Terrain.h
│   │
│   ├── Structures.h
│   └── main.cpp
│
└── tests/
    └── Console tests
```

---

## 🔤 Font

The project uses **Helvetica**.

- Place your own `Helvetica.ttf` inside the `fonts` folder.
- If Helvetica is unavailable, the bundled **Liberation Sans** font is used as a fallback. It has the same letter widths as Helvetica.
- Keep the `fonts` folder next to `MarsRover.exe` or run the program from the project folder.

---

<div align="center">

### 🌌 Exploring Mars, One Algorithm at a Time.

**Mars Rover — Data Structures & Algorithms Semester Final Project**

</div>
