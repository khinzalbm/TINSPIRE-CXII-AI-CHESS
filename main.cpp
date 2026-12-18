#include <libndls.h>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <cmath>
#include <algorithm>

// ============================================================================
// SCREEN & COLOR UTILITIES (320x240 RGB565)
// ============================================================================
static const int SCR_W = 320;
static const int SCR_H = 240;
static uint16_t fb[SCR_W * SCR_H];

static inline uint16_t rgb(int r, int g, int b) {
    return (uint16_t)(((r & 0xF8) << 8) | ((g & 0xFC) << 3) | ((b & 0xF8) >> 3));
}

static inline void putPx(int x, int y, uint16_t c) {
    if ((unsigned)x < SCR_W && (unsigned)y < SCR_H) fb[y * SCR_W + x] = c;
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

// ============================================================================
// COMPACT 5x7 BITMAP FONT (UPPERCASE, DIGITS, SYMBOLS)
// ============================================================================
static const uint8_t* getGlyph(char ch) {
    if (ch >= 'a' && ch <= 'z') ch -= 32;
    static const uint8_t G_SPACE[7] = {0,0,0,0,0,0,0};
    static const uint8_t G_A[7] = {0x0E,0x11,0x11,0x1F,0x11,0x11,0x11};
    static const uint8_t G_B[7] = {0x1E,0x11,0x11,0x1E,0x11,0x11,0x1E};
    static const uint8_t G_C[7] = {0x0E,0x11,0x10,0x10,0x10,0x11,0x0E};
    static const uint8_t G_D[7] = {0x1E,0x11,0x11,0x11,0x11,0x11,0x1E};
    static const uint8_t G_E[7] = {0x1F,0x10,0x10,0x1E,0x10,0x10,0x1F};
    static const uint8_t G_F[7] = {0x1F,0x10,0x10,0x1E,0x10,0x10,0x10};
    static const uint8_t G_G[7] = {0x0E,0x11,0x10,0x17,0x11,0x11,0x0F};
    static const uint8_t G_H[7] = {0x11,0x11,0x11,0x1F,0x11,0x11,0x11};
    static const uint8_t G_I[7] = {0x0E,0x04,0x04,0x04,0x04,0x04,0x0E};
    static const uint8_t G_J[7] = {0x07,0x02,0x02,0x02,0x12,0x12,0x0C};
    static const uint8_t G_K[7] = {0x11,0x12,0x14,0x18,0x14,0x12,0x11};
    static const uint8_t G_L[7] = {0x10,0x10,0x10,0x10,0x10,0x10,0x1F};
    static const uint8_t G_M[7] = {0x11,0x1B,0x15,0x15,0x11,0x11,0x11};
    static const uint8_t G_N[7] = {0x11,0x19,0x15,0x13,0x11,0x11,0x11};
    static const uint8_t G_O[7] = {0x0E,0x11,0x11,0x11,0x11,0x11,0x0E};
    static const uint8_t G_P[7] = {0x1E,0x11,0x11,0x1E,0x10,0x10,0x10};
    static const uint8_t G_Q[7] = {0x0E,0x11,0x11,0x11,0x15,0x12,0x0D};
    static const uint8_t G_R[7] = {0x1E,0x11,0x11,0x1E,0x14,0x12,0x11};
    static const uint8_t G_S[7] = {0x0F,0x10,0x10,0x0E,0x01,0x01,0x1E};
    static const uint8_t G_T[7] = {0x1F,0x04,0x04,0x04,0x04,0x04,0x04};
    static const uint8_t G_U[7] = {0x11,0x11,0x11,0x11,0x11,0x11,0x0E};
    static const uint8_t G_V[7] = {0x11,0x11,0x11,0x11,0x11,0x0A,0x04};
    static const uint8_t G_W[7] = {0x11,0x11,0x11,0x15,0x15,0x1B,0x11};
    static const uint8_t G_X[7] = {0x11,0x11,0x0A,0x04,0x0A,0x11,0x11};
    static const uint8_t G_Y[7] = {0x11,0x11,0x0A,0x04,0x04,0x04,0x04};
    static const uint8_t G_Z[7] = {0x1F,0x01,0x02,0x04,0x08,0x10,0x1F};
    static const uint8_t G_0[7] = {0x0E,0x11,0x13,0x15,0x19,0x11,0x0E};
    static const uint8_t G_1[7] = {0x04,0x0C,0x04,0x04,0x04,0x04,0x0E};
    static const uint8_t G_2[7] = {0x0E,0x11,0x01,0x06,0x08,0x10,0x1F};
    static const uint8_t G_3[7] = {0x1E,0x01,0x01,0x0E,0x01,0x01,0x1E};
    static const uint8_t G_4[7] = {0x02,0x06,0x0A,0x12,0x1F,0x02,0x02};
    static const uint8_t G_5[7] = {0x1F,0x10,0x1E,0x01,0x01,0x11,0x0E};
    static const uint8_t G_6[7] = {0x0E,0x10,0x1E,0x11,0x11,0x11,0x0E};
    static const uint8_t G_7[7] = {0x1F,0x01,0x02,0x04,0x08,0x08,0x08};
    static const uint8_t G_8[7] = {0x0E,0x11,0x11,0x0E,0x11,0x11,0x0E};
    static const uint8_t G_9[7] = {0x0E,0x11,0x11,0x0F,0x01,0x02,0x0C};
    static const uint8_t G_PLUS[7]  = {0x00,0x04,0x04,0x1F,0x04,0x04,0x00};
    static const uint8_t G_MINUS[7] = {0x00,0x00,0x00,0x1F,0x00,0x00,0x00};
    static const uint8_t G_COLON[7] = {0x00,0x04,0x04,0x00,0x04,0x04,0x00};
    static const uint8_t G_DOT[7]   = {0x00,0x00,0x00,0x00,0x00,0x0C,0x0C};
    static const uint8_t G_SLASH[7] = {0x01,0x02,0x02,0x04,0x08,0x08,0x10};
    static const uint8_t G_EQ[7]    = {0x00,0x00,0x1F,0x00,0x1F,0x00,0x00};
    static const uint8_t G_BANG[7]  = {0x04,0x04,0x04,0x04,0x04,0x00,0x04};
    static const uint8_t G_LT[7]    = {0x02,0x04,0x08,0x10,0x08,0x04,0x02};
    static const uint8_t G_GT[7]    = {0x08,0x04,0x02,0x01,0x02,0x04,0x08};
    static const uint8_t G_LP[7]    = {0x02,0x04,0x08,0x08,0x08,0x04,0x02};
    static const uint8_t G_RP[7]    = {0x08,0x04,0x02,0x02,0x02,0x04,0x08};
    static const uint8_t G_HASH[7]  = {0x0A,0x0A,0x1F,0x0A,0x1F,0x0A,0x0A};
    static const uint8_t G_PIPE[7]  = {0x04,0x04,0x04,0x04,0x04,0x04,0x04};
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
        case '0': return G_0; case '1': return G_1; case '2': return G_2;
        case '3': return G_3; case '4': return G_4; case '5': return G_5;
        case '6': return G_6; case '7': return G_7; case '8': return G_8;
        case '9': return G_9;
        case '+': return G_PLUS; case '-': return G_MINUS; case ':': return G_COLON;
        case '.': return G_DOT;  case '/': return G_SLASH; case '=': return G_EQ;
        case '!': return G_BANG; case '<': return G_LT;    case '>': return G_GT;
        case '(': return G_LP;   case ')': return G_RP;    case '#': return G_HASH;
        case '|': return G_PIPE; default:  return G_SPACE;
    }
}

