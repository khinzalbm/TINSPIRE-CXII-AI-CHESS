#include <libndls.h>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <cmath>
#include <ctime>
#include <algorithm>

// ============================================================================
// SCREEN & MODERN ROUNDED GRAPHICS (320x240 RGB565)
// ============================================================================
static const int SCR_W = 320;
static const int SCR_H = 240;
static uint16_t fb[SCR_W * SCR_H];
static uint16_t fbBg[SCR_W * SCR_H];

static inline uint16_t rgb(int r, int g, int b) {
    return (uint16_t)(((r & 0xF8) << 8) | ((g & 0xFC) << 3) | ((b & 0xF8) >> 3));
}

// chess.com inspired dark palette
static const uint16_t COL_BG      = 0x2124; // #262421 charcoal
static const uint16_t COL_CARD    = 0x3165; // #312E2B elevated card
static const uint16_t COL_BORDER  = 0x4207; // #44403C subtle border
static const uint16_t COL_GREEN   = 0x85A9; // #81B64C chess.com green
static const uint16_t COL_GREEN_H = 0x9E6B; // #9BCE5E bright green hover

static inline void putPx(int x, int y, uint16_t c) {
    if ((unsigned)x < (unsigned)SCR_W && (unsigned)y < (unsigned)SCR_H)
        fb[y * SCR_W + x] = c;
}

static void fillRect(int x, int y, int w, int h, uint16_t c) {
    if (x < 0) { w += x; x = 0; }
    if (y < 0) { h += y; y = 0; }
    if (x + w > SCR_W) w = SCR_W - x;
    if (y + h > SCR_H) h = SCR_H - y;
    if (w <= 0 || h <= 0) return;
    for (int j = y; j < y + h; ++j) {
        uint16_t* row = fb + j * SCR_W + x;
        for (int i = 0; i < w; ++i) row[i] = c;
    }
}

static void drawRect(int x, int y, int w, int h, uint16_t c, int t = 1) {
    fillRect(x, y, w, t, c);
    fillRect(x, y + h - t, w, t, c);
    fillRect(x, y, t, h, c);
    fillRect(x + w - t, y, t, h, c);
}

static void fillCircle(int cx, int cy, int r, uint16_t c) {
    for (int dy = -r; dy <= r; ++dy)
        for (int dx = -r; dx <= r; ++dx)
            if (dx * dx + dy * dy <= r * r) putPx(cx + dx, cy + dy, c);
}

static void drawCircleOutline(int cx, int cy, int r, uint16_t c) {
    int r2out = r * r;
    int r2in = (r > 1) ? (r - 1) * (r - 1) : 0;
    for (int dy = -r; dy <= r; ++dy) {
        for (int dx = -r; dx <= r; ++dx) {
            int d2 = dx * dx + dy * dy;
            if (d2 <= r2out && d2 >= r2in) putPx(cx + dx, cy + dy, c);
        }
    }
}

static void fillRoundRect(int x, int y, int w, int h, int r, uint16_t c) {
    if (w <= 0 || h <= 0) return;
    if (r < 0) r = 0;
    if (r * 2 > w) r = w / 2;
    if (r * 2 > h) r = h / 2;
    fillRect(x + r, y, w - 2 * r, h, c);
    fillRect(x, y + r, r, h - 2 * r, c);
    fillRect(x + w - r, y + r, r, h - 2 * r, c);
    int r2 = r * r;
    for (int dy = 0; dy <= r; ++dy) {
        for (int dx = 0; dx <= r; ++dx) {
            if (dx * dx + dy * dy <= r2) {
                putPx(x + r - dx,         y + r - dy,         c);
                putPx(x + w - 1 - r + dx, y + r - dy,         c);
                putPx(x + r - dx,         y + h - 1 - r + dy, c);
                putPx(x + w - 1 - r + dx, y + h - 1 - r + dy, c);
            }
        }
    }
}

static void drawRoundRect(int x, int y, int w, int h, int r, uint16_t c) {
    if (w <= 0 || h <= 0) return;
    if (r < 0) r = 0;
    if (r * 2 > w) r = w / 2;
    if (r * 2 > h) r = h / 2;
    fillRect(x + r, y, w - 2 * r, 1, c);
    fillRect(x + r, y + h - 1, w - 2 * r, 1, c);
    fillRect(x, y + r, 1, h - 2 * r, c);
    fillRect(x + w - 1, y + r, 1, h - 2 * r, c);
    int r2out = r * r;
    int r2in = (r > 1) ? (r - 1) * (r - 1) : 0;
    for (int dy = 0; dy <= r; ++dy) {
        for (int dx = 0; dx <= r; ++dx) {
            int d2 = dx * dx + dy * dy;
            if (d2 <= r2out && d2 >= r2in) {
                putPx(x + r - dx,         y + r - dy,         c);
                putPx(x + w - 1 - r + dx, y + r - dy,         c);
                putPx(x + r - dx,         y + h - 1 - r + dy, c);
                putPx(x + w - 1 - r + dx, y + h - 1 - r + dy, c);
            }
        }
    }
}

static void drawLine(int x0, int y0, int x1, int y1, uint16_t c, int thick = 1) {
    int dx = abs(x1 - x0), sx = x0 < x1 ? 1 : -1;
    int dy = -abs(y1 - y0), sy = y0 < y1 ? 1 : -1;
    int err = dx + dy;
    while (true) {
        if (thick <= 1) putPx(x0, y0, c);
        else fillCircle(x0, y0, thick / 2, c);
        if (x0 == x1 && y0 == y1) break;
        int e2 = 2 * err;
        if (e2 >= dy) { err += dy; x0 += sx; }
        if (e2 <= dx) { err += dx; y0 += sy; }
    }
}

static void drawArrow(int x0, int y0, int x1, int y1, uint16_t c) {
    drawLine(x0, y0, x1, y1, c, 3);
    double ang = atan2((double)(y1 - y0), (double)(x1 - x0));
    double a1 = ang + 2.55, a2 = ang - 2.55;
    int ax1 = x1 + (int)round(cos(a1) * 9.0);
    int ay1 = y1 + (int)round(sin(a1) * 9.0);
    int ax2 = x1 + (int)round(cos(a2) * 9.0);
    int ay2 = y1 + (int)round(sin(a2) * 9.0);
    drawLine(x1, y1, ax1, ay1, c, 2);
    drawLine(x1, y1, ax2, ay2, c, 2);
}

// ============================================================================
// MODERN PROPORTIONAL SANS-SERIF BITMAP FONT (UPPER + LOWER + DIGITS)
// ============================================================================
struct Glyph {
    uint8_t w;
    uint8_t rows[7];
};

static const Glyph& getModernGlyph(char ch) {
    static const Glyph G_SP = {3, {0,0,0,0,0,0,0}};
    static const Glyph G_A = {5, {0x0E,0x11,0x11,0x1F,0x11,0x11,0x11}};
    static const Glyph G_B = {5, {0x1E,0x11,0x11,0x1E,0x11,0x11,0x1E}};
    static const Glyph G_C = {5, {0x0E,0x11,0x10,0x10,0x10,0x11,0x0E}};
    static const Glyph G_D = {5, {0x1C,0x12,0x11,0x11,0x11,0x12,0x1C}};
    static const Glyph G_E = {4, {0x1E,0x10,0x10,0x1C,0x10,0x10,0x1E}};
    static const Glyph G_F = {4, {0x1E,0x10,0x10,0x1C,0x10,0x10,0x10}};
    static const Glyph G_G = {5, {0x0E,0x11,0x10,0x17,0x11,0x11,0x0E}};
    static const Glyph G_H = {5, {0x11,0x11,0x11,0x1F,0x11,0x11,0x11}};
    static const Glyph G_I = {3, {0x1C,0x08,0x08,0x08,0x08,0x08,0x1C}};
    static const Glyph G_J = {4, {0x02,0x02,0x02,0x02,0x12,0x12,0x0C}};
    static const Glyph G_K = {5, {0x11,0x12,0x14,0x18,0x14,0x12,0x11}};
    static const Glyph G_L = {4, {0x10,0x10,0x10,0x10,0x10,0x10,0x1E}};
    static const Glyph G_M = {5, {0x11,0x1B,0x15,0x15,0x11,0x11,0x11}};
    static const Glyph G_N = {5, {0x11,0x19,0x15,0x13,0x11,0x11,0x11}};
    static const Glyph G_O = {5, {0x0E,0x11,0x11,0x11,0x11,0x11,0x0E}};
    static const Glyph G_P = {5, {0x1E,0x11,0x11,0x1E,0x10,0x10,0x10}};
    static const Glyph G_Q = {5, {0x0E,0x11,0x11,0x11,0x15,0x12,0x0D}};
    static const Glyph G_R = {5, {0x1E,0x11,0x11,0x1E,0x14,0x12,0x11}};
    static const Glyph G_S = {5, {0x0E,0x11,0x10,0x0E,0x01,0x11,0x0E}};
    static const Glyph G_T = {5, {0x1F,0x04,0x04,0x04,0x04,0x04,0x04}};
    static const Glyph G_U = {5, {0x11,0x11,0x11,0x11,0x11,0x11,0x0E}};
    static const Glyph G_V = {5, {0x11,0x11,0x11,0x11,0x11,0x0A,0x04}};
    static const Glyph G_W = {5, {0x11,0x11,0x11,0x15,0x15,0x1B,0x11}};
    static const Glyph G_X = {5, {0x11,0x11,0x0A,0x04,0x0A,0x11,0x11}};
    static const Glyph G_Y = {5, {0x11,0x11,0x0A,0x04,0x04,0x04,0x04}};
    static const Glyph G_Z = {5, {0x1F,0x01,0x02,0x04,0x08,0x10,0x1F}};

    static const Glyph G_a = {4, {0x00,0x00,0x0C,0x02,0x0E,0x12,0x0E}};
    static const Glyph G_b = {4, {0x10,0x10,0x1C,0x12,0x12,0x12,0x1C}};
    static const Glyph G_c = {4, {0x00,0x00,0x0E,0x10,0x10,0x10,0x0E}};
    static const Glyph G_d = {4, {0x02,0x02,0x0E,0x12,0x12,0x12,0x0E}};
    static const Glyph G_e = {4, {0x00,0x00,0x0C,0x12,0x1E,0x10,0x0E}};
    static const Glyph G_f = {3, {0x0C,0x10,0x1C,0x10,0x10,0x10,0x10}};
    static const Glyph G_g = {4, {0x00,0x00,0x0E,0x12,0x0E,0x02,0x0C}};
    static const Glyph G_h = {4, {0x10,0x10,0x1C,0x12,0x12,0x12,0x12}};
    static const Glyph G_i = {2, {0x10,0x00,0x10,0x10,0x10,0x10,0x10}};
    static const Glyph G_j = {3, {0x04,0x00,0x04,0x04,0x04,0x14,0x08}};
    static const Glyph G_k = {4, {0x10,0x10,0x12,0x14,0x18,0x14,0x12}};
    static const Glyph G_l = {2, {0x10,0x10,0x10,0x10,0x10,0x10,0x08}};
    static const Glyph G_m = {5, {0x00,0x00,0x1A,0x15,0x15,0x15,0x15}};
    static const Glyph G_n = {4, {0x00,0x00,0x1C,0x12,0x12,0x12,0x12}};
    static const Glyph G_o = {4, {0x00,0x00,0x0C,0x12,0x12,0x12,0x0C}};
    static const Glyph G_p = {4, {0x00,0x00,0x1C,0x12,0x1C,0x10,0x10}};
    static const Glyph G_q = {4, {0x00,0x00,0x0E,0x12,0x0E,0x02,0x02}};
    static const Glyph G_r = {3, {0x00,0x00,0x14,0x18,0x10,0x10,0x10}};
    static const Glyph G_s = {4, {0x00,0x00,0x0E,0x10,0x0C,0x02,0x1C}};
    static const Glyph G_t = {3, {0x08,0x08,0x1C,0x08,0x08,0x08,0x04}};
    static const Glyph G_u = {4, {0x00,0x00,0x12,0x12,0x12,0x12,0x0E}};
    static const Glyph G_v = {5, {0x00,0x00,0x11,0x11,0x11,0x0A,0x04}};
    static const Glyph G_w = {5, {0x00,0x00,0x11,0x15,0x15,0x15,0x0A}};
    static const Glyph G_x = {4, {0x00,0x00,0x12,0x0C,0x0C,0x12,0x12}};
    static const Glyph G_y = {4, {0x00,0x00,0x12,0x12,0x0E,0x02,0x0C}};
    static const Glyph G_z = {4, {0x00,0x00,0x1E,0x04,0x08,0x10,0x1E}};

    static const Glyph G_0 = {4, {0x0C,0x12,0x12,0x12,0x12,0x12,0x0C}};
    static const Glyph G_1 = {3, {0x08,0x18,0x08,0x08,0x08,0x08,0x1C}};
    static const Glyph G_2 = {4, {0x0C,0x12,0x02,0x04,0x08,0x10,0x1E}};
    static const Glyph G_3 = {4, {0x1C,0x02,0x02,0x0C,0x02,0x02,0x1C}};
    static const Glyph G_4 = {4, {0x04,0x0C,0x14,0x1E,0x04,0x04,0x04}};
    static const Glyph G_5 = {4, {0x1E,0x10,0x1C,0x02,0x02,0x12,0x0C}};
    static const Glyph G_6 = {4, {0x0C,0x10,0x1C,0x12,0x12,0x12,0x0C}};
    static const Glyph G_7 = {4, {0x1E,0x02,0x04,0x04,0x08,0x08,0x08}};
    static const Glyph G_8 = {4, {0x0C,0x12,0x12,0x0C,0x12,0x12,0x0C}};
    static const Glyph G_9 = {4, {0x0C,0x12,0x12,0x0E,0x02,0x04,0x18}};

    static const Glyph G_PLUS  = {5, {0x00,0x04,0x04,0x1F,0x04,0x04,0x00}};
    static const Glyph G_MINUS = {4, {0x00,0x00,0x00,0x1E,0x00,0x00,0x00}};
    static const Glyph G_COLON = {2, {0x00,0x10,0x10,0x00,0x10,0x10,0x00}};
    static const Glyph G_DOT   = {2, {0x00,0x00,0x00,0x00,0x00,0x10,0x10}};
    static const Glyph G_SLASH = {4, {0x02,0x02,0x04,0x04,0x08,0x08,0x10}};
    static const Glyph G_EQ    = {4, {0x00,0x00,0x1E,0x00,0x1E,0x00,0x00}};
    static const Glyph G_BANG  = {2, {0x10,0x10,0x10,0x10,0x10,0x00,0x10}};
    static const Glyph G_QMARK = {4, {0x0C,0x12,0x02,0x04,0x08,0x00,0x08}};
    static const Glyph G_PCT   = {5, {0x19,0x1A,0x04,0x04,0x0B,0x13,0x00}};
    static const Glyph G_LT    = {3, {0x04,0x08,0x10,0x08,0x04,0x00,0x00}};
    static const Glyph G_GT    = {3, {0x10,0x08,0x04,0x08,0x10,0x00,0x00}};
    static const Glyph G_LP    = {3, {0x04,0x08,0x10,0x10,0x10,0x08,0x04}};
    static const Glyph G_RP    = {3, {0x10,0x08,0x04,0x04,0x04,0x08,0x10}};
    static const Glyph G_HASH  = {5, {0x0A,0x0A,0x1F,0x0A,0x1F,0x0A,0x0A}};
    static const Glyph G_PIPE  = {2, {0x10,0x10,0x10,0x10,0x10,0x10,0x10}};

    switch (ch) {
        case 'A': return G_A; case 'B': return G_B; case 'C': return G_C;
        case 'D': return G_D; case 'E': return G_E; case 'F': return G_F;
        case 'G': return G_G; case 'H': return G_H; case 'I': return G_I;
        case 'J': return G_J; case 'K': return G_K; case 'L': return G_L;
        case 'M': return G_M; case 'N': return G_N; case 'O': return G_O;
        case 'P': return G_P; case 'Q': return G_Q; case 'R': return G_R;
        case 'S': return G_S; case 'T': return G_T; case 'U': return G_U;
        case 'V': return G_V; case 'W': return G_W; case 'X': return G_X;
        case 'Y': return G_Y; case 'Z': return G_Z;
        case 'a': return G_a; case 'b': return G_b; case 'c': return G_c;
        case 'd': return G_d; case 'e': return G_e; case 'f': return G_f;
        case 'g': return G_g; case 'h': return G_h; case 'i': return G_i;
        case 'j': return G_j; case 'k': return G_k; case 'l': return G_l;
        case 'm': return G_m; case 'n': return G_n; case 'o': return G_o;
        case 'p': return G_p; case 'q': return G_q; case 'r': return G_r;
        case 's': return G_s; case 't': return G_t; case 'u': return G_u;
        case 'v': return G_v; case 'w': return G_w; case 'x': return G_x;
        case 'y': return G_y; case 'z': return G_z;
        case '0': return G_0; case '1': return G_1; case '2': return G_2;
        case '3': return G_3; case '4': return G_4; case '5': return G_5;
        case '6': return G_6; case '7': return G_7; case '8': return G_8;
        case '9': return G_9;
        case '+': return G_PLUS;  case '-': return G_MINUS; case ':': return G_COLON;
        case '.': return G_DOT;   case '/': return G_SLASH; case '=': return G_EQ;
        case '!': return G_BANG;  case '?': return G_QMARK; case '%': return G_PCT;
        case '<': return G_LT;    case '>': return G_GT;    case '(': return G_LP;
        case ')': return G_RP;    case '#': return G_HASH;  case '|': return G_PIPE;
        default:  return G_SP;
    }
}

