// ============================================================================
//  Algorithms.h  -  path finding, minimum spanning trees and sorting.
//
//  PATH FINDING (the terrain grid is treated as a graph: every walkable cell is
//  a node, and it is connected to its walkable up/down/left/right neighbours)
//     BFS          queue      fewest STEPS, ignores the cost of craters
//     DFS          stack      finds A path (no recursion, uses our own Stack)
//     Dijkstra     min-heap   cheapest path by ENERGY COST
//     Backtracking recursion  walks towards the goal, undoes a step at dead ends
//
//  MINIMUM SPANNING TREE (the CHEAPEST links that connect the cells, with NO loops)
//     Prim         min-heap   grows ONE tree from the start cell
//     Kruskal      min-heap   takes the cheapest links that join two separate groups
//                  + union-find (DisjointSet) to know which groups are already joined
//
//  SORTING
//     mergeSort           ascending   (split in halves, sort, merge)
//     quickSortDescending descending  (partition around a pivot)
// ============================================================================


//All your functions are declared as inline mainly because your code is written inside a header file (Algorithms.h) 
//rather than a .cpp file, so for the safe side, only if they are used again they tend to have other definitions in the other files

#ifndef ALGORITHMS_H
#define ALGORITHMS_H

#include "Terrain.h"

const int INF = 1000000000;

// Everything a path finder returns.
struct PathResult {
    bool found;
    int  path[MAX_CELLS];       // the route: cell ids from start to goal
    int  pathLength;
    int  visited[MAX_CELLS];    // cells in the order the algorithm explored them
    int  visitedCount;
    int  cost;                  // energy the route costs
    PathResult() : found(false), pathLength(0), visitedCount(0), cost(0) {}
};

// Every algorithm remembers for each cell "which cell did I come from"
// (parent[]). Following the parents backwards from the goal gives the route.

inline void buildPath(const Terrain& t, const int parent[], int goal, PathResult& res) {
    int length = 0;
    for (int v = goal; v != -1; v = parent[v]){
    	res.path[length++] = v;
	}      // goal -> start
	
    for (int i = 0; i < length / 2; i++){
		swapInts(res.path[i], res.path[length - 1 - i]);
	}   // reverse
	
    res.pathLength = length;
    res.found = true;
    res.cost = 0;                                                          // the start cell costs nothing
    for (int i = 1; i < length; i++){
    	res.cost += t.cost(res.path[i] / COLS, res.path[i] % COLS);
	} 
}

// ----------------------------------------------------------------------------
//  BFS - Breadth First Search.  A QUEUE makes it explore in growing rings.
//  If goal is -1 it explores every reachable cell (used to find reachable cells).
// ----------------------------------------------------------------------------

inline PathResult bfs(const Terrain& t, int start, int goal) {
	
    PathResult res;
    int  parent[MAX_CELLS];
    bool seen[MAX_CELLS];
    for (int i = 0; i < MAX_CELLS; i++) { parent[i] = -1; seen[i] = false; }

    Queue queue;
    queue.enqueue(start);
    seen[start] = true;
    
    while (!queue.empty()) {
        int u = queue.dequeue();                                   // oldest cell in the queue
        res.visited[res.visitedCount++] = u;
        
        if (u == goal) { 
			buildPath(t, parent, goal, res); 
			break; 
		}
		
        for (int d = 0; d < 4; d++) {
            int nr = u / COLS + DR[d], nc = u % COLS + DC[d];
            if (!t.walkable(nr, nc)) continue;
            int v = cellId(nr, nc);
            if (!seen[v]) { seen[v] = true; parent[v] = u; queue.enqueue(v); }
        }
        
    }
    return res;
}

// ----------------------------------------------------------------------------
//  DFS - Depth First Search with a STACK (no recursion).
//  The cell pushed LAST is popped FIRST, so the search keeps going deeper.
//  parent[v] is overwritten by every push, so it always holds the cell that
//  pushed v LAST - which is exactly the one whose entry is popped first.
// ----------------------------------------------------------------------------