static void drawText(int x, int y, const char* s, uint16_t c, int scale = 1) {
    int cx = x;
    while (*s) {
        const uint8_t* g = getGlyph(*s++);
        for (int r = 0; r < 7; ++r) {
            uint8_t row = g[r];
            for (int col = 0; col < 5; ++col) {
                if (row & (0x10 >> col)) {
                    fillRect(cx + col * scale, y + r * scale, scale, scale, c);
                }
            }
        }
        cx += 6 * scale;
    }
}

static void drawTextCentered(int cx, int y, const char* s, uint16_t c, int scale = 1) {
    int w = (int)strlen(s) * 6 * scale - scale;
    drawText(cx - w / 2, y, s, c, scale);
}

// ============================================================================
// 16x16 SHADED PIXEL-ART CHESS PIECE SPRITES
// '.'=transparent, '#'=outline, 'O'=fill, '+'=accent/highlight
// ============================================================================
static const char* SPRITE[7][16] = {
    {""},
    // 1: PAWN
    {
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
    // 2: KNIGHT
    {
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
    // 3: BISHOP
    {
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
    // 4: ROOK
    {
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
    // 5: QUEEN
    {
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
    // 6: KING
    {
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
    uint16_t cOut = isW ? rgb(22, 24, 30)   : rgb(235, 238, 246);
    uint16_t cFil = isW ? rgb(252, 250, 242): rgb(36, 38, 46);
    uint16_t cAcc = isW ? rgb(210, 206, 194): rgb(86, 92, 108);
    uint16_t cShd = rgb(18, 22, 18);

    int ox = x + (sqSz - 16) / 2;
    int oy = y + (sqSz - 16) / 2;

    // Subtle drop shadow
    for (int r = 0; r < 16; ++r) {
        const char* row = SPRITE[pt][r];
        for (int c = 0; c < 16; ++c) {
            if (row[c] != '.') putPx(ox + c + 1, oy + r + 1, cShd);
        }
    }
    // Main sprite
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
// THEMES & DIFFICULTY LEVELS
// ============================================================================
struct Theme {
    const char* name;
    uint16_t light, dark, hlL, hlD, sel, dot;
};

static Theme THEMES[3];
static void initThemes() {
    THEMES[0] = {"CLASSIC", rgb(238,238,210), rgb(118,150,86),  rgb(246,246,130), rgb(186,202,68), rgb(78,166,242), rgb(42,108,50)};
    THEMES[1] = {"WALNUT",  rgb(240,217,181), rgb(181,136,99),  rgb(247,236,122), rgb(218,195,75), rgb(92,162,235), rgb(110,74,46)};
    THEMES[2] = {"SLATE",   rgb(220,226,232), rgb(116,138,162), rgb(242,235,135), rgb(175,185,92), rgb(68,180,235), rgb(52,74,98)};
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
    {"NOVICE",       600,  1,   1500, false, 180},
    {"CASUAL",       900,  2,   5000, false,  75},
    {"CLUB",        1250,  3,  18000, false,  20},
    {"INTERMED.",   1550,  4,  45000, true,    0},
    {"ADVANCED",    1850,  5, 110000, true,    0},
    {"MASTER",      2150,  6, 260000, true,    0},
    {"GRANDMASTER", 2350,  8, 600000, true,    0}
};

// ============================================================================
// CHESS ENGINE CORE
// ============================================================================
static const int PIECE_VAL[7] = {0, 100, 320, 330, 500, 900, 20000};
static const char* PIECE_LTR[7] = {"", "", "N", "B", "R", "Q", "K"};

static const int PST[7][64] = {
    {0},
    { // Pawn
         0,  0,  0,  0,  0,  0,  0,  0,
        50, 50, 50, 50, 50, 50, 50, 50,
        10, 10, 20, 30, 30, 20, 10, 10,
         5,  5, 10, 25, 25, 10,  5,  5,
         0,  0,  0, 20, 20,  0,  0,  0,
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
    int8_t side;     // 1 = White, -1 = Black
    uint8_t castling;// bit0=WK, bit1=WQ, bit2=BK, bit3=BQ
    int8_t epSq;     // -1 or 0..63
    uint8_t halfMove;
    uint64_t hash;
};

// Zobrist Hashing & Transposition Table (65,536 entries ~1MB)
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
    for (int s = 0; s < 64; ++s) {
        if (pos.sq[s] != 0) h ^= zPiece[pos.sq[s] + 6][s];
    }
    h ^= zCastle[pos.castling & 15];
    h ^= zEp[pos.epSq < 0 ? 64 : pos.epSq];
    if (pos.side == -1) h ^= zSide;
    return h;
}

struct TTEntry {
    uint64_t key;
    int16_t score;
    int8_t depth;
    uint8_t flag; // 0=empty, 1=EXACT, 2=LOWER, 3=UPPER
    uint8_t bestFrom, bestTo, bestPromo;
};

static const int TT_SIZE = 1 << 16;
static const int TT_MASK = TT_SIZE - 1;
static TTEntry tt[TT_SIZE];

static bool isAttacked(const Position& pos, int s, int bySide) {
    int r = s >> 3, c = s & 7;
    // Pawn
    int pr = r + bySide;
    if (pr >= 0 && pr < 8) {
        if (c > 0 && pos.sq[(pr << 3) | (c - 1)] == bySide * 1) return true;
        if (c < 7 && pos.sq[(pr << 3) | (c + 1)] == bySide * 1) return true;
    }
    // Knight
    static const int kdr[8] = {-2,-2,-1,-1, 1, 1, 2, 2};
    static const int kdc[8] = {-1, 1,-2, 2,-2, 2,-1, 1};
    for (int i = 0; i < 8; ++i) {
        int nr = r + kdr[i], nc = c + kdc[i];
        if ((unsigned)nr < 8 && (unsigned)nc < 8 && pos.sq[(nr << 3) | nc] == bySide * 2) return true;
    }
    // King
    for (int dr = -1; dr <= 1; ++dr) {
        for (int dc = -1; dc <= 1; ++dc) {
            if (!dr && !dc) continue;
            int nr = r + dr, nc = c + dc;
            if ((unsigned)nr < 8 && (unsigned)nc < 8 && pos.sq[(nr << 3) | nc] == bySide * 6) return true;
        }
    }
    // Orthogonal (Rook/Queen)
    static const int odr[4] = {-1, 1, 0, 0}, odc[4] = {0, 0, -1, 1};
    for (int d = 0; d < 4; ++d) {
        int nr = r + odr[d], nc = c + odc[d];
        while ((unsigned)nr < 8 && (unsigned)nc < 8) {
            int p = pos.sq[(nr << 3) | nc];
            if (p) { if (p == bySide * 4 || p == bySide * 5) return true; break; }
            nr += odr[d]; nc += odc[d];
        }
    }
    // Diagonal (Bishop/Queen)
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
    for (int s = 0; s < 64; ++s) {
        if (pos.sq[s] == k) return isAttacked(pos, s, -side);
    }
    return true;
}

static void makeMove(Position& pos, const Move& m, Undo& u) {
    u.captured = pos.sq[m.to];
    u.epSq     = pos.epSq;
    u.castling = pos.castling;
    u.halfMove = pos.halfMove;
    u.hash     = pos.hash;

    int8_t moved = pos.sq[m.from];
    int color = (moved > 0) ? 1 : -1;

    pos.sq[m.from] = 0;
    pos.sq[m.to] = (m.flags & FL_PROMO) ? (int8_t)(color * m.promo) : moved;

    if (m.flags & FL_EP) {
        int capSq = (m.from & 56) | (m.to & 7);
        u.captured = pos.sq[capSq];
        pos.sq[capSq] = 0;
    } else if (m.flags & FL_CASTLE) {
        if (m.to == 62) { pos.sq[61] = pos.sq[63]; pos.sq[63] = 0; }
        else if (m.to == 58) { pos.sq[59] = pos.sq[56]; pos.sq[56] = 0; }
        else if (m.to == 6)  { pos.sq[5]  = pos.sq[7];  pos.sq[7]  = 0; }
        else if (m.to == 2)  { pos.sq[3]  = pos.sq[0];  pos.sq[0]  = 0; }
    }

    pos.castling &= CASTLE_MASK[m.from] & CASTLE_MASK[m.to];
    pos.epSq = -1;
    if (abs(moved) == 1 && abs((int)m.to - (int)m.from) == 16) {
        pos.epSq = (int8_t)((m.from + m.to) / 2);
    }
    pos.halfMove = (abs(moved) == 1 || (m.flags & (FL_CAP | FL_EP))) ? 0 : (pos.halfMove + 1);
    pos.side = -pos.side;
    pos.hash = computeHash(pos);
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
// EVALUATION & SEARCH (ITERATIVE DEEPENING + TT + NULL-MOVE + QUIESCENCE)
// ============================================================================
static int evaluate(const Position& pos) {
    int score = 0, wB = 0, bB = 0, queens = 0;
    for (int s = 0; s < 64; ++s) {
        int pt = abs(pos.sq[s]);
        if (pt == 5) queens++;
        else if (pt == 3) { if (pos.sq[s] > 0) wB++; else bB++; }
    }
    bool endgame = (queens == 0);
    for (int s = 0; s < 64; ++s) {
        int p = pos.sq[s];
        if (!p) continue;
        int pt = abs(p);
        int idx = (p > 0) ? s : ((7 - (s >> 3)) << 3) | (s & 7);
        int pstVal = (pt == 6 && endgame) ? PST_KING_END[idx] : PST[pt][idx];
        if (p > 0) score += PIECE_VAL[pt] + pstVal;
        else       score -= PIECE_VAL[pt] + pstVal;
    }
    if (wB >= 2) score += 30;
    if (bB >= 2) score -= 30;
    return score;
}

static int searchNodes, searchMaxNodes;
static bool searchAbort, searchUseQ;
static Move killers[32][2];

static void scoreMoves(const Position& pos, Move* m, int n, int ply, uint8_t ttF, uint8_t ttT) {
    for (int i = 0; i < n; ++i) {
        if (m[i].from == ttF && m[i].to == ttT) { m[i].score = 30000; continue; }
        int sc = 0;
        if (m[i].flags & FL_CAP) {
            int vic = (m[i].flags & FL_EP) ? 1 : abs(pos.sq[m[i].to]);
            int att = abs(pos.sq[m[i].from]);
            sc = 10000 + PIECE_VAL[vic] * 10 - PIECE_VAL[att];
        } else if (ply < 32) {
            if (killers[ply][0].from == m[i].from && killers[ply][0].to == m[i].to) sc = 8000;
            else if (killers[ply][1].from == m[i].from && killers[ply][1].to == m[i].to) sc = 7000;
        }
        if (m[i].flags & FL_PROMO) sc += 9000;
        if (m[i].flags & FL_CASTLE) sc += 500;
        m[i].score = (int16_t)sc;
    }
}

static void pickNext(Move* m, int n, int idx) {
    int best = idx;
    for (int i = idx + 1; i < n; ++i) if (m[i].score > m[best].score) best = i;
    if (best != idx) std::swap(m[idx], m[best]);
}

static int quiesce(Position& pos, int alpha, int beta, int qDepth) {
    if (++searchNodes >= searchMaxNodes) { searchAbort = true; return 0; }
    int standPat = pos.side * evaluate(pos);
    if (standPat >= beta) return beta;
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
    if ((++searchNodes & 2047) == 0) {
        if (searchNodes >= searchMaxNodes || isKeyPressed(KEY_NSPIRE_ESC)) {
            searchAbort = true;
            return 0;
        }
    }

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
    if (depth <= 0) {
        return searchUseQ ? quiesce(pos, alpha, beta, 3) : (pos.side * evaluate(pos));
    }

    // Null-Move Pruning
    if (allowNull && !chk && depth >= 3 && ply > 0 && hasNonPawnMaterial(pos, pos.side)) {
        int8_t savedEp = pos.epSq;
        uint64_t savedHash = pos.hash;
        pos.epSq = -1;
        pos.side = -pos.side;
        pos.hash = computeHash(pos);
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

    for (int i = 0; i < n; ++i) {
        pickNext(moves, n, i);
        Undo u;
        makeMove(pos, moves[i], u);
        int sc = -negamax(pos, depth - 1, -beta, -alpha, ply + 1, true);
        unmakeMove(pos, moves[i], u);
        if (searchAbort) return 0;

        if (sc > bestSc) {
            bestSc = sc;
            bestM = moves[i];
        }
        if (sc > alpha) {
            alpha = sc;
            if (alpha >= beta) {
                if (!(moves[i].flags & FL_CAP) && ply < 32) {
                    killers[ply][1] = killers[ply][0];
                    killers[ply][0] = moves[i];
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

static bool findBestMove(Position& pos, int maxDepth, int maxNodes, bool useQ, int noise, Move& outMove, int& outEvalWhite) {
    Move moves[256];
    int n = genMoves(pos, moves, false);
    if (n == 0) return false;

    memset(killers, 0, sizeof(killers));
    searchNodes = 0;
    searchMaxNodes = maxNodes;
    searchAbort = false;
    searchUseQ = useQ;

    Move bestOverall = moves[0];
    int bestScore = -32000;

    for (int d = 1; d <= maxDepth; ++d) {
        TTEntry& te = tt[pos.hash & TT_MASK];
        scoreMoves(pos, moves, n, 0, (te.key == pos.hash) ? te.bestFrom : 255, (te.key == pos.hash) ? te.bestTo : 255);

        int alpha = -32000, beta = 32000;
        Move iterBest = moves[0];
        int iterBestSc = -32000;

        for (int i = 0; i < n; ++i) {
            pickNext(moves, n, i);
            Undo u;
            makeMove(pos, moves[i], u);
            int sc = -negamax(pos, d - 1, -beta, -alpha, 1, true);
            unmakeMove(pos, moves[i], u);
            if (searchAbort && d > 1) break;

            if (noise > 0 && d == maxDepth) {
                sc += (int)(nextRand64() % (uint64_t)(noise * 2 + 1)) - noise;
            }
            if (sc > iterBestSc) {
                iterBestSc = sc;
                iterBest = moves[i];
            }
            if (sc > alpha) alpha = sc;
        }
        if (searchAbort && d > 1) break;
        bestOverall = iterBest;
        bestScore = iterBestSc;
        if (bestScore > 28000 || bestScore < -28000) break;
    }

    outMove = bestOverall;
    outEvalWhite = bestScore * pos.side;
    return true;
}

// ============================================================================
// GAME STATE, HISTORY, ELO PERSISTENCE & UI
// ============================================================================
struct Snapshot {
    Position pos;
    int moveNum;
    bool hasLast;
    Move lastMove;
    char lastTxt[16];
    int evalWhite;
};

static Position gPos;
static Snapshot gHist[160];
static int gHistN = 0;
static uint64_t gRepHashes[320];
static int gRepN = 0;

static int gScreen = 0; // 0=Menu, 1=Game
static int gMenuIdx = 0; // 0=Play, 1=Side, 2=Level, 3=Theme, 4=Exit
static int gPlayerColor = 1;
static int gLevelIdx = 3; // Default: Intermediate (1550)
static int gThemeIdx = 0;
static int gPlayerElo = 1000;
static int gLastEloDelta = 0;
static bool gEloUpdated = false;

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
static int gMoveNum = 1;
static int gEvalWhite = 0;
static bool gGameOver = false;
static bool gInCheck = false;
static char gStatus[24] = "YOUR TURN";

static bool gPromoOpen = false;
static Move gPromoBase;
static int gPromoIdx = 0;
static const uint8_t PROMO_OPTS[4] = {5, 4, 3, 2};

static void loadPlayerElo() {
    FILE* f = fopen("chess_elo.dat.tns", "rb");
    if (f) {
        int v = 1000;
        if (fread(&v, sizeof(int), 1, f) == 1 && v >= 100 && v <= 3000) gPlayerElo = v;
        fclose(f);
    }
}

static void savePlayerElo() {
    FILE* f = fopen("chess_elo.dat.tns", "wb");
    if (f) {
        fwrite(&gPlayerElo, sizeof(int), 1, f);
        fclose(f);
    }
}

static void updatePlayerElo(double score) {
    if (gEloUpdated) return;
    gEloUpdated = true;
    int aiElo = LEVELS[gLevelIdx].elo;
    double expected = 1.0 / (1.0 + pow(10.0, (double)(aiElo - gPlayerElo) / 400.0));
    int delta = (int)round(32.0 * (score - expected));
    gPlayerElo += delta;
    if (gPlayerElo < 100) gPlayerElo = 100;
    if (gPlayerElo > 3000) gPlayerElo = 3000;
    gLastEloDelta = delta;
    savePlayerElo();
}

static void formatMove(const Position& pos, const Move& m, char* out) {
    if (m.flags & FL_CASTLE) {
        strcpy(out, ((m.to & 7) == 6) ? "O-O" : "O-O-O");
        return;
    }
    int pt = abs(pos.sq[m.from]);
    char f1 = 'A' + (m.from & 7), r1 = '8' - (m.from >> 3);
    char f2 = 'A' + (m.to & 7),   r2 = '8' - (m.to >> 3);
    char sep = (m.flags & (FL_CAP | FL_EP)) ? 'X' : '-';
    if (m.flags & FL_PROMO) {
        snprintf(out, 16, "%c%c%c%c%c=%s", f1, r1, sep, f2, r2, PIECE_LTR[m.promo]);
    } else {
        snprintf(out, 16, "%s%c%c%c%c%c", PIECE_LTR[pt], f1, r1, sep, f2, r2);
    }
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
            bool playerWon = (gPos.side != gPlayerColor);
            strcpy(gStatus, playerWon ? "MATE! YOU WIN!" : "MATE! AI WINS!");
            updatePlayerElo(playerWon ? 1.0 : 0.0);
        } else {
            strcpy(gStatus, "STALEMATE DRAW");
            updatePlayerElo(0.5);
        }
    } else if (isInsufficient(gPos)) {
        gGameOver = true;
        strcpy(gStatus, "DRAW MATERIAL");
        updatePlayerElo(0.5);
    } else if (gPos.halfMove >= 100) {
        gGameOver = true;
        strcpy(gStatus, "DRAW 50-MOVE");
        updatePlayerElo(0.5);
    } else if (isThreefold()) {
        gGameOver = true;
        strcpy(gStatus, "DRAW REPEAT");
        updatePlayerElo(0.5);
    } else {
        gGameOver = false;
        if (gPos.side == gPlayerColor) {
            strcpy(gStatus, gInCheck ? "CHECK! YOUR TURN" : "YOUR TURN");
        } else {
            strcpy(gStatus, "AI THINKING...");
        }
    }
}

static void startNewGame() {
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
    gPos.side = 1;
    gPos.castling = 15;
    gPos.epSq = -1;
    gPos.halfMove = 0;
    gPos.hash = computeHash(gPos);

    memset(tt, 0, sizeof(tt));
    gHistN = 0;
    gRepN = 0;
    gRepHashes[gRepN++] = gPos.hash;
    gCurR = (gPlayerColor == 1) ? 6 : 1;
    gCurC = 4;
    gSelSq = -1;
    gHasLast = false;
    strcpy(gLastTxt, "--");
    gHasHint = false;
    gHintTxt[0] = 0;
    gMoveNum = 1;
    gEvalWhite = 0;
    gGameOver = false;
    gPromoOpen = false;
    gEloUpdated = false;
    gLastEloDelta = 0;
    gScreen = 1;
    refreshStatus();
}

// ============================================================================
// RENDERING (MENU & BOARD + EVAL BAR + SIDEBAR)
// ============================================================================
static void renderMenu() {
    Theme& th = THEMES[gThemeIdx];
    fillRect(0, 0, SCR_W, SCR_H, rgb(18, 20, 26));

    // Top & bottom accent checker bars
    for (int i = 0; i < 20; ++i) {
        uint16_t c = (i & 1) ? rgb(32, 36, 46) : th.dark;
        fillRect(i * 16, 0, 16, 6, c);
        fillRect(i * 16, SCR_H - 6, 16, 6, c);
    }

    // Header & Flanking Pieces
    drawPieceSprite(6,  48, 16, 24);
    drawPieceSprite(-2, 248, 16, 24);
    drawTextCentered(SCR_W / 2, 14, "CHESS AI", rgb(248, 250, 255), 2);

    char eloBuf[32];
    snprintf(eloBuf, sizeof(eloBuf), "YOUR ELO: %d", gPlayerElo);
    drawTextCentered(SCR_W / 2, 34, eloBuf, rgb(255, 208, 72), 1);

    const Level& lv = LEVELS[gLevelIdx];
    char rowTxt[5][36];
    strcpy(rowTxt[0], "PLAY GAME");
    snprintf(rowTxt[1], 36, "SIDE: < %s >", (gPlayerColor == 1) ? "WHITE" : "BLACK");
    snprintf(rowTxt[2], 36, "AI: < %s %d >", lv.name, lv.elo);
    snprintf(rowTxt[3], 36, "BOARD: < %s >", th.name);
    strcpy(rowTxt[4], "EXIT");

    int bw = 244, bh = 26, bx = (SCR_W - bw) / 2, sy = 52, gap = 31;
    for (int i = 0; i < 5; ++i) {
        int by = sy + i * gap;
        bool act = (gMenuIdx == i);
        uint16_t bg = (i == 0) ? (act ? rgb(56, 152, 78) : rgb(38, 96, 52))
                    : (i == 4) ? (act ? rgb(148, 52, 56) : rgb(82, 34, 38))
                    : (act ? rgb(46, 56, 76) : rgb(30, 34, 44));
        fillRect(bx, by, bw, bh, bg);
        drawRect(bx, by, bw, bh, act ? rgb(0, 214, 255) : rgb(66, 74, 92), act ? 2 : 1);
        drawTextCentered(SCR_W / 2, by + 9, rowTxt[i], rgb(248, 250, 255), 1);
    }

    drawTextCentered(SCR_W / 2, SCR_H - 18, "ARROWS: CHANGE | ENTER: SELECT", rgb(132, 142, 162), 1);
    lcd_blit(fb, SCR_320x240_565);
}

static void renderGame() {
    Theme& th = THEMES[gThemeIdx];
    fillRect(0, 0, SCR_W, SCR_H, rgb(18, 20, 26));

    const int sqSz = 26;
    const int boardPx = sqSz * 8; // 208x208
    const int ox = 16; // room for Eval Bar on left!
    const int oy = (SCR_H - boardPx) / 2; // 16

    // Evaluation Bar (Left of board)
    int evalBarX = 4, evalBarW = 8;
    int clamped = std::max(-800, std::min(800, gEvalWhite));
    int whiteH = boardPx / 2 + (clamped * (boardPx / 2)) / 800;
    if (gPlayerColor == 1) {
        fillRect(evalBarX, oy, evalBarW, boardPx - whiteH, rgb(42, 46, 54));
        fillRect(evalBarX, oy + boardPx - whiteH, evalBarW, whiteH, rgb(244, 244, 238));
    } else {
        fillRect(evalBarX, oy, evalBarW, whiteH, rgb(244, 244, 238));
        fillRect(evalBarX, oy + whiteH, evalBarW, boardPx - whiteH, rgb(42, 46, 54));
    }
    drawRect(evalBarX, oy, evalBarW, boardPx, rgb(90, 96, 114), 1);

    // Legal destination map for selected piece
    uint8_t legalDst[64];
    memset(legalDst, 0, 64);
    if (gSelSq >= 0) {
        for (int i = 0; i < gLegalN; ++i) {
            if (gLegal[i].from == gSelSq) {
                legalDst[gLegal[i].to] = (gLegal[i].flags & (FL_CAP | FL_EP)) ? 2 : 1;
            }
        }
    }

    // Draw Board
    for (int r = 0; r < 8; ++r) {
        for (int c = 0; c < 8; ++c) {
            int s = (r << 3) | c;
            int vr = (gPlayerColor == 1) ? r : (7 - r);
            int vc = (gPlayerColor == 1) ? c : (7 - c);
            int x = ox + vc * sqSz;
            int y = oy + vr * sqSz;
            bool isL = ((r + c) & 1) == 0;

            uint16_t col = isL ? th.light : th.dark;
            if (gHasLast && (gLastMove.from == s || gLastMove.to == s)) col = isL ? th.hlL : th.hlD;
            if (gSelSq == s) col = th.sel;
            if (gInCheck && gPos.sq[s] == gPos.side * 6) col = rgb(216, 58, 58);

            fillRect(x, y, sqSz, sqSz, col);

            // Hint highlight
            if (gHasHint && (gHintMove.from == s || gHintMove.to == s)) {
                drawRect(x + 1, y + 1, sqSz - 2, sqSz - 2, rgb(255, 196, 0), 2);
            }

            // Legal move indicator
            if (legalDst[s] == 1) {
                fillCircle(x + sqSz / 2, y + sqSz / 2, 4, th.dot);
            } else if (legalDst[s] == 2) {
                drawRect(x + 2, y + 2, sqSz - 4, sqSz - 4, rgb(220, 52, 52), 2);
            }

            // Piece sprite
            if (gPos.sq[s] != 0) drawPieceSprite(gPos.sq[s], x, y, sqSz);
        }
    }

    drawRect(ox - 1, oy - 1, boardPx + 2, boardPx + 2, rgb(92, 98, 118), 1);

    // Rank & File coordinates outside board
    for (int i = 0; i < 8; ++i) {
        char fStr[2] = {(char)('A' + ((gPlayerColor == 1) ? i : (7 - i))), 0};
        char rStr[2] = {(char)('8' - ((gPlayerColor == 1) ? i : (7 - i))), 0};
        drawText(ox + i * sqSz + 10, oy + boardPx + 4, fStr, rgb(140, 148, 168), 1);
        drawText(ox + boardPx + 4, oy + i * sqSz + 9, rStr, rgb(140, 148, 168), 1);
    }

    // Cursor
    if (!gPromoOpen) {
        int cvr = (gPlayerColor == 1) ? gCurR : (7 - gCurR);
        int cvc = (gPlayerColor == 1) ? gCurC : (7 - gCurC);
        drawRect(ox + cvc * sqSz, oy + cvr * sqSz, sqSz, sqSz, rgb(0, 220, 255), 2);
    } else {
        // Promotion Modal
        int mw = 152, mh = 64;
        int mx = ox + (boardPx - mw) / 2, my = oy + (boardPx - mh) / 2;
        fillRect(mx, my, mw, mh, rgb(22, 26, 36));
        drawRect(mx, my, mw, mh, rgb(0, 214, 255), 2);
        drawTextCentered(mx + mw / 2, my + 7, "PROMOTE PAWN", rgb(248, 250, 255), 1);
        for (int i = 0; i < 4; ++i) {
            int bx = mx + 10 + i * 34, by = my + 24;
            fillRect(bx, by, 30, 30, (i == gPromoIdx) ? rgb(56, 108, 164) : rgb(40, 46, 58));
            drawRect(bx, by, 30, 30, (i == gPromoIdx) ? rgb(0, 214, 255) : rgb(90, 98, 118), 1);
            drawPieceSprite(gPlayerColor * PROMO_OPTS[i], bx, by, 30);
        }
    }

    // Right Sidebar
    int sx = ox + boardPx + 14;
    drawText(sx, 14, "CHESS AI", rgb(248, 250, 255), 1);

    uint16_t stCol = gGameOver ? rgb(255, 206, 70)
                   : gInCheck  ? rgb(255, 96, 96)
                   : (gPos.side == gPlayerColor ? rgb(126, 236, 136) : rgb(96, 212, 255));
    drawText(sx, 28, gStatus, stCol, 1);

    char buf[24];
    snprintf(buf, sizeof(buf), "AI:%d", LEVELS[gLevelIdx].elo);
    drawText(sx, 44, buf, rgb(195, 202, 218), 1);
    if (gGameOver && gEloUpdated) {
        snprintf(buf, sizeof(buf), "ELO:%d(%+d)", gPlayerElo, gLastEloDelta);
        drawText(sx, 56, buf, rgb(255, 208, 72), 1);
    } else {
        snprintf(buf, sizeof(buf), "ELO:%d", gPlayerElo);
        drawText(sx, 56, buf, rgb(255, 208, 72), 1);
    }
    snprintf(buf, sizeof(buf), "M#%d %s", gMoveNum, gLastTxt);
    drawText(sx, 70, buf, rgb(210, 216, 228), 1);

    if (gHasHint) {
        snprintf(buf, sizeof(buf), "H:%s", gHintTxt);
        drawText(sx, 84, buf, rgb(255, 204, 0), 1);
    }

    fillRect(sx, 98, SCR_W - sx - 4, 1, rgb(64, 70, 88));

    drawText(sx, 106, "ENT:SEL",  rgb(162, 170, 188), 1);
    drawText(sx, 118, "ESC:CLR",  rgb(162, 170, 188), 1);
    drawText(sx, 130, "H:HINT",   rgb(255, 204, 0),   1);
    drawText(sx, 142, "U/DEL:",   rgb(120, 210, 255), 1);
    drawText(sx, 152, " UNDO",    rgb(120, 210, 255), 1);
    drawText(sx, 166, "T:THEME",  rgb(162, 170, 188), 1);
    drawText(sx, 178, "R:RESET",  rgb(162, 170, 188), 1);
    drawText(sx, 190, "M:MENU",   rgb(162, 170, 188), 1);

    lcd_blit(fb, SCR_320x240_565);
}

// ============================================================================
// PLAYER ACTIONS & MAIN LOOP
// ============================================================================
static void saveSnap() {
    if (gHistN >= 160) return;
    gHist[gHistN++] = {gPos, gMoveNum, gHasLast, gLastMove, "", gEvalWhite};
    strcpy(gHist[gHistN - 1].lastTxt, gLastTxt);
}

static void undoTurn() {
    if (gHistN == 0) return;
    Snapshot& sn = gHist[--gHistN];
    gPos = sn.pos;
    gMoveNum = sn.moveNum;
    gHasLast = sn.hasLast;
    gLastMove = sn.lastMove;
    strcpy(gLastTxt, sn.lastTxt);
    gEvalWhite = sn.evalWhite;
    if (gRepN > 2) gRepN -= 2;
    gSelSq = -1;
    gHasHint = false;
    gPromoOpen = false;
    refreshStatus();
}

static void runAITurn() {
    if (gGameOver || gPos.side == gPlayerColor) return;
    strcpy(gStatus, "AI THINKING...");
    renderGame();

    const Level& lv = LEVELS[gLevelIdx];
    Move aiMove;
    int evW = gEvalWhite;
    if (findBestMove(gPos, lv.maxDepth, lv.maxNodes, lv.useQ, lv.noise, aiMove, evW)) {
        formatMove(gPos, aiMove, gLastTxt);
        Undo u;
        makeMove(gPos, aiMove, u);
        if (gRepN < 320) gRepHashes[gRepN++] = gPos.hash;
        gLastMove = aiMove;
        gHasLast = true;
        gEvalWhite = evW;
        if (gPos.side == 1) gMoveNum++;
    }
    refreshStatus();
    renderGame();
}

static void commitPlayerMove(const Move& m) {
    saveSnap();
    formatMove(gPos, m, gLastTxt);
    Undo u;
    makeMove(gPos, m, u);
    if (gRepN < 320) gRepHashes[gRepN++] = gPos.hash;
    gLastMove = m;
    gHasLast = true;
    gHasHint = false;
    gSelSq = -1;
    gPromoOpen = false;
    if (gPos.side == 1) gMoveNum++;
    refreshStatus();
    renderGame();
    if (!gGameOver) runAITurn();
}

static void runHint() {
    if (gGameOver || gPos.side != gPlayerColor) return;
    strcpy(gStatus, "HINT THINKING");
    renderGame();
    Move hm;
    int evW = gEvalWhite;
    if (findBestMove(gPos, 4, 45000, true, 0, hm, evW)) {
        gHintMove = hm;
        gHasHint = true;
        formatMove(gPos, hm, gHintTxt);
        gEvalWhite = evW;
    }
    refreshStatus();
    renderGame();
}

static void waitKeyRelease() {
    while (any_key_pressed()) msleep(15);
}

int main() {
    initThemes();
    initZobrist();
    loadPlayerElo();

    if (!lcd_init(SCR_320x240_565)) return 1;

    renderMenu();
    bool running = true;

    while (running) {
        if (!any_key_pressed()) { msleep(20); continue; }

        if (gScreen == 0) {
            if (isKeyPressed(KEY_NSPIRE_UP)) {
                gMenuIdx = (gMenuIdx + 4) % 5;
                renderMenu(); waitKeyRelease();
            } else if (isKeyPressed(KEY_NSPIRE_DOWN)) {
                gMenuIdx = (gMenuIdx + 1) % 5;
                renderMenu(); waitKeyRelease();
            } else if (isKeyPressed(KEY_NSPIRE_LEFT) || isKeyPressed(KEY_NSPIRE_RIGHT)) {
                int step = isKeyPressed(KEY_NSPIRE_RIGHT) ? 1 : -1;
                if (gMenuIdx == 1) gPlayerColor = -gPlayerColor;
                else if (gMenuIdx == 2) gLevelIdx = (gLevelIdx + 7 + step) % 7;
                else if (gMenuIdx == 3) gThemeIdx = (gThemeIdx + 3 + step) % 3;
                renderMenu(); waitKeyRelease();
            } else if (isKeyPressed(KEY_NSPIRE_ENTER) || isKeyPressed(KEY_NSPIRE_CLICK)) {
                waitKeyRelease();
                if (gMenuIdx == 0) {
                    startNewGame();
                    renderGame();
                    if (gPlayerColor == -1) runAITurn();
                } else if (gMenuIdx == 1) { gPlayerColor = -gPlayerColor; renderMenu(); }
                else if (gMenuIdx == 2) { gLevelIdx = (gLevelIdx + 1) % 7; renderMenu(); }
                else if (gMenuIdx == 3) { gThemeIdx = (gThemeIdx + 1) % 3; renderMenu(); }
                else if (gMenuIdx == 4) { running = false; }
            } else if (isKeyPressed(KEY_NSPIRE_ESC)) {
                waitKeyRelease();
                running = false;
            }
        } else {
            if (gPromoOpen) {
                if (isKeyPressed(KEY_NSPIRE_LEFT)) {
                    gPromoIdx = (gPromoIdx + 3) % 4; renderGame(); waitKeyRelease();
                } else if (isKeyPressed(KEY_NSPIRE_RIGHT)) {
                    gPromoIdx = (gPromoIdx + 1) % 4; renderGame(); waitKeyRelease();
                } else if (isKeyPressed(KEY_NSPIRE_ENTER) || isKeyPressed(KEY_NSPIRE_CLICK)) {
                    waitKeyRelease();
                    gPromoBase.promo = PROMO_OPTS[gPromoIdx];
                    commitPlayerMove(gPromoBase);
                } else if (isKeyPressed(KEY_NSPIRE_ESC)) {
                    gPromoOpen = false; renderGame(); waitKeyRelease();
                }
            } else {
                int dir = gPlayerColor;
                if (isKeyPressed(KEY_NSPIRE_UP)) {
                    gCurR = std::max(0, std::min(7, gCurR - dir));
                    renderGame(); msleep(110);
                } else if (isKeyPressed(KEY_NSPIRE_DOWN)) {
                    gCurR = std::max(0, std::min(7, gCurR + dir));
                    renderGame(); msleep(110);
                } else if (isKeyPressed(KEY_NSPIRE_LEFT)) {
                    gCurC = std::max(0, std::min(7, gCurC - dir));
                    renderGame(); msleep(110);
                } else if (isKeyPressed(KEY_NSPIRE_RIGHT)) {
                    gCurC = std::max(0, std::min(7, gCurC + dir));
                    renderGame(); msleep(110);
                } else if (isKeyPressed(KEY_NSPIRE_ENTER) || isKeyPressed(KEY_NSPIRE_CLICK)) {
                    waitKeyRelease();
                    int sq = (gCurR << 3) | gCurC;
                    if (!gGameOver && gPos.side == gPlayerColor) {
                        bool moved = false;
                        if (gSelSq >= 0) {
                            for (int i = 0; i < gLegalN; ++i) {
                                if (gLegal[i].from == gSelSq && gLegal[i].to == sq) {
                                    if (gLegal[i].flags & FL_PROMO) {
                                        gPromoBase = gLegal[i];
                                        gPromoIdx = 0;
                                        gPromoOpen = true;
                                        renderGame();
                                    } else {
                                        commitPlayerMove(gLegal[i]);
                                    }
                                    moved = true;
                                    break;
                                }
                            }
                        }
                        if (!moved) {
                            gSelSq = (gPos.sq[sq] * gPlayerColor > 0) ? sq : -1;
                            renderGame();
                        }
                    }
                } else if (isKeyPressed(KEY_NSPIRE_ESC)) {
                    gSelSq = -1; renderGame(); waitKeyRelease();
                } else if (isKeyPressed(KEY_NSPIRE_U) || isKeyPressed(KEY_NSPIRE_DEL)) {
                    waitKeyRelease(); undoTurn(); renderGame();
                } else if (isKeyPressed(KEY_NSPIRE_H)) {
                    waitKeyRelease(); runHint();
                } else if (isKeyPressed(KEY_NSPIRE_T)) {
                    gThemeIdx = (gThemeIdx + 1) % 3; renderGame(); waitKeyRelease();
                } else if (isKeyPressed(KEY_NSPIRE_R)) {
                    waitKeyRelease();
                    startNewGame(); renderGame();
                    if (gPlayerColor == -1) runAITurn();
                } else if (isKeyPressed(KEY_NSPIRE_M)) {
                    waitKeyRelease();
                    gScreen = 0; renderMenu();
                }
            }
        }
    }

    lcd_init(SCR_TYPE_INVALID);
    return 0;
}
