// ============================================================================
//  MARS ROVER  -  simple DSA project
//
//  A rover drives over a Martian map (random terrain or a maze), collects
//  numbered science samples and every data structure of the course is used
//  to store / show them:
//
//     Path finding : BFS (queue), DFS (stack), Dijkstra (min-heap), Backtracking
//     Maze maker   : Prim and Kruskal (minimum spanning trees)
//     BST -> AVL   : collected sample numbers, then balanced
//     Merge sort   : samples in ascending order      Quick sort : descending order
//     Min / Max heap: smallest / biggest sample number
//     Linked-list priority queue : samples ordered by EXPIRY DATE
//     Hash table   : find a sample by its number, and no duplicate numbers
//
//  BUILD:  see README.txt     Windows: double-click build.bat     Linux/macOS: make
//  TEST :  make test          (console tests, no raylib needed)
//
//  CONTROLS: Enter = start, Space = stop, + / - = speed, 1-4 = path finder (works while driving), C = compare screen, A = analysis screen (all 6 algorithms). The rover has a battery; when it is
//  nearly empty it drives home by itself, recharges and continues (see planNextSample).
//
//  Every data structure lives in its own header in this folder (Stack.h, Queue.h,
//  Heap.h, BST.h, AVL.h, ExpiryQueue.h, HashTable.h, DisjointSet.h ...).
//  Structures.h includes all of them.
// ============================================================================
#include "raylib.h"
#include "Structures.h"
#include "Terrain.h"
#include "Algorithms.h"
#include "Gfx.h"

// ----------------------------------------------------------------------------
//  Window layout
// ----------------------------------------------------------------------------
const int CELL     = 20;                    // size of one map cell in pixels
const int MAP_X    = 0;
const int MAP_Y    = 28;                    // the status bar is above the map
const int MAP_W    = COLS * CELL;           // 820
const int MAP_H    = ROWS * CELL;           // 540
const int PANEL_X  = MAP_W;                 // the right panel starts here
const int WINDOW_W = 1280;
const int WINDOW_H = 720;

// colours (our own names, so they never clash with raylib's)
const Color cBack   = { 14, 15, 20, 255 };
const Color cPanel  = { 26, 28, 38, 255 };
const Color cSand   = { 196, 128, 76, 255 };
const Color cCrater = { 150, 88, 54, 255 };
const Color cRock   = { 58, 54, 62, 255 };
const Color cAccent = { 255, 176, 66, 255 };
const Color cGood   = { 110, 220, 140, 255 };
const Color cDim    = { 150, 155, 175, 255 };

// ----------------------------------------------------------------------------
//  Samples
// ----------------------------------------------------------------------------
const int NUM_SAMPLES = 12;

struct Sample {
    int  number;        // the sample number (1..99), unique
    int  expiry;        // expiry date written as yyyymmdd, e.g. 20271105
    int  row, col;      // where it lies on the map
    bool collected;
};

// "20271105" -> "05/11/2027"
string twoDigits(int v) { return v < 10 ? "0" + toText(v) : toText(v); }
string dateText(int d)  { return twoDigits(d % 100) + "/" + twoDigits((d / 100) % 100) + "/" + toText(d / 10000); }

// ----------------------------------------------------------------------------
//  Program state (global variables, to keep the code simple)
// ----------------------------------------------------------------------------
Terrain terrain;
string  mapName = "";

Sample samples[NUM_SAMPLES];                // every sample lying on the map
HashTable table;                            // sample number -> index in samples[]

// ---- what the rover has collected so far ----
int         collectedList[NUM_SAMPLES];     // sample numbers in the order they were collected
int         collectedCount = 0;
BST         bst;                            // collected numbers (not balanced)
AVL         avl;                            // the BST passed through an AVL tree (balanced)
int         ascending[NUM_SAMPLES];         // sorted with MERGE sort
int         descending[NUM_SAMPLES];        // sorted with QUICK sort
Heap        minHeap(false);                 // root = smallest collected number
Heap        maxHeap(true);                  // root = biggest collected number
ExpiryQueue expiryQueue;                    // linked-list priority queue (earliest expiry first)

// ---- rover and battery ----
const int MAX_ENERGY     = 400;             // a full battery
const int LOW_ENERGY     = 80;              // 20 %: "very low" -> the rover drives home by itself
const int ENERGY_RESERVE = 10;              // safety margin kept when a trip is planned

int   roverR = BASE_R, roverC = BASE_C;
int   energy = MAX_ENERGY;                  // energy left in the battery
int   energyUsed = 0;                       // energy spent so far (all trips together)
bool  returning = false;                    // driving back to the base because the battery is low
bool  charging = false;                     // standing at the base while the battery is refilled
float chargeLevel = 0;
int   route[MAX_CELLS];                     // the cells the rover is driving along
int   routeLength = 0, routeIndex = 0;      // how long it is, and how far we are
float stepDelay = 0.04f;                    // seconds per move
float stepTimer = 0;
bool  paused = false;
bool  autoMission = false;                  // keep driving to the nearest sample by itself

// ---- path finding ----
const char* algoNames[4] = { "BFS", "DFS (stack)", "Dijkstra", "Backtracking" };
int        algo = 2;                        // 0 BFS, 1 DFS, 2 Dijkstra, 3 Backtracking
PathResult lastResult;
bool       hasResult = false;
int        routeAlgo = 2;                   // the algorithm that made the route the rover is driving now
int        targetSample = -1;               // index of the sample the rover is driving to (-1 = none)

// ---- comparison of the path finders (what the rover REALLY drove with each one) ----
struct AlgoStats {
    int samples;                            // samples collected on trips planned by this algorithm
    int steps;                              // cells driven
    int energy;                             // fuel (energy) spent
    int explored;                           // cells the algorithm looked at while planning
    int trips;                              // routes planned
};
AlgoStats stats[4];
bool showCompare = false;                   // the comparison screen is open

void resetStats() {
    for (int a = 0; a < 4; a++) stats[a].samples = stats[a].steps = stats[a].energy = stats[a].explored = stats[a].trips = 0;
}

// ---- user interface ----
enum View { VIEW_TREES, VIEW_SORTED, VIEW_HEAPS, VIEW_QUEUE, VIEW_HASH };
const char* viewNames[5] = { "Trees", "Sorted", "Heaps", "Queue", "Hash" };
int    view = VIEW_TREES;
string message = "";
int    highlightNumber = -1;                // sample number to highlight in the views
bool   typing = false;                      // typing a number for the hash search
string typed = "";
int    seedCounter = 3;

// ----------------------------------------------------------------------------
//  Samples: placing and collecting
// ----------------------------------------------------------------------------
int sampleAt(int r, int c) {                // index of the sample lying on (r,c) or -1
    for (int i = 0; i < NUM_SAMPLES; i++)
        if (samples[i].row == r && samples[i].col == c) return i;
    return -1;
}

// Forget everything that was collected (new map or restart).
void clearCollected() {
    bst.clear();
    avl.clear();
    minHeap.clear();
    maxHeap.clear();
    expiryQueue.clear();
    collectedCount = 0;
    for (int i = 0; i < NUM_SAMPLES; i++) samples[i].collected = false;
    highlightNumber = -1;
}

// Put the samples on the map.
void placeSamples() {
    table.clear();
    for (int i = 0; i < NUM_SAMPLES; i++) samples[i].row = samples[i].col = -1;

    // Only use cells the rover can really reach: BFS from the base with goal -1
    // explores everything reachable.
    PathResult reach = bfs(terrain, cellId(BASE_R, BASE_C), -1);

    for (int i = 0; i < NUM_SAMPLES; i++) {
        // pick a random reachable cell, not too close to the base and not used yet
        for (int attempt = 0; attempt < 1000; attempt++) {
            int id = reach.visited[randomInt(reach.visitedCount)];
            int r = id / COLS, c = id % COLS;
            int minDistance = attempt < 300 ? 6 : 0;
            if (iabs(r - BASE_R) + iabs(c - BASE_C) >= minDistance && sampleAt(r, c) == -1) {
                samples[i].row = r;
                samples[i].col = c;
                break;
            }
        }

        // HASHING #1: every sample number must be unique. table.find() checks
        // a number in O(1) instead of comparing it with all other samples.
        int number;
        do { number = 1 + randomInt(99); } while (table.find(number) != -1);
        samples[i].number = number;
        table.insert(number, i);                                   // remember: number -> index i

        // expiry date between 2027 and 2028, stored as yyyymmdd
        samples[i].expiry = (2027 + randomInt(2)) * 10000 + (1 + randomInt(12)) * 100 + (1 + randomInt(28));
    }
    clearCollected();
}

