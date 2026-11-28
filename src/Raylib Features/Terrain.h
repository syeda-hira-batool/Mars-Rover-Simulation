// ============================================================================
//  Terrain.h  -  the Martian surface: a grid of cells.
//  Two kinds of maps can be generated:
//     * generateRandom()  : sand, craters and rock fields
//     * mazePrim()        : a maze built with PRIM'S  minimum spanning tree algorithm
//     * mazeKruskal()     : a maze built with KRUSKAL'S minimum spanning tree algorithm
//
//  HOW A MAZE IS BUILT
//   Cells at ODD row and ODD column are "rooms", everything else starts as ROCK
//   (walls). Every wall between two neighbouring rooms gets a random weight.
//   A minimum spanning tree connects ALL rooms with the fewest/cheapest walls
//   knocked down and with NO loops -> a perfect maze.
// ============================================================================
#ifndef TERRAIN_H
#define TERRAIN_H

#include "Structures.h"

enum Ground { SAND, CRATER, ROCK };       // SAND cost 1, CRATER cost 5, ROCK = wall

const int BASE_R = 1;                     // the base station (rover start)
const int BASE_C = 1;
const int DR[4] = { -1, 1, 0, 0 };        // the 4 directions: up, down, left, right
const int DC[4] = { 0, 0, -1, 1 };

inline int cellId(int r, int c) { return r * COLS + c; }   // (row, col) -> one number

class Terrain {
public:
    Ground cell[ROWS][COLS];

    Terrain() { fill(SAND); }

    void fill(Ground g) {
        for (int r = 0; r < ROWS; r++)
            for (int c = 0; c < COLS; c++) cell[r][c] = g;
    }
    bool inside(int r, int c) const { return r >= 0 && r < ROWS && c >= 0 && c < COLS; }
    bool walkable(int r, int c) const { return inside(r, c) && cell[r][c] != ROCK; }
    int  cost(int r, int c) const { return cell[r][c] == CRATER ? 5 : 1; }   // energy to ENTER the cell

    // ------------------------------------------------------------------------
    //  Random terrain
    // ------------------------------------------------------------------------
    // Paint a diamond-shaped blob of 'type'; each cell is painted with 'chance' percent.
    void paintBlob(int cr, int cc, int radius, int chance, Ground type) {
        for (int dr = -radius; dr <= radius; dr++)
            for (int dc = -radius; dc <= radius; dc++) {
                if (iabs(dr) + iabs(dc) > radius) continue;
                int r = cr + dr, c = cc + dc;
                if (inside(r, c) && randomInt(100) < chance) cell[r][c] = type;
            }
    }

    void generateRandom(unsigned seed) {
        seedRandom(seed);
        fill(SAND);
        for (int i = 0; i < MAX_CELLS / 55; i++)                   // crater fields (slow ground)
            paintBlob(randomInt(ROWS), randomInt(COLS), 1 + randomInt(3), 85, CRATER);
        for (int i = 0; i < MAX_CELLS / 40; i++)                   // rock fields (obstacles)
            paintBlob(randomInt(ROWS), randomInt(COLS), 1 + randomInt(2), 75, ROCK);
        for (int dr = -2; dr <= 2; dr++)                           // keep the base area free
            for (int dc = -2; dc <= 2; dc++)
                if (inside(BASE_R + dr, BASE_C + dc)) cell[BASE_R + dr][BASE_C + dc] = SAND;
    }

    // ------------------------------------------------------------------------
    //  Maze: PRIM'S algorithm
    //  Grow ONE tree from the base. Always knock down the CHEAPEST wall that
    //  connects the tree to a room that is not in the tree yet.
    // ------------------------------------------------------------------------
    // Put the walls around room (r,c) in the heap. A wall is stored as
    //   value = (room id) * 4 + direction        key = its random weight
    void addWalls(Heap& walls, int r, int c) {
        for (int d = 0; d < 4; d++) {
            int nr = r + 2 * DR[d], nc = c + 2 * DC[d];            // the room on the other side
            if (nr >= 1 && nr <= ROWS - 2 && nc >= 1 && nc <= COLS - 2)
                walls.push(randomInt(100), cellId(r, c) * 4 + d);
        }
    }

    void mazePrim(unsigned seed) {
        seedRandom(seed);
        fill(ROCK);
        Heap walls;                                                // MIN heap: cheapest wall on top
        cell[BASE_R][BASE_C] = SAND;                               // the tree starts with the base room
        addWalls(walls, BASE_R, BASE_C);

        while (!walls.empty()) {
            int code = walls.pop().value;
            int room = code / 4, d = code % 4;
            int r = room / COLS, c = room % COLS;                  // room inside the tree
            int nr = r + 2 * DR[d], nc = c + 2 * DC[d];            // room on the other side
            if (cell[nr][nc] != ROCK) continue;                    // already in the tree -> would make a loop
            cell[r + DR[d]][c + DC[d]] = SAND;                     // knock the wall down
            cell[nr][nc] = SAND;                                   // the new room joins the tree
            addWalls(walls, nr, nc);                               // its walls become candidates
        }
        finishMaze();
    }

    // ------------------------------------------------------------------------
    //  Maze: KRUSKAL'S algorithm
    //  Look at ALL walls from the cheapest to the most expensive. Knock a wall
    //  down only if the two rooms next to it are not connected yet (union-find).
    // ------------------------------------------------------------------------
    void mazeKruskal(unsigned seed) {
        seedRandom(seed);
        fill(ROCK);
        Heap walls;                                                // MIN heap gives the walls in weight order
        DisjointSet rooms;                                         // which rooms are already connected

        for (int r = 1; r <= ROWS - 2; r += 2)
            for (int c = 1; c <= COLS - 2; c += 2) {
                cell[r][c] = SAND;                                 // every room starts alone
                if (r + 2 <= ROWS - 2) walls.push(randomInt(100), cellId(r, c) * 4 + 1);   // wall below
                if (c + 2 <= COLS - 2) walls.push(randomInt(100), cellId(r, c) * 4 + 3);   // wall to the right
            }

        while (!walls.empty()) {
            int code = walls.pop().value;                          // cheapest wall left
            int room = code / 4, d = code % 4;
            int r = room / COLS, c = room % COLS;
            int nr = r + 2 * DR[d], nc = c + 2 * DC[d];
            if (rooms.join(cellId(r, c), cellId(nr, nc)))          // different sets? then connect them
                cell[r + DR[d]][c + DC[d]] = SAND;                 // knock the wall down
        }
        finishMaze();
    }

    // A perfect maze has only ONE route between two cells, so all path
    // algorithms would find the same route. Knock down some extra walls (loops)
    // and add craters so that the algorithms give different answers.
    void finishMaze() {
        for (int i = 0; i < MAX_CELLS / 14; i++) {
            int r = 1 + randomInt(ROWS - 2), c = 1 + randomInt(COLS - 2);
            if (cell[r][c] == ROCK) cell[r][c] = SAND;
        }
        for (int i = 0; i < MAX_CELLS / 12; i++) {
            int r = randomInt(ROWS), c = randomInt(COLS);
            if (cell[r][c] == SAND) cell[r][c] = CRATER;
        }
        cell[BASE_R][BASE_C] = SAND;
    }
};

#endif