inline PathResult dfs(const Terrain& t, int start, int goal) {
	
    PathResult res;
    int  parent[MAX_CELLS];
    bool seen[MAX_CELLS];
    for (int i = 0; i < MAX_CELLS; i++) { parent[i] = -1; seen[i] = false; }

    Stack stack;
    stack.push(start);
    
    while (!stack.empty()) {
        int u = stack.pop();
        
        if (seen[u]){
        	continue;  
		}                                    // reached earlier by another way
		
        seen[u] = true;
        res.visited[res.visitedCount++] = u;
        
        if (u == goal) { 
			buildPath(t, parent, goal, res); 
			break; 
		}
		
        for (int d = 0; d < 4; d++) {
            int nr = u / COLS + DR[d], nc = u % COLS + DC[d];
            if (!t.walkable(nr, nc)){
            	continue;
			}
			 
            int v = cellId(nr, nc);
            
            if (!seen[v]) { 
				parent[v] = u; stack.push(v);
			}
        }
    }
    return res;
}

// ----------------------------------------------------------------------------
//  Dijkstra - always expands the cell with the LOWEST total cost so far.
//  A MIN HEAP gives that cell quickly. When we find a cheaper way to a cell we
//  just push it again; the old (more expensive) entry is skipped when popped.
//  distOut (optional) receives the cheapest cost from start to EVERY cell.
// ----------------------------------------------------------------------------

inline PathResult dijkstra(const Terrain& t, int start, int goal, int distOut[] = nullptr) {
	
    PathResult res;
    int dist[MAX_CELLS], parent[MAX_CELLS];
    for (int i = 0; i < MAX_CELLS; i++) { dist[i] = INF; parent[i] = -1; }

    Heap heap;                                                     // MIN heap: key = cost, value = cell
    dist[start] = 0;
    heap.push(0, start);
    
    while (!heap.empty()) {
        HeapItem top = heap.pop();
        int u = top.value;
        if (top.key > dist[u]){
			continue;
		}                           // old entry, a cheaper one was already used
		
        res.visited[res.visitedCount++] = u;
        if (u == goal) break;
        
        for (int d = 0; d < 4; d++) {
        	
            int nr = u / COLS + DR[d], nc = u % COLS + DC[d];
            if (!t.walkable(nr, nc)) {
            	continue;
			}
			
            int v = cellId(nr, nc);
            int newCost = dist[u] + t.cost(nr, nc);
            
            if (newCost < dist[v]) {                               // found a cheaper way to v
                dist[v] = newCost;
                parent[v] = u;
                heap.push(newCost, v);
            }
        }
    }
    
    if (goal >= 0 && dist[goal] < INF){
    	buildPath(t, parent, goal, res);
	} 
	
    if (distOut){
    	for (int i = 0; i < MAX_CELLS; i++){
    		distOut[i] = dist[i];
		} 
	} 
    return res;
}

// ----------------------------------------------------------------------------
//  Backtracking - walk forward; at a dead end UNDO the last step and try the
//  next choice. The neighbours that are closest to the goal are tried first.
// ----------------------------------------------------------------------------

struct Backtracker {
    const Terrain& t;
    int  goal;
    bool seen[MAX_CELLS];
    PathResult& res;                  // res.path is the CURRENT route; it grows and shrinks

    Backtracker(const Terrain& terrain, int g, PathResult& r) : t(terrain), goal(g), res(r) {
        for (int i = 0; i < MAX_CELLS; i++) seen[i] = false;
    }

    bool solve(int u) {
    	
        seen[u] = true;
        res.path[res.pathLength++] = u;                            // CHOOSE: step onto the cell
        res.visited[res.visitedCount++] = u;
        if (u == goal) return true;                                // success

        // Collect the free neighbours and sort them by distance to the goal.
        int next[4], away[4], n = 0;
        
        for (int d = 0; d < 4; d++) {
            int nr = u / COLS + DR[d], nc = u % COLS + DC[d];
            if (!t.walkable(nr, nc) || seen[cellId(nr, nc)]) continue;
            next[n] = cellId(nr, nc);
            away[n] = iabs(nr - goal / COLS) + iabs(nc - goal % COLS);   // Manhattan distance
            n++;
        }
        
        for (int i = 1; i < n; i++)                                // tiny insertion sort (n <= 4)
            for (int j = i; j > 0 && away[j] < away[j - 1]; j--) {
                swapInts(away[j], away[j - 1]);
                swapInts(next[j], next[j - 1]);
            }

        for (int i = 0; i < n; i++)
            if (!seen[next[i]] && solve(next[i])) return true;     // EXPLORE the next choice

        res.pathLength--;                                          // dead end: UNDO the step (backtrack)
        return false;
    }
};