// The rover stands on sample i: store it in every data structure.
void collectSample(int i) {
    Sample& s = samples[i];
    s.collected = true;
    if (!returning) stats[routeAlgo].samples++;                    // credit the algorithm that drove here
    if (i == targetSample) targetSample = -1;
    collectedList[collectedCount++] = s.number;

    bst.insert(s.number);                                          // 1) into the BST...
    avl.clear();                                                   // 2) ...then pass the whole BST
    passThroughAVL(bst.root, avl);                                 //    through the AVL tree to balance it

    minHeap.push(s.number);                                        // 3) min and max heap
    maxHeap.push(s.number);

    expiryQueue.push(s.number, s.expiry);                          // 4) priority queue by expiry date

    for (int k = 0; k < collectedCount; k++) ascending[k] = descending[k] = collectedList[k];
    mergeSort(ascending, 0, collectedCount - 1);                   // 5) sorted copies
    quickSortDescending(descending, 0, collectedCount - 1);

    highlightNumber = s.number;
    message = "Collected sample #" + toText(s.number) + "  (expires " + dateText(s.expiry) + ")";
    cout << "Collected #" << s.number << " (" << collectedCount << "/" << NUM_SAMPLES << ")" << endl;
}

// ----------------------------------------------------------------------------
//  Rover: driving
// ----------------------------------------------------------------------------
void resetRover() {
    roverR = BASE_R;
    roverC = BASE_C;
    energy = MAX_ENERGY;
    energyUsed = 0;
    returning = charging = false;
    paused = false;
    routeLength = routeIndex = 0;
    hasResult = false;
    autoMission = false;
    targetSample = -1;
    resetStats();
}

PathResult runAlgorithm(int which, int start, int goal) {
    if (which == 0) return bfs(terrain, start, goal);
    if (which == 1) return dfs(terrain, start, goal);
    if (which == 3) return backtracking(terrain, start, goal);
    return dijkstra(terrain, start, goal);
}

// ----------------------------------------------------------------------------
//  ANALYSIS: runs ALL six algorithms on the current map, with the same targets,
//  and keeps every number so the analysis screen can show them side by side.
//  Every algorithm drives from the base to every sample on the map.
//  BFS, DFS, Dijkstra and Backtracking are real path finders.  Prim and Kruskal
//  build a minimum spanning tree and the rover drives along the tree.
// ----------------------------------------------------------------------------
const int NUM_ANALYSIS = 6;
const char* analysisNames[NUM_ANALYSIS] = { "BFS", "DFS (stack)", "Dijkstra", "Backtracking", "Prim (MST)", "Kruskal (MST)" };

struct AnalysisCell { bool found; int steps, energy, explored; };                  // one algorithm, one sample
struct AnalysisRow  { int found, steps, energy, explored, timeTenths; };           // one algorithm, all samples

AnalysisCell aCell[NUM_ANALYSIS][NUM_SAMPLES];
AnalysisRow  aRow[NUM_ANALYSIS];
bool         aOk[NUM_ANALYSIS];                 // found a route to every sample that can be reached (fair to compare)
int          aTarget[NUM_SAMPLES];              // query k goes to sample aTarget[k]
int          aQueries = 0;
int          aOverall = -1;                     // the winner (-1 = no data)
int          aPrimLinks = 0, aKruskalLinks = 0;
bool         showAnalysis = false;
int          analysisPage = 0;                  // 0 = summary, 1 = every sample

SpanningTree        primTree, kruskalTree;
SpanningTreeWalker  primWalk, kruskalWalk;

PathResult analysisPath(int a, int goal) {
    int start = cellId(BASE_R, BASE_C);
    if (a < 4)  return runAlgorithm(a, start, goal);
    if (a == 4) return primWalk.path(terrain, start, goal);
    return kruskalWalk.path(terrain, start, goal);
}

// metric: 0 steps, 1 energy, 2 cells explored, 3 computing time
int analysisValue(int a, int metric) {
    if (metric == 0) return aRow[a].steps;
    if (metric == 1) return aRow[a].energy;
    if (metric == 2) return aRow[a].explored;
    return aRow[a].timeTenths;
}

int analysisBest(int metric) {                  // the lowest value among the fair algorithms
    int best = -1;
    for (int a = 0; a < NUM_ANALYSIS; a++)
        if (aOk[a] && (best == -1 || analysisValue(a, metric) < best)) best = analysisValue(a, metric);
    return best;
}

void runAnalysis() {
    const int REPS = 10;                        // every algorithm runs 10 times, to measure its time
    int start = cellId(BASE_R, BASE_C);
    aQueries = 0;
    for (int i = 0; i < NUM_SAMPLES; i++)
        if (samples[i].row >= 0) aTarget[aQueries++] = i;

    for (int a = 0; a < NUM_ANALYSIS; a++) {
        AnalysisRow& row = aRow[a];
        row.found = row.steps = row.energy = row.explored = 0;
        double t0 = GetTime();
        for (int rep = 0; rep < REPS; rep++) {
            if (a == 4) { primTree = prim(terrain, start);  primWalk.build(primTree); }        // the tree is built first...
            if (a == 5) { kruskalTree = kruskal(terrain);   kruskalWalk.build(kruskalTree); }
            for (int k = 0; k < aQueries; k++) {                                              // ...then every sample is visited
                Sample& s = samples[aTarget[k]];
                PathResult r = analysisPath(a, cellId(s.row, s.col));
                if (rep > 0) continue;                                                        // the numbers are the same every time
                AnalysisCell& c = aCell[a][k];
                c.found    = r.found;
                c.steps    = r.found ? r.pathLength - 1 : 0;
                c.energy   = r.found ? r.cost : 0;
                c.explored = r.visitedCount;
                if (r.found) { row.found++; row.steps += c.steps; row.energy += c.energy; }
                row.explored += c.explored;
            }
        }
        double seconds = GetTime() - t0;
        row.timeTenths = aQueries > 0 ? (int)(seconds * 1e7 / REPS / aQueries) : 0;        // tenths of a microsecond per route
    }
    aPrimLinks = primTree.linkCount;
    aKruskalLinks = kruskalTree.linkCount;

    // Only algorithms that reached every reachable sample are compared with each other.
    int maxFound = 0;
    for (int a = 0; a < NUM_ANALYSIS; a++) maxFound = bigger(maxFound, aRow[a].found);
    for (int a = 0; a < NUM_ANALYSIS; a++) aOk[a] = maxFound > 0 && aRow[a].found == maxFound;

    // The winner: the LEAST ENERGY (the battery is what limits the rover). A tie is decided by
    // fewer steps, then by fewer cells explored.
    aOverall = -1;
    for (int a = 0; a < NUM_ANALYSIS; a++) {
        if (!aOk[a]) continue;
        if (aOverall == -1) { aOverall = a; continue; }
        const AnalysisRow& x = aRow[a];
        const AnalysisRow& y = aRow[aOverall];
        if (x.energy < y.energy
            || (x.energy == y.energy && x.steps < y.steps)
            || (x.energy == y.energy && x.steps == y.steps && x.explored < y.explored)) aOverall = a;
    }
}

void openAnalysis() {
    runAnalysis();
    analysisPage = 0;
    showAnalysis = true;
}

bool atBase() { return roverR == BASE_R && roverC == BASE_C; }

// The cheapest energy needed to drive from a cell back to the base (Dijkstra).
int energyToBase(int from) {
    PathResult r = dijkstra(terrain, from, cellId(BASE_R, BASE_C));
    return r.found ? r.cost : INF;
}

