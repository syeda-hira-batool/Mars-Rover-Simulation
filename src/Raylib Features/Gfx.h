// ============================================================================
//  Gfx.h  -  the program's FONT (Helvetica) for the raylib window.
//
//  loadAppFont() looks for a Helvetica font file in this order:
//     1. fonts/Helvetica.ttf  (or .otf)  <- put YOUR copy of Helvetica here
//     2. fonts/LiberationSans-Regular.ttf  (bundled, free, same letter widths as Helvetica/Arial)
//     3. system fonts: Arial (Windows/Mac), Nimbus Sans (a Helvetica clone), Liberation Sans
//  If nothing is found raylib's built-in pixel font is used.
//  drawTxt / textW replace raylib's DrawText / MeasureText.
// ============================================================================
#ifndef GFX_H
#define GFX_H

#include "raylib.h"

void        loadAppFont();            // call once, after InitWindow
void        unloadAppFont();
void        drawTxt(const char* text, int x, int y, int size, Color color);
int         textW(const char* text, int size);
const char* fontFile();               // path of the font in use ("" = built-in)

#endif
