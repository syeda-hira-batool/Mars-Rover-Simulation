#ifndef COMMON_H
#define COMMON_H

// ============================================================================
//  Common.h - shared sizes and tiny helper functions used by every structure.
// ============================================================================


#include <iostream>
#include <string>
#include <cmath>
using namespace std;

// ---- Shared sizes ---------------------------------------------------------
// ROWS and COLS must be ODD, so that the maze generators fit the grid exactly.
const int ROWS      = 27;
const int COLS      = 41;
const int MAX_CELLS = ROWS * COLS;          // number of cells on the map
const int MAX_STACK = 4 * MAX_CELLS + 10;   // DFS pushes at most 4 neighbours per cell
const int MAX_HEAP  = 4 * MAX_CELLS + 10;   // Dijkstra pushes at most one item per edge

// ---- Small helpers (replace rand(), abs(), to_string()) ---------------------
static unsigned long long rngState = 1;        // static: every .cpp file that includes this header gets its own copy

inline void seedRandom(unsigned seed) {
    rngState = seed * 2654435761ULL + 12345ULL;
    for (int i = 0; i < 10; i++) rngState = rngState * 6364136223846793005ULL + 1442695040888963407ULL;
}

// Random number from 0 to n-1  (a simple "linear congruential generator").
inline int randomInt(int n) {
    rngState = rngState * 6364136223846793005ULL + 1442695040888963407ULL;
    return (int)((rngState >> 33) % n);
}

inline int iabs(int v){ 
	return v < 0 ? -v : v;
}

inline int bigger(int a, int b){ 
	return a > b ? a : b;
}

inline void swapInts(int& a, int& b) {
	int t = a;
	a = b;
	b = t; 
}

// number -> text  (we write it ourselves because to_string is missing in some old MinGW versions)
inline string toText(int v) {
    if (v == 0) return "0";
    bool negative = v < 0;
    if (negative) v = -v;
    string s = "";
    while (v > 0) { s = char('0' + v % 10) + s; v /= 10; }
    return negative ? "-" + s : s;
}

#endif