// Find a path (with the selected algorithm, or with 'which' when given) and start driving along it.
bool goTo(int r, int c, int which = -1, bool forSample = true) {
    if (which < 0) which = algo;
    lastResult = runAlgorithm(which, cellId(roverR, roverC), cellId(r, c));
    hasResult = true;

    if (!lastResult.found) {
        message = string(algoNames[which]) + ": no path to that cell";
        routeLength = routeIndex = 0;
        targetSample = -1;
        autoMission = false;
        return false;
    }
    routeAlgo = which;
    targetSample = forSample ? sampleAt(r, c) : -1;                // remember where we are going
    if (forSample) {
        stats[which].trips++;
        stats[which].explored += lastResult.visitedCount;
    }
    for (int i = 0; i < lastResult.pathLength; i++) route[i] = lastResult.path[i];
    routeLength = lastResult.pathLength;
    routeIndex = 1;                                                // index 0 is where we already are
    message = string(algoNames[which]) + ": explored " + toText(lastResult.visitedCount) + " cells, route "
            + toText(lastResult.pathLength - 1) + " steps, energy cost " + toText(lastResult.cost);
    return true;
}

// Battery low: drive home along the CHEAPEST route (Dijkstra), whatever algorithm is selected.
void returnToBase(const string& why) {
    if (!goTo(BASE_R, BASE_C, 2, false)) {
        returning = false;
        message = why + " - but there is no way back to the base!";
        return;
    }
    returning = true;
    message = why + ": driving back to the base (energy cost " + toText(lastResult.cost) + ")";
}

// The user picks a path finder. If the rover is driving to a sample right now, a NEW route
// is made from the cell where it stands, with the new algorithm, and the rover follows that one.
// (The drive home is not changed: it always uses Dijkstra, the cheapest way.)
void chooseAlgorithm(int which) {
    algo = which;
    bool driving = !returning && !charging && targetSample >= 0 && routeIndex < routeLength;
    if (!driving || which == routeAlgo) return;

    int row = samples[targetSample].row, col = samples[targetSample].col;
    int homeCost = energyToBase(cellId(row, col));                 // cheapest way home from the sample

    if (!goTo(row, col, which)) return;                            // same target, new algorithm
    message = "Switched to " + message;

    // This algorithm may choose a route that is too long for the battery. We still follow it (you asked
    // for it), but we warn you. If the energy gets very low the rover drives home by itself anyway.
    if (homeCost >= INF || lastResult.cost + homeCost + ENERGY_RESERVE > energy)
        message += "  (WARNING: may not leave enough energy to get home)";
}

void startCharging() {
    returning = false;
    charging = true;
    chargeLevel = (float)energy;
    message = "At the base: recharging the battery...";
}

// Auto mission: drive to the nearest sample that the battery can afford (trip there + trip home +
// a small reserve). When the battery is too low for that, go home, recharge and carry on.
void planNextSample() {
    int here = cellId(roverR, roverC);
    if (!atBase() && energy <= LOW_ENERGY) { returnToBase("Energy very low"); return; }

    int dist[MAX_CELLS];
    dijkstra(terrain, here, -1, dist);                             // cheapest cost from here to EVERY cell
    bool open[NUM_SAMPLES];
    int  left = 0;
    for (int i = 0; i < NUM_SAMPLES; i++) {
        open[i] = !samples[i].collected && samples[i].row >= 0 && dist[cellId(samples[i].row, samples[i].col)] < INF;
        if (open[i]) left++;
    }
    if (left == 0) {                                               // nothing left to collect
        if (!atBase()) { returnToBase("All reachable samples collected"); return; }
        autoMission = false;
        message = "Mission finished: " + toText(collectedCount) + " of " + toText(NUM_SAMPLES) + " samples collected";
        return;
    }

    for (int attempt = 0; attempt < left; attempt++) {             // nearest sample first
        int best = -1;
        for (int i = 0; i < NUM_SAMPLES; i++)
            if (open[i] && (best == -1 || dist[cellId(samples[i].row, samples[i].col)] < dist[cellId(samples[best].row, samples[best].col)])) best = i;
        open[best] = false;

        int target = cellId(samples[best].row, samples[best].col);
        int homeCost = energyToBase(target);
        int which = algo;
        PathResult trip = runAlgorithm(which, here, target);
        if (which != 2 && trip.found && homeCost < INF && trip.cost + homeCost + ENERGY_RESERVE > energy) {
            which = 2;                                             // this algorithm's route is too expensive:
            trip = runAlgorithm(2, here, target);                  // take the cheapest route instead
        }
        if (trip.found && homeCost < INF && trip.cost + homeCost + ENERGY_RESERVE <= energy) {
            goTo(samples[best].row, samples[best].col, which);
            return;
        }
    }

    // no sample is affordable with the energy we have left
    if (!atBase()) { returnToBase("Energy too low for the next sample"); return; }
    if (energy < MAX_ENERGY) { startCharging(); return; }
    autoMission = false;
    message = "Mission stopped: the remaining samples are too far for a full battery";
}

void updateRover(float dt) {
    if (paused) return;

    if (charging) {                                                // refill the battery (2 seconds for a full charge)
        chargeLevel += dt * (MAX_ENERGY / 2.0f);
        if (chargeLevel >= MAX_ENERGY) {
            chargeLevel = (float)MAX_ENERGY;
            charging = false;
            message = autoMission ? "Battery full - the mission continues." : "Battery full.";
        }
        energy = (int)chargeLevel;
        return;
    }

    if (routeIndex < routeLength) {
        stepTimer += dt;
        while (stepTimer >= stepDelay && routeIndex < routeLength) {
            stepTimer -= stepDelay;
            int id = route[routeIndex++];                          // move one cell
            roverR = id / COLS;
            roverC = id % COLS;
            int spent = terrain.cost(roverR, roverC);
            energy -= spent;
            if (energy < 0) energy = 0;
            energyUsed += spent;
            if (!returning) {                                      // trips to samples only (not the drive home)
                stats[routeAlgo].steps++;
                stats[routeAlgo].energy += spent;
            }
            int s = sampleAt(roverR, roverC);
            if (s != -1 && !samples[s].collected) collectSample(s);

            // battery very low -> turn round and drive home (the cheapest way)
            if (!returning && !atBase() && energy <= LOW_ENERGY) {
                returnToBase("Energy very low");
                break;
            }
        }
    } else if (returning) {                                        // the route home is finished
        if (atBase()) startCharging();
        else returnToBase("Re-planning the way home");
    } else if (autoMission) {
        planNextSample();
    }
}

// ----------------------------------------------------------------------------
//  Actions (used by both buttons and keyboard)
// ----------------------------------------------------------------------------
// kind: 0 = random terrain, 1 = Prim maze, 2 = Kruskal maze
void newWorld(int kind) {
    seedCounter++;
    unsigned seed = seedCounter * 7919u;
    if (kind == 0) { terrain.generateRandom(seed);  mapName = "Random terrain"; }
    if (kind == 1) { terrain.mazePrim(seed);        mapName = "Maze (Prim)"; }
    if (kind == 2) { terrain.mazeKruskal(seed);     mapName = "Maze (Kruskal)"; }
    resetRover();
    placeSamples();
    message = "New map: " + mapName + ". Press Enter to start the mission.";
}

void restartMission() {
    resetRover();
    clearCollected();
    message = "Mission restarted on the same map. Press Enter to start.";
}

// Enter = start (or continue) the mission.  Space = stop.
void startMission() {
    paused = false;
    if (!autoMission) { autoMission = true; message = "Mission started."; }
    else if (!charging) message = "Mission running.";
}

void stopMission() {
    paused = true;
    message = "Stopped. Press Enter to start again.";
}

void faster() { stepDelay = stepDelay / 2 < 0.005f ? 0.005f : stepDelay / 2; }
void slower() { stepDelay = stepDelay * 2 > 0.4f ? 0.4f : stepDelay * 2; }

string speedText() { return toText((int)(1.0f / stepDelay + 0.5f)) + " cells/s"; }

string roverState() {
    if (paused)      return "STOPPED";
    if (charging)    return "CHARGING";
    if (returning)   return "RETURNING TO BASE";
    if (autoMission) return "EXPLORING";
    return "IDLE";
}

void showMax() {
    if (maxHeap.empty()) { message = "No samples collected yet."; return; }
    highlightNumber = maxHeap.peek().key;                          // the root of the MAX heap
    message = "Maximum sample number = " + toText(highlightNumber) + "  (root of the MAX heap)";
    view = VIEW_HEAPS;
}

