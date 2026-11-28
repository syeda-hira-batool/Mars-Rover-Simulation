#include "Gfx.h"
#include <iostream>
#include <string>
using namespace std;

namespace {

string fontPath;                       // empty = use raylib's built-in font
const int MAX_SIZE = 64;
Font cache[MAX_SIZE];                  // one crisp copy of the font per text size
bool loaded[MAX_SIZE];

bool tryFile(const string& path) {
    if (!FileExists(path.c_str())) return false;
    fontPath = path;
    return true;
}

Font& fontFor(int size) {
    if (size < 1) size = 1;
    if (size >= MAX_SIZE) size = MAX_SIZE - 1;
    if (!loaded[size]) {
        cache[size] = LoadFontEx(fontPath.c_str(), size, nullptr, 0);   // ASCII characters
        SetTextureFilter(cache[size].texture, TEXTURE_FILTER_BILINEAR);
        loaded[size] = true;
    }
    return cache[size];
}

}  // namespace

void loadAppFont() {
    string app = GetApplicationDirectory();
    string folders[6] = { "fonts/", "../fonts/", "./", app + "fonts/", app + "../fonts/", app };
    const char* names[] = { "Helvetica.ttf", "helvetica.ttf", "Helvetica.otf", "HelveticaNeue.ttf",
                            "LiberationSans-Regular.ttf" };               // bundled fallback is last
    for (int n = 0; n < 5 && fontPath.empty(); n++)
        for (int d = 0; d < 6 && fontPath.empty(); d++)
            tryFile(folders[d] + names[n]);

    const char* system[] = {
        "C:/Windows/Fonts/arial.ttf",                                    // Windows (Helvetica-compatible)
        "/Library/Fonts/Arial.ttf", "/System/Library/Fonts/Supplemental/Arial.ttf",   // macOS
        "/usr/share/fonts/opentype/urw-base35/NimbusSans-Regular.otf",   // Linux: Helvetica clone
        "/usr/share/fonts/truetype/liberation/LiberationSans-Regular.ttf" };
    for (int i = 0; i < 5 && fontPath.empty(); i++) tryFile(system[i]);

    if (fontPath.empty()) cout << "Font: raylib built-in font (no Helvetica-like font found)" << endl;
    else                  cout << "Font: " << fontPath << endl;
}

void unloadAppFont() {
    for (int i = 0; i < MAX_SIZE; i++)
        if (loaded[i]) { UnloadFont(cache[i]); loaded[i] = false; }
}

void drawTxt(const char* text, int x, int y, int size, Color color) {
    if (fontPath.empty()) { DrawText(text, x, y, size, color); return; }
    DrawTextEx(fontFor(size), text, Vector2{ (float)x, (float)y }, (float)size, 0.0f, color);
}

int textW(const char* text, int size) {
    if (fontPath.empty()) return MeasureText(text, size);
    return (int)MeasureTextEx(fontFor(size), text, (float)size, 0.0f).x;
}

const char* fontFile() { return fontPath.c_str(); }