static int measureText(const char* s, int scale = 1) {
    int w = 0;
    while (*s) w += (getModernGlyph(*s++).w + 1) * scale;
    return (w > 0) ? (w - scale) : 0;
}

static void drawText(int x, int y, const char* s, uint16_t c, int scale = 1) {
    int cx = x;
    while (*s) {
        const Glyph& g = getModernGlyph(*s++);
        for (int r = 0; r < 7; ++r) {
            uint8_t row = g.rows[r];
            for (int col = 0; col < g.w; ++col) {
                if (row & (0x10 >> col))
                    fillRect(cx + col * scale, y + r * scale, scale, scale, c);
            }
        }
        cx += (g.w + 1) * scale;
    }
}

static void drawTextCentered(int cx, int y, const char* s, uint16_t c, int scale = 1) {
    drawText(cx - measureText(s, scale) / 2, y, s, c, scale);
}

// ============================================================================
// 16x16 SHADED PIXEL-ART CHESS PIECE SPRITES
// ============================================================================
static const char* SPRITE[7][16] = {
    {""},
    { // PAWN
        "................",
        "......####......",
        ".....#OO++#.....",
        ".....#OOOO#.....",
        ".....#OOOO#.....",
        "......####......",
        ".....#OOOO#.....",
        "......#OO#......",
        "......#OO#......",
        ".....#OOO+#.....",
        "....#OOOOO+#....",
        "...#OOOOOOO+#...",
        "..#OOOOOOOOO+#..",
        "..#++++++++++#..",
        "..############..",
        "................"
    },
    { // KNIGHT
        ".......##.......",
        "......#O+#......",
        ".....#OOO+#.....",
        "....#O#OOO+#....",
        "...#OOOOOOO+#...",
        "..#OOOOO#OOO#...",
        "..#OOOO##OOO+#..",
        "...####.#OOO+#..",
        ".......#OOOO+#..",
        "......#OOOOO+#..",
        ".....#OOOOOO+#..",
        "....#OOOOOOO+#..",
        "...#OOOOOOOO+#..",
        "..#++++++++++#..",
        "..############..",
        "................"
    },
    { // BISHOP
        ".......##.......",
        "......#O+#......",
        ".......##.......",
        ".....##OO##.....",
        "....#OO+#OO#....",
        "....#OO#OOO#....",
        "....#OOOOOO#....",
        ".....#OOOO#.....",
        "......####......",
        ".....#OOO+#.....",
        ".....#OOO+#.....",
        "....#OOOOO+#....",
        "...#OOOOOOO+#...",
        "..#++++++++++#..",
        "..############..",
        "................"
    },
    { // ROOK
        "................",
        "..###..##..###..",
        "..#O#..##..#O#..",
        "..#O########O#..",
        "..#OOOOOOOOO+#..",
        "...#OOOOOOO+#...",
        "....#OOOOO+#....",
        "....#OOOOO+#....",
        "....#OOOOO+#....",
        "....#OOOOO+#....",
        "....#OOOOO+#....",
        "...#OOOOOOO+#...",
        "..#OOOOOOOOO+#..",
        "..#++++++++++#..",
        "..############..",
        "................"
    },
    { // QUEEN
        ".......##.......",
        "..#...#O+#...#..",
        ".#O#..#OO#..#O#.",
        "..#O#.#OO#.#O#..",
        "..#O#.#OO#.#O#..",
        "...#O##OO##O#...",
        "...#OOOOOOO+#...",
        "...#OOOOOOO+#...",
        "....#OOOOO+#....",
        "....#++++++#....",
        "....#OOOOO+#....",
        "...#OOOOOOO+#...",
        "..#OOOOOOOOO+#..",
        "..#++++++++++#..",
        "..############..",
        "................"
    },
    { // KING
        ".......##.......",
        ".....######.....",
        ".......##.......",
        "....###OO###....",
        "...#OO+##+OO#...",
        "..#OOO+##+OOO#..",
        "..#OOO+##+OOO#..",
        "...#OO+##+OO#...",
        "....#OOOOOO#....",
        "....#++++++#....",
        "....#OOOOO+#....",
        "...#OOOOOOO+#...",
        "..#OOOOOOOOO+#..",
        "..#++++++++++#..",
        "..############..",
        "................"
    }
};

static void drawPieceSprite(int p, int x, int y, int sqSz) {
    int pt = abs(p);
    if (pt < 1 || pt > 6) return;
    bool isW = (p > 0);
    uint16_t cOut = isW ? rgb(24, 24, 28)   : rgb(238, 240, 246);
    uint16_t cFil = isW ? rgb(252, 250, 244): rgb(38, 38, 44);
    uint16_t cAcc = isW ? rgb(212, 208, 196): rgb(88, 92, 106);
    uint16_t cShd = rgb(20, 22, 20);

    int ox = x + (sqSz - 16) / 2;
    int oy = y + (sqSz - 16) / 2;

    for (int r = 0; r < 16; ++r) {
        const char* row = SPRITE[pt][r];
        for (int c = 0; c < 16; ++c)
            if (row[c] != '.') putPx(ox + c + 1, oy + r + 1, cShd);
    }
    for (int r = 0; r < 16; ++r) {
        const char* row = SPRITE[pt][r];
        for (int c = 0; c < 16; ++c) {
            char px = row[c];
            if (px == '#') putPx(ox + c, oy + r, cOut);
            else if (px == 'O') putPx(ox + c, oy + r, cFil);
            else if (px == '+') putPx(ox + c, oy + r, cAcc);
        }
    }
}

// ============================================================================
// THEMES, LEVELS & TIME CONTROLS
// ============================================================================
struct Theme {
    const char* name;
    uint16_t light, dark, hlL, hlD, sel, dot;
};

static Theme THEMES[3];
static void initThemes() {
    THEMES[0] = {"Green",  rgb(238,238,210), rgb(118,150,86),  rgb(246,246,130), rgb(186,202,68), rgb(78,166,242), rgb(42,108,50)};
    THEMES[1] = {"Walnut", rgb(240,217,181), rgb(181,136,99),  rgb(247,236,122), rgb(218,195,75), rgb(92,162,235), rgb(110,74,46)};
    THEMES[2] = {"Slate",  rgb(220,226,232), rgb(116,138,162), rgb(242,235,135), rgb(175,185,92), rgb(68,180,235), rgb(52,74,98)};
}

struct Level {
    const char* name;
    int elo;
    int maxDepth;
    int maxNodes;
    bool useQ;
    int noise;
};

static const Level LEVELS[7] = {
    {"Novice",       600,  2,    2500, false, 150},
    {"Casual",       950,  3,   10000, false,  55},
    {"Club",        1300,  4,   30000, true,   15},
    {"Intermed.",   1600,  5,   80000, true,    0},
    {"Advanced",    1950,  6,  190000, true,    0},
    {"Master",      2300,  8,  420000, true,    0},
    {"Max",         2600, 11,  900000, true,    0}
};

struct TimeCtrl {
    const char* name;
    int baseSec;
    int incSec;
};

static const TimeCtrl TIME_CTRLS[5] = {
    {"Off",   0,   0},
    {"3+2", 180,   2},
    {"5+0", 300,   0},
    {"10+0",600,   0},
    {"15+10",900, 10}
};

// ============================================================================
// CHESS ENGINE CORE
// ============================================================================
static const int PIECE_VAL[7] = {0, 100, 320, 330, 500, 900, 20000};
static const int MAT_PTS[7]   = {0, 1, 3, 3, 5, 9, 0};
static const char* PIECE_LTR[7] = {"", "", "N", "B", "R", "Q", "K"};

static const int PST[7][64] = {
    {0},
    { // Pawn
         0,  0,  0,  0,  0,  0,  0,  0,
        50, 50, 50, 50, 50, 50, 50, 50,
        10, 10, 20, 30, 30, 20, 10, 10,
         5,  5, 10, 25, 25, 10,  5,  5,
         0,  0,  0, 24, 24,  0,  0,  0,
         5, -5,-10,  0,  0,-10, -5,  5,
         5, 10, 10,-20,-20, 10, 10,  5,
         0,  0,  0,  0,  0,  0,  0,  0
    },
    { // Knight
        -50,-40,-30,-30,-30,-30,-40,-50,
        -40,-20,  0,  0,  0,  0,-20,-40,
        -30,  0, 10, 15, 15, 10,  0,-30,
        -30,  5, 15, 20, 20, 15,  5,-30,
        -30,  0, 15, 20, 20, 15,  0,-30,
        -30,  5, 10, 15, 15, 10,  5,-30,
        -40,-20,  0,  5,  5,  0,-20,-40,
        -50,-40,-30,-30,-30,-30,-40,-50
    },
    { // Bishop
        -20,-10,-10,-10,-10,-10,-10,-20,
        -10,  0,  0,  0,  0,  0,  0,-10,
        -10,  0,  5, 10, 10,  5,  0,-10,
        -10,  5,  5, 10, 10,  5,  5,-10,
        -10,  0, 10, 10, 10, 10,  0,-10,
        -10, 10, 10, 10, 10, 10, 10,-10,
        -10,  5,  0,  0,  0,  0,  5,-10,
        -20,-10,-10,-10,-10,-10,-10,-20
    },
    { // Rook
         0,  0,  0,  0,  0,  0,  0,  0,
         5, 10, 10, 10, 10, 10, 10,  5,
        -5,  0,  0,  0,  0,  0,  0, -5,
        -5,  0,  0,  0,  0,  0,  0, -5,
        -5,  0,  0,  0,  0,  0,  0, -5,
        -5,  0,  0,  0,  0,  0,  0, -5,
        -5,  0,  0,  0,  0,  0,  0, -5,
         0,  0,  0,  5,  5,  0,  0,  0
    },
    { // Queen
        -20,-10,-10, -5, -5,-10,-10,-20,
        -10,  0,  0,  0,  0,  0,  0,-10,
        -10,  0,  5,  5,  5,  5,  0,-10,
         -5,  0,  5,  5,  5,  5,  0, -5,
          0,  0,  5,  5,  5,  5,  0, -5,
        -10,  5,  5,  5,  5,  5,  0,-10,
        -10,  0,  5,  0,  0,  0,  0,-10,
        -20,-10,-10, -5, -5,-10,-10,-20
    },
    { // King Midgame
        -30,-40,-40,-50,-50,-40,-40,-30,
        -30,-40,-40,-50,-50,-40,-40,-30,
        -30,-40,-40,-50,-50,-40,-40,-30,
        -30,-40,-40,-50,-50,-40,-40,-30,
        -20,-30,-30,-40,-40,-30,-30,-20,
        -10,-20,-20,-20,-20,-20,-20,-10,
         20, 20,  0,  0,  0,  0, 20, 20,
         20, 30, 10,  0,  0, 10, 30, 20
    }
};

static const int PST_KING_END[64] = {
    -50,-40,-30,-20,-20,-30,-40,-50,
    -30,-20,-10,  0,  0,-10,-20,-30,
    -30,-10, 20, 30, 30, 20,-10,-30,
    -30,-10, 30, 40, 40, 30,-10,-30,
    -30,-10, 30, 40, 40, 30,-10,-30,
    -30,-10, 20, 30, 30, 20,-10,-30,
    -30,-30,  0,  0,  0,  0,-30,-30,
    -50,-30,-30,-30,-30,-30,-30,-50
};

static const uint8_t CASTLE_MASK[64] = {
     7,15,15,15, 3,15,15,11,
    15,15,15,15,15,15,15,15,
    15,15,15,15,15,15,15,15,
    15,15,15,15,15,15,15,15,
    15,15,15,15,15,15,15,15,
    15,15,15,15,15,15,15,15,
    15,15,15,15,15,15,15,15,
    13,15,15,15,12,15,15,14
};

enum MoveFlags { FL_NONE = 0, FL_CAP = 1, FL_EP = 2, FL_CASTLE = 4, FL_PROMO = 8 };

struct Move {
    uint8_t from, to, promo, flags;
    int16_t score;
};

struct Undo {
    int8_t captured;
    int8_t epSq;
    uint8_t castling;
    uint8_t halfMove;
    uint64_t hash;
};

struct Position {
    int8_t sq[64];
    int8_t side;
    uint8_t castling;
    int8_t epSq;
    uint8_t halfMove;
    uint64_t hash;
};

static uint64_t zPiece[13][64], zCastle[16], zEp[65], zSide;
static uint64_t rngState = 0x9E3779B97F4A7C15ULL;

static uint64_t nextRand64() {
    uint64_t x = rngState;
    x ^= x << 13; x ^= x >> 7; x ^= x << 17;
    rngState = x;
    return x;
}

static void initZobrist() {
    for (int p = 0; p < 13; ++p)
        for (int s = 0; s < 64; ++s) zPiece[p][s] = nextRand64();
    for (int c = 0; c < 16; ++c) zCastle[c] = nextRand64();
    for (int e = 0; e < 65; ++e) zEp[e] = nextRand64();
    zSide = nextRand64();
}

static uint64_t computeHash(const Position& pos) {
    uint64_t h = 0;
    for (int s = 0; s < 64; ++s)
        if (pos.sq[s] != 0) h ^= zPiece[pos.sq[s] + 6][s];
    h ^= zCastle[pos.castling & 15];
    h ^= zEp[pos.epSq < 0 ? 64 : pos.epSq];
    if (pos.side == -1) h ^= zSide;
    return h;
}

struct TTEntry {
    uint64_t key;
    int16_t score;
    int8_t depth;
    uint8_t flag;
    uint8_t bestFrom, bestTo, bestPromo;
};

static const int TT_SIZE = 1 << 16;
static const int TT_MASK = TT_SIZE - 1;
static TTEntry tt[TT_SIZE];

static bool isAttacked(const Position& pos, int s, int bySide) {
    int r = s >> 3, c = s & 7;
    int pr = r + bySide;
    if (pr >= 0 && pr < 8) {
        if (c > 0 && pos.sq[(pr << 3) | (c - 1)] == bySide * 1) return true;
        if (c < 7 && pos.sq[(pr << 3) | (c + 1)] == bySide * 1) return true;
    }
    static const int kdr[8] = {-2,-2,-1,-1, 1, 1, 2, 2};
    static const int kdc[8] = {-1, 1,-2, 2,-2, 2,-1, 1};
    for (int i = 0; i < 8; ++i) {
        int nr = r + kdr[i], nc = c + kdc[i];
        if ((unsigned)nr < 8 && (unsigned)nc < 8 && pos.sq[(nr << 3) | nc] == bySide * 2) return true;
    }
    for (int dr = -1; dr <= 1; ++dr) {
        for (int dc = -1; dc <= 1; ++dc) {
            if (!dr && !dc) continue;
            int nr = r + dr, nc = c + dc;
            if ((unsigned)nr < 8 && (unsigned)nc < 8 && pos.sq[(nr << 3) | nc] == bySide * 6) return true;
        }
    }
    static const int odr[4] = {-1, 1, 0, 0}, odc[4] = {0, 0, -1, 1};
    for (int d = 0; d < 4; ++d) {
        int nr = r + odr[d], nc = c + odc[d];
        while ((unsigned)nr < 8 && (unsigned)nc < 8) {
            int p = pos.sq[(nr << 3) | nc];
            if (p) { if (p == bySide * 4 || p == bySide * 5) return true; break; }
            nr += odr[d]; nc += odc[d];
        }
    }
    static const int ddr[4] = {-1,-1, 1, 1}, ddc[4] = {-1, 1,-1, 1};
    for (int d = 0; d < 4; ++d) {
        int nr = r + ddr[d], nc = c + ddc[d];
        while ((unsigned)nr < 8 && (unsigned)nc < 8) {
            int p = pos.sq[(nr << 3) | nc];
            if (p) { if (p == bySide * 3 || p == bySide * 5) return true; break; }
            nr += ddr[d]; nc += ddc[d];
        }
    }
    return false;
}