void showMin() {
    if (minHeap.empty()) { message = "No samples collected yet."; return; }
    highlightNumber = minHeap.peek().key;                          // the root of the MIN heap
    message = "Minimum sample number = " + toText(highlightNumber) + "  (root of the MIN heap)";
    view = VIEW_HEAPS;
}

// Take the sample that expires first out of the priority queue (e.g. to analyse it).
void processNext() {
    int number, expiry;
    if (!expiryQueue.pop(number, expiry)) { message = "The priority queue is empty."; return; }
    highlightNumber = number;
    message = "Analysing sample #" + toText(number) + " - it expires first (" + dateText(expiry) + ")";
    view = VIEW_QUEUE;
}

// HASHING #2: find a sample by its number without searching all samples.
void findSample(int number) {
    int bucketNumber = table.hashOf(number);
    int index = table.find(number);                                // only looks inside ONE bucket
    view = VIEW_HASH;
    string how = toText(number) + " % " + toText(TABLE_SIZE) + " = bucket " + toText(bucketNumber) + ".  ";
    if (index == -1) { message = how + "Sample #" + toText(number) + " does not exist."; highlightNumber = -1; return; }
    Sample& s = samples[index];
    highlightNumber = number;
    message = how + "Sample #" + toText(number) + " at row " + toText(s.row) + ", col " + toText(s.col)
            + ", expires " + dateText(s.expiry) + (s.collected ? ", already collected." : ", not collected yet.");
}

// Right click: turn a cell into a rock / back into sand.
void toggleRock(int r, int c) {
    if ((r == BASE_R && c == BASE_C) || (r == roverR && c == roverC) || sampleAt(r, c) != -1) return;
    terrain.cell[r][c] = (terrain.cell[r][c] == ROCK) ? SAND : ROCK;
    routeLength = routeIndex = 0;                                  // the old route may not be valid any more
    targetSample = -1;
    hasResult = false;
    autoMission = false;
    returning = false;
    message = "Terrain edited. Press Enter to continue the mission.";
}

// ----------------------------------------------------------------------------
//  Drawing helpers
// ----------------------------------------------------------------------------
void text(const string& s, int x, int y, int size, Color color) { drawTxt(s.c_str(), x, y, size, color); }

void centeredText(const string& s, int cx, int cy, int size, Color color) {
    drawTxt(s.c_str(), cx - textW(s.c_str(), size) / 2, cy - size / 2, size, color);
}

// Draws a button and returns true when it was clicked.
bool button(int x, int y, int w, int h, const string& label, bool active) {
    Rectangle rec = { (float)x, (float)y, (float)w, (float)h };
    bool hover = CheckCollisionPointRec(GetMousePosition(), rec);
    Color fill = active ? cAccent : (hover ? Color{ 74, 80, 104, 255 } : Color{ 46, 50, 66, 255 });
    DrawRectangleRec(rec, fill);
    centeredText(label, x + w / 2, y + h / 2, 14, active ? BLACK : WHITE);
    return hover && IsMouseButtonPressed(MOUSE_BUTTON_LEFT);
}

// A round tree/heap node with a number inside.
void drawNode(int x, int y, int number, Color fill) {
    DrawCircle(x, y, 13, fill);
    DrawCircleLines(x, y, 13, WHITE);
    centeredText(toText(number), x, y, 12, BLACK);
}

// ---- tree drawing ----
// The x position of a node is its place in the sorted order (left subtree size),
// so nodes never overlap. y depends on the depth.
struct TreeArea { int x, y, w; float levelHeight; };

void drawTreeNode(TreeNode* n, int offset, int depth, int total, int parentX, int parentY, const TreeArea& a) {
    if (!n) return;
    int x = a.x + (int)((offset + treeSize(n->left) + 0.5f) * a.w / total);
    int y = a.y + 16 + (int)(depth * a.levelHeight);
    if (depth > 0) DrawLine(parentX, parentY, x, y, cDim);         // line to the parent
    drawTreeNode(n->left, offset, depth + 1, total, x, y, a);
    drawTreeNode(n->right, offset + treeSize(n->left) + 1, depth + 1, total, x, y, a);
    drawNode(x, y, n->key, n->key == highlightNumber ? cAccent : cGood);
}

void drawTree(TreeNode* root, int x, int y, int w, int h) {
    if (!root) { text("(empty - collect a sample first)", x + 10, y + 20, 14, cDim); return; }
    int levels = treeHeight(root);
    TreeArea a;
    a.x = x; a.y = y; a.w = w;
    a.levelHeight = levels > 1 ? (h - 40.0f) / (levels - 1) : 0;
    if (a.levelHeight > 42) a.levelHeight = 42;
    drawTreeNode(root, 0, 0, treeSize(root), 0, 0, a);
}

// ---- heap drawing ----
// Node i of a heap sits on level L (level 0 = root, level 1 has 2 nodes, ...).
void heapNodePosition(int i, int x, int y, int w, float levelHeight, int& px, int& py) {
    int level = 0, first = 0;                                      // 'first' = index of the first node of that level
    while (i >= first + (1 << level)) { first += (1 << level); level++; }
    int slots = 1 << level;                                        // how many nodes fit on this level
    px = x + (int)((i - first + 0.5f) * w / slots);
    py = y + 16 + (int)(level * levelHeight);
}

void drawHeap(const Heap& heap, int x, int y, int w, int h, Color rootColor) {
    if (heap.empty()) { text("(empty - collect a sample first)", x + 10, y + 20, 14, cDim); return; }
    int levels = 1;
    while ((1 << levels) - 1 < heap.size()) levels++;
    float levelHeight = levels > 1 ? (h - 40.0f) / (levels - 1) : 0;
    if (levelHeight > 48) levelHeight = 48;

    for (int i = 1; i < heap.size(); i++) {                        // lines first, so nodes cover them
        int px, py, cx, cy;
        heapNodePosition(i, x, y, w, levelHeight, cx, cy);
        heapNodePosition((i - 1) / 2, x, y, w, levelHeight, px, py);
        DrawLine(px, py, cx, cy, cDim);
    }
    for (int i = 0; i < heap.size(); i++) {
        int px, py;
        heapNodePosition(i, x, y, w, levelHeight, px, py);
        drawNode(px, py, heap.keyAt(i), i == 0 ? rootColor : Color{ 120, 160, 230, 255 });
    }
}

// A row of numbers in boxes.
void drawNumberRow(const int numbers[], int count, int x, int y) {
    if (count == 0) { text("(nothing collected yet)", x, y + 6, 14, cDim); return; }
    for (int i = 0; i < count; i++) {
        Rectangle box = { (float)(x + i * 36), (float)y, 34, 28 };
        DrawRectangleRec(box, numbers[i] == highlightNumber ? cAccent : Color{ 46, 50, 66, 255 });
        centeredText(toText(numbers[i]), x + i * 36 + 17, y + 14, 14, numbers[i] == highlightNumber ? BLACK : WHITE);
    }
}

// ----------------------------------------------------------------------------
//  The five views of the right panel
// ----------------------------------------------------------------------------
void drawTreesView(int x, int y, int w) {
    text("BST  -  height " + toText(treeHeight(bst.root)) + ",  " + toText(treeSize(bst.root)) + " nodes  (not balanced)",
         x, y, 15, cAccent);
    drawTree(bst.root, x, y + 22, w, 230);
    text("AVL  -  height " + toText(treeHeight(avl.root)) + ",  " + toText(avl.rotations) + " rotations  (balanced copy of the BST)",
         x, y + 275, 15, cAccent);
    drawTree(avl.root, x, y + 297, w, 230);
    text("Numbers go into the BST, then the BST is passed through the AVL.", x, y + 538, 12, cDim);
}

void drawSortedView(int x, int y) {
    text("Collected order (as the rover found them)", x, y, 15, cAccent);
    drawNumberRow(collectedList, collectedCount, x, y + 24);
    text("Ascending  -  MERGE SORT", x, y + 90, 15, cAccent);
    drawNumberRow(ascending, collectedCount, x, y + 114);
    text("Descending  -  QUICK SORT", x, y + 180, 15, cAccent);
    drawNumberRow(descending, collectedCount, x, y + 204);

    text("Merge sort: cut in halves, sort each half, merge them.", x, y + 270, 13, cDim);
    text("Quick sort: pick a pivot, bigger go left, smaller go right.", x, y + 290, 13, cDim);
}