inline PathResult backtracking(const Terrain& t, int start, int goal) {
	
    PathResult res;
    Backtracker solver(t, goal, res);
    
    if (solver.solve(start)) {
        res.found = true;
        res.cost = 0;
        for (int i = 1; i < res.pathLength; i++) res.cost += t.cost(res.path[i] / COLS, res.path[i] % COLS);
    }
    
    return res;
}

// ============================================================================
//  MINIMUM SPANNING TREE
//
//  A spanning tree connects every cell of a region with exactly (cells - 1)
//  links, so there is NO loop. The MINIMUM one has the lowest total weight -
//  think of the cheapest network of cables that reaches every walkable cell.
//  A link joins two walkable neighbours (up/down/left/right). Its weight is the
//  energy cost of BOTH cells added together:  sand-sand = 2,  sand-crater = 6,
//  crater-crater = 10. (A link must weigh the same in both directions, so we
//  cannot use "the cost of the cell we ENTER" like the path finders do.)
// ============================================================================

// Everything Prim and Kruskal return.
struct SpanningTree {
    int  from[MAX_CELLS];       // link number i joins cell from[i] ...
    int  to[MAX_CELLS];         // ... with cell to[i]       (links are in the order they were chosen)
    int  weight[MAX_CELLS];     // the weight of link i
    int  linkCount;             // number of links in the tree
    int  cost;                  // total weight of all the links
    int  cellCount;             // number of cells the tree connects
    SpanningTree() : linkCount(0), cost(0), cellCount(0) {}
};

inline int linkWeight(const Terrain& t, int a, int b) {
    return t.cost(a / COLS, a % COLS) + t.cost(b / COLS, b % COLS);
}

// ----------------------------------------------------------------------------
//  Prim - grows ONE tree from the start cell. A MIN HEAP holds every link that
//  leaves the tree and we always take the CHEAPEST one. If that link leads to a
//  cell that is already in the tree it would make a loop, so it is skipped.
//  Only the cells that can be reached from start are connected.
//  A link is stored in the heap as   value = (cell id) * 4 + direction
//                                    key   = its weight
// ----------------------------------------------------------------------------

// Put every link that leaves cell u into the heap.
inline void addLinks(const Terrain& t, Heap& links, int u) {
    for (int d = 0; d < 4; d++) {
        int nr = u / COLS + DR[d], nc = u % COLS + DC[d];
        if (t.walkable(nr, nc))
            links.push(linkWeight(t, u, cellId(nr, nc)), u * 4 + d);
    }
}

inline SpanningTree prim(const Terrain& t, int start) {

    SpanningTree tree;
    if (!t.walkable(start / COLS, start % COLS)) return tree;      // cannot start inside a rock

    bool inTree[MAX_CELLS];
    for (int i = 0; i < MAX_CELLS; i++) inTree[i] = false;

    Heap links;                                                    // MIN heap: cheapest link on top
    inTree[start] = true;                                          // the tree starts with one cell
    tree.cellCount = 1;
    addLinks(t, links, start);

    while (!links.empty()) {
        HeapItem top = links.pop();                                // cheapest link left
        int u = top.value / 4, d = top.value % 4;                  // u is a cell inside the tree
        int v = cellId(u / COLS + DR[d], u % COLS + DC[d]);        // the cell on the other side
        if (inTree[v]) continue;                                   // already in the tree -> would make a loop

        inTree[v] = true;                                          // v joins the tree
        tree.from[tree.linkCount]   = u;
        tree.to[tree.linkCount]     = v;
        tree.weight[tree.linkCount] = top.key;
        tree.linkCount++;
        tree.cost += top.key;
        tree.cellCount++;
        addLinks(t, links, v);                                     // the links of v become candidates
    }
    return tree;
}

// ----------------------------------------------------------------------------
//  Kruskal - looks at ALL the links, from the cheapest to the most expensive.
//  A link is accepted only if its two cells are NOT connected yet; a
//  DISJOINT SET (union-find) answers that question quickly. Otherwise the
//  link would make a loop and it is thrown away.
//  It works on every walkable cell at once. If rocks split the map into
//  separate areas it builds one tree for each area.
// ----------------------------------------------------------------------------