static bool inCheck(const Position& pos, int side) {
    int k = side * 6;
    for (int s = 0; s < 64; ++s)
        if (pos.sq[s] == k) return isAttacked(pos, s, -side);
    return true;
}

static void makeMove(Position& pos, const Move& m, Undo& u) {
    u.captured = pos.sq[m.to];
    u.epSq     = pos.epSq;
    u.castling = pos.castling;
    u.halfMove = pos.halfMove;
    u.hash     = pos.hash;

    uint64_t h = pos.hash;
    h ^= zCastle[pos.castling & 15];
    h ^= zEp[pos.epSq < 0 ? 64 : pos.epSq];

    int8_t moved = pos.sq[m.from];
    int color = (moved > 0) ? 1 : -1;
    int8_t placed = (m.flags & FL_PROMO) ? (int8_t)(color * m.promo) : moved;

    h ^= zPiece[moved + 6][m.from];
    if (pos.sq[m.to] != 0) h ^= zPiece[pos.sq[m.to] + 6][m.to];
    h ^= zPiece[placed + 6][m.to];

    pos.sq[m.from] = 0;
    pos.sq[m.to] = placed;

    if (m.flags & FL_EP) {
        int capSq = (m.from & 56) | (m.to & 7);
        u.captured = pos.sq[capSq];
        h ^= zPiece[u.captured + 6][capSq];
        pos.sq[capSq] = 0;
    } else if (m.flags & FL_CASTLE) {
        int rf = 0, rt = 0;
        if (m.to == 62) { rf = 63; rt = 61; }
        else if (m.to == 58) { rf = 56; rt = 59; }
        else if (m.to == 6)  { rf = 7;  rt = 5;  }
        else if (m.to == 2)  { rf = 0;  rt = 3;  }
        int8_t rook = pos.sq[rf];
        h ^= zPiece[rook + 6][rf];
        h ^= zPiece[rook + 6][rt];
        pos.sq[rt] = rook;
        pos.sq[rf] = 0;
    }

    pos.castling &= CASTLE_MASK[m.from] & CASTLE_MASK[m.to];
    pos.epSq = -1;
    if (abs(moved) == 1 && abs((int)m.to - (int)m.from) == 16)
        pos.epSq = (int8_t)((m.from + m.to) / 2);

    pos.halfMove = (abs(moved) == 1 || (m.flags & (FL_CAP | FL_EP))) ? 0 : (pos.halfMove + 1);
    pos.side = -pos.side;

    h ^= zCastle[pos.castling & 15];
    h ^= zEp[pos.epSq < 0 ? 64 : pos.epSq];
    h ^= zSide;
    pos.hash = h;
}

static void unmakeMove(Position& pos, const Move& m, const Undo& u) {
    pos.side     = -pos.side;
    pos.castling = u.castling;
    pos.epSq     = u.epSq;
    pos.halfMove = u.halfMove;
    pos.hash     = u.hash;

    int8_t moved = pos.sq[m.to];
    if (m.flags & FL_PROMO) moved = (int8_t)(pos.side * 1);

    pos.sq[m.from] = moved;
    if (m.flags & FL_EP) {
        pos.sq[m.to] = 0;
        pos.sq[(m.from & 56) | (m.to & 7)] = u.captured;
    } else {
        pos.sq[m.to] = u.captured;
    }

    if (m.flags & FL_CASTLE) {
        if (m.to == 62) { pos.sq[63] = pos.sq[61]; pos.sq[61] = 0; }
        else if (m.to == 58) { pos.sq[56] = pos.sq[59]; pos.sq[59] = 0; }
        else if (m.to == 6)  { pos.sq[7]  = pos.sq[5];  pos.sq[5]  = 0; }
        else if (m.to == 2)  { pos.sq[0]  = pos.sq[3];  pos.sq[3]  = 0; }
    }
}

static int genMoves(Position& pos, Move* out, bool capsOnly) {
    Move pseudo[256];
    int n = 0;
    int side = pos.side;
    auto push = [&](int f, int t, int pr, int fl) {
        pseudo[n++] = {(uint8_t)f, (uint8_t)t, (uint8_t)pr, (uint8_t)fl, 0};
    };

    int dir = -side;
    int startR = (side == 1) ? 6 : 1;
    int promoR = (side == 1) ? 0 : 7;

    for (int s = 0; s < 64; ++s) {
        int p = pos.sq[s];
        if (p * side <= 0) continue;
        int pt = abs(p), r = s >> 3, c = s & 7;

        if (pt == 1) {
            int nr = r + dir;
            if ((unsigned)nr < 8) {
                int ns = (nr << 3) | c;
                if (pos.sq[ns] == 0) {
                    if (nr == promoR) push(s, ns, 5, FL_PROMO);
                    else if (!capsOnly) {
                        push(s, ns, 0, FL_NONE);
                        if (r == startR) {
                            int ns2 = ((r + 2 * dir) << 3) | c;
                            if (pos.sq[ns2] == 0) push(s, ns2, 0, FL_NONE);
                        }
                    }
                }
                for (int dc = -1; dc <= 1; dc += 2) {
                    int nc = c + dc;
                    if ((unsigned)nc < 8) {
                        int cs = (nr << 3) | nc;
                        if (pos.sq[cs] * side < 0) {
                            if (nr == promoR) push(s, cs, 5, FL_CAP | FL_PROMO);
                            else push(s, cs, 0, FL_CAP);
                        } else if (cs == pos.epSq) {
                            push(s, cs, 0, FL_CAP | FL_EP);
                        }
                    }
                }
            }
        } else if (pt == 2) {
            static const int kdr[8] = {-2,-2,-1,-1, 1, 1, 2, 2};
            static const int kdc[8] = {-1, 1,-2, 2,-2, 2,-1, 1};
            for (int i = 0; i < 8; ++i) {
                int nr = r + kdr[i], nc = c + kdc[i];
                if ((unsigned)nr < 8 && (unsigned)nc < 8) {
                    int ns = (nr << 3) | nc;
                    if (pos.sq[ns] * side < 0) push(s, ns, 0, FL_CAP);
                    else if (!capsOnly && pos.sq[ns] == 0) push(s, ns, 0, FL_NONE);
                }
            }
        } else if (pt == 3 || pt == 4 || pt == 5) {
            static const int dr[8] = {-1,-1, 1, 1,-1, 1, 0, 0};
            static const int dc[8] = {-1, 1,-1, 1, 0, 0,-1, 1};
            int startD = (pt == 4) ? 4 : 0;
            int endD   = (pt == 3) ? 4 : 8;
            for (int d = startD; d < endD; ++d) {
                int nr = r + dr[d], nc = c + dc[d];
                while ((unsigned)nr < 8 && (unsigned)nc < 8) {
                    int ns = (nr << 3) | nc;
                    if (pos.sq[ns] == 0) {
                        if (!capsOnly) push(s, ns, 0, FL_NONE);
                    } else {
                        if (pos.sq[ns] * side < 0) push(s, ns, 0, FL_CAP);
                        break;
                    }
                    nr += dr[d]; nc += dc[d];
                }
            }
        } else if (pt == 6) {
            for (int dr = -1; dr <= 1; ++dr) {
                for (int dc = -1; dc <= 1; ++dc) {
                    if (!dr && !dc) continue;
                    int nr = r + dr, nc = c + dc;
                    if ((unsigned)nr < 8 && (unsigned)nc < 8) {
                        int ns = (nr << 3) | nc;
                        if (pos.sq[ns] * side < 0) push(s, ns, 0, FL_CAP);
                        else if (!capsOnly && pos.sq[ns] == 0) push(s, ns, 0, FL_NONE);
                    }
                }
            }
            if (!capsOnly) {
                if (side == 1 && s == 60 && !isAttacked(pos, 60, -1)) {
                    if ((pos.castling & 1) && !pos.sq[61] && !pos.sq[62] && pos.sq[63] == 4 &&
                        !isAttacked(pos, 61, -1) && !isAttacked(pos, 62, -1))
                        push(60, 62, 0, FL_CASTLE);
                    if ((pos.castling & 2) && !pos.sq[59] && !pos.sq[58] && !pos.sq[57] && pos.sq[56] == 4 &&
                        !isAttacked(pos, 59, -1) && !isAttacked(pos, 58, -1))
                        push(60, 58, 0, FL_CASTLE);
                } else if (side == -1 && s == 4 && !isAttacked(pos, 4, 1)) {
                    if ((pos.castling & 4) && !pos.sq[5] && !pos.sq[6] && pos.sq[7] == -4 &&
                        !isAttacked(pos, 5, 1) && !isAttacked(pos, 6, 1))
                        push(4, 6, 0, FL_CASTLE);
                    if ((pos.castling & 8) && !pos.sq[3] && !pos.sq[2] && !pos.sq[1] && pos.sq[0] == -4 &&
                        !isAttacked(pos, 3, 1) && !isAttacked(pos, 2, 1))
                        push(4, 2, 0, FL_CASTLE);
                }
            }
        }
    }

    int legalN = 0;
    for (int i = 0; i < n; ++i) {
        Undo u;
        makeMove(pos, pseudo[i], u);
        if (!inCheck(pos, side)) out[legalN++] = pseudo[i];
        unmakeMove(pos, pseudo[i], u);
    }
    return legalN;
}

// ============================================================================
// EVALUATION & TIME-CAPPED PROGRESSIVE SEARCH
// ============================================================================
static int evaluate(const Position& pos) {
    int score = 0, wB = 0, bB = 0, queens = 0;
    int wPawns[8] = {0}, bPawns[8] = {0};

    for (int s = 0; s < 64; ++s) {
        int p = pos.sq[s];
        if (!p) continue;
        int pt = abs(p);
        if (pt == 5) queens++;
        else if (pt == 3) { if (p > 0) wB++; else bB++; }
        else if (pt == 1) { if (p > 0) wPawns[s & 7]++; else bPawns[s & 7]++; }
    }

    bool endgame = (queens == 0);
    static const int PASSED_BONUS[8] = {0, 10, 18, 32, 55, 90, 135, 0};

    for (int s = 0; s < 64; ++s) {
        int p = pos.sq[s];
        if (!p) continue;
        int pt = abs(p);
        int r = s >> 3, c = s & 7;
        int idx = (p > 0) ? s : ((7 - r) << 3) | c;
        int pstVal = (pt == 6 && endgame) ? PST_KING_END[idx] : PST[pt][idx];
        int val = PIECE_VAL[pt] + pstVal;

        if (pt == 1) {
            if (p > 0) {
                if (wPawns[c] > 1) val -= 14;
                if ((c == 0 || wPawns[c - 1] == 0) && (c == 7 || wPawns[c + 1] == 0)) val -= 12;
            } else {
                if (bPawns[c] > 1) val -= 14;
                if ((c == 0 || bPawns[c - 1] == 0) && (c == 7 || bPawns[c + 1] == 0)) val -= 12;
            }
            bool passed = true;
            for (int fc = std::max(0, c - 1); fc <= std::min(7, c + 1); ++fc) {
                if (p > 0 && bPawns[fc] > 0) { passed = false; break; }
                if (p < 0 && wPawns[fc] > 0) { passed = false; break; }
            }
            if (passed) val += PASSED_BONUS[(p > 0) ? (7 - r) : r];
        } else if (pt == 3) {
            static const int bdr[4] = {-1,-1, 1, 1}, bdc[4] = {-1, 1,-1, 1};
            int mob = 0;
            for (int d = 0; d < 4; ++d) {
                int nr = r + bdr[d], nc = c + bdc[d];
                while ((unsigned)nr < 8 && (unsigned)nc < 8) {
                    mob++;
                    if (pos.sq[(nr << 3) | nc] != 0) break;
                    nr += bdr[d]; nc += bdc[d];
                }
            }
            val += mob * 3;
        } else if (pt == 4) {
            int ownP = (p > 0) ? wPawns[c] : bPawns[c];
            int oppP = (p > 0) ? bPawns[c] : wPawns[c];
            if (ownP == 0 && oppP == 0) val += 24;
            else if (ownP == 0) val += 12;
            if ((p > 0 && r == 1) || (p < 0 && r == 6)) val += 22;
        } else if (pt == 6 && !endgame) {
            int shieldR = (p > 0) ? (r - 1) : (r + 1);
            if ((unsigned)shieldR < 8) {
                for (int fc = std::max(0, c - 1); fc <= std::min(7, c + 1); ++fc)
                    if (pos.sq[(shieldR << 3) | fc] == p / 6) val += 10;
            }
        }

        if (p > 0) score += val;
        else       score -= val;
    }
    if (wB >= 2) score += 38;
    if (bB >= 2) score -= 38;
    return score;
}

static int getMaterialDiffWhite(const Position& pos) {
    int diff = 0;
    for (int s = 0; s < 64; ++s) {
        int p = pos.sq[s];
        if (p > 0) diff += MAT_PTS[p];
        else if (p < 0) diff -= MAT_PTS[-p];
    }
    return diff;
}

static uint64_t gRepHashes[260];
static int gRepN = 0;

static int searchNodes, searchMaxNodes, searchDepthReached;
static time_t searchDeadline = 0;
static bool searchAbort, searchUseQ;
static Move killers[32][2];
static int historyTbl[2][64][64];
static uint64_t searchPath[64];

static int gSearchCursorLastDir = 0;
static int gSearchCursorLastNodes = 0;

typedef void (*DepthCallback)(int depth, const Move& bestM, int evalWhite);
static void pollSearchCursor();

static bool isSearchRepetition(uint64_t h, int ply) {
    for (int i = 0; i < ply; ++i)
        if (searchPath[i] == h) return true;
    int cnt = 0;
    for (int i = 0; i < gRepN; ++i)
        if (gRepHashes[i] == h && ++cnt >= 2) return true;
    return false;
}

static void scoreMoves(const Position& pos, Move* m, int n, int ply, uint8_t ttF, uint8_t ttT) {
    int sideIdx = (pos.side == 1) ? 0 : 1;
    for (int i = 0; i < n; ++i) {
        if (m[i].from == ttF && m[i].to == ttT) { m[i].score = 30000; continue; }
        int sc = 0;
        if (m[i].flags & FL_CAP) {
            int vic = (m[i].flags & FL_EP) ? 1 : abs(pos.sq[m[i].to]);
            int att = abs(pos.sq[m[i].from]);
            sc = 12000 + PIECE_VAL[vic] * 10 - PIECE_VAL[att];
        } else {
            if (ply < 32 && killers[ply][0].from == m[i].from && killers[ply][0].to == m[i].to) sc = 9000;
            else if (ply < 32 && killers[ply][1].from == m[i].from && killers[ply][1].to == m[i].to) sc = 8000;
            else sc = std::min(7000, historyTbl[sideIdx][m[i].from][m[i].to]);
        }
        if (m[i].flags & FL_PROMO) sc += 10000;
        if (m[i].flags & FL_CASTLE) sc += 600;
        m[i].score = (int16_t)sc;
    }
}

static void pickNext(Move* m, int n, int idx) {
    int best = idx;
    for (int i = idx + 1; i < n; ++i) if (m[i].score > m[best].score) best = i;
    if (best != idx) std::swap(m[idx], m[best]);
}

static inline bool checkSearchLimits() {
    if ((++searchNodes & 511) == 0) {
        pollSearchCursor();
        if (searchNodes >= searchMaxNodes ||
            (searchDeadline != 0 && time(NULL) >= searchDeadline) ||
            isKeyPressed(KEY_NSPIRE_ESC)) {
            searchAbort = true;
            return true;
        }
    }
    return false;
}

static int quiesce(Position& pos, int alpha, int beta, int qDepth) {
    if (checkSearchLimits()) return 0;
    int standPat = pos.side * evaluate(pos);
    if (standPat >= beta) return beta;
    if (standPat + 975 < alpha) return alpha;
    if (standPat > alpha) alpha = standPat;
    if (qDepth <= 0) return alpha;

    Move moves[128];
    int n = genMoves(pos, moves, true);
    scoreMoves(pos, moves, n, 31, 255, 255);
    for (int i = 0; i < n; ++i) {
        pickNext(moves, n, i);
        Undo u;
        makeMove(pos, moves[i], u);
        int sc = -quiesce(pos, -beta, -alpha, qDepth - 1);
        unmakeMove(pos, moves[i], u);
        if (searchAbort) return 0;
        if (sc >= beta) return beta;
        if (sc > alpha) alpha = sc;
    }
    return alpha;
}

static bool hasNonPawnMaterial(const Position& pos, int side) {
    for (int s = 0; s < 64; ++s) {
        int p = pos.sq[s] * side;
        if (p >= 2 && p <= 5) return true;
    }
    return false;
}