void drawHeapsView(int x, int y, int w) {
    string minText = minHeap.empty() ? "" : "   smallest = " + toText(minHeap.peek().key);
    string maxText = maxHeap.empty() ? "" : "   biggest = " + toText(maxHeap.peek().key);
    text("MIN HEAP" + minText, x, y, 15, cAccent);
    drawHeap(minHeap, x, y + 22, w, 230, Color{ 90, 220, 255, 255 });
    text("MAX HEAP" + maxText, x, y + 275, 15, cAccent);
    drawHeap(maxHeap, x, y + 297, w, 230, Color{ 255, 120, 120, 255 });
    text("The root (top node) of a heap is always the min / max.", x, y + 538, 12, cDim);
}

void drawQueueView(int x, int y) {
    text("PRIORITY QUEUE (linked list) - earliest expiry date first", x, y, 15, cAccent);
    int count = expiryQueue.size();
    if (count == 0) text("(empty - collect a sample first)", x, y + 30, 14, cDim);

    int i = 0;
    for (ExpiryNode* n = expiryQueue.head; n; n = n->next, i++) {
        int bx = x + (i % 5) * 88;                                 // 5 nodes per row
        int by = y + 54 + (i / 5) * 78;
        if (i == 0) text("HEAD", bx + 20, by - 18, 13, cGood);
        DrawRectangle(bx, by, 72, 44, n->number == highlightNumber ? cAccent : Color{ 46, 50, 66, 255 });
        Color ink = n->number == highlightNumber ? BLACK : WHITE;
        centeredText("#" + toText(n->number), bx + 36, by + 13, 15, ink);
        centeredText(dateText(n->expiry), bx + 36, by + 32, 11, ink);
        if (n->next && i % 5 != 4) text(">", bx + 76, by + 14, 16, WHITE);   // the "next" pointer
        if (!n->next) text("NULL", bx + 20, by + 50, 12, cDim);
    }
    text("New samples are inserted where the list stays sorted by date.", x, y + 400, 12, cDim);
    text("Process Next (E) removes the HEAD = the earliest expiry.", x, y + 420, 12, cDim);
}

void drawHashView(int x, int y) {
    text("HASH TABLE  -  bucket = sample number % " + toText(TABLE_SIZE), x, y, 15, cAccent);
    for (int b = 0; b < TABLE_SIZE; b++) {
        int by = y + 30 + b * 54;
        DrawRectangle(x, by, 40, 40, Color{ 70, 76, 100, 255 });
        centeredText("[" + toText(b) + "]", x + 20, by + 20, 14, WHITE);
        // long chains (many collisions): make the boxes narrower so every node fits
        int length = 0;
        for (HashNode* n = table.bucket[b]; n; n = n->next) length++;
        int slot = length > 0 ? 370 / length : 76;                 // pixels available per node
        if (slot > 76) slot = 76;
        int boxW = slot - 14;
        int i = 0;
        for (HashNode* n = table.bucket[b]; n; n = n->next, i++) {
            int bx = x + 56 + i * slot;
            Sample& s = samples[n->index];
            Color fill = n->key == highlightNumber ? cAccent : (s.collected ? Color{ 60, 130, 85, 255 } : Color{ 46, 50, 66, 255 });
            DrawRectangle(bx, by, boxW, 40, fill);
            centeredText("#" + toText(n->key), bx + boxW / 2, by + 20, 14, n->key == highlightNumber ? BLACK : WHITE);
            if (n->next) text(">", bx + boxW + 3, by + 12, 16, WHITE);
        }
        if (table.bucket[b] == nullptr) text("empty", x + 56, by + 12, 14, cDim);
    }
    text("Green = collected.  Two numbers in the same bucket = a collision:", x, y + 412, 12, cDim);
    text("they are chained in a linked list. Press F to look a number up.", x, y + 430, 12, cDim);
}

// ----------------------------------------------------------------------------
//  Drawing the map
// ----------------------------------------------------------------------------
void drawMap() {
    // ground
    for (int r = 0; r < ROWS; r++)
        for (int c = 0; c < COLS; c++) {
            int x = MAP_X + c * CELL, y = MAP_Y + r * CELL;
            Ground g = terrain.cell[r][c];
            DrawRectangle(x, y, CELL - 1, CELL - 1, g == SAND ? cSand : (g == CRATER ? cCrater : cRock));
            if (g == CRATER) DrawCircle(x + CELL / 2, y + CELL / 2, 5, Color{ 110, 62, 38, 255 });
        }

    // cells the algorithm explored, and the route it found
    if (hasResult) {
        for (int i = 0; i < lastResult.visitedCount; i++) {
            int id = lastResult.visited[i];
            DrawRectangle(MAP_X + (id % COLS) * CELL, MAP_Y + (id / COLS) * CELL, CELL - 1, CELL - 1, Color{ 90, 170, 255, 80 });
        }
        if (lastResult.found)
            for (int i = 0; i < lastResult.pathLength; i++) {
                int id = lastResult.path[i];
                DrawCircle(MAP_X + (id % COLS) * CELL + CELL / 2, MAP_Y + (id / COLS) * CELL + CELL / 2, 3, Color{ 255, 240, 120, 255 });
            }
    }

    // base station
    DrawRectangle(MAP_X + BASE_C * CELL, MAP_Y + BASE_R * CELL, CELL - 1, CELL - 1, Color{ 60, 120, 230, 255 });
    centeredText("B", MAP_X + BASE_C * CELL + CELL / 2, MAP_Y + BASE_R * CELL + CELL / 2, 12, WHITE);

    // samples
    for (int i = 0; i < NUM_SAMPLES; i++) {
        int cx = MAP_X + samples[i].col * CELL + CELL / 2, cy = MAP_Y + samples[i].row * CELL + CELL / 2;
        if (samples[i].collected) { DrawCircleLines(cx, cy, 8, Color{ 255, 255, 255, 90 }); continue; }
        DrawCircle(cx, cy, 9, cGood);
        centeredText(toText(samples[i].number), cx, cy, 11, BLACK);
    }

    // rover (a little pulsing circle; sin() comes from <cmath>)
    int rx = MAP_X + roverC * CELL + CELL / 2, ry = MAP_Y + roverR * CELL + CELL / 2;
    float pulse = 1.5f * (float)sin(GetTime() * 6);
    DrawCircle(rx, ry, 8 + pulse, WHITE);
    DrawCircle(rx, ry, 4, Color{ 220, 50, 50, 255 });

    // hovered cell
    Vector2 m = GetMousePosition();
    int hc = ((int)m.x - MAP_X) / CELL, hr = ((int)m.y - MAP_Y) / CELL;
    if (m.x >= MAP_X && m.x < MAP_X + MAP_W && m.y >= MAP_Y && m.y < MAP_Y + MAP_H)
        DrawRectangleLines(MAP_X + hc * CELL, MAP_Y + hr * CELL, CELL - 1, CELL - 1, WHITE);
}

// ----------------------------------------------------------------------------
//  Status bar, message area and the right panel (with all buttons)
// ----------------------------------------------------------------------------
void drawStatusBar() {
    DrawRectangle(0, 0, MAP_W, MAP_Y, cPanel);
    text("MARS ROVER  |  " + mapName + "  |  algorithm: " + string(algoNames[algo]) + "  |  " + roverState(),
         10, 7, 15, WHITE);
}