inline SpanningTree kruskal(const Terrain& t) {

    SpanningTree tree;
    Heap links;                                                    // MIN heap gives the links in weight order
    DisjointSet joined;                                            // which cells are already connected

    for (int r = 0; r < ROWS; r++)
        for (int c = 0; c < COLS; c++) {
            if (!t.walkable(r, c)) continue;
            int u = cellId(r, c);
            tree.cellCount++;
            if (t.walkable(r + 1, c)) links.push(linkWeight(t, u, cellId(r + 1, c)), u * 4 + 1);   // link below
            if (t.walkable(r, c + 1)) links.push(linkWeight(t, u, cellId(r, c + 1)), u * 4 + 3);   // link to the right
        }

    while (!links.empty()) {
        HeapItem top = links.pop();                                // cheapest link left
        int u = top.value / 4, d = top.value % 4;
        int v = cellId(u / COLS + DR[d], u % COLS + DC[d]);
        if (!joined.join(u, v)) continue;                          // same set already -> would make a loop

        tree.from[tree.linkCount]   = u;                           // different sets: the link joins them
        tree.to[tree.linkCount]     = v;
        tree.weight[tree.linkCount] = top.key;
        tree.linkCount++;
        tree.cost += top.key;
    }
    return tree;
}

// ----------------------------------------------------------------------------
//  Route along a spanning tree.  A tree has exactly ONE route between two
//  cells. build() remembers the neighbours of every cell inside the tree and
//  path() walks along those links (with a queue, like BFS) from start until it
//  reaches the goal.  Used by the Analysis screen to compare Prim and Kruskal
//  with the real path finders.
// ----------------------------------------------------------------------------
struct SpanningTreeWalker {
    int neighbour[MAX_CELLS][4];
    int degree[MAX_CELLS];

    void build(const SpanningTree& tree) {
        for (int i = 0; i < MAX_CELLS; i++) degree[i] = 0;
        for (int i = 0; i < tree.linkCount; i++) {
            int a = tree.from[i], b = tree.to[i];
            neighbour[a][degree[a]++] = b;
            neighbour[b][degree[b]++] = a;
        }
    }

    PathResult path(const Terrain& t, int start, int goal) const {
        PathResult res;
        int  parent[MAX_CELLS];
        bool seen[MAX_CELLS];
        for (int i = 0; i < MAX_CELLS; i++) { parent[i] = -1; seen[i] = false; }

        Queue queue;
        queue.enqueue(start);
        seen[start] = true;
        while (!queue.empty()) {
            int u = queue.dequeue();
            res.visited[res.visitedCount++] = u;
            if (u == goal) { buildPath(t, parent, goal, res); break; }
            for (int i = 0; i < degree[u]; i++) {
                int v = neighbour[u][i];
                if (!seen[v]) { seen[v] = true; parent[v] = u; queue.enqueue(v); }
            }
        }
        return res;
    }
};

// ============================================================================
//  SORTING   (the arrays hold at most MAX_SORT numbers)
// ============================================================================

const int MAX_SORT = 100;

// MERGE SORT (ascending): cut the array in two halves, sort each half
// (recursively), then MERGE the two sorted halves into one sorted array.

inline void mergeSort(int a[], int left, int right) {
	
    if (left >= right) return;                                     // 0 or 1 number: already sorted
    int mid = (left + right) / 2;
    mergeSort(a, left, mid);
    mergeSort(a, mid + 1, right);

    int temp[MAX_SORT];
    int i = left, j = mid + 1, k = 0;
    while (i <= mid && j <= right){
    	temp[k++] = (a[i] <= a[j]) ? a[i++] : a[j++];
	}                                 // take the smaller front number
        
    while (i <= mid){
    	temp[k++] = a[i++]; 
	}                          // copy what is left
	
    while (j <= right){
    	temp[k++] = a[j++];
	} 
	
    for (k = 0; k < right - left + 1; k++){
    	 a[left + k] = temp[k];  // write back
	}
    
}

// QUICK SORT (descending): choose a pivot, move the BIGGER numbers to its left
// and the smaller ones to its right, then sort both sides (recursively).

inline void quickSortDescending(int a[], int low, int high) {
    if (low >= high){
    	return;
	}
	
    int pivot = a[high];                                           // last number is the pivot
    int i = low - 1;  
	                                            // end of the "bigger than pivot" part
    for (int j = low; j < high; j++){
    	
    	if (a[j] > pivot) { 
			i++;
			swapInts(a[i], a[j]);
		}
	}
        
    swapInts(a[i + 1], a[high]);                                   // pivot goes to its final place
    quickSortDescending(a, low, i);
    quickSortDescending(a, i + 2, high);
}

#endif