static int negamax(Position& pos, int depth, int alpha, int beta, int ply, bool allowNull) {
    if (checkSearchLimits()) return 0;

    if (ply > 0 && (pos.halfMove >= 100 || isSearchRepetition(pos.hash, ply))) return 0;
    if (ply < 64) searchPath[ply] = pos.hash;

    int origAlpha = alpha;
    TTEntry& te = tt[pos.hash & TT_MASK];
    uint8_t ttF = 255, ttT = 255;
    if (te.key == pos.hash && te.flag != 0) {
        ttF = te.bestFrom; ttT = te.bestTo;
        if (te.depth >= depth && ply > 0) {
            int s = te.score;
            if (s > 28000) s -= ply; else if (s < -28000) s += ply;
            if (te.flag == 1) return s;
            if (te.flag == 2 && s > alpha) alpha = s;
            else if (te.flag == 3 && s < beta) beta = s;
            if (alpha >= beta) return s;
        }
    }

    bool chk = inCheck(pos, pos.side);
    if (chk && ply < 22) depth++;

    if (depth <= 0) {
        return searchUseQ ? quiesce(pos, alpha, beta, 4) : (pos.side * evaluate(pos));
    }

    if (!chk && depth <= 3 && ply > 0 && abs(beta) < 25000) {
        int staticEval = pos.side * evaluate(pos);
        if (staticEval - 95 * depth >= beta) return staticEval;
    }

    if (allowNull && !chk && depth >= 3 && ply > 0 && hasNonPawnMaterial(pos, pos.side)) {
        int8_t savedEp = pos.epSq;
        uint64_t savedHash = pos.hash;
        pos.hash ^= zEp[pos.epSq < 0 ? 64 : pos.epSq] ^ zEp[64] ^ zSide;
        pos.epSq = -1;
        pos.side = -pos.side;
        int sc = -negamax(pos, depth - 3, -beta, -beta + 1, ply + 1, false);
        pos.side = -pos.side;
        pos.epSq = savedEp;
        pos.hash = savedHash;
        if (searchAbort) return 0;
        if (sc >= beta) return beta;
    }

    Move moves[256];
    int n = genMoves(pos, moves, false);
    if (n == 0) return chk ? (-29000 + ply) : 0;

    scoreMoves(pos, moves, n, ply, ttF, ttT);

    Move bestM = moves[0];
    int bestSc = -32000;
    int sideIdx = (pos.side == 1) ? 0 : 1;

    for (int i = 0; i < n; ++i) {
        pickNext(moves, n, i);
        Undo u;
        makeMove(pos, moves[i], u);

        int sc;
        if (i >= 4 && depth >= 3 && !chk && !(moves[i].flags & (FL_CAP | FL_PROMO))) {
            sc = -negamax(pos, depth - 2, -alpha - 1, -alpha, ply + 1, true);
            if (!searchAbort && sc > alpha)
                sc = -negamax(pos, depth - 1, -beta, -alpha, ply + 1, true);
        } else {
            sc = -negamax(pos, depth - 1, -beta, -alpha, ply + 1, true);
        }

        unmakeMove(pos, moves[i], u);
        if (searchAbort) return 0;

        if (sc > bestSc) { bestSc = sc; bestM = moves[i]; }
        if (sc > alpha) {
            alpha = sc;
            if (alpha >= beta) {
                if (!(moves[i].flags & FL_CAP) && ply < 32) {
                    killers[ply][1] = killers[ply][0];
                    killers[ply][0] = moves[i];
                    historyTbl[sideIdx][moves[i].from][moves[i].to] += depth * depth;
                }
                break;
            }
        }
    }

    te.key = pos.hash;
    int storeSc = bestSc;
    if (storeSc > 28000) storeSc += ply; else if (storeSc < -28000) storeSc -= ply;
    te.score = (int16_t)storeSc;
    te.depth = (int8_t)depth;
    te.flag  = (bestSc <= origAlpha) ? 3 : ((bestSc >= beta) ? 2 : 1);
    te.bestFrom  = bestM.from;
    te.bestTo    = bestM.to;
    te.bestPromo = bestM.promo;
    return bestSc;
}

static bool findBestMove(Position pos, int maxDepth, int maxNodes, bool useQ, int noise,
                         Move& outMove, int& outEvalWhite, DepthCallback onDepth = nullptr, int maxSec = 0) {
    Move moves[256];
    int n = genMoves(pos, moves, false);
    if (n == 0) return false;

    memset(killers, 0, sizeof(killers));
    memset(historyTbl, 0, sizeof(historyTbl));
    searchNodes = 0;
    searchMaxNodes = maxNodes;
    searchDeadline = (maxSec > 0) ? (time(NULL) + maxSec) : 0;
    searchAbort = false;
    searchUseQ = useQ;
    searchDepthReached = 1;
    searchPath[0] = pos.hash;
    gSearchCursorLastNodes = 0;

    Move bestOverall = moves[0];
    int bestScore = -32000;

    for (int d = 1; d <= maxDepth; ++d) {
        TTEntry& te = tt[pos.hash & TT_MASK];
        scoreMoves(pos, moves, n, 0, (te.key == pos.hash) ? te.bestFrom : 255, (te.key == pos.hash) ? te.bestTo : 255);

        int alpha = -32000, beta = 32000;
        if (d >= 4 && abs(bestScore) < 25000) {
            alpha = bestScore - 55;
            beta  = bestScore + 55;
        }

        bool reSearch = true;
        Move iterBest = moves[0];
        int iterBestSc = -32000;

        while (reSearch) {
            reSearch = false;
            iterBestSc = -32000;
            int curAlpha = alpha;

            for (int i = 0; i < n; ++i) {
                pickNext(moves, n, i);
                Undo u;
                makeMove(pos, moves[i], u);
                int sc = -negamax(pos, d - 1, -beta, -curAlpha, 1, true);
                unmakeMove(pos, moves[i], u);
                if (searchAbort && d > 1) break;

                if (noise > 0 && d == maxDepth)
                    sc += (int)(nextRand64() % (uint64_t)(noise * 2 + 1)) - noise;

                if (sc > iterBestSc) { iterBestSc = sc; iterBest = moves[i]; }
                if (sc > curAlpha) curAlpha = sc;
                if (curAlpha >= beta) break;
            }
            if (searchAbort && d > 1) break;
            if (iterBestSc <= alpha && alpha > -32000) { alpha = -32000; reSearch = true; }
            else if (iterBestSc >= beta && beta < 32000) { beta = 32000; reSearch = true; }
        }

        if (searchAbort && d > 1) break;
        bestOverall = iterBest;
        bestScore = iterBestSc;
        searchDepthReached = d;

        TTEntry& rootTe = tt[pos.hash & TT_MASK];
        rootTe.key = pos.hash;
        rootTe.bestFrom = bestOverall.from;
        rootTe.bestTo = bestOverall.to;
        rootTe.bestPromo = bestOverall.promo;
        rootTe.flag = 1;

        if (onDepth) onDepth(d, bestOverall, bestScore * pos.side);
        if (bestScore > 28000 || bestScore < -28000) break;
    }

    searchDeadline = 0;
    outMove = bestOverall;
    outEvalWhite = bestScore * pos.side;
    return true;
}

static bool tryOpeningBook(Position& pos, int moveNum, Move& outMove) {
    if (moveNum > 2) return false;
    Move leg[256];
    int n = genMoves(pos, leg, false);
    auto pick = [&](uint8_t f, uint8_t t) -> bool {
        for (int i = 0; i < n; ++i)
            if (leg[i].from == f && leg[i].to == t) { outMove = leg[i]; return true; }
        return false;
    };
    if (moveNum == 1 && pos.side == 1) {
        static const uint8_t opts[4][2] = {{52,36}, {51,35}, {62,45}, {50,34}};
        int r = (int)(nextRand64() % 4);
        return pick(opts[r][0], opts[r][1]);
    }
    if (moveNum == 1 && pos.side == -1) {
        if (pos.sq[36] == 1) {
            static const uint8_t opts[4][2] = {{12,28}, {10,26}, {12,20}, {10,18}};
            int r = (int)(nextRand64() % 4);
            return pick(opts[r][0], opts[r][1]);
        }
        if (pos.sq[35] == 1) {
            static const uint8_t opts[2][2] = {{11,27}, {6,21}};
            int r = (int)(nextRand64() % 2);
            return pick(opts[r][0], opts[r][1]);
        }
    }
    if (moveNum == 2 && pos.side == 1 && pos.sq[36] == 1 && pos.sq[28] == -1) return pick(62, 45);
    if (moveNum == 2 && pos.side == -1 && pos.sq[36] == 1 && pos.sq[28] == -1 && pos.sq[45] == 2) return pick(1, 18);
    return false;
}

static void formatMove(const Position& pos, const Move& m, char* out) {
    if (m.flags & FL_CASTLE) {
        strcpy(out, ((m.to & 7) == 6) ? "O-O" : "O-O-O");
        return;
    }
    int pt = abs(pos.sq[m.from]);
    char f1 = 'a' + (m.from & 7), r1 = '8' - (m.from >> 3);
    char f2 = 'a' + (m.to & 7),   r2 = '8' - (m.to >> 3);
    char sep = (m.flags & (FL_CAP | FL_EP)) ? 'x' : '-';
    if (m.flags & FL_PROMO)
        snprintf(out, 16, "%c%c%c%c%c=%s", f1, r1, sep, f2, r2, PIECE_LTR[m.promo]);
    else
        snprintf(out, 16, "%s%c%c%c%c%c", PIECE_LTR[pt], f1, r1, sep, f2, r2);
}

// Standard Algebraic Notation (SAN) for PGN export
static void formatSAN(Position pos, const Move& m, char* out, int sz) {
    char tmp[12];
    int idx = 0;
    if (m.flags & FL_CASTLE) {
        strcpy(tmp, ((m.to & 7) == 6) ? "O-O" : "O-O-O");
        idx = (int)strlen(tmp);
    } else {
        int pt = abs(pos.sq[m.from]);
        bool isCap = (m.flags & (FL_CAP | FL_EP)) != 0;
        if (pt == 1) {
            if (isCap) tmp[idx++] = (char)('a' + (m.from & 7));
        } else {
            tmp[idx++] = PIECE_LTR[pt][0];
            if (pt >= 2 && pt <= 5) {
                Move leg[256];
                int n = genMoves(pos, leg, false);
                bool ambig = false, sameFile = false, sameRank = false;
                for (int i = 0; i < n; ++i) {
                    if (leg[i].to == m.to && leg[i].from != m.from && pos.sq[leg[i].from] == pos.sq[m.from]) {
                        ambig = true;
                        if ((leg[i].from & 7) == (m.from & 7)) sameFile = true;
                        if ((leg[i].from >> 3) == (m.from >> 3)) sameRank = true;
                    }
                }
                if (ambig) {
                    if (!sameFile) tmp[idx++] = (char)('a' + (m.from & 7));
                    else if (!sameRank) tmp[idx++] = (char)('8' - (m.from >> 3));
                    else {
                        tmp[idx++] = (char)('a' + (m.from & 7));
                        tmp[idx++] = (char)('8' - (m.from >> 3));
                    }
                }
            }
        }
        if (isCap) tmp[idx++] = 'x';
        tmp[idx++] = (char)('a' + (m.to & 7));
        tmp[idx++] = (char)('8' - (m.to >> 3));
        if (m.flags & FL_PROMO) {
            tmp[idx++] = '=';
            tmp[idx++] = PIECE_LTR[m.promo][0];
        }
        tmp[idx] = 0;
    }

    Undo u;
    makeMove(pos, m, u);
    if (inCheck(pos, pos.side)) {
        Move opp[256];
        int oppN = genMoves(pos, opp, false);
        if (idx < 10) tmp[idx++] = (oppN == 0) ? '#' : '+';
        tmp[idx] = 0;
    }
    unmakeMove(pos, m, u);
    snprintf(out, sz, "%s", tmp);
}

static void extractPV(Position pos, char* outBuf, int bufSz, int maxPlies = 5) {
    outBuf[0] = 0;
    for (int p = 0; p < maxPlies; ++p) {
        TTEntry& te = tt[pos.hash & TT_MASK];
        if (te.key != pos.hash || te.flag == 0) break;
        Move leg[256];
        int n = genMoves(pos, leg, false);
        int found = -1;
        for (int i = 0; i < n; ++i)
            if (leg[i].from == te.bestFrom && leg[i].to == te.bestTo) { found = i; break; }
        if (found < 0) break;
        char mt[16];
        formatMove(pos, leg[found], mt);
        if (p > 0 && (int)strlen(outBuf) + 1 < bufSz) strcat(outBuf, " ");
        if ((int)(strlen(outBuf) + strlen(mt)) < bufSz - 1) strcat(outBuf, mt);
        Undo u;
        makeMove(pos, leg[found], u);
    }
    if (outBuf[0] == 0) strcpy(outBuf, "--");
}

static void formatEval(int evalWhite, char* out, int sz) {
    if (evalWhite > 28000) {
        int m = std::max(1, (29000 - evalWhite + 1) / 2);
        snprintf(out, sz, "+M%d", m);
    } else if (evalWhite < -28000) {
        int m = std::max(1, (29000 + evalWhite + 1) / 2);
        snprintf(out, sz, "-M%d", m);
    } else {
        int tenths = abs(evalWhite) / 10;
        snprintf(out, sz, "%c%d.%d", (evalWhite >= 0) ? '+' : '-', tenths / 10, tenths % 10);
    }
}

static void buildTacticalTip(Position pos, const Move& m, int evalWhite, char* outTip) {
    int side = pos.side;
    int sideEval = evalWhite * side;
    int movedPt = abs(pos.sq[m.from]);
    int capPt = (m.flags & FL_EP) ? 1 : abs(pos.sq[m.to]);

    Undo u;
    makeMove(pos, m, u);
    Move opp[256];
    int oppN = genMoves(pos, opp, false);
    bool givesChk = inCheck(pos, pos.side);
    unmakeMove(pos, m, u);

    if (oppN == 0 && givesChk) { strcpy(outTip, "Mate in 1!"); return; }
    if (sideEval > 28000) {
        int mateN = std::max(1, (29000 - sideEval + 1) / 2);
        snprintf(outTip, 18, "Mate in %d!", mateN);
        return;
    }
    if (sideEval < -28000) {
        int mateN = std::max(1, (29000 + sideEval + 1) / 2);
        snprintf(outTip, 18, "Mated in %d", mateN);
        return;
    }
    if (m.flags & FL_PROMO)    { strcpy(outTip, "Promotes!"); return; }
    if (capPt == 5)            { strcpy(outTip, "Wins Queen"); return; }
    if (capPt == 4)            { strcpy(outTip, "Wins Rook"); return; }
    if (capPt == 3 || capPt == 2) { strcpy(outTip, "Wins Piece"); return; }
    if (givesChk)              { strcpy(outTip, "Check"); return; }
    if (m.flags & FL_CASTLE)   { strcpy(outTip, "King Safety"); return; }
    if (capPt == 1)            { strcpy(outTip, "Wins Pawn"); return; }
    int fr = m.from >> 3, tr = m.to >> 3, tc = m.to & 7;
    if ((movedPt == 2 || movedPt == 3) && ((side == 1 && fr == 7) || (side == -1 && fr == 0))) {
        strcpy(outTip, "Develops"); return;
    }
    if (tr >= 3 && tr <= 4 && tc >= 2 && tc <= 5) { strcpy(outTip, "Center"); return; }
    strcpy(outTip, "Solid");
}

// ============================================================================
// 12 VERIFIED TACTICS / PUZZLES & FULL 6-FIELD FEN IMPORT / EXPORT
// ============================================================================
struct Puzzle {
    const char* name;
    const char* fen;
    uint8_t solFrom, solTo;
};

static const Puzzle PUZZLES[12] = {
    {"Back Rank Mate",  "6k1/5ppp/8/8/8/8/5PPP/3R2K1 w - - 0 1",                        59,  3},
    {"Smothered Mate",  "6rk/6pp/7N/8/8/8/5PPP/6K1 w - - 0 1",                          23, 13},
    {"Scholars Mate",   "r1bqk2r/pppp1ppp/2n2n2/2b1p2Q/2B1P3/8/PPPP1PPP/RNB1K1NR w KQkq - 0 1", 31, 13},
    {"Rook Battery",    "5k2/8/5K2/8/8/8/R7/7R w - - 0 1",                              48,  0},
    {"Pawn Promo Mate", "7k/4P1pp/8/8/8/8/6PP/6K1 w - - 0 1",                           12,  4},
    {"Arabian Mate",    "7k/8/5N2/8/8/8/6PP/R5K1 w - - 0 1",                            56,  0},
    {"Bishop+Q Mate",   "6k1/5ppp/8/8/8/2B5/5PPP/6QK w - - 0 1",                        62, 14},
    {"Royal Fork",      "4k3/8/8/3q4/8/2N5/8/4K3 w - - 0 1",                            42, 27},
    {"Corridor Mate",   "5k2/5ppp/8/8/8/8/5PPP/4Q1K1 w - - 0 1",                        60,  4},
    {"Epaulette Mate",  "3rkr2/8/8/8/8/8/4Q3/4K3 w - - 0 1",                            52, 20},
    {"Bishop Mate",     "6bk/6p1/6K1/8/8/2B5/8/8 w - - 0 1",                            42, 14},
    {"Queen Backrank",  "6k1/5ppp/8/8/8/8/2Q2PPP/3R2K1 w - - 0 1",                      50,  2}
};