// The battery: a bar that is green, then amber, then red. The red line marks LOW_ENERGY:
// when the energy falls to that line the rover drives home by itself.
void drawEnergyBar(int x, int y) {
    int barX = x + 70, barW = 300, barH = 18;
    float f = (float)energy / MAX_ENERGY;
    Color red = { 230, 70, 70, 255 };
    Color fill = energy <= LOW_ENERGY ? red : (f < 0.5f ? cAccent : cGood);
    text("ENERGY", x, y + 2, 14, WHITE);
    DrawRectangle(barX, y, barW, barH, Color{ 40, 44, 58, 255 });
    DrawRectangle(barX, y, (int)(barW * f), barH, fill);
    DrawRectangleLines(barX, y, barW, barH, WHITE);
    int lowX = barX + barW * LOW_ENERGY / MAX_ENERGY;
    DrawLine(lowX, y - 3, lowX, y + barH + 3, red);
    text(toText(energy) + " / " + toText(MAX_ENERGY) + "  (" + toText(energy * 100 / MAX_ENERGY) + "%)", barX + barW + 10, y + 2, 14, WHITE);

    int sx = barX + barW + 140;
    if (charging)                                   text("CHARGING", sx, y + 2, 14, cGood);
    else if (returning)                             text("RETURNING TO BASE", sx, y + 2, 14, red);
    else if (energy <= LOW_ENERGY && ((int)(GetTime() * 2) % 2 == 0)) text("LOW ENERGY", sx, y + 2, 14, red);
}

void drawBottomArea() {
    int y = MAP_Y + MAP_H;
    DrawRectangle(0, y, MAP_W, WINDOW_H - y, cPanel);
    text(message, 10, y + 6, 15, cAccent);
    string info = "Collected " + toText(collectedCount) + "/" + toText(NUM_SAMPLES) + "   |   energy used " + toText(energyUsed);
    if (hasResult && lastResult.found)
        info += "   |   last route: " + toText(lastResult.pathLength - 1) + " steps, cost " + toText(lastResult.cost)
              + ", explored " + toText(lastResult.visitedCount) + " cells";
    text(info, 10, y + 28, 14, WHITE);
    drawEnergyBar(10, y + 52);

    // start / stop / speed controls (the same as the keys)
    int by = y + 80;
    if (button(10,  by, 112, 26, "Stop  [Space]",  paused))                  stopMission();
    if (button(130, by, 112, 26, "Start  [Enter]", !paused && autoMission))  startMission();
    if (button(250, by, 112, 26, "Slower  [-]",    false))                   slower();
    if (button(370, by, 112, 26, "Faster  [+]",    false))                   faster();
    text("Speed: " + speedText(), 496, by + 5, 14, WHITE);
    if (button(660, by, 112, 26, "Compare  [C]", false))   showCompare = true;
    if (button(690, by - 34, 112, 26, "Analysis  [A]", false)) openAnalysis();

    text("Space: stop   Enter: start   -: slower   +: faster   1-4: BFS DFS Dijkstra Backtracking   R: restart", 10, y + 114, 12, cDim);
    text("G: new terrain   P: Prim maze   K: Kruskal maze   X: max   N: min   F: find (hash)   E: process next   Tab: change view   A: analysis", 10, y + 129, 12, cDim);
    text("Right click: rock on/off.  Sand cost 1, crater 5, rock = blocked.  Blue tint = cells explored.  Red line = go-home level.", 10, y + 144, 12, cDim);
}

void drawPanel() {
    DrawRectangle(PANEL_X, 0, WINDOW_W - PANEL_X, WINDOW_H, cPanel);
    int x = PANEL_X + 10, w = 105, gap = 6;

    // row 1: path finding algorithm
    for (int i = 0; i < 4; i++)
        if (button(x + i * (w + gap), 10, w, 28, algoNames[i], algo == i)) chooseAlgorithm(i);

    // row 2: map and mission
    if (button(x, 44, w, 28, "New Terrain", false))   newWorld(0);
    if (button(x + (w + gap), 44, w, 28, "Prim Maze", false))    newWorld(1);
    if (button(x + 2 * (w + gap), 44, w, 28, "Kruskal Maze", false)) newWorld(2);
    if (button(x + 3 * (w + gap), 44, w, 28, "Restart", false)) restartMission();

    // row 3: questions about the samples
    if (button(x, 78, w, 28, "Max Sample", false))             showMax();
    if (button(x + (w + gap), 78, w, 28, "Min Sample", false)) showMin();
    if (button(x + 2 * (w + gap), 78, w, 28, "Find (hash)", false)) { typing = true; typed = ""; }
    if (button(x + 3 * (w + gap), 78, w, 28, "Process Next", false)) processNext();

    // row 4: which view to show
    for (int i = 0; i < 5; i++)
        if (button(x + i * 88, 114, 82, 28, viewNames[i], view == i)) view = i;

    // the selected view
    DrawRectangleLines(PANEL_X + 5, 150, WINDOW_W - PANEL_X - 10, WINDOW_H - 155, Color{ 70, 76, 100, 255 });
    int vx = x + 4, vy = 160, vw = WINDOW_W - PANEL_X - 28;
    if (view == VIEW_TREES)  drawTreesView(vx, vy, vw);
    if (view == VIEW_SORTED) drawSortedView(vx, vy);
    if (view == VIEW_HEAPS)  drawHeapsView(vx, vy, vw);
    if (view == VIEW_QUEUE)  drawQueueView(vx, vy);
    if (view == VIEW_HASH)   drawHashView(vx, vy);
}

// ----------------------------------------------------------------------------
//  The comparison screen: fuel (energy) and steps of every path finder
// ----------------------------------------------------------------------------
// total / n with ONE decimal, as text ("-" when n is 0).  e.g. 130 / 4 -> "32.5"
string perSample(int total, int n) {
    if (n == 0) return "-";
    int tenths = total * 10 / n;
    return toText(tenths / 10) + "." + toText(tenths % 10);
}

bool algoUsed(int a) { return stats[a].steps > 0; }

// One bar chart: a bar for every algorithm that was used. The lowest value is green.
void drawBars(const string& title, int x, int y, const int tenths[4]) {
    text(title, x, y, 16, cAccent);
    int best = -1, biggest = 1;
    for (int a = 0; a < 4; a++) {
        if (stats[a].samples == 0) continue;
        if (best == -1 || tenths[a] < tenths[best]) best = a;
        biggest = bigger(biggest, tenths[a]);
    }
    for (int a = 0; a < 4; a++) {
        int by = y + 30 + a * 38;
        text(algoNames[a], x, by + 6, 14, WHITE);
        if (stats[a].samples == 0) { text("-", x + 130, by + 6, 14, cDim); continue; }
        int len = (int)((long long)tenths[a] * 330 / biggest);
        if (len < 3) len = 3;
        DrawRectangle(x + 130, by, len, 24, a == best ? cGood : cAccent);
        text(perSample(tenths[a], 10), x + 130 + len + 8, by + 6, 14, WHITE);
    }
}

void drawCompareScreen() {
    DrawRectangle(0, 0, WINDOW_W, WINDOW_H, cBack);
    text("ALGORITHM COMPARISON  -  fuel cost and steps", 30, 18, 24, cAccent);
    text("Counts only what the rover really drove to reach samples. The drive home (always Dijkstra) is not counted.", 30, 52, 14, cDim);

    // ---- table ----
    const int colX[7] = { 30, 230, 330, 430, 570, 720, 880 };
    const char* head[7] = { "Algorithm", "Samples", "Steps", "Fuel (energy)", "Steps / sample", "Fuel / sample", "Cells explored" };
    DrawRectangle(20, 84, WINDOW_W - 40, 30, cPanel);
    for (int c = 0; c < 7; c++) text(head[c], colX[c], 91, 15, cAccent);
    for (int a = 0; a < 4; a++) {
        int y = 120 + a * 36;
        if (a == algo) DrawRectangle(20, y - 4, WINDOW_W - 40, 32, Color{ 40, 44, 58, 255 });
        Color ink = algoUsed(a) ? WHITE : cDim;
        string name = algoNames[a];
        if (a == algo) name += "  <";                              // the one that is selected now
        text(name, colX[0], y + 2, 15, ink);
        if (!algoUsed(a)) { text("not used yet", colX[1], y + 2, 15, cDim); continue; }
        text(toText(stats[a].samples),                       colX[1], y + 2, 15, ink);
        text(toText(stats[a].steps),                         colX[2], y + 2, 15, ink);
        text(toText(stats[a].energy),                        colX[3], y + 2, 15, ink);
        text(perSample(stats[a].steps,  stats[a].samples),   colX[4], y + 2, 15, ink);
        text(perSample(stats[a].energy, stats[a].samples),   colX[5], y + 2, 15, ink);
        text(toText(stats[a].explored),                      colX[6], y + 2, 15, ink);
    }

    // ---- bar charts (value x 10, so one decimal can be shown) ----
    int stepsTenths[4], fuelTenths[4];
    for (int a = 0; a < 4; a++) {
        int n = stats[a].samples > 0 ? stats[a].samples : 1;
        stepsTenths[a] = stats[a].steps  * 10 / n;
        fuelTenths[a]  = stats[a].energy * 10 / n;
    }
    drawBars("Fuel per sample (lower is better)",  30,  290, fuelTenths);
    drawBars("Steps per sample (lower is better)", 660, 290, stepsTenths);

    // ---- who is best ----
    int bestFuel = -1, bestSteps = -1;
    for (int a = 0; a < 4; a++) {
        if (stats[a].samples == 0) continue;
        if (bestFuel  == -1 || fuelTenths[a]  < fuelTenths[bestFuel])   bestFuel  = a;
        if (bestSteps == -1 || stepsTenths[a] < stepsTenths[bestSteps]) bestSteps = a;
    }
    if (bestFuel == -1) {
        text("No data yet. Press Enter, let the rover collect samples (try different algorithms with 1-4), then come back.", 30, 490, 15, cDim);
    } else {
        text("Least fuel per sample:  " + string(algoNames[bestFuel]), 30, 490, 16, cGood);
        text("Fewest steps per sample:  " + string(algoNames[bestSteps]), 30, 516, 16, cGood);
    }
    text("Tip: press 1-4 while the rover is driving and it switches to that algorithm at once.", 30, 570, 14, cDim);
    text("Different algorithms may collect different samples, so compare the per-sample numbers. Press Restart (R) to start the counting again.", 30, 592, 14, cDim);

    if (button(30, 660, 140, 32, "Close  [C]", false)) showCompare = false;
}