static bool loadFEN(Position& pos, const char* fen, int* outFullMove = nullptr) {
    memset(pos.sq, 0, 64);
    pos.castling = 0; pos.epSq = -1; pos.halfMove = 0; pos.side = 1;
    int sq = 0;
    const char* p = fen;
    while (*p == ' ' || *p == '\t' || *p == '\r' || *p == '\n') p++;
    while (*p && *p != ' ' && sq < 64) {
        if (*p == '/') { p++; continue; }
        if (*p >= '1' && *p <= '8') { sq += (*p - '0'); p++; continue; }
        int8_t v = 0;
        switch (*p) {
            case 'P': v =  1; break; case 'N': v =  2; break; case 'B': v =  3; break;
            case 'R': v =  4; break; case 'Q': v =  5; break; case 'K': v =  6; break;
            case 'p': v = -1; break; case 'n': v = -2; break; case 'b': v = -3; break;
            case 'r': v = -4; break; case 'q': v = -5; break; case 'k': v = -6; break;
            default: return false;
        }
        pos.sq[sq++] = v;
        p++;
    }
    if (sq != 64) return false;
    while (*p == ' ') p++;
    if (*p == 'b' || *p == 'B') pos.side = -1;
    else pos.side = 1;
    while (*p && *p != ' ') p++;
    while (*p == ' ') p++;
    while (*p && *p != ' ') {
        if (*p == 'K') pos.castling |= 1;
        else if (*p == 'Q') pos.castling |= 2;
        else if (*p == 'k') pos.castling |= 4;
        else if (*p == 'q') pos.castling |= 8;
        p++;
    }
    while (*p == ' ') p++;
    if (*p >= 'a' && *p <= 'h' && p[1] >= '1' && p[1] <= '8') {
        int fc = *p - 'a';
        int fr = '8' - p[1];
        pos.epSq = (int8_t)((fr << 3) | fc);
    }
    while (*p && *p != ' ') p++;
    while (*p == ' ') p++;
    if (*p >= '0' && *p <= '9') {
        pos.halfMove = (uint8_t)std::min(255, atoi(p));
        while (*p && *p != ' ') p++;
    }
    while (*p == ' ') p++;
    if (outFullMove) {
        int fm = (*p >= '0' && *p <= '9') ? atoi(p) : 1;
        *outFullMove = std::max(1, fm);
    }
    pos.hash = computeHash(pos);
    return true;
}

static void buildFEN(const Position& pos, int fullMove, char* out, int sz) {
    static const char W_CHR[7] = {' ', 'P', 'N', 'B', 'R', 'Q', 'K'};
    static const char B_CHR[7] = {' ', 'p', 'n', 'b', 'r', 'q', 'k'};
    char board[80];
    int idx = 0;

    for (int r = 0; r < 8; ++r) {
        int empty = 0;
        for (int c = 0; c < 8; ++c) {
            int p = pos.sq[(r << 3) | c];
            if (p == 0) {
                empty++;
            } else {
                if (empty > 0) { board[idx++] = (char)('0' + empty); empty = 0; }
                board[idx++] = (p > 0) ? W_CHR[p] : B_CHR[-p];
            }
        }
        if (empty > 0) board[idx++] = (char)('0' + empty);
        if (r < 7) board[idx++] = '/';
    }
    board[idx] = 0;

    char cast[5];
    int ci = 0;
    if (pos.castling & 1) cast[ci++] = 'K';
    if (pos.castling & 2) cast[ci++] = 'Q';
    if (pos.castling & 4) cast[ci++] = 'k';
    if (pos.castling & 8) cast[ci++] = 'q';
    if (ci == 0) cast[ci++] = '-';
    cast[ci] = 0;

    char ep[3] = "-";
    if (pos.epSq >= 0 && pos.epSq < 64) {
        ep[0] = (char)('a' + (pos.epSq & 7));
        ep[1] = (char)('8' - (pos.epSq >> 3));
        ep[2] = 0;
    }

    snprintf(out, sz, "%s %c %s %s %d %d",
             board, (pos.side == 1) ? 'w' : 'b', cast, ep, (int)pos.halfMove, fullMove);
}

// ============================================================================
// PERSISTENT STATS, 3 SAVE SLOTS, PGN LOG & GAME STATE
// ============================================================================
enum GameMode { MODE_AI = 0, MODE_2P = 1, MODE_TACTICS = 2, MODE_ENGINE = 3 };

struct StatsData {
    uint32_t magic;
    int wins, losses, draws;
    int curStreak, bestStreak;
    int peakElo;
    int puzzlesSolved;
    int totalMoves, totalAccSum;
};

static StatsData gStats = {0x53544154, 0, 0, 0, 0, 0, 1000, 0, 0, 0};

static const int MAX_LOG_MOVES = 240;
static char gMoveLog[MAX_LOG_MOVES][12];
static int gMoveLogN = 0;
static bool gStartedFromFEN = false;
static char gStartFEN[128] = "";

struct Snapshot {
    Position pos;
    int moveNum;
    bool hasLast;
    Move lastMove;
    char lastTxt[16];
    int evalWhite;
    int timeMs[2];
    int repN;
    int moveLogN;
};

static Position gPos;
static Snapshot gHist[120];
static int gHistN = 0;

static int gScreen = 0;      // 0=Menu, 1=Game, 2=Analysis, 3=Stats
static int gMenuIdx = 0;     // 0..10
static int gMode = MODE_AI;
static int gPlayModeSel = MODE_AI;
static int gPlayerColor = 1;
static int gViewFlip = 0;
static int gLevelIdx = 3;
static int gTimeIdx = 0;
static int gThemeIdx = 0;
static int gPuzzleIdx = 0;
static bool gPuzzleSolvedFlag = false;

static int gSaveSlot = 0; // 0..2 -> Slot 1..3
static bool gSlotExists[3] = {false, false, false};
static bool gHasFenFile = false;

static int gPlayerElo = 1000;
static int gLastEloDelta = 0;
static bool gEloUpdated = false;

static int gTimeMs[2] = {0, 0};
static int gIncMs = 0;

static int gCurR = 6, gCurC = 4;
static int gSelSq = -1;
static Move gLegal[256];
static int gLegalN = 0;
static bool gHasLast = false;
static Move gLastMove;
static char gLastTxt[16] = "--";
static bool gHasHint = false;
static Move gHintMove;
static char gHintTxt[16] = "";
static char gHintTip[18] = "";
static char gPVTxt[48] = "--";
static int gMoveNum = 1;
static int gEvalWhite = 0;
static bool gGameOver = false;
static bool gInCheck = false;
static char gStatus[24] = "White";

static char gAccTag[14] = "";
static uint16_t gAccCol = 0;
static int gAccMoves = 0;
static int gAccSum = 0;
static int gCntBest = 0, gCntGood = 0, gCntInacc = 0, gCntBlunder = 0;

static bool gPromoOpen = false;
static Move gPromoBase;
static int gPromoIdx = 0;
static const uint8_t PROMO_OPTS[4] = {5, 4, 3, 2};

static void renderGame(int hideSq = -1, bool blitNow = true);
static void renderAnalysis(bool searching = false);
static void renderStats();
static void refreshStatus();
static void runHint(int depth = 5, int nodes = 75000);
static void waitActionRelease();

static void getSlotFilename(int slot, char* out, int sz) {
    snprintf(out, sz, "chess_slot%d.tns", slot + 1);
}

static void refreshFileFlags() {
    for (int i = 0; i < 3; ++i) {
        char fn[32];
        getSlotFilename(i, fn, sizeof(fn));
        FILE* f = fopen(fn, "rb");
        gSlotExists[i] = (f != nullptr);
        if (f) fclose(f);
    }
    FILE* ff = fopen("chess_fen.txt.tns", "rb");
    gHasFenFile = (ff != nullptr);
    if (ff) fclose(ff);
}

static bool exportFENFile() {
    char fen[128];
    buildFEN(gPos, gMoveNum, fen, sizeof(fen));
    FILE* f = fopen("chess_fen.txt.tns", "wb");
    if (!f) return false;
    fprintf(f, "%s\n", fen);
    fclose(f);
    gHasFenFile = true;
    return true;
}

static bool importFENFile() {
    FILE* f = fopen("chess_fen.txt.tns", "rb");
    if (!f) return false;
    char buf[160];
    if (!fgets(buf, sizeof(buf), f)) { fclose(f); return false; }
    fclose(f);

    Position tmp;
    int fm = 1;
    if (!loadFEN(tmp, buf, &fm)) return false;

    gMode = MODE_ENGINE;
    gPos = tmp;
    gMoveNum = fm;
    gStartedFromFEN = true;
    buildFEN(gPos, gMoveNum, gStartFEN, sizeof(gStartFEN));
    memset(tt, 0, sizeof(tt));
    gViewFlip = 0;
    gHistN = 0; gRepN = 0; gRepHashes[gRepN++] = gPos.hash;
    gMoveLogN = 0;
    gCurR = (gPos.side == 1) ? 6 : 1; gCurC = 4;
    gSelSq = -1; gHasLast = false; strcpy(gLastTxt, "--");
    gHasHint = false; gHintTxt[0] = 0; gHintTip[0] = 0; strcpy(gPVTxt, "--");
    gEvalWhite = 0; gGameOver = false; gPromoOpen = false;
    gEloUpdated = false; gLastEloDelta = 0;
    gAccTag[0] = 0; gAccMoves = 0; gAccSum = 0;
    gCntBest = gCntGood = gCntInacc = gCntBlunder = 0;
    gScreen = 1;
    refreshStatus();
    return true;
}

static bool exportPGNFile() {
    FILE* f = fopen("chess_game.pgn.tns", "wb");
    if (!f) return false;

    const char* res = "*";
    if (gGameOver) {
        if (gLegalN == 0 && gInCheck) res = (gPos.side == 1) ? "0-1" : "1-0";
        else if (strstr(gStatus, "Time! Black")) res = "0-1";
        else if (strstr(gStatus, "Time! White")) res = "1-0";
        else if (strstr(gStatus, "You Win")) res = (gPlayerColor == 1) ? "1-0" : "0-1";
        else res = "1/2-1/2";
    }

    char wName[24], bName[24];
    if (gMode == MODE_AI) {
        if (gPlayerColor == 1) {
            strcpy(wName, "You");
            snprintf(bName, sizeof(bName), "Bot %d", LEVELS[gLevelIdx].elo);
        } else {
            snprintf(wName, sizeof(wName), "Bot %d", LEVELS[gLevelIdx].elo);
            strcpy(bName, "You");
        }
    } else if (gMode == MODE_2P) {
        strcpy(wName, "White");
        strcpy(bName, "Black");
    } else {
        strcpy(wName, "Analysis W");
        strcpy(bName, "Analysis B");
    }

    fprintf(f, "[Event \"chess.com Nspire\"]\n");
    fprintf(f, "[Site \"TI-Nspire CX II\"]\n");
    fprintf(f, "[White \"%s\"]\n", wName);
    fprintf(f, "[Black \"%s\"]\n", bName);
    fprintf(f, "[Result \"%s\"]\n", res);
    if (gStartedFromFEN && gStartFEN[0]) {
        fprintf(f, "[SetUp \"1\"]\n");
        fprintf(f, "[FEN \"%s\"]\n", gStartFEN);
    }
    fprintf(f, "\n");

    for (int i = 0; i < gMoveLogN; ++i) {
        if ((i & 1) == 0) fprintf(f, "%d. %s ", (i / 2) + 1, gMoveLog[i]);
        else fprintf(f, "%s ", gMoveLog[i]);
        if ((i % 10) == 9) fprintf(f, "\n");
    }
    fprintf(f, "%s\n", res);
    fclose(f);
    return true;
}

static inline bool isBoardFlipped() {
    if (gMode != MODE_AI) return gViewFlip != 0;
    return (gPlayerColor == -1) ^ (gViewFlip != 0);
}

static int getDirKey() {
    if (isKeyPressed(KEY_NSPIRE_UP))    return 1;
    if (isKeyPressed(KEY_NSPIRE_DOWN))  return 2;
    if (isKeyPressed(KEY_NSPIRE_LEFT))  return 3;
    if (isKeyPressed(KEY_NSPIRE_RIGHT)) return 4;
    return 0;
}

static void pollSearchCursor() {
    if (gScreen != 1 || gPromoOpen) return;

    int curDir = getDirKey();
    if (curDir == 0) {
        gSearchCursorLastDir = 0;
        return;
    }
    bool fire = false;
    if (curDir != gSearchCursorLastDir) {
        gSearchCursorLastDir = curDir;
        gSearchCursorLastNodes = searchNodes;
        fire = true;
    } else if (searchNodes - gSearchCursorLastNodes >= 8000) {
        gSearchCursorLastNodes = searchNodes;
        fire = true;
    }
    if (fire) {
        int dir = isBoardFlipped() ? -1 : 1;
        if (curDir == 1) gCurR = std::max(0, std::min(7, gCurR - dir));
        else if (curDir == 2) gCurR = std::max(0, std::min(7, gCurR + dir));
        else if (curDir == 3) gCurC = std::max(0, std::min(7, gCurC - dir));
        else if (curDir == 4) gCurC = std::max(0, std::min(7, gCurC + dir));
        renderGame();
    }
}

static void saveStats() {
    FILE* f = fopen("chess_stats.tns", "wb");
    if (f) { fwrite(&gStats, sizeof(gStats), 1, f); fclose(f); }
}

static void loadPersistentData() {
    FILE* f = fopen("chess_elo.dat.tns", "rb");
    if (f) {
        int v = 1000;
        if (fread(&v, sizeof(int), 1, f) == 1 && v >= 100 && v <= 3000) gPlayerElo = v;
        fclose(f);
    }
    FILE* st = fopen("chess_stats.tns", "rb");
    if (st) {
        StatsData tmp;
        if (fread(&tmp, sizeof(tmp), 1, st) == 1 && tmp.magic == 0x53544154) gStats = tmp;
        fclose(st);
    }
    if (gStats.peakElo < gPlayerElo) gStats.peakElo = gPlayerElo;
    refreshFileFlags();
}

static void savePlayerElo() {
    FILE* f = fopen("chess_elo.dat.tns", "wb");
    if (f) { fwrite(&gPlayerElo, sizeof(int), 1, f); fclose(f); }
}

struct SaveFileData {
    uint32_t magic;
    Position pos;
    int mode, playerColor, levelIdx, timeIdx, themeIdx;
    int timeMs[2], incMs, moveNum, evalWhite;
    bool hasLast;
    Move lastMove;
    char lastTxt[16];
    int accMoves, accSum, cntBest, cntGood, cntInacc, cntBlunder;
    bool startedFromFEN;
    char startFEN[128];
    int moveLogN;
    char moveLog[MAX_LOG_MOVES][12];
};

static bool saveGameSlot(int slot) {
    char fn[32];
    getSlotFilename(slot, fn, sizeof(fn));
    FILE* f = fopen(fn, "wb");
    if (!f) return false;
    SaveFileData d;
    d.magic = 0x43485335;
    d.pos = gPos; d.mode = gMode; d.playerColor = gPlayerColor;
    d.levelIdx = gLevelIdx; d.timeIdx = gTimeIdx; d.themeIdx = gThemeIdx;
    d.timeMs[0] = gTimeMs[0]; d.timeMs[1] = gTimeMs[1]; d.incMs = gIncMs;
    d.moveNum = gMoveNum; d.evalWhite = gEvalWhite;
    d.hasLast = gHasLast; d.lastMove = gLastMove;
    strcpy(d.lastTxt, gLastTxt);
    d.accMoves = gAccMoves; d.accSum = gAccSum;
    d.cntBest = gCntBest; d.cntGood = gCntGood;
    d.cntInacc = gCntInacc; d.cntBlunder = gCntBlunder;
    d.startedFromFEN = gStartedFromFEN;
    strcpy(d.startFEN, gStartFEN);
    d.moveLogN = gMoveLogN;
    memcpy(d.moveLog, gMoveLog, sizeof(gMoveLog));
    fwrite(&d, sizeof(d), 1, f);
    fclose(f);
    gSlotExists[slot] = true;
    return true;
}