// ----------------------------------------------------------------------------
//  The analysis screen: all six algorithms side by side + the conclusion
// ----------------------------------------------------------------------------
string tenthsText(int tenths) { return toText(tenths / 10) + "." + toText(tenths % 10); }

// The names of the best algorithm(s) for one metric ("all equal" if every fair algorithm ties).
string analysisWinners(int metric) {
    int best = analysisBest(metric), count = 0, fair = 0;
    string names = "";
    for (int a = 0; a < NUM_ANALYSIS; a++) {
        if (!aOk[a]) continue;
        fair++;
        if (analysisValue(a, metric) != best) continue;
        names += (count == 0 ? "" : ", ") + string(analysisNames[a]);
        count++;
    }
    if (fair > 1 && count == fair) return "all equal";
    return names;
}

Color analysisInk(int a, int metric) {          // green = best, white = fair, grey = did not reach every sample
    if (!aOk[a]) return cDim;
    return analysisValue(a, metric) == analysisBest(metric) ? cGood : WHITE;
}

// One bar chart: a bar for every algorithm, the lowest (best) bar is green.
void drawAnalysisBars(const string& title, int x, int y, int metric) {
    text(title, x, y, 16, cAccent);
    int biggest = 1;
    for (int a = 0; a < NUM_ANALYSIS; a++)
        if (aOk[a]) biggest = bigger(biggest, analysisValue(a, metric));
    for (int a = 0; a < NUM_ANALYSIS; a++) {
        int by = y + 28 + a * 26;
        text(analysisNames[a], x, by + 3, 14, WHITE);
        if (!aOk[a]) { text("-", x + 110, by + 3, 14, cDim); continue; }
        int v = analysisValue(a, metric);
        int len = (int)((long long)v * 220 / biggest);
        if (len < 3) len = 3;
        DrawRectangle(x + 110, by, len, 20, v == analysisBest(metric) ? cGood : cAccent);
        text(toText(v), x + 110 + len + 8, by + 3, 14, WHITE);
    }
}

// Page 1: one row per algorithm, every number side by side, then three bar charts.
void drawAnalysisSummary() {
    text("Every algorithm drives from the base to all " + toText(aQueries) + " samples of this map (same map, same targets, so the numbers can be compared).",
         30, 52, 14, cDim);

    const int colX[10] = { 30, 190, 295, 400, 505, 610, 715, 840, 960, 1100 };
    const char* head[10] = { "Algorithm", "Routes found", "Total steps", "Total energy", "Avg steps", "Avg energy",
                             "Cells explored", "Avg explored", "Energy vs best", "Time (us)" };
    DrawRectangle(20, 84, WINDOW_W - 40, 30, cPanel);
    for (int c = 0; c < 10; c++) text(head[c], colX[c], 91, 15, cAccent);

    int bestEnergy = analysisBest(1);
    for (int a = 0; a < NUM_ANALYSIS; a++) {
        int y = 120 + a * 32;
        const AnalysisRow& r = aRow[a];
        Color ink = aOk[a] ? WHITE : cDim;
        text(analysisNames[a], colX[0], y + 2, 15, ink);
        text(toText(r.found) + " / " + toText(aQueries), colX[1], y + 2, 15, aOk[a] ? WHITE : Color{ 230, 70, 70, 255 });
        text(toText(r.steps),                      colX[2], y + 2, 15, analysisInk(a, 0));
        text(toText(r.energy),                     colX[3], y + 2, 15, analysisInk(a, 1));
        text(perSample(r.steps,  r.found),         colX[4], y + 2, 15, analysisInk(a, 0));
        text(perSample(r.energy, r.found),         colX[5], y + 2, 15, analysisInk(a, 1));
        text(toText(r.explored),                   colX[6], y + 2, 15, analysisInk(a, 2));
        text(perSample(r.explored, aQueries),      colX[7], y + 2, 15, analysisInk(a, 2));
        if (!aOk[a])                    text("-", colX[8], y + 2, 15, cDim);
        else if (r.energy == bestEnergy) text("best", colX[8], y + 2, 15, cGood);
        else text("+" + toText((int)((long long)(r.energy - bestEnergy) * 100 / bestEnergy)) + "%", colX[8], y + 2, 15, ink);
        text(tenthsText(r.timeTenths) + " us",     colX[9], y + 2, 15, analysisInk(a, 3));
    }
    text("Prim and Kruskal first build a spanning tree (Prim: " + toText(aPrimLinks) + " links, Kruskal: " + toText(aKruskalLinks)
         + " links) and then drive along it. Their time includes building the tree.  Energy: sand 1, crater 5.", 30, 312, 12, cDim);

    drawAnalysisBars("Total energy (lower is better)",       30,  334, 1);
    drawAnalysisBars("Total steps (lower is better)",        450, 334, 0);
    drawAnalysisBars("Cells explored (lower is better)",     870, 334, 2);
}

// Page 2: the route to EVERY sample, for every algorithm:  steps / energy / cells explored.
void drawAnalysisSamples() {
    text("Each box: steps / energy / cells explored.   Green = the lowest energy for that sample.", 30, 52, 14, cDim);
    DrawRectangle(20, 84, WINDOW_W - 40, 30, cPanel);
    text("Sample", 30, 91, 15, cAccent);
    for (int a = 0; a < NUM_ANALYSIS; a++) text(analysisNames[a], 170 + a * 183, 91, 15, cAccent);

    for (int k = 0; k < aQueries; k++) {
        int y = 120 + k * 28;
        Sample& s = samples[aTarget[k]];
        text("#" + toText(s.number) + "  r" + toText(s.row) + " c" + toText(s.col), 30, y + 2, 14, WHITE);
        int best = -1;                                             // lowest energy in this row
        for (int a = 0; a < NUM_ANALYSIS; a++)
            if (aCell[a][k].found && (best == -1 || aCell[a][k].energy < best)) best = aCell[a][k].energy;
        for (int a = 0; a < NUM_ANALYSIS; a++) {
            const AnalysisCell& c = aCell[a][k];
            if (!c.found) { text("no route", 170 + a * 183, y + 2, 14, Color{ 230, 70, 70, 255 }); continue; }
            text(toText(c.steps) + " / " + toText(c.energy) + " / " + toText(c.explored), 170 + a * 183, y + 2, 14,
                 c.energy == best ? cGood : WHITE);
        }
    }

    int y = 120 + aQueries * 28 + 8;                               // the totals
    DrawRectangle(20, y - 4, WINDOW_W - 40, 28, cPanel);
    text("TOTAL", 30, y + 2, 14, cAccent);
    for (int a = 0; a < NUM_ANALYSIS; a++)
        text(toText(aRow[a].steps) + " / " + toText(aRow[a].energy) + " / " + toText(aRow[a].explored), 170 + a * 183, y + 2, 14,
             aOk[a] && aRow[a].energy == analysisBest(1) ? cGood : cAccent);
}

// The conclusion, below both pages: which algorithm works best and why.
void drawAnalysisConclusion() {
    int y = 526;
    if (aOverall < 0) {
        text("No data: there are no samples on the map that the rover can reach.", 30, y, 15, cDim);
        return;
    }
    int worst = aOverall;                                          // the most expensive fair algorithm
    for (int a = 0; a < NUM_ANALYSIS; a++)
        if (aOk[a] && aRow[a].energy > aRow[worst].energy) worst = a;
    int bestEnergy = aRow[aOverall].energy;

    text("CONCLUSION:  " + string(analysisNames[aOverall]) + " works best on this map", 30, y, 18, cGood);
    string why = string(analysisNames[aOverall]) + " reached all " + toText(aRow[aOverall].found) + " samples with the least energy: "
               + toText(bestEnergy) + " in total (" + perSample(bestEnergy, aRow[aOverall].found) + " per sample).";
    if (worst != aOverall && bestEnergy > 0)
        why += "  The most expensive was " + string(analysisNames[worst]) + " with " + toText(aRow[worst].energy)
             + " (+" + toText((int)((long long)(aRow[worst].energy - bestEnergy) * 100 / bestEnergy)) + "%).";
    else if (worst == aOverall)
        why += "  Every fair algorithm used the same energy.";
    text(why, 30, y + 28, 14, WHITE);

    text("Least energy:  "          + analysisWinners(1), 30,  y + 52, 14, cGood);
    text("Fewest steps:  "          + analysisWinners(0), 640, y + 52, 14, cGood);
    text("Fewest cells explored:  " + analysisWinners(2), 30,  y + 72, 14, cGood);
    text("Fastest to compute:  "    + analysisWinners(3), 640, y + 72, 14, cGood);

    text("Dijkstra always finds the cheapest-energy route. BFS finds the fewest steps but treats a crater like sand, so it can waste energy.", 30, y + 98, 13, cDim);
    text("DFS and Backtracking only find A route, usually long and winding. Prim and Kruskal drive along a spanning tree: it has only one route between two cells, so it is often a detour.", 30, y + 116, 13, cDim);
}

void drawAnalysisScreen() {
    DrawRectangle(0, 0, WINDOW_W, WINDOW_H, cBack);
    text("ALGORITHM ANALYSIS  -  BFS, DFS, Dijkstra, Backtracking, Prim, Kruskal", 30, 14, 24, cAccent);
    if (button(1000, 16, 110, 28, "Summary", analysisPage == 0))     analysisPage = 0;
    if (button(1120, 16, 120, 28, "Per sample", analysisPage == 1))  analysisPage = 1;

    if (analysisPage == 0) drawAnalysisSummary();
    else                   drawAnalysisSamples();
    drawAnalysisConclusion();

    text("Tab: switch page", 200, 668, 14, cDim);
    if (button(30, 660, 140, 32, "Close  [A]", false)) showAnalysis = false;
}

// ----------------------------------------------------------------------------
//  Input
// ----------------------------------------------------------------------------
void handleTyping() {                                              // typing a sample number to search
    int ch = GetCharPressed();
    while (ch > 0) {
        if (ch >= '0' && ch <= '9' && typed.size() < 3) typed += (char)ch;
        ch = GetCharPressed();
    }
    if (IsKeyPressed(KEY_BACKSPACE) && !typed.empty()) typed.erase(typed.size() - 1, 1);
    if (IsKeyPressed(KEY_ESCAPE)) typing = false;
    if (IsKeyPressed(KEY_ENTER)) {
        int number = 0;
        for (size_t i = 0; i < typed.size(); i++) number = number * 10 + (typed[i] - '0');
        if (!typed.empty()) findSample(number);
        typing = false;
    }
}

void handleKeys() {
    if (IsKeyPressed(KEY_ONE))   chooseAlgorithm(0);
    if (IsKeyPressed(KEY_TWO))   chooseAlgorithm(1);
    if (IsKeyPressed(KEY_THREE)) chooseAlgorithm(2);
    if (IsKeyPressed(KEY_FOUR))  chooseAlgorithm(3);
    if (IsKeyPressed(KEY_G))     newWorld(0);
    if (IsKeyPressed(KEY_P))     newWorld(1);
    if (IsKeyPressed(KEY_K))     newWorld(2);
    if (IsKeyPressed(KEY_R))     restartMission();
    if (IsKeyPressed(KEY_C))     showCompare = true;
    if (IsKeyPressed(KEY_A))     openAnalysis();
    if (IsKeyPressed(KEY_SPACE)) stopMission();
    if (IsKeyPressed(KEY_ENTER)) startMission();
    if (IsKeyPressed(KEY_X))     showMax();
    if (IsKeyPressed(KEY_N))     showMin();
    if (IsKeyPressed(KEY_E))     processNext();
    if (IsKeyPressed(KEY_F))     { typing = true; typed = ""; }
    if (IsKeyPressed(KEY_TAB))   view = (view + 1) % 5;
    if (IsKeyPressed(KEY_EQUAL) || IsKeyPressed(KEY_KP_ADD))      faster();
    if (IsKeyPressed(KEY_MINUS) || IsKeyPressed(KEY_KP_SUBTRACT)) slower();
}

void handleMouseOnMap() {
    Vector2 m = GetMousePosition();
    if (m.x < MAP_X || m.x >= MAP_X + MAP_W || m.y < MAP_Y || m.y >= MAP_Y + MAP_H) return;
    int c = ((int)m.x - MAP_X) / CELL, r = ((int)m.y - MAP_Y) / CELL;
    if (IsMouseButtonPressed(MOUSE_BUTTON_RIGHT)) toggleRock(r, c);
}

void drawSearchBox() {
    DrawRectangle(MAP_W / 2 - 170, MAP_Y + MAP_H / 2 - 40, 340, 80, Color{ 20, 22, 30, 240 });
    DrawRectangleLines(MAP_W / 2 - 170, MAP_Y + MAP_H / 2 - 40, 340, 80, cAccent);
    centeredText("Find sample number (hash table):", MAP_W / 2, MAP_Y + MAP_H / 2 - 18, 15, WHITE);
    centeredText(typed + "_", MAP_W / 2, MAP_Y + MAP_H / 2 + 12, 22, cAccent);
}

// ----------------------------------------------------------------------------
//  main
// ----------------------------------------------------------------------------
int main() {
    InitWindow(WINDOW_W, WINDOW_H, "Mars Rover - DSA project");
    loadAppFont();                           // Helvetica (see Gfx.h)
    SetExitKey(KEY_NULL);                    // Esc must not close the window while typing
    SetTargetFPS(60);
    newWorld(0);

    bool quit = false;
    while (!quit && !WindowShouldClose()) {
        // ---- input ----
        if (typing) handleTyping();
        else if (showCompare) {                                    // the comparison screen is open
            if (IsKeyPressed(KEY_C) || IsKeyPressed(KEY_ESCAPE)) showCompare = false;
        }
        else if (showAnalysis) {                                   // the analysis screen is open
            if (IsKeyPressed(KEY_A) || IsKeyPressed(KEY_ESCAPE)) showAnalysis = false;
            if (IsKeyPressed(KEY_TAB)) analysisPage = 1 - analysisPage;
        }
        else {
            handleKeys();
            handleMouseOnMap();
            if (IsKeyPressed(KEY_ESCAPE)) quit = true;
        }

        // ---- update ----
        float dt = GetFrameTime();
        if (dt > 0.05f) dt = 0.05f;
        updateRover(dt);

        // ---- draw ----
        BeginDrawing();
        ClearBackground(cBack);
        if (showCompare) drawCompareScreen();
        else if (showAnalysis) drawAnalysisScreen();
        else {
            drawMap();
            drawStatusBar();
            drawBottomArea();
            drawPanel();
            if (typing) drawSearchBox();
        }
        EndDrawing();
    }
    unloadAppFont();
    CloseWindow();
    return 0;
}