static bool loadGameSlot(int slot) {
    char fn[32];
    getSlotFilename(slot, fn, sizeof(fn));
    FILE* f = fopen(fn, "rb");
    if (!f) return false;
    SaveFileData d;
    bool ok = (fread(&d, sizeof(d), 1, f) == 1 && d.magic == 0x43485335);
    fclose(f);
    if (!ok) return false;
    gPos = d.pos; gMode = d.mode; gPlayerColor = d.playerColor;
    gLevelIdx = d.levelIdx; gTimeIdx = d.timeIdx; gThemeIdx = d.themeIdx;
    gTimeMs[0] = d.timeMs[0]; gTimeMs[1] = d.timeMs[1]; gIncMs = d.incMs;
    gMoveNum = d.moveNum; gEvalWhite = d.evalWhite;
    gHasLast = d.hasLast; gLastMove = d.lastMove;
    strcpy(gLastTxt, d.lastTxt);
    gAccMoves = d.accMoves; gAccSum = d.accSum;
    gCntBest = d.cntBest; gCntGood = d.cntGood;
    gCntInacc = d.cntInacc; gCntBlunder = d.cntBlunder;
    gStartedFromFEN = d.startedFromFEN;
    strcpy(gStartFEN, d.startFEN);
    gMoveLogN = std::max(0, std::min(MAX_LOG_MOVES, d.moveLogN));
    memcpy(gMoveLog, d.moveLog, sizeof(gMoveLog));
    gHistN = 0; gRepN = 0; gRepHashes[gRepN++] = gPos.hash;
    gSelSq = -1; gHasHint = false; gPromoOpen = false; gEloUpdated = false;
    gAccTag[0] = 0; gHintTxt[0] = 0; gHintTip[0] = 0; strcpy(gPVTxt, "--");
    gScreen = 1;
    refreshStatus();
    return true;
}

static void recordGameResult(double score) {
    if (gEloUpdated || gMode != MODE_AI) return;
    gEloUpdated = true;

    int aiElo = LEVELS[gLevelIdx].elo;
    double expected = 1.0 / (1.0 + pow(10.0, (double)(aiElo - gPlayerElo) / 400.0));
    int delta = (int)round(32.0 * (score - expected));
    gPlayerElo = std::max(100, std::min(3000, gPlayerElo + delta));
    gLastEloDelta = delta;
    savePlayerElo();

    if (score > 0.75) {
        gStats.wins++;
        gStats.curStreak++;
        if (gStats.curStreak > gStats.bestStreak) gStats.bestStreak = gStats.curStreak;
    } else if (score < 0.25) {
        gStats.losses++;
        gStats.curStreak = 0;
    } else {
        gStats.draws++;
    }
    if (gPlayerElo > gStats.peakElo) gStats.peakElo = gPlayerElo;
    saveStats();
}

static bool isInsufficient(const Position& pos) {
    int minor = 0;
    for (int s = 0; s < 64; ++s) {
        int pt = abs(pos.sq[s]);
        if (pt == 1 || pt == 4 || pt == 5) return false;
        if (pt == 2 || pt == 3) minor++;
    }
    return minor <= 1;
}

static bool isThreefold() {
    int cnt = 0;
    for (int i = 0; i < gRepN; ++i) if (gRepHashes[i] == gPos.hash) cnt++;
    return cnt >= 3;
}

static void refreshStatus() {
    gInCheck = inCheck(gPos, gPos.side);
    gLegalN = genMoves(gPos, gLegal, false);
    if (gLegalN == 0) {
        gGameOver = true;
        if (gInCheck) {
            if (gMode == MODE_2P || gMode == MODE_ENGINE) {
                strcpy(gStatus, (gPos.side == 1) ? "Black Wins" : "White Wins");
            } else {
                bool playerWon = (gPos.side != gPlayerColor);
                strcpy(gStatus, playerWon ? "You Win!" : "Checkmate");
                recordGameResult(playerWon ? 1.0 : 0.0);
            }
        } else {
            strcpy(gStatus, "Stalemate");
            recordGameResult(0.5);
        }
    } else if (isInsufficient(gPos)) {
        gGameOver = true; strcpy(gStatus, "Draw"); recordGameResult(0.5);
    } else if (gPos.halfMove >= 100) {
        gGameOver = true; strcpy(gStatus, "50-Move Draw"); recordGameResult(0.5);
    } else if (isThreefold()) {
        gGameOver = true; strcpy(gStatus, "Repetition"); recordGameResult(0.5);
    } else {
        gGameOver = false;
        if (gMode == MODE_TACTICS) {
            snprintf(gStatus, sizeof(gStatus), "Puzzle %d/12", gPuzzleIdx + 1);
        } else if (gMode == MODE_ENGINE) {
            strcpy(gStatus, (gPos.side == 1) ? "White Move" : "Black Move");
        } else if (gMode == MODE_2P) {
            strcpy(gStatus, (gPos.side == 1) ? (gInCheck ? "Check! W" : "White")
                                             : (gInCheck ? "Check! B" : "Black"));
        } else if (gPos.side == gPlayerColor) {
            strcpy(gStatus, gInCheck ? "Check!" : "Your Move");
        } else {
            strcpy(gStatus, "Thinking...");
        }
    }
}

static void startPuzzle(int idx) {
    gMode = MODE_TACTICS;
    gPuzzleIdx = (idx + 12) % 12;
    gPuzzleSolvedFlag = false;
    loadFEN(gPos, PUZZLES[gPuzzleIdx].fen);
    gStartedFromFEN = true;
    strcpy(gStartFEN, PUZZLES[gPuzzleIdx].fen);
    memset(tt, 0, sizeof(tt));
    gPlayerColor = gPos.side;
    gViewFlip = 0;
    gHistN = 0; gRepN = 0; gRepHashes[gRepN++] = gPos.hash;
    gMoveLogN = 0;
    gCurR = (gPlayerColor == 1) ? 6 : 1; gCurC = 4;
    gSelSq = -1; gHasLast = false; strcpy(gLastTxt, "--");
    gHasHint = false; gHintTxt[0] = 0; gHintTip[0] = 0; strcpy(gPVTxt, "--");
    gMoveNum = 1; gEvalWhite = 0; gGameOver = false; gPromoOpen = false;
    gAccTag[0] = 0;
    gScreen = 1;
    refreshStatus();
}

static void startNewGame(int targetMode) {
    gMode = targetMode;
    if (gMode == MODE_TACTICS) { startPuzzle(0); return; }

    static const int8_t INIT[64] = {
        -4,-2,-3,-5,-6,-3,-2,-4,
        -1,-1,-1,-1,-1,-1,-1,-1,
         0, 0, 0, 0, 0, 0, 0, 0,
         0, 0, 0, 0, 0, 0, 0, 0,
         0, 0, 0, 0, 0, 0, 0, 0,
         0, 0, 0, 0, 0, 0, 0, 0,
         1, 1, 1, 1, 1, 1, 1, 1,
         4, 2, 3, 5, 6, 3, 2, 4
    };
    memcpy(gPos.sq, INIT, 64);
    gPos.side = 1; gPos.castling = 15; gPos.epSq = -1; gPos.halfMove = 0;
    gPos.hash = computeHash(gPos);
    gStartedFromFEN = false;
    gStartFEN[0] = 0;
    memset(tt, 0, sizeof(tt));

    gTimeMs[0] = gTimeMs[1] = TIME_CTRLS[gTimeIdx].baseSec * 1000;
    gIncMs = TIME_CTRLS[gTimeIdx].incSec * 1000;
    gViewFlip = 0;

    gHistN = 0; gRepN = 0; gRepHashes[gRepN++] = gPos.hash;
    gMoveLogN = 0;
    gCurR = (gPlayerColor == 1 || gMode != MODE_AI) ? 6 : 1;
    gCurC = 4;
    gSelSq = -1; gHasLast = false; strcpy(gLastTxt, "--");
    gHasHint = false; gHintTxt[0] = 0; gHintTip[0] = 0; strcpy(gPVTxt, "--");
    gMoveNum = 1; gEvalWhite = 0; gGameOver = false; gPromoOpen = false;
    gEloUpdated = false; gLastEloDelta = 0;
    gAccTag[0] = 0; gAccMoves = 0; gAccSum = 0;
    gCntBest = gCntGood = gCntInacc = gCntBlunder = 0;
    gScreen = 1;
    refreshStatus();
}

// ============================================================================
// SMOOTH PIECE ANIMATION (6-FRAME EASE-OUT, ~60ms)
// ============================================================================
static void animateMove(int fromSq, int toSq, int piece) {
    const int sqSz = 26, ox = 16, oy = 16;
    bool fl = isBoardFlipped();
    int fr = fromSq >> 3, fc = fromSq & 7;
    int tr = toSq >> 3,   tc = toSq & 7;
    int x0 = ox + (fl ? (7 - fc) : fc) * sqSz;
    int y0 = oy + (fl ? (7 - fr) : fr) * sqSz;
    int x1 = ox + (fl ? (7 - tc) : tc) * sqSz;
    int y1 = oy + (fl ? (7 - tr) : tr) * sqSz;

    renderGame(fromSq, false);
    memcpy(fbBg, fb, sizeof(fb));

    const int frames = 6;
    for (int f = 1; f <= frames; ++f) {
        float t = (float)f / (float)frames;
        float ease = 1.0f - (1.0f - t) * (1.0f - t);
        int cx = x0 + (int)((x1 - x0) * ease);
        int cy = y0 + (int)((y1 - y0) * ease);
        memcpy(fb, fbBg, sizeof(fb));
        drawPieceSprite(piece, cx, cy, sqSz);
        lcd_blit(fb, SCR_320x240_565);
        msleep(10);
    }
}

// ============================================================================
// RENDERING: POLISHED CHESS.COM MENU, STATS, BOARD & ANALYSIS
// ============================================================================
static void renderMenu() {
    Theme& th = THEMES[gThemeIdx];
    fillRect(0, 0, SCR_W, SCR_H, COL_BG);

    fillRoundRect(14, 5, 292, 26, 13, COL_CARD);
    drawRoundRect(14, 5, 292, 26, 13, COL_BORDER);

    fillCircle(29, 18, 10, rgb(40, 38, 35));
    drawCircleOutline(29, 18, 10, COL_GREEN);
    drawPieceSprite(6, 19, 8, 20);

    fillCircle(291, 18, 10, rgb(40, 38, 35));
    drawCircleOutline(291, 18, 10, COL_GREEN);
    drawPieceSprite(-2, 281, 8, 20);

    drawTextCentered(SCR_W / 2 - 26, 11, "chess.com", COL_GREEN, 2);

    char eloBuf[20];
    snprintf(eloBuf, sizeof(eloBuf), "%d Elo", gPlayerElo);
    fillRoundRect(202, 10, 70, 16, 8, rgb(56, 48, 26));
    drawRoundRect(202, 10, 70, 16, 8, rgb(224, 180, 56));
    drawTextCentered(237, 15, eloBuf, rgb(255, 218, 92), 1);

    const char* playLabels[3] = {"Play Bots", "Play 2-Player", "Play Puzzles"};
    const char* modeNames[3]  = {"Bots", "2-Player", "Puzzles"};
    const Level& lv = LEVELS[gLevelIdx];
    char rowTxt[11][38];
    strcpy(rowTxt[0], playLabels[gPlayModeSel]);
    strcpy(rowTxt[1], "Analysis");
    strcpy(rowTxt[2], "Stats");
    snprintf(rowTxt[3], 38, "Resume: < Slot %d%s >", gSaveSlot + 1, gSlotExists[gSaveSlot] ? "" : " Empty");
    strcpy(rowTxt[4], gHasFenFile ? "Load FEN (chess_fen.txt)" : "Load FEN (No File)");
    snprintf(rowTxt[5], 38, "Mode:  < %s >", modeNames[gPlayModeSel]);
    snprintf(rowTxt[6], 38, "Side:  < %s >", (gPlayerColor == 1) ? "White" : "Black");
    snprintf(rowTxt[7], 38, "Bot:  < %s %d >", lv.name, lv.elo);
    snprintf(rowTxt[8], 38, "Clock:  < %s >", TIME_CTRLS[gTimeIdx].name);
    snprintf(rowTxt[9], 38, "Board:  < %s >", th.name);
    strcpy(rowTxt[10], "Quit");

    int bw = 250, bh = 15, bx = (SCR_W - bw) / 2, sy = 36, gap = 17;
    for (int i = 0; i < 11; ++i) {
        int by = sy + i * gap;
        bool act = (gMenuIdx == i);
        bool dim = (i == 3 && !gSlotExists[gSaveSlot]) || (i == 4 && !gHasFenFile);
        uint16_t bg = (i == 0) ? (act ? COL_GREEN_H : COL_GREEN)
                    : (i == 1) ? (act ? rgb(56, 146, 206) : rgb(38, 96, 138))
                    : (i == 2) ? (act ? rgb(138, 92, 202) : rgb(78, 52, 118))
                    : (i == 3 || i == 4) ? (act ? rgb(82, 110, 142) : (dim ? rgb(42, 40, 38) : rgb(52, 66, 86)))
                    : (i == 10)? (act ? rgb(176, 62, 62)  : rgb(96, 40, 40))
                    : (act ? rgb(66, 62, 58) : COL_CARD);
        uint16_t bd = act ? rgb(245, 245, 240) : COL_BORDER;

        fillRoundRect(bx, by, bw, bh, 7, bg);
        drawRoundRect(bx, by, bw, bh, 7, bd);
        if (act) fillCircle(bx + 9, by + bh / 2, 2, rgb(255, 255, 255));

        uint16_t tc = dim ? rgb(120, 116, 112) : rgb(250, 250, 248);
        drawTextCentered(SCR_W / 2, by + 4, rowTxt[i], tc, 1);
    }

    drawTextCentered(SCR_W / 2, SCR_H - 11, "Arrows: Navigate   |   Enter: Select", rgb(146, 142, 136), 1);
    lcd_blit(fb, SCR_320x240_565);
}

static void renderStats() {
    fillRect(0, 0, SCR_W, SCR_H, COL_BG);

    fillRoundRect(12, 8, 296, 24, 12, COL_CARD);
    drawRoundRect(12, 8, 296, 24, 12, COL_GREEN);
    drawTextCentered(SCR_W / 2, 16, "chess.com  |  Player Stats", rgb(245, 248, 240), 1);

    int totalGames = gStats.wins + gStats.losses + gStats.draws;
    int winPct = (totalGames > 0) ? (gStats.wins * 100 / totalGames) : 0;
    int avgAcc = (gStats.totalMoves > 0) ? (gStats.totalAccSum / gStats.totalMoves) : 100;

    char buf[52];

    fillRoundRect(14, 40, 292, 52, 10, COL_CARD);
    drawRoundRect(14, 40, 292, 52, 10, COL_BORDER);
    snprintf(buf, sizeof(buf), "Record:  %dW - %dL - %dD   (%d%% Win)", gStats.wins, gStats.losses, gStats.draws, winPct);
    drawText(26, 48, buf, rgb(248, 248, 244), 1);

    int barX = 26, barY = 66, barW = 268, barH = 14;
    fillRoundRect(barX, barY, barW, barH, 7, rgb(36, 34, 32));
    if (totalGames > 0) {
        int wW = (gStats.wins * barW) / totalGames;
        int dW = (gStats.draws * barW) / totalGames;
        if (wW > 0) fillRoundRect(barX, barY, wW, barH, 6, COL_GREEN);
        if (dW > 0) fillRect(barX + wW, barY, dW, barH, rgb(156, 152, 146));
        int lW = barW - wW - dW;
        if (lW > 0) fillRoundRect(barX + wW + dW, barY, lW, barH, 6, rgb(214, 72, 68));
    }
    drawRoundRect(barX, barY, barW, barH, 7, COL_BORDER);

    fillRoundRect(14, 100, 140, 52, 10, COL_CARD);
    drawRoundRect(14, 100, 140, 52, 10, COL_BORDER);
    drawText(24, 108, "Rating", rgb(166, 162, 156), 1);
    snprintf(buf, sizeof(buf), "%d", gPlayerElo);
    drawText(24, 120, buf, rgb(255, 214, 84), 2);
    snprintf(buf, sizeof(buf), "Peak: %d", gStats.peakElo);
    drawText(24, 140, buf, rgb(206, 202, 196), 1);

    fillRoundRect(166, 100, 140, 52, 10, COL_CARD);
    drawRoundRect(166, 100, 140, 52, 10, COL_BORDER);
    drawText(176, 108, "Win Streak", rgb(166, 162, 156), 1);
    snprintf(buf, sizeof(buf), "%d", gStats.curStreak);
    drawText(176, 120, buf, COL_GREEN_H, 2);
    snprintf(buf, sizeof(buf), "Best: %d", gStats.bestStreak);
    drawText(176, 140, buf, rgb(206, 202, 196), 1);

    fillRoundRect(14, 160, 292, 46, 10, COL_CARD);
    drawRoundRect(14, 160, 292, 46, 10, COL_BORDER);
    snprintf(buf, sizeof(buf), "Accuracy:  %d%%  (%d moves)", avgAcc, gStats.totalMoves);
    drawText(26, 170, buf, rgb(92, 202, 248), 1);
    snprintf(buf, sizeof(buf), "Puzzles Solved:  %d", gStats.puzzlesSolved);
    drawText(26, 186, buf, rgb(222, 188, 255), 1);

    drawTextCentered(SCR_W / 2, 218, "R: Reset Stats   |   Esc / M: Menu", rgb(146, 142, 136), 1);
    lcd_blit(fb, SCR_320x240_565);
}

static void renderGame(int hideSq, bool blitNow) {
    Theme& th = THEMES[gThemeIdx];
    fillRect(0, 0, SCR_W, SCR_H, COL_BG);

    const int sqSz = 26, boardPx = 208, ox = 16, oy = 16;
    bool fl = isBoardFlipped();

    int evalBarX = 4, evalBarW = 8;
    int clamped = std::max(-800, std::min(800, gEvalWhite));
    int whiteH = boardPx / 2 + (clamped * (boardPx / 2)) / 800;
    fillRoundRect(evalBarX, oy, evalBarW, boardPx, 4, rgb(48, 46, 44));
    if (!fl) {
        if (whiteH > 4) fillRoundRect(evalBarX, oy + boardPx - whiteH, evalBarW, whiteH, 4, rgb(244, 244, 238));
    } else {
        if (whiteH > 4) fillRoundRect(evalBarX, oy, evalBarW, whiteH, 4, rgb(244, 244, 238));
    }
    drawRoundRect(evalBarX, oy, evalBarW, boardPx, 4, COL_BORDER);

    uint8_t legalDst[64];
    memset(legalDst, 0, 64);
    if (gSelSq >= 0) {
        for (int i = 0; i < gLegalN; ++i)
            if (gLegal[i].from == gSelSq)
                legalDst[gLegal[i].to] = (gLegal[i].flags & (FL_CAP | FL_EP)) ? 2 : 1;
    }

    for (int r = 0; r < 8; ++r) {
        for (int c = 0; c < 8; ++c) {
            int s = (r << 3) | c;
            int vr = fl ? (7 - r) : r;
            int vc = fl ? (7 - c) : c;
            int x = ox + vc * sqSz, y = oy + vr * sqSz;
            bool isL = ((r + c) & 1) == 0;

            uint16_t col = isL ? th.light : th.dark;
            if (gHasLast && (gLastMove.from == s || gLastMove.to == s)) col = isL ? th.hlL : th.hlD;
            if (gSelSq == s) col = th.sel;
            if (gInCheck && gPos.sq[s] == gPos.side * 6) col = rgb(216, 58, 58);

            fillRect(x, y, sqSz, sqSz, col);
            if (legalDst[s] == 1) fillCircle(x + sqSz / 2, y + sqSz / 2, 4, th.dot);
            else if (legalDst[s] == 2) drawRect(x + 2, y + 2, sqSz - 4, sqSz - 4, rgb(220, 52, 52), 2);

            if (gPos.sq[s] != 0 && s != hideSq) drawPieceSprite(gPos.sq[s], x, y, sqSz);
        }
    }

    if (gHasHint) {
        int fr = gHintMove.from >> 3, fc = gHintMove.from & 7;
        int tr = gHintMove.to >> 3,   tc = gHintMove.to & 7;
        int x0 = ox + (fl ? (7 - fc) : fc) * sqSz + sqSz / 2;
        int y0 = oy + (fl ? (7 - fr) : fr) * sqSz + sqSz / 2;
        int x1 = ox + (fl ? (7 - tc) : tc) * sqSz + sqSz / 2;
        int y1 = oy + (fl ? (7 - tr) : tr) * sqSz + sqSz / 2;
        drawArrow(x0, y0, x1, y1, rgb(255, 204, 0));
    }

    drawRect(ox - 1, oy - 1, boardPx + 2, boardPx + 2, COL_BORDER, 1);

    for (int i = 0; i < 8; ++i) {
        char fStr[2] = {(char)('a' + (fl ? (7 - i) : i)), 0};
        char rStr[2] = {(char)('8' - (fl ? (7 - i) : i)), 0};
        drawText(ox + i * sqSz + 10, oy + boardPx + 4, fStr, rgb(146, 142, 136), 1);
        drawText(ox + boardPx + 4, oy + i * sqSz + 9, rStr, rgb(146, 142, 136), 1);
    }

    if (!gPromoOpen) {
        int cvr = fl ? (7 - gCurR) : gCurR;
        int cvc = fl ? (7 - gCurC) : gCurC;
        drawRect(ox + cvc * sqSz, oy + cvr * sqSz, sqSz, sqSz, rgb(0, 220, 255), 2);
    } else {
        int mw = 152, mh = 64;
        int mx = ox + (boardPx - mw) / 2, my = oy + (boardPx - mh) / 2;
        fillRoundRect(mx, my, mw, mh, 10, COL_CARD);
        drawRoundRect(mx, my, mw, mh, 10, COL_GREEN);
        drawTextCentered(mx + mw / 2, my + 7, "Promote", rgb(248, 250, 245), 1);
        for (int i = 0; i < 4; ++i) {
            int bx = mx + 10 + i * 34, by = my + 24;
            fillRoundRect(bx, by, 30, 30, 6, (i == gPromoIdx) ? COL_GREEN : rgb(46, 44, 40));
            drawRoundRect(bx, by, 30, 30, 6, (i == gPromoIdx) ? rgb(255, 255, 255) : COL_BORDER);
            drawPieceSprite(gPos.side * PROMO_OPTS[i], bx, by, 30);
        }
    }

    int sx = ox + boardPx + 14;
    int sw = SCR_W - sx - 4;
    char buf[28];

    fillRoundRect(sx - 2, 10, sw + 2, 92, 8, COL_CARD);
    drawRoundRect(sx - 2, 10, sw + 2, 92, 8, COL_BORDER);

    uint16_t stCol = gGameOver ? rgb(255, 206, 70)
                   : gInCheck  ? rgb(255, 96, 96)
                   : (gMode == MODE_ENGINE ? rgb(92, 202, 248)
                   : (gPos.side == gPlayerColor || gMode == MODE_2P ? COL_GREEN_H : rgb(180, 188, 204)));
    drawText(sx + 2, 16, gStatus, stCol, 1);

    int yOff = 29;
    if (gTimeIdx > 0 && (gMode == MODE_AI || gMode == MODE_2P)) {
        int ws = std::max(0, gTimeMs[0] / 1000), bs = std::max(0, gTimeMs[1] / 1000);
        snprintf(buf, sizeof(buf), "W %02d:%02d", ws / 60, ws % 60);
        drawText(sx + 2, yOff, buf, (ws < 30) ? rgb(255, 86, 86) : rgb(245, 245, 240), 1);
        snprintf(buf, sizeof(buf), "B %02d:%02d", bs / 60, bs % 60);
        drawText(sx + 2, yOff + 10, buf, (bs < 30) ? rgb(255, 86, 86) : rgb(180, 176, 170), 1);
        yOff += 22;
    } else if (gMode == MODE_AI) {
        snprintf(buf, sizeof(buf), "Bot %d", LEVELS[gLevelIdx].elo);
        drawText(sx + 2, yOff, buf, rgb(196, 192, 186), 1);
        if (gGameOver && gEloUpdated) snprintf(buf, sizeof(buf), "%d(%+d)", gPlayerElo, gLastEloDelta);
        else snprintf(buf, sizeof(buf), "You %d", gPlayerElo);
        drawText(sx + 2, yOff + 10, buf, rgb(255, 212, 78), 1);
        yOff += 22;
    }

    char evStr[12];
    formatEval(gEvalWhite, evStr, sizeof(evStr));
    int matDiff = getMaterialDiffWhite(gPos);
    if (matDiff != 0) snprintf(buf, sizeof(buf), "%s (%+d)", evStr, matDiff);
    else snprintf(buf, sizeof(buf), "Ev %s", evStr);
    drawText(sx + 2, yOff, buf, rgb(92, 202, 248), 1);
    snprintf(buf, sizeof(buf), "#%d %s", gMoveNum, gLastTxt);
    drawText(sx + 2, yOff + 10, buf, rgb(222, 218, 212), 1);

    if (gHasHint) {
        snprintf(buf, sizeof(buf), "%s", gHintTxt);
        drawText(sx + 2, yOff + 21, buf, rgb(255, 204, 0), 1);
        drawText(sx + 2, yOff + 31, gHintTip, rgb(255, 232, 120), 1);
    } else if (gAccTag[0]) {
        drawText(sx + 2, yOff + 22, gAccTag, gAccCol, 1);
    }

    fillRoundRect(sx - 2, 108, sw + 2, 114, 8, COL_CARD);
    drawRoundRect(sx - 2, 108, sw + 2, 114, 8, COL_BORDER);
    drawText(sx + 3, 114, "A: Analyze", rgb(92, 202, 248),  1);
    drawText(sx + 3, 127, "H: Hint",    rgb(255, 204, 0),   1);
    drawText(sx + 3, 140, "U: Undo",    rgb(166, 212, 255), 1);
    snprintf(buf, sizeof(buf), "S: Save S%d", gSaveSlot + 1);
    drawText(sx + 3, 153, buf,          COL_GREEN_H,        1);
    drawText(sx + 3, 166, "E: FEN",     rgb(222, 188, 255), 1);
    drawText(sx + 3, 179, "P: PGN",     rgb(222, 188, 255), 1);
    drawText(sx + 3, 192, "F: Flip",    rgb(176, 172, 166), 1);
    drawText(sx + 3, 205, "M: Menu",    rgb(176, 172, 166), 1);

    if (blitNow) lcd_blit(fb, SCR_320x240_565);
}

static void renderAnalysis(bool searching) {
    fillRect(0, 0, SCR_W, SCR_H, COL_BG);
    fillRoundRect(12, 8, 296, 24, 12, searching ? rgb(56, 46, 20) : COL_CARD);
    drawRoundRect(12, 8, 296, 24, 12, searching ? rgb(255, 204, 0) : COL_GREEN);
    drawTextCentered(SCR_W / 2, 16,
                     searching ? "Deep Analysis... (Esc to stop)" : "chess.com  |  Analysis",
                     searching ? rgb(255, 216, 78) : COL_GREEN_H, 1);

    char evStr[16];
    formatEval(gEvalWhite, evStr, sizeof(evStr));
    drawText(16, 38, evStr, rgb(255, 255, 255), 2);

    int bx = 110, by = 40, bw = 196, bh = 14;
    int clamped = std::max(-800, std::min(800, gEvalWhite));
    int wW = bw / 2 + (clamped * (bw / 2)) / 800;
    fillRoundRect(bx, by, bw, bh, 7, rgb(48, 46, 44));
    if (wW > 4) fillRoundRect(bx, by, wW, bh, 7, rgb(242, 242, 236));
    drawRoundRect(bx, by, bw, bh, 7, COL_BORDER);

    char buf[56];
    snprintf(buf, sizeof(buf), "Depth %d   |   Nodes %d   |   %s",
             searchDepthReached, searchNodes, (gPos.side == 1) ? "White" : "Black");
    drawText(16, 62, buf, rgb(186, 182, 176), 1);

    fillRoundRect(14, 76, 292, 50, 10, COL_CARD);
    drawRoundRect(14, 76, 292, 50, 10, COL_BORDER);
    snprintf(buf, sizeof(buf), "Best: %s   (%s)", gHasHint ? gHintTxt : "--", gHasHint ? gHintTip : "Press Enter");
    drawText(24, 84, buf, rgb(255, 204, 0), 1);
    drawText(24, 100, "Line:", rgb(156, 152, 146), 1);
    drawText(54, 100, gPVTxt, rgb(244, 244, 240), 1);

    fillRoundRect(14, 134, 292, 66, 10, COL_CARD);
    drawRoundRect(14, 134, 292, 66, 10, COL_BORDER);
    int avgAcc = (gAccMoves > 0) ? (gAccSum / gAccMoves) : 100;
    snprintf(buf, sizeof(buf), "Accuracy: %d%%   (%d moves)", avgAcc, gAccMoves);
    drawText(24, 142, buf, COL_GREEN_H, 1);
    snprintf(buf, sizeof(buf), "Best/Great: %d    Good: %d", gCntBest, gCntGood);
    drawText(24, 160, buf, rgb(216, 212, 206), 1);
    snprintf(buf, sizeof(buf), "Inaccuracy: %d    Blunder: %d", gCntInacc, gCntBlunder);
    drawText(24, 176, buf, rgb(255, 136, 92), 1);

    drawTextCentered(SCR_W / 2, 214,
                     searching ? "Returning to board when complete..."
                               : "Ent: Deep | B: Best | E: FEN | P: PGN | Esc: Back",
                     rgb(146, 142, 136), 1);
    lcd_blit(fb, SCR_320x240_565);
}

// ============================================================================
// LIVE DEEP ANALYSIS CALLBACK & GAMEPLAY ACTIONS
// ============================================================================
static void onDeepSearchDepth(int depth, const Move& bestM, int evalWhite) {
    (void)depth;
    gHintMove = bestM;
    gHasHint = true;
    gEvalWhite = evalWhite;
    formatMove(gPos, bestM, gHintTxt);
    buildTacticalTip(gPos, bestM, evalWhite, gHintTip);
    extractPV(gPos, gPVTxt, sizeof(gPVTxt), 5);
    renderAnalysis(true);
}

static void runDeepAnalysisAndReturn() {
    if (gGameOver) {
        gScreen = 1;
        renderGame();
        return;
    }
    renderAnalysis(true);
    Move hm;
    int evW = gEvalWhite;
    if (findBestMove(gPos, 10, 300000, true, 0, hm, evW, onDeepSearchDepth, 4)) {
        gHintMove = hm;
        gHasHint = true;
        gEvalWhite = evW;
        formatMove(gPos, hm, gHintTxt);
        buildTacticalTip(gPos, hm, evW, gHintTip);
        extractPV(gPos, gPVTxt, sizeof(gPVTxt), 5);
    }
    if (any_key_pressed()) waitActionRelease();
    refreshStatus();
    gScreen = 1;
    renderGame();
}

static void saveSnap() {
    if (gHistN >= 120) return;
    Snapshot& sn = gHist[gHistN++];
    sn.pos = gPos; sn.moveNum = gMoveNum; sn.hasLast = gHasLast;
    sn.lastMove = gLastMove; strcpy(sn.lastTxt, gLastTxt);
    sn.evalWhite = gEvalWhite;
    sn.timeMs[0] = gTimeMs[0]; sn.timeMs[1] = gTimeMs[1];
    sn.repN = gRepN;
    sn.moveLogN = gMoveLogN;
}

static void undoTurn() {
    if (gHistN == 0) return;
    Snapshot& sn = gHist[--gHistN];
    gPos = sn.pos; gMoveNum = sn.moveNum; gHasLast = sn.hasLast;
    gLastMove = sn.lastMove; strcpy(gLastTxt, sn.lastTxt);
    gEvalWhite = sn.evalWhite;
    gTimeMs[0] = sn.timeMs[0]; gTimeMs[1] = sn.timeMs[1];
    gRepN = std::max(1, sn.repN);
    gMoveLogN = std::max(0, sn.moveLogN);
    gSelSq = -1; gHasHint = false; gPromoOpen = false; gAccTag[0] = 0;
    refreshStatus();
    if (gMode == MODE_ENGINE && !gGameOver) runHint(5, 65000);
}

static void evaluatePlayerMove(const Move& played, const Move& engineBest, int evalBeforeW, int evalAfterW, int moverSide) {
    bool isExactBest = (played.from == engineBest.from && played.to == engineBest.to);
    int cpl = (evalBeforeW - evalAfterW) * moverSide;
    if (cpl < 0) cpl = 0;

    int score = isExactBest ? 100 : std::max(0, 100 - cpl / 4);
    gAccMoves++;
    gAccSum += score;
    gStats.totalMoves++;
    gStats.totalAccSum += score;

    if (isExactBest || cpl <= 15) { strcpy(gAccTag, "Best!");     gAccCol = COL_GREEN_H;      gCntBest++; }
    else if (cpl <= 45)           { strcpy(gAccTag, "Great!");    gAccCol = rgb(92, 202, 248); gCntBest++; }
    else if (cpl <= 90)           { strcpy(gAccTag, "Good");      gAccCol = rgb(162, 224, 136);gCntGood++; }
    else if (cpl <= 175)          { strcpy(gAccTag, "Inacc ?!");  gAccCol = rgb(255, 210, 70); gCntInacc++; }
    else if (cpl <= 310)          { strcpy(gAccTag, "Mistake ?"); gAccCol = rgb(255, 145, 60); gCntInacc++; }
    else                          { strcpy(gAccTag, "Blunder??"); gAccCol = rgb(255, 76, 76);  gCntBlunder++; }
}

static void runAITurn() {
    if (gGameOver || gMode != MODE_AI || gPos.side == gPlayerColor) return;
    strcpy(gStatus, "Thinking...");
    renderGame();

    time_t t0 = time(NULL);
    const Level& lv = LEVELS[gLevelIdx];
    Move aiMove;
    int evW = gEvalWhite;
    bool gotMove = false;

    if (gLevelIdx >= 2 && tryOpeningBook(gPos, gMoveNum, aiMove)) {
        gotMove = true;
    } else {
        gotMove = findBestMove(gPos, lv.maxDepth, lv.maxNodes, lv.useQ, lv.noise, aiMove, evW, nullptr, 5);
    }

    if (gotMove) {
        int elapsedMs = (int)(time(NULL) - t0) * 1000;
        int aiIdx = (gPos.side == 1) ? 0 : 1;
        if (gTimeIdx > 0) {
            gTimeMs[aiIdx] -= elapsedMs;
            if (gTimeMs[aiIdx] <= 0) {
                gTimeMs[aiIdx] = 0;
                gGameOver = true;
                strcpy(gStatus, "You Win!");
                recordGameResult(1.0);
                renderGame();
                return;
            }
            gTimeMs[aiIdx] += gIncMs;
        }

        if (gMoveLogN < MAX_LOG_MOVES) formatSAN(gPos, aiMove, gMoveLog[gMoveLogN++], 12);
        formatMove(gPos, aiMove, gLastTxt);
        int movingPiece = gPos.sq[aiMove.from];
        animateMove(aiMove.from, aiMove.to, movingPiece);

        Undo u;
        makeMove(gPos, aiMove, u);
        if (gRepN < 260) gRepHashes[gRepN++] = gPos.hash;
        gLastMove = aiMove; gHasLast = true; gEvalWhite = evW;
        extractPV(gPos, gPVTxt, sizeof(gPVTxt), 5);
        if (gPos.side == 1) gMoveNum++;
    }
    refreshStatus();
    renderGame();
}

static void commitPlayerMove(const Move& m) {
    if (gMode == MODE_TACTICS) {
        const Puzzle& pz = PUZZLES[gPuzzleIdx];
        Undo u;
        int movingPiece = gPos.sq[m.from];
        animateMove(m.from, m.to, movingPiece);
        makeMove(gPos, m, u);
        Move opp[256];
        bool isMate = (genMoves(gPos, opp, false) == 0 && inCheck(gPos, gPos.side));
        if ((m.from == pz.solFrom && m.to == pz.solTo) || isMate) {
            if (!gPuzzleSolvedFlag) {
                gPuzzleSolvedFlag = true;
                gStats.puzzlesSolved++;
                saveStats();
            }
            strcpy(gAccTag, "Solved!");
            gAccCol = COL_GREEN_H;
            gLastMove = m; gHasLast = true; gSelSq = -1; gHasHint = false;
            strcpy(gStatus, "N: Next");
            gGameOver = true;
            renderGame();
        } else {
            unmakeMove(gPos, m, u);
            strcpy(gAccTag, "Try Again");
            gAccCol = rgb(255, 96, 96);
            gSelSq = -1;
            renderGame();
        }
        return;
    }

    int moverSide = gPos.side;
    Move bestBefore = m;
    int evalBeforeW = gEvalWhite;

    if (gMode == MODE_AI || gMode == MODE_2P) {
        if (gHasHint) bestBefore = gHintMove;
        else findBestMove(gPos, 4, 24000, true, 0, bestBefore, evalBeforeW);
    }

    saveSnap();
    if (gMoveLogN < MAX_LOG_MOVES) formatSAN(gPos, m, gMoveLog[gMoveLogN++], 12);
    formatMove(gPos, m, gLastTxt);
    int movingPiece = gPos.sq[m.from];
    animateMove(m.from, m.to, movingPiece);

    Undo u;
    makeMove(gPos, m, u);
    if (gRepN < 260) gRepHashes[gRepN++] = gPos.hash;
    if (gTimeIdx > 0 && (gMode == MODE_AI || gMode == MODE_2P))
        gTimeMs[(moverSide == 1) ? 0 : 1] += gIncMs;

    gLastMove = m; gHasLast = true; gHasHint = false;
    gSelSq = -1; gPromoOpen = false;
    if (gPos.side == 1) gMoveNum++;

    if (gMode == MODE_ENGINE) {
        refreshStatus();
        renderGame();
        if (!gGameOver) runHint(5, 65000);
        return;
    }

    Move tmpM;
    int evalAfterW = evalBeforeW;
    if (findBestMove(gPos, 3, 18000, true, 0, tmpM, evalAfterW)) {
        evaluatePlayerMove(m, bestBefore, evalBeforeW, evalAfterW, moverSide);
        gEvalWhite = evalAfterW;
    }

    refreshStatus();
    renderGame();
    if (!gGameOver && gMode == MODE_AI) runAITurn();
}

static void runHint(int depth, int nodes) {
    if (gGameOver) return;
    if (gMode == MODE_TACTICS) {
        gHintMove.from = PUZZLES[gPuzzleIdx].solFrom;
        gHintMove.to   = PUZZLES[gPuzzleIdx].solTo;
        gHasHint = true;
        strcpy(gHintTxt, "Hint");
        strcpy(gHintTip, "Best Move");
        renderGame();
        return;
    }
    strcpy(gStatus, "Thinking...");
    if (gScreen == 1) renderGame();
    Move hm;
    int evW = gEvalWhite;
    if (findBestMove(gPos, depth, nodes, true, 0, hm, evW, nullptr, 3)) {
        gHintMove = hm;
        gHasHint = true;
        formatMove(gPos, hm, gHintTxt);
        buildTacticalTip(gPos, hm, evW, gHintTip);
        gEvalWhite = evW;
        extractPV(gPos, gPVTxt, sizeof(gPVTxt), 5);
    }
    refreshStatus();
    if (gScreen == 1) renderGame();
    else if (gScreen == 2) renderAnalysis(false);
}

static void waitActionRelease() {
    while (any_key_pressed()) msleep(15);
    msleep(40);
}

int main() {
    initThemes();
    initZobrist();
    loadPersistentData();
    if (!lcd_init(SCR_320x240_565)) return 1;

    renderMenu();
    bool running = true;
    int clockTickAccum = 0;
    int holdDir = 0;
    int holdTimer = 0;

    while (running) {
        int curDir = getDirKey();
        if (curDir == 0) { holdDir = 0; holdTimer = 0; }

        if (!any_key_pressed()) {
            msleep(20);
            if (gScreen == 1 && !gGameOver && gTimeIdx > 0 && (gMode == MODE_AI || gMode == MODE_2P)) {
                int idx = (gPos.side == 1) ? 0 : 1;
                gTimeMs[idx] -= 20;
                clockTickAccum += 20;
                if (gTimeMs[idx] <= 0) {
                    gTimeMs[idx] = 0;
                    gGameOver = true;
                    strcpy(gStatus, (idx == 0) ? "Time! Black" : "Time! White");
                    recordGameResult((idx == 0 && gPlayerColor == -1) || (idx == 1 && gPlayerColor == 1) ? 1.0 : 0.0);
                    renderGame();
                } else if (clockTickAccum >= 1000) {
                    clockTickAccum = 0;
                    renderGame();
                }
            }
            continue;
        }

        bool dirFire = false;
        if (curDir != 0) {
            if (curDir != holdDir) {
                holdDir = curDir; holdTimer = 0; dirFire = true;
            } else {
                msleep(20);
                holdTimer += 20;
                if (holdTimer >= 190) { holdTimer = 100; dirFire = true; }
            }
        }

        if (gScreen == 0) {
            if (dirFire) {
                if (curDir == 1) gMenuIdx = (gMenuIdx + 10) % 11;
                else if (curDir == 2) gMenuIdx = (gMenuIdx + 1) % 11;
                else {
                    int step = (curDir == 4) ? 1 : -1;
                    if (gMenuIdx == 3) gSaveSlot = (gSaveSlot + 3 + step) % 3;
                    else if (gMenuIdx == 5) gPlayModeSel = (gPlayModeSel + 3 + step) % 3;
                    else if (gMenuIdx == 6) gPlayerColor = -gPlayerColor;
                    else if (gMenuIdx == 7) gLevelIdx = (gLevelIdx + 7 + step) % 7;
                    else if (gMenuIdx == 8) gTimeIdx = (gTimeIdx + 5 + step) % 5;
                    else if (gMenuIdx == 9) gThemeIdx = (gThemeIdx + 3 + step) % 3;
                }
                renderMenu();
            } else if (isKeyPressed(KEY_NSPIRE_ENTER) || isKeyPressed(KEY_NSPIRE_CLICK)) {
                waitActionRelease();
                if (gMenuIdx == 0) {
                    startNewGame(gPlayModeSel); renderGame();
                    if (gMode == MODE_AI && gPlayerColor == -1) runAITurn();
                } else if (gMenuIdx == 1) {
                    startNewGame(MODE_ENGINE); renderGame();
                    runHint(5, 65000);
                } else if (gMenuIdx == 2) {
                    gScreen = 3; renderStats();
                } else if (gMenuIdx == 3 && gSlotExists[gSaveSlot]) {
                    if (loadGameSlot(gSaveSlot)) renderGame();
                } else if (gMenuIdx == 4 && gHasFenFile) {
                    if (importFENFile()) { renderGame(); runHint(5, 65000); }
                } else if (gMenuIdx == 5) { gPlayModeSel = (gPlayModeSel + 1) % 3; renderMenu(); }
                else if (gMenuIdx == 6) { gPlayerColor = -gPlayerColor; renderMenu(); }
                else if (gMenuIdx == 7) { gLevelIdx = (gLevelIdx + 1) % 7; renderMenu(); }
                else if (gMenuIdx == 8) { gTimeIdx = (gTimeIdx + 1) % 5; renderMenu(); }
                else if (gMenuIdx == 9) { gThemeIdx = (gThemeIdx + 1) % 3; renderMenu(); }
                else if (gMenuIdx == 10) { running = false; }
            } else if (isKeyPressed(KEY_NSPIRE_ESC)) {
                waitActionRelease(); running = false;
            }
        } else if (gScreen == 3) {
            if (isKeyPressed(KEY_NSPIRE_ESC) || isKeyPressed(KEY_NSPIRE_M)) {
                waitActionRelease(); gScreen = 0; renderMenu();
            } else if (isKeyPressed(KEY_NSPIRE_R)) {
                waitActionRelease();
                gStats = {0x53544154, 0, 0, 0, 0, 0, gPlayerElo, 0, 0, 0};
                saveStats();
                renderStats();
            }
        } else if (gScreen == 2) {
            if (isKeyPressed(KEY_NSPIRE_A) || isKeyPressed(KEY_NSPIRE_ESC)) {
                waitActionRelease(); gScreen = 1; renderGame();
            } else if (isKeyPressed(KEY_NSPIRE_ENTER) || isKeyPressed(KEY_NSPIRE_CLICK)) {
                waitActionRelease();
                runDeepAnalysisAndReturn();
            } else if (isKeyPressed(KEY_NSPIRE_B)) {
                waitActionRelease();
                if (gHasHint && !gGameOver) {
                    gScreen = 1;
                    commitPlayerMove(gHintMove);
                }
            } else if (isKeyPressed(KEY_NSPIRE_E)) {
                waitActionRelease();
                if (exportFENFile()) { strcpy(gAccTag, "FEN Saved"); gAccCol = COL_GREEN_H; gScreen = 1; renderGame(); }
            } else if (isKeyPressed(KEY_NSPIRE_P)) {
                waitActionRelease();
                if (exportPGNFile()) { strcpy(gAccTag, "PGN Saved"); gAccCol = COL_GREEN_H; gScreen = 1; renderGame(); }
            }
        } else {
            if (gPromoOpen) {
                if (dirFire && (curDir == 3 || curDir == 4)) {
                    gPromoIdx = (gPromoIdx + ((curDir == 4) ? 1 : 3)) % 4;
                    renderGame();
                } else if (isKeyPressed(KEY_NSPIRE_ENTER) || isKeyPressed(KEY_NSPIRE_CLICK)) {
                    waitActionRelease(); gPromoBase.promo = PROMO_OPTS[gPromoIdx]; commitPlayerMove(gPromoBase);
                } else if (isKeyPressed(KEY_NSPIRE_ESC)) {
                    gPromoOpen = false; renderGame(); waitActionRelease();
                }
            } else {
                int dir = isBoardFlipped() ? -1 : 1;
                if (dirFire) {
                    if (curDir == 1) gCurR = std::max(0, std::min(7, gCurR - dir));
                    else if (curDir == 2) gCurR = std::max(0, std::min(7, gCurR + dir));
                    else if (curDir == 3) gCurC = std::max(0, std::min(7, gCurC - dir));
                    else if (curDir == 4) gCurC = std::max(0, std::min(7, gCurC + dir));
                    renderGame();
                } else if (isKeyPressed(KEY_NSPIRE_ENTER) || isKeyPressed(KEY_NSPIRE_CLICK)) {
                    waitActionRelease();
                    int sq = (gCurR << 3) | gCurC;
                    bool canMove = !gGameOver && (gMode != MODE_AI || gPos.side == gPlayerColor);
                    if (canMove) {
                        bool moved = false;
                        if (gSelSq >= 0) {
                            for (int i = 0; i < gLegalN; ++i) {
                                if (gLegal[i].from == gSelSq && gLegal[i].to == sq) {
                                    if (gLegal[i].flags & FL_PROMO) {
                                        gPromoBase = gLegal[i]; gPromoIdx = 0; gPromoOpen = true; renderGame();
                                    } else commitPlayerMove(gLegal[i]);
                                    moved = true; break;
                                }
                            }
                        }
                        if (!moved) {
                            gSelSq = (gPos.sq[sq] * gPos.side > 0) ? sq : -1;
                            renderGame();
                        }
                    }
                } else if (isKeyPressed(KEY_NSPIRE_ESC)) { gSelSq = -1; renderGame(); waitActionRelease(); }
                else if (isKeyPressed(KEY_NSPIRE_U) || isKeyPressed(KEY_NSPIRE_DEL)) { waitActionRelease(); undoTurn(); renderGame(); }
                else if (isKeyPressed(KEY_NSPIRE_H)) { waitActionRelease(); runHint(5, 75000); }
                else if (isKeyPressed(KEY_NSPIRE_A)) { waitActionRelease(); gScreen = 2; renderAnalysis(false); }
                else if (isKeyPressed(KEY_NSPIRE_S)) {
                    waitActionRelease();
                    if (saveGameSlot(gSaveSlot)) {
                        snprintf(gAccTag, sizeof(gAccTag), "Saved S%d", gSaveSlot + 1);
                        gAccCol = COL_GREEN_H;
                        renderGame();
                    }
                } else if (isKeyPressed(KEY_NSPIRE_E)) {
                    waitActionRelease();
                    if (exportFENFile()) { strcpy(gAccTag, "FEN Saved"); gAccCol = COL_GREEN_H; renderGame(); }
                } else if (isKeyPressed(KEY_NSPIRE_P)) {
                    waitActionRelease();
                    if (exportPGNFile()) { strcpy(gAccTag, "PGN Saved"); gAccCol = COL_GREEN_H; renderGame(); }
                } else if (isKeyPressed(KEY_NSPIRE_F)) { gViewFlip ^= 1; renderGame(); waitActionRelease(); }
                else if (isKeyPressed(KEY_NSPIRE_T)) { gThemeIdx = (gThemeIdx + 1) % 3; renderGame(); waitActionRelease(); }
                else if (isKeyPressed(KEY_NSPIRE_N) && gMode == MODE_TACTICS) { waitActionRelease(); startPuzzle(gPuzzleIdx + 1); renderGame(); }
                else if (isKeyPressed(KEY_NSPIRE_R)) {
                    waitActionRelease(); startNewGame(gMode); renderGame();
                    if (gMode == MODE_AI && gPlayerColor == -1) runAITurn();
                    else if (gMode == MODE_ENGINE) runHint(5, 65000);
                } else if (isKeyPressed(KEY_NSPIRE_M)) {
                    waitActionRelease(); saveStats(); refreshFileFlags(); gScreen = 0; renderMenu();
                }
            }
        }
    }

    saveStats();
    lcd_init(SCR_TYPE_INVALID);
    return 0;
}
