// triominoes_sim.cpp
// Monte Carlo simulator for the triangular tile game Triominoes (Tri-Ominos).
//
// Build:  g++ -O2 -ffp-contract=off -std=c++17 -pthread -o triominoes_sim triominoes_sim.cpp
//         (-ffp-contract=off keeps results identical across machines; with
//         fused multiply-add a handful of near-tied decisions can differ.)
// Run:    ./triominoes_sim --help
//
// Board model: the numbers live on the lattice points, not on the tiles.
// Every tile corner meeting at a point must show the same number, so a point's
// number is fixed as soon as any tile touches it.
//
//   Point (i, j): i runs right, j runs up-right.
//   Each (i, j) owns two triangular cells:
//     up   U(i,j): corners (i,j) (i,j+1) (i+1,j)        clockwise
//     down D(i,j): corners (i,j+1) (i+1,j+1) (i+1,j)    clockwise
//
// Tiles are stored as a <= b <= c read clockwise, which yields exactly the 56
// real tiles. A tile may be rotated but never flipped.

#include <algorithm>
#include <array>
#include <atomic>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <ctime>
#include <random>
#include <string>
#include <thread>
#include <vector>

// ----------------------------------------------------------------- rules ----
// Editions of the game disagree on several points, so every rule is a run-time
// setting. Three presets are provided and any setting can be overridden with
// --set key=value.
enum class Opening { HighestTriple, RandomAnyTile };
enum class Blocked {
    LowestCollectsDifference,  // lowest hand collects (theirs - own) from each opponent
    FewestTilesNet,            // fewest tiles wins: + all other hands - own hand
    EachSubtractsOwn           // nobody wins: everyone loses their own hand
};

struct Rules {
    std::string name = "wikipedia";
    std::string overrides;         // "key=value;..." applied on top of the preset
    bool allTiles = false;         // false: the real 56 tiles. true: all 76.
    Opening opening = Opening::HighestTriple;
    int openTripleBonus = 10;      // opening with a triple: value + this
    int openZeroExtra = 30;        // ...and this much more if it is 0-0-0
    int drawPenalty = 5;           // per tile drawn
    int maxDraws = 3;              // 0 = keep drawing until something fits
    bool playAfterDraw = true;     // false: drawing ends the turn, even if the tile fits
    int failPenalty = 10;          // still nothing after the last allowed draw
    int emptyPenalty = 10;         // cannot play and the pool is empty
    int bridge = 40;               // one side matched, opposite corner touching
    int twoSide = 0;               // two or three sides matched, no hexagon
    int hex[4] = {0, 50, 100, 150};  // 0..3 hexagons closed by one tile
    int outBonus = 25;             // for emptying your hand
    Blocked blocked = Blocked::LowestCollectsDifference;
    int target = 400;              // a game runs until someone reaches this
    // Race variant: no points at all. First to empty their hand wins the game;
    // if nobody can play and the pool is empty it is a draw. Internally every
    // tile placed counts +1 and every tile drawn -1, so "score" means tiles.
    bool race = false;

    // The rules as summarised on Wikipedia. The default until D-024 and the rule
    // set of every result logged before it; the base the other presets build on.
    static Rules wikipedia() { return Rules(); }
    // Pressman's Tri-Ominos rulebook (US), the author's edition and the default
    // since D-024 (main() starts from it). It sets no draw limit, gives 40 for a
    // two-sided match, and is silent on multiple hexagons (60/70 used here, the
    // only published figures). A blocked round goes to the fewest tiles.
    static Rules pressman() {
        Rules r;
        r.name = "pressman";
        r.maxDraws = 0;
        r.twoSide = 40;
        r.hex[2] = 60;
        r.hex[3] = 70;
        r.blocked = Blocked::FewestTilesNet;
        return r;
    }
    // Goliath's Triominos instruction sheet (2024, Europe/UK): random starter,
    // no opening bonus, no penalty when the pool is empty, 60/70 for multiple
    // hexagons, and in a blocked round everyone loses their own hand.
    static Rules goliath() {
        Rules r;
        r.name = "goliath";
        r.opening = Opening::RandomAnyTile;
        r.openTripleBonus = 0;
        r.openZeroExtra = 0;
        r.emptyPenalty = 0;
        r.hex[2] = 60;
        r.hex[3] = 70;
        r.blocked = Blocked::EachSubtractsOwn;
        return r;
    }
    // The race variant as described by a player: if you cannot play you draw one
    // tile and the turn passes to the next player. No penalties, no bonuses.
    // Other readings: --set playDrawn=1 lets the drawn tile be played at once,
    // and adding --set draws=0 keeps drawing until something fits.
    static Rules raceGame() {
        Rules r;
        r.name = "race";
        r.race = true;
        r.openTripleBonus = r.openZeroExtra = 0;
        r.drawPenalty = 1;
        r.maxDraws = 1;
        r.playAfterDraw = false;
        r.failPenalty = r.emptyPenalty = 0;
        r.bridge = r.twoSide = r.outBonus = 0;
        r.hex[1] = r.hex[2] = r.hex[3] = 0;
        r.blocked = Blocked::EachSubtractsOwn;
        return r;
    }
    static bool preset(const std::string& n, Rules& out) {
        if (n == "wikipedia") out = wikipedia();
        else if (n == "pressman") out = pressman();
        else if (n == "goliath") out = goliath();
        else if (n == "race") out = raceGame();
        else return false;
        return true;
    }
    bool set(const std::string& key, const std::string& value) {
        int v = std::atoi(value.c_str());
        if (key == "draws") maxDraws = v;
        else if (key == "playDrawn") playAfterDraw = v != 0;
        else if (key == "drawPenalty") drawPenalty = v;
        else if (key == "failPenalty") failPenalty = v;
        else if (key == "emptyPenalty") emptyPenalty = v;
        else if (key == "bridge") bridge = v;
        else if (key == "twoSide") twoSide = v;
        else if (key == "hex1") hex[1] = v;
        else if (key == "hex2") hex[2] = v;
        else if (key == "hex3") hex[3] = v;
        else if (key == "out") outBonus = v;
        else if (key == "target") target = v;
        else if (key == "openBonus") openTripleBonus = v;
        else if (key == "zeroExtra") openZeroExtra = v;
        else if (key == "opening" && value == "triple") opening = Opening::HighestTriple;
        else if (key == "opening" && value == "random") opening = Opening::RandomAnyTile;
        else if (key == "blocked" && value == "difference") blocked = Blocked::LowestCollectsDifference;
        else if (key == "blocked" && value == "fewest") blocked = Blocked::FewestTilesNet;
        else if (key == "blocked" && value == "subtract") blocked = Blocked::EachSubtractsOwn;
        else return false;
        overrides += (overrides.empty() ? "" : ";") + key + "=" + value;
        return true;
    }
    std::string describe() const {
        char buf[400];
        if (race) {
            std::snprintf(buf, sizeof buf,
                          "race%s%s | %d tiles | opening %s | cannot play: draw %s | first to empty their "
                          "hand wins, blocked game is a draw",
                          overrides.empty() ? "" : " + ", overrides.c_str(), allTiles ? 76 : 56,
                          opening == Opening::HighestTriple ? "highest triple" : "random player, any tile",
                          !playAfterDraw ? "one tile and pass"
                          : maxDraws ? (std::to_string(maxDraws) + " tile(s), playing one if it fits").c_str()
                                     : "until something fits");
            return buf;
        }
        // A random opener scores the tile's value only (playRound), so the
        // triple bonuses are shown only with the highest-triple rule (BUG-010).
        char open[80];
        if (opening == Opening::HighestTriple)
            std::snprintf(open, sizeof open, "highest triple (+%d, 0-0-0 +%d more)", openTripleBonus, openZeroExtra);
        else
            std::snprintf(open, sizeof open, "random player, any tile (its value only)");
        std::snprintf(buf, sizeof buf,
                      "%s%s%s | %d tiles | opening %s | draw -%d x %s, fail -%d, "
                      "empty pool -%d | bridge %d, two sides %d, hexagons %d/%d/%d | out +%d | blocked: %s | "
                      "target %d",
                      name.c_str(), overrides.empty() ? "" : " + ", overrides.c_str(), allTiles ? 76 : 56, open,
                      drawPenalty,
                      maxDraws ? std::to_string(maxDraws).c_str() : "unlimited", failPenalty, emptyPenalty,
                      bridge, twoSide, hex[1], hex[2], hex[3], outBonus,
                      blocked == Blocked::LowestCollectsDifference ? "lowest hand collects differences"
                      : blocked == Blocked::FewestTilesNet ? "fewest tiles takes other hands less own"
                                                           : "each loses own hand",
                      target);
        return buf;
    }
};
static Rules R;
static inline int handSize(int players) { return players == 2 ? 9 : players <= 4 ? 7 : 6; }

// ----------------------------------------------------------------- tiles ----
struct Tile {
    int8_t n[3];  // clockwise
    int sum() const { return n[0] + n[1] + n[2]; }
    bool triple() const { return n[0] == n[1] && n[1] == n[2]; }
};

// The real set stores each tile as a <= b <= c read clockwise: 56 tiles. The
// full set adds the 20 mirror images of the tiles with three different numbers.
constexpr int kMaxTiles = 76;
static std::vector<Tile> gTiles;
static int gNumTiles = 0;
// What a placed tile is worth before bonuses: its numbers, or 1 in a race.
static inline int tileValue(const Tile& t) { return R.race ? 1 : t.sum(); }
static void buildTiles(bool all) {
    gTiles.clear();
    for (int a = 0; a <= 5; ++a)
        for (int b = a; b <= 5; ++b)
            for (int c = b; c <= 5; ++c) {
                gTiles.push_back({{(int8_t)a, (int8_t)b, (int8_t)c}});
                if (all && a < b && b < c) gTiles.push_back({{(int8_t)a, (int8_t)c, (int8_t)b}});
            }
    gNumTiles = (int)gTiles.size();
}

// ----------------------------------------------------------------- board ----
constexpr int N = 96;  // 56 tiles cannot reach the edge from the centre
constexpr int kCentre = N / 2;
constexpr int8_t UNSET = -1;

struct Cell {
    int16_t i, j;
    bool up;
};

struct Pt {
    int16_t i, j;
};

// Corners in clockwise order.
static inline void cornersOf(Cell c, Pt out[3]) {
    if (c.up) {
        out[0] = {c.i, c.j};
        out[1] = {c.i, (int16_t)(c.j + 1)};
        out[2] = {(int16_t)(c.i + 1), c.j};
    } else {
        out[0] = {c.i, (int16_t)(c.j + 1)};
        out[1] = {(int16_t)(c.i + 1), (int16_t)(c.j + 1)};
        out[2] = {(int16_t)(c.i + 1), c.j};
    }
}

// Edge neighbours. out[k] lies across the edge opposite corner k.
static inline void neighboursOf(Cell c, Cell out[3]) {
    if (c.up) {
        out[0] = {c.i, c.j, false};
        out[1] = {c.i, (int16_t)(c.j - 1), false};
        out[2] = {(int16_t)(c.i - 1), c.j, false};
    } else {
        out[0] = {(int16_t)(c.i + 1), c.j, true};
        out[1] = {c.i, c.j, true};
        out[2] = {c.i, (int16_t)(c.j + 1), true};
    }
}

// The six cells around a point.
static inline void cellsAround(Pt p, Cell out[6]) {
    int16_t i = p.i, j = p.j;
    out[0] = {i, j, true};
    out[1] = {(int16_t)(i - 1), j, false};
    out[2] = {(int16_t)(i - 1), j, true};
    out[3] = {(int16_t)(i - 1), (int16_t)(j - 1), false};
    out[4] = {i, (int16_t)(j - 1), true};
    out[5] = {i, (int16_t)(j - 1), false};
}

struct Move {
    int handIdx;   // index into the player's hand
    Cell cell;
    int8_t v[3];   // numbers placed on the cell's corners, clockwise
    int hexes;     // hexagons completed (0..3)
    bool bridge;
    bool twoSide;  // matched two or three sides without closing a hexagon
    int score;     // tile value plus bonuses, before any draw penalties
};

struct Board {
    int8_t point[N][N];
    uint8_t filled[N][N][2];
    uint8_t inFrontier[N][N][2];
    std::vector<Cell> frontier;  // empty cells sharing an edge with a filled one
    int tilesPlaced = 0;

    void reset() {
        std::memset(point, UNSET, sizeof point);
        std::memset(filled, 0, sizeof filled);
        std::memset(inFrontier, 0, sizeof inFrontier);
        frontier.clear();
        tilesPlaced = 0;
    }
    bool isFilled(Cell c) const { return filled[c.i][c.j][c.up]; }

    // What a tile placed in an empty cell would earn on top of its own value.
    // Hexagons, bridge and two sides depend on the cell and the tiles around it,
    // never on which tile goes in or how it is turned, so callers that try many
    // tiles in one cell work this out once (bestInCell, legalMoves, the counter).
    struct CellBonus { int hexes; bool bridge; bool twoSide; int points; };
    CellBonus cellBonus(Cell c) const {
        Pt p[3];
        cornersOf(c, p);
        Cell nb[3];
        neighboursOf(c, nb);
        int shared = 0, sharedIdx = -1;
        for (int k = 0; k < 3; ++k)
            if (isFilled(nb[k])) { ++shared; sharedIdx = k; }
        CellBonus cb;
        // Bridge: one matched side, and the opposite corner already touches a tile.
        cb.bridge = (shared == 1 && point[p[sharedIdx].i][p[sharedIdx].j] != UNSET);
        cb.hexes = 0;
        for (int k = 0; k < 3; ++k) {
            Cell around[6];
            cellsAround(p[k], around);
            int count = 0;
            for (int q = 0; q < 6; ++q) count += isFilled(around[q]);
            if (count == 5) ++cb.hexes;  // this tile would be the sixth
        }
        cb.twoSide = (shared >= 2 && cb.hexes == 0);
        cb.points = R.hex[cb.hexes] + (cb.bridge ? R.bridge : 0) + (cb.twoSide ? R.twoSide : 0);
        return cb;
    }
    // The numbers already on a cell's corners (UNSET where none), clockwise.
    void cornerValues(Cell c, int8_t want[3]) const {
        Pt p[3];
        cornersOf(c, p);
        for (int k = 0; k < 3; ++k) want[k] = point[p[k].i][p[k].j];
    }
    // Whether tile t fits corners `want` in any rotation.
    static bool fitsSomeRotation(const int8_t want[3], const Tile& t) {
        const int rotations = t.triple() ? 1 : 3;
        for (int r = 0; r < rotations; ++r) {
            bool ok = true;
            for (int k = 0; k < 3 && ok; ++k) ok = want[k] == UNSET || want[k] == t.n[(k + r) % 3];
            if (ok) return true;
        }
        return false;
    }

    // Fills in hexes/bridge/score. Returns false if the placement is illegal.
    // Assumes the cell is empty and (unless the board is empty) on the frontier.
    bool evaluate(Move& m, int tileSum) const {
        int8_t want[3];
        cornerValues(m.cell, want);
        for (int k = 0; k < 3; ++k)
            if (want[k] != UNSET && want[k] != m.v[k]) return false;
        const CellBonus cb = cellBonus(m.cell);
        m.bridge = cb.bridge;
        m.hexes = cb.hexes;
        m.twoSide = cb.twoSide;
        m.score = tileSum + cb.points;
        return true;
    }

    // Journal for look-ahead: mark(), play any number of tiles, rollback().
    struct Change { Cell c; int8_t old[3]; };
    struct Mark { size_t n; std::vector<Cell> frontier; int placed; };
    std::vector<Change> journal;
    bool journaling = false;
    Mark mark() {
        journaling = true;
        return {journal.size(), frontier, tilesPlaced};
    }
    void rollback(const Mark& mk) {
        while (journal.size() > mk.n) {
            const Change& ch = journal.back();
            Pt p[3];
            cornersOf(ch.c, p);
            for (int k = 0; k < 3; ++k) point[p[k].i][p[k].j] = ch.old[k];
            filled[ch.c.i][ch.c.j][ch.c.up] = 0;
            journal.pop_back();
        }
        for (const Cell& c : frontier) inFrontier[c.i][c.j][c.up] = 0;
        frontier = mk.frontier;
        for (const Cell& c : frontier) inFrontier[c.i][c.j][c.up] = 1;
        tilesPlaced = mk.placed;
    }

    // What place() changed, so one tile can be taken back exactly (unplace).
    struct PlaceUndo { int8_t old[3]; int removedAt; int added; };

    PlaceUndo place(const Move& m) {
        Cell c = m.cell;
        if (c.i < 2 || c.j < 2 || c.i > N - 4 || c.j > N - 4) {
            std::fprintf(stderr, "board overflow\n");
            std::abort();
        }
        PlaceUndo u;
        u.removedAt = -1;
        u.added = 0;
        Pt p[3];
        cornersOf(c, p);
        for (int k = 0; k < 3; ++k) u.old[k] = point[p[k].i][p[k].j];
        if (journaling) {
            Change ch;
            ch.c = c;
            for (int k = 0; k < 3; ++k) ch.old[k] = u.old[k];
            journal.push_back(ch);
        }
        for (int k = 0; k < 3; ++k) point[p[k].i][p[k].j] = m.v[k];
        filled[c.i][c.j][c.up] = 1;
        ++tilesPlaced;
        if (inFrontier[c.i][c.j][c.up]) {
            inFrontier[c.i][c.j][c.up] = 0;
            for (size_t f = 0; f < frontier.size(); ++f)
                if (frontier[f].i == c.i && frontier[f].j == c.j && frontier[f].up == c.up) {
                    u.removedAt = (int)f;
                    frontier[f] = frontier.back();
                    frontier.pop_back();
                    break;
                }
        }
        Cell nb[3];
        neighboursOf(c, nb);
        for (int k = 0; k < 3; ++k)
            if (!isFilled(nb[k]) && !inFrontier[nb[k].i][nb[k].j][nb[k].up]) {
                inFrontier[nb[k].i][nb[k].j][nb[k].up] = 1;
                frontier.push_back(nb[k]);
                ++u.added;
            }
        return u;
    }
    // Exact inverse of the most recent place(), frontier order included.
    void unplace(const Move& m, const PlaceUndo& u) {
        const Cell c = m.cell;
        for (int k = 0; k < u.added; ++k) {
            const Cell x = frontier.back();
            inFrontier[x.i][x.j][x.up] = 0;
            frontier.pop_back();
        }
        if (u.removedAt >= 0) {
            if ((size_t)u.removedAt == frontier.size()) frontier.push_back(c);
            else { frontier.push_back(frontier[u.removedAt]); frontier[u.removedAt] = c; }
            inFrontier[c.i][c.j][c.up] = 1;
        }
        Pt p[3];
        cornersOf(c, p);
        for (int k = 0; k < 3; ++k) point[p[k].i][p[k].j] = u.old[k];
        filled[c.i][c.j][c.up] = 0;
        --tilesPlaced;
    }

    // Trial placement for look-ahead: changes points and filled only, so
    // evaluate() sees the new position. The frontier list is left alone.
    struct Undo { int8_t old[3]; };
    Undo tempPlace(const Move& m) {
        Undo u;
        Pt p[3];
        cornersOf(m.cell, p);
        for (int k = 0; k < 3; ++k) {
            u.old[k] = point[p[k].i][p[k].j];
            point[p[k].i][p[k].j] = m.v[k];
        }
        filled[m.cell.i][m.cell.j][m.cell.up] = 1;
        return u;
    }
    void undo(const Move& m, const Undo& u) {
        Pt p[3];
        cornersOf(m.cell, p);
        for (int k = 0; k < 3; ++k) point[p[k].i][p[k].j] = u.old[k];
        filled[m.cell.i][m.cell.j][m.cell.up] = 0;
    }
    // Best score a tile could get in one cell, or -1 if it does not fit. Every
    // rotation that fits scores the same, since the bonuses belong to the cell.
    int bestInCell(Cell c, const Tile& t) const {
        int8_t want[3];
        cornerValues(c, want);
        return fitsSomeRotation(want, t) ? tileValue(t) + cellBonus(c).points : -1;
    }
    // The same for a cell whose corners and bonus the caller has already read.
    static int bestInCell(const int8_t want[3], int bonusPoints, const Tile& t) {
        return fitsSomeRotation(want, t) ? tileValue(t) + bonusPoints : -1;
    }

    // Every legal move for a hand of tile ids.
    void legalMoves(const std::vector<int>& hand, std::vector<Move>& out) const {
        out.clear();
        for (const Cell& c : frontier) {
            int8_t want[3];
            cornerValues(c, want);
            bool haveBonus = false;
            CellBonus cb;
            for (int h = 0; h < (int)hand.size(); ++h) {
                const Tile& t = gTiles[hand[h]];
                int rotations = t.triple() ? 1 : 3;
                for (int r = 0; r < rotations; ++r) {
                    Move m;
                    bool ok = true;
                    for (int k = 0; k < 3; ++k) {
                        m.v[k] = t.n[(k + r) % 3];
                        if (want[k] != UNSET && want[k] != m.v[k]) { ok = false; break; }
                    }
                    if (!ok) continue;
                    if (!haveBonus) { cb = cellBonus(c); haveBonus = true; }
                    m.handIdx = h;
                    m.cell = c;
                    m.hexes = cb.hexes;
                    m.bridge = cb.bridge;
                    m.twoSide = cb.twoSide;
                    m.score = tileValue(t) + cb.points;
                    out.push_back(m);
                }
            }
        }
    }
};

// --------------------------------------------------------------- players ----
enum class Strategy { Random, Greedy, Counter, Inferrer, Flexible, Planner, Rollout };
constexpr int kNumStrategies = 7;

static const char* name(Strategy s) {
    static const char* names[] = {"random", "greedy", "counter", "inferrer", "flexible", "planner", "rollout"};
    return names[(int)s];
}

// How much the counter cares about the next player's result, relative to its
// own points. 1 = a point denied is worth a point scored.
static double gLambda = 1.0;
// How much the planner values each of its own remaining tiles that will still
// fit somewhere after its move, in the same units as the score.
static double gFlex = -1.0;   // unset: 5 points in the points game, 1 tile in a race
// How fragile a single fit is. A tile that fits in k places counts as
// 1 - decay^k of a playable tile, so with decay 0 any fit counts fully and with
// decay 0.5 a tile with one place left counts half. This rewards using a rare
// opening for a hard tile while the easy tiles can wait.
static double gDecay = -1.0;  // unset: 0.5 in the points game, 0 in a race

// What a player is allowed to see. Smarter strategies (tile counting, blocking)
// can be written against this without touching the engine.
struct View {
    Board& board;  // strategies may use tempPlace/undo but must restore it
    const std::vector<int>& hand;
    const std::vector<int>& handSizes;  // every player's tile count
    const std::vector<uint8_t>& seen;   // seen[id] = 1 if on the board
    // ruledOut[p][id] = 1 if player p provably does not hold tile id. Public
    // knowledge: when p had to draw, nothing in their hand fitted the board.
    const std::vector<std::vector<uint8_t>>& ruledOut;
    // fresh[p] = tiles p drew and had to keep since then, which ruledOut says nothing about.
    const std::vector<int>& fresh;
    int poolSize;
    int self;
};

// Expected result of the next player's turn, assuming they play greedily and
// that their hand is a random draw from the n tiles they could be holding.
// `scores` holds the best score of each of those tiles that fits somewhere.
// If they hold nothing playable they draw from the other `outside` unseen
// tiles, of which `kOut` are playable with total best score `sumOut`.
// `fresh` of their tiles are unknown draws, on top of the h constrained ones.
static double expectedReply(std::vector<int>& scores, int n, int h, int outside, int kOut,
                            double sumOut, int pool, int fresh = 0) {
    std::sort(scores.rbegin(), scores.rend());
    const int k = (int)scores.size();
    double pNone = 1.0, e = 0.0;
    for (int r = 0; r < k; ++r) {  // their best tile is the r-th best overall
        e += pNone * h / (double)(n - r) * scores[r];
        pNone *= std::max(0, n - h - r) / (double)(n - r);
    }
    if (pNone <= 0.0) return e;
    // They hold nothing playable: they draw, paying for each tile.
    const int m = outside, D = R.maxDraws ? std::min(R.maxDraws, pool) : pool;
    const double mean = kOut ? sumOut / kOut : 0.0;
    if (!R.playAfterDraw) {
        // Drawing ends the turn. Their only other hope is a tile drawn earlier.
        double pFreshNone = 1.0;
        for (int t = 0; t < fresh && m - t > 0; ++t) pFreshNone *= std::max(0, m - kOut - t) / (double)(m - t);
        const int d = std::min(std::max(1, R.maxDraws), pool);
        const double pass = -(R.drawPenalty * d + (d ? R.failPenalty : R.emptyPenalty));
        return e + pNone * ((1.0 - pFreshNone) * mean + pFreshNone * pass);
    }
    double q = 1.0, blocked = 0.0;
    for (int d = 1; d <= D && m - (d - 1) > 0; ++d) {
        blocked += q * kOut / (double)(m - (d - 1)) * (mean - R.drawPenalty * d);
        q *= std::max(0, m - kOut - (d - 1)) / (double)(m - (d - 1));
    }
    blocked += q * -(R.drawPenalty * D + (R.maxDraws && D == R.maxDraws ? R.failPenalty : R.emptyPenalty));
    return e + pNone * blocked;
}

// Counter: counts the unseen tiles and looks one turn ahead. Each move is
// valued as its own score minus the expected result of the next player's turn.
// Inferrer: the same, but it also leaves out of the next player's possible
// hand every tile their earlier draws prove they cannot be holding.
// Planner: the inferrer, plus a bonus for every tile left in its own hand that
// would still fit somewhere on the board after the move.
static int chooseCounter(const View& v, const std::vector<Move>& moves, std::mt19937_64& rng,
                         bool infer, double flexWeight = 0.0, std::vector<double>* outValues = nullptr) {
    Board& b = v.board;
    const int P = (int)v.handSizes.size();
    bool mine[kMaxTiles] = {false};
    for (int id : v.hand) mine[id] = true;
    int unseen[kMaxTiles], n = 0, unseenSum = 0;
    for (int id = 0; id < gNumTiles; ++id)
        if (!v.seen[id] && !mine[id]) { unseen[n++] = id; unseenSum += gTiles[id].sum(); }
    const int next = (v.self + 1) % P;
    int nCand = 0;  // unseen tiles the next player could be holding
    bool cand[kMaxTiles];
    for (int u = 0; u < n; ++u) nCand += cand[u] = !(infer && v.ruledOut[next][unseen[u]]);
    const int fresh = infer ? std::min(v.fresh[next], v.handSizes[next]) : 0;
    const int h = std::min(v.handSizes[next] - fresh, nCand);
    const int F = (int)b.frontier.size();

    // Base table: best score of each unseen tile in each frontier cell.
    static thread_local std::vector<int16_t> base;
    static thread_local int16_t frontIdx[N][N][2];
    static thread_local bool init = false;
    if (!init) { std::memset(frontIdx, -1, sizeof frontIdx); init = true; }
    static thread_local std::vector<int16_t> ownBase;  // the same for the tiles in hand
    const int H = flexWeight != 0.0 ? (int)v.hand.size() : 0;
    base.assign((size_t)n * F, -1);
    ownBase.assign((size_t)H * F, -1);
    for (int f = 0; f < F; ++f) {
        const Cell& c = b.frontier[f];
        frontIdx[c.i][c.j][c.up] = (int16_t)f;
        int8_t want[3];
        b.cornerValues(c, want);
        const int bonus = b.cellBonus(c).points;
        for (int u = 0; u < n; ++u) base[(size_t)u * F + f] = (int16_t)Board::bestInCell(want, bonus, gTiles[unseen[u]]);
        for (int o = 0; o < H; ++o) ownBase[(size_t)o * F + f] = (int16_t)Board::bestInCell(want, bonus, gTiles[v.hand[o]]);
    }
    // Each unseen tile's fitting cells, best score first, so that a move's
    // best untouched cell is the first entry the move does not affect; and how
    // many cells each tile in hand fits, so a move need only subtract the cells
    // it affects. Both give exactly the integers a full scan would.
    static thread_local std::vector<int16_t> order;
    static thread_local std::vector<int> orderLen, ownFitsAll;
    order.resize((size_t)n * F);
    orderLen.assign(n, 0);
    for (int u = 0; u < n; ++u) {
        const int16_t* row = &base[(size_t)u * F];
        int16_t* ord = &order[(size_t)u * F];
        int L = 0;
        for (int f = 0; f < F; ++f)
            if (row[f] >= 0) ord[L++] = (int16_t)f;
        std::sort(ord, ord + L, [row](int16_t a, int16_t b2) { return row[a] > row[b2]; });
        orderLen[u] = L;
    }
    ownFitsAll.assign(H, 0);
    for (int o = 0; o < H; ++o)
        for (int f = 0; f < F; ++f) ownFitsAll[o] += ownBase[(size_t)o * F + f] >= 0;

    double bestValue = -1e18;
    int pick = 0, ties = 0;
    std::vector<int> scores;
    std::vector<uint8_t> skip(F);
    int skipList[19], nSkip = 0;  // the frontier cells a move affects: its own and up to 18 around it
    for (int k = 0; k < (int)moves.size(); ++k) {
        const Move& m = moves[k];
        double value;
        if (v.hand.size() == 1 || n == 0) {
            // Going out: 25 plus whatever the others are left holding.
            int oppTiles = 0;
            for (int p = 0; p < P; ++p)
                if (p != v.self) oppTiles += v.handSizes[p];
            if (R.race && v.hand.size() == 1) value = 1e9;  // this move wins
            else value = m.score + (v.hand.size() == 1 ? R.outBonus + (n ? unseenSum * (double)oppTiles / n : 0.0) : 0.0);
        } else {
            Board::Undo undo = b.tempPlace(m);
            // Only cells touching one of the new tile's corners can change.
            for (int q = 0; q < nSkip; ++q) skip[skipList[q]] = 0;
            nSkip = 0;
            auto skipCell = [&](int f) { if (!skip[f]) { skip[f] = 1; skipList[nSkip++] = f; } };
            if (F) skipCell(frontIdx[m.cell.i][m.cell.j][m.cell.up]);
            Cell live[18];
            int nLive = 0;
            Pt p[3];
            cornersOf(m.cell, p);
            for (int c3 = 0; c3 < 3; ++c3) {
                Cell around[6];
                cellsAround(p[c3], around);
                for (int a = 0; a < 6; ++a) {
                    const Cell& c = around[a];
                    if (b.isFilled(c)) continue;
                    bool dup = false;
                    for (int q = 0; q < nLive; ++q)
                        dup |= (live[q].i == c.i && live[q].j == c.j && live[q].up == c.up);
                    if (dup) continue;
                    int16_t f = frontIdx[c.i][c.j][c.up];
                    if (f >= 0) skipCell(f);
                    Cell nb[3];
                    neighboursOf(c, nb);
                    if (b.isFilled(nb[0]) || b.isFilled(nb[1]) || b.isFilled(nb[2])) live[nLive++] = c;
                }
            }
            int8_t liveWant[18][3];
            int liveBonus[18];
            for (int q = 0; q < nLive; ++q) {
                b.cornerValues(live[q], liveWant[q]);
                liveBonus[q] = b.cellBonus(live[q]).points;
            }
            scores.clear();
            int kAll = 0;
            double sumAll = 0;
            for (int u = 0; u < n; ++u) {
                int best = -1;
                const int16_t* row = &base[(size_t)u * F];
                const int16_t* ord = &order[(size_t)u * F];
                for (int t = 0; t < orderLen[u]; ++t)
                    if (!skip[ord[t]]) { best = row[ord[t]]; break; }
                for (int q = 0; q < nLive; ++q)
                    best = std::max(best, Board::bestInCell(liveWant[q], liveBonus[q], gTiles[unseen[u]]));
                if (best < 0) continue;
                ++kAll;
                sumAll += best;
                if (cand[u]) scores.push_back(best);
            }
            double ownPlayable = 0;
            for (int o = 0; o < H; ++o) {
                if (o == m.handIdx) continue;
                int fits = ownFitsAll[o];
                const int16_t* row = &ownBase[(size_t)o * F];
                for (int q = 0; q < nSkip; ++q) fits -= row[skipList[q]] >= 0;
                for (int q = 0; q < nLive; ++q) fits += Board::fitsSomeRotation(liveWant[q], gTiles[v.hand[o]]);
                if (fits) ownPlayable += gDecay > 0.0 ? 1.0 - std::pow(gDecay, fits) : 1.0;
            }
            b.undo(m, undo);
            // If they hold nothing playable, every playable tile is outside their hand.
            value = m.score - gLambda * expectedReply(scores, nCand, h, n - h, kAll, sumAll, v.poolSize, fresh) +
                    flexWeight * ownPlayable;
        }
        if (outValues) (*outValues)[k] = value;
        if (value > bestValue + 1e-9) { bestValue = value; ties = 1; pick = k; }
        else if (value > bestValue - 1e-9 && rng() % ++ties == 0) pick = k;
    }
    for (const Cell& c : b.frontier) frontIdx[c.i][c.j][c.up] = -1;
    return pick;
}


// ------------------------------------------------------------ look-ahead ----
// End-of-round settlement, shared by the real engine and the look-ahead.
// `outPlayer` is who emptied their hand, or -1 for a blocked round.
static void settleRound(const std::vector<std::vector<int>>& hand, std::vector<int>& score, int outPlayer,
                        std::mt19937_64& rng) {
    const int P = (int)hand.size();
    std::vector<int> left(P, 0);
    for (int p = 0; p < P; ++p)
        for (int id : hand[p]) left[p] += gTiles[id].sum();
    if (outPlayer >= 0) {
        score[outPlayer] += R.outBonus;
        for (int p = 0; p < P; ++p) score[outPlayer] += left[p];
    } else if (R.blocked == Blocked::EachSubtractsOwn) {
        for (int p = 0; p < P; ++p) score[p] -= left[p];
    } else {
        // Ties are settled by the other measure (tiles or total), then a coin flip.
        const bool byTiles = R.blocked == Blocked::FewestTilesNet;
        std::vector<int> order(P);
        for (int p = 0; p < P; ++p) order[p] = p;
        for (int k = P - 1; k > 0; --k) std::swap(order[k], order[rng() % (k + 1)]);
        auto key = [&](int p) {
            int tiles = (int)hand[p].size();
            return byTiles ? std::make_pair(tiles, left[p]) : std::make_pair(left[p], tiles);
        };
        int winner = order[0];
        for (int p : order)
            if (key(p) < key(winner)) winner = p;
        if (byTiles) {
            for (int p = 0; p < P; ++p) score[winner] += p == winner ? -left[p] : left[p];
        } else {
            for (int p = 0; p < P; ++p) score[winner] += left[p] - left[winner];
        }
    }
}

// A complete position that can be played forward: used to imagine the rest of
// a round once the hidden tiles have been dealt out in one possible way.
struct Sim {
    Board* b = nullptr;
    std::vector<std::vector<int>> hand;
    std::vector<int> pool;  // drawn from the back
    std::vector<int> score;
    int cur = 0, passes = 0, outPlayer = -1;
    bool over = false, blocked = false;
};

// Plays greedy turns for everyone until the round ends or `plies` turns have
// been taken (0 = no limit). Follows exactly the same rules as playRound.
static void simulate(Sim& s, int plies, std::mt19937_64& playRng, std::mt19937_64& settleRng) {
    const int P = (int)s.hand.size();
    static thread_local std::vector<Move> moves;
    for (int taken = 0; !s.over && (plies == 0 || taken < plies); ++taken) {
        const int cur = s.cur;
        s.b->legalMoves(s.hand[cur], moves);
        int drawn = 0;
        while (moves.empty() && (R.maxDraws == 0 || drawn < R.maxDraws) && !s.pool.empty()) {
            s.hand[cur].push_back(s.pool.back());
            s.pool.pop_back();
            ++drawn;
            s.score[cur] -= R.drawPenalty;
            if (R.playAfterDraw) s.b->legalMoves(s.hand[cur], moves);
            else if (R.maxDraws == 0) break;
        }
        if (moves.empty()) {
            s.score[cur] -= (R.maxDraws && drawn == R.maxDraws) ? R.failPenalty : R.emptyPenalty;
            s.passes = s.pool.empty() ? s.passes + 1 : 0;
            if (s.passes >= P) { s.over = s.blocked = true; break; }
        } else {
            s.passes = 0;
            int best = -1, ties = 0, pick = 0;
            for (int k = 0; k < (int)moves.size(); ++k) {
                if (moves[k].score > best) { best = moves[k].score; ties = 1; pick = k; }
                else if (moves[k].score == best && playRng() % ++ties == 0) pick = k;
            }
            const Move m = moves[pick];
            s.b->place(m);
            s.hand[cur][m.handIdx] = s.hand[cur].back();
            s.hand[cur].pop_back();
            s.score[cur] += m.score;
            if (s.hand[cur].empty()) { s.over = true; s.outPlayer = cur; break; }
        }
        s.cur = (cur + 1) % P;
    }
    if (s.over) settleRound(s.hand, s.score, s.outPlayer, settleRng);
}

// Rollout player. For each of its most promising moves (ranked by the
// planner), it deals the unseen tiles out in many ways consistent with what
// has been played and with what the opponents' draws rule out, plays each deal
// forward with everyone greedy, and picks the move with the best average
// result. The same deals are used for every candidate move.
static int gRollSamples = 40;  // possible deals imagined per decision
static int gRollWidth = 6;     // candidate moves examined
static int gRollHorizon = 8;   // turns played forward after the move; 0 = to the end of the round

static int chooseRollout(const View& v, const std::vector<Move>& moves, std::mt19937_64& rng) {
    const int P = (int)v.handSizes.size(), M = (int)moves.size();
    if (M == 1) return 0;
    static thread_local std::vector<double> prior;
    prior.assign(M, 0.0);
    const int plannerPick = chooseCounter(v, moves, rng, true, gFlex, &prior);
    if (R.race && v.hand.size() == 1) return plannerPick;
    std::vector<int> cand(M);
    for (int k = 0; k < M; ++k) cand[k] = k;
    std::swap(cand[0], cand[plannerPick]);  // the planner's choice is always examined, and wins ties
    std::stable_sort(cand.begin() + 1, cand.end(), [&](int a, int c) { return prior[a] > prior[c]; });
    const int K = std::min(gRollWidth, M);
    if (K == 1) return plannerPick;

    bool mine[kMaxTiles] = {false};
    for (int id : v.hand) mine[id] = true;
    std::vector<int> unseen;
    for (int id = 0; id < gNumTiles; ++id)
        if (!v.seen[id] && !mine[id]) unseen.push_back(id);
    const int n = (int)unseen.size();

    Board& b = v.board;
    std::vector<double> total(K, 0.0);
    Sim base;
    base.hand.resize(P);
    std::vector<uint8_t> used(n);
    for (int s = 0; s < gRollSamples; ++s) {
        // One possible world: opponents' hands, then the pool in a random order.
        for (int k = n - 1; k > 0; --k) std::swap(unseen[k], unseen[rng() % (k + 1)]);
        std::fill(used.begin(), used.end(), 0);
        for (int step = 1; step < P; ++step) {
            const int p = (v.self + step) % P;
            std::vector<int>& h = base.hand[p];
            h.clear();
            const int need = v.handSizes[p], fresh = std::min(v.fresh[p], need);
            for (int k = 0; k < n && (int)h.size() < need - fresh; ++k)
                if (!used[k] && !v.ruledOut[p][unseen[k]]) { used[k] = 1; h.push_back(unseen[k]); }
            for (int k = 0; k < n && (int)h.size() < need; ++k)  // unknown draws, or a shortfall
                if (!used[k]) { used[k] = 1; h.push_back(unseen[k]); }
        }
        base.pool.clear();
        for (int k = 0; k < n; ++k)
            if (!used[k]) base.pool.push_back(unseen[k]);
        const uint64_t worldSeed = rng();
        for (int c = 0; c < K; ++c) {
            const Move& m = moves[cand[c]];
            Sim sim;
            sim.b = &b;
            sim.hand = base.hand;
            sim.hand[v.self] = v.hand;
            sim.pool = base.pool;
            sim.score.assign(P, 0);
            Board::Mark mk = b.mark();
            b.place(m);
            sim.hand[v.self][m.handIdx] = sim.hand[v.self].back();
            sim.hand[v.self].pop_back();
            sim.score[v.self] += m.score;
            std::mt19937_64 world(worldSeed);
            if (sim.hand[v.self].empty()) {
                sim.over = true;
                sim.outPlayer = v.self;
                settleRound(sim.hand, sim.score, sim.outPlayer, world);
            } else {
                sim.cur = (v.self + 1) % P;
                simulate(sim, gRollHorizon, world, world);
            }
            b.rollback(mk);
            double others = 0;
            for (int p = 0; p < P; ++p)
                if (p != v.self) others += sim.score[p];
            double value = sim.score[v.self] - others / (P - 1);
            if (R.race)  // only the result matters; tiles break ties
                value = 0.01 * value + (!sim.over || sim.blocked ? 0.0 : sim.outPlayer == v.self ? 1.0 : -1.0);
            total[c] += value;
        }
    }
    b.journaling = false;
    int best = 0;
    for (int c = 1; c < K; ++c)
        if (total[c] > total[best] + 1e-9) best = c;
    return cand[best];
}

// ---------------------------------------------------------------- endgame ----
// With two players and an empty pool nothing is hidden: the opponent holds
// exactly the tiles that are not on the board or in your hand. From there the
// round is a game of perfect information and can be solved exactly.
//
// Values are margins: the points the player to move will gain from here to the
// end of the round, settlement included, minus the opponent's, with both
// playing perfectly. Search is negamax with alpha-beta and a transposition
// table; if a position needs more than the node budget it is left unsolved.
static long gEndgameBudget = 300000;

struct Endgame {
    static constexpr int INF = 30000;
    Board* b = nullptr;
    std::vector<int> hand[2];
    long nodes = 0;
    bool aborted = false;
    uint64_t hash = 0;
    struct Entry { uint64_t key; int16_t val; uint8_t flag; uint32_t gen; };  // flag: 1 exact, 2 lower, 3 upper
    std::vector<Entry> tt;
    uint32_t gen = 0;
    std::vector<std::vector<Move>> stack;

    void begin(Board& board, const std::vector<int>& h0, const std::vector<int>& h1) {
        if (tt.empty()) { tt.assign(1 << 18, Entry{0, 0, 0, 0}); stack.resize(kMaxTiles + 2); }
        b = &board;
        hand[0] = h0;
        hand[1] = h1;
        nodes = 0;
        aborted = false;
        hash = 0;
        ++gen;
    }
    static uint64_t moveKey(const Move& m) {
        uint64_t x = (uint64_t)m.cell.i | ((uint64_t)m.cell.j << 8) | ((uint64_t)m.cell.up << 16) |
                     ((uint64_t)m.v[0] << 20) | ((uint64_t)m.v[1] << 24) | ((uint64_t)m.v[2] << 28);
        x += 0x9E3779B97F4A7C15ull;
        x = (x ^ (x >> 30)) * 0xBF58476D1CE4E5B9ull;
        x = (x ^ (x >> 27)) * 0x94D049BB133111EBull;
        return x ^ (x >> 31);
    }
    int handSum(int p) const {
        int t = 0;
        for (int id : hand[p]) t += gTiles[id].sum();
        return t;
    }
    // Settlement of a blocked round, as a margin for `cur`.
    int blockedMargin(int cur) const {
        const int mine = handSum(cur), theirs = handSum(1 - cur);
        if (R.blocked != Blocked::FewestTilesNet) return theirs - mine;
        const int a = (int)hand[cur].size(), o = (int)hand[1 - cur].size();
        if (a != o) return a < o ? theirs - mine : -(mine - theirs);
        return theirs - mine;  // equal tiles: lower total wins and collects the difference
    }
    // Value for `cur` of playing m now (m.handIdx indexes hand[cur]).
    int after(int cur, const Move& m, int alpha, int beta, int ply) {
        const int idx = m.handIdx, id = hand[cur][idx];
        const Board::PlaceUndo u = b->place(m);
        hand[cur][idx] = hand[cur].back();
        hand[cur].pop_back();
        const uint64_t k = moveKey(m);
        hash ^= k;
        int v;
        if (hand[cur].empty()) v = m.score + R.outBonus + handSum(1 - cur);
        else v = m.score - solve(1 - cur, 0, -(beta - m.score), -(alpha - m.score), ply + 1);
        hash ^= k;
        if ((size_t)idx == hand[cur].size()) hand[cur].push_back(id);
        else { hand[cur].push_back(hand[cur][idx]); hand[cur][idx] = id; }
        b->unplace(m, u);
        return v;
    }
    int solve(int cur, int passes, int alpha, int beta, int ply) {
        if (aborted || ++nodes > gEndgameBudget) { aborted = true; return 0; }
        const uint64_t key = hash ^ (cur ? 0xA24BAED4963EE407ull : 0) ^ (passes ? 0x9FB21C651E98DF25ull : 0);
        Entry& e = tt[key & (tt.size() - 1)];
        const int alpha0 = alpha;
        if (e.gen == gen && e.key == key) {
            if (e.flag == 1) return e.val;
            if (e.flag == 2 && e.val >= beta) return e.val;
            if (e.flag == 3 && e.val <= alpha) return e.val;
        }
        std::vector<Move>& moves = stack[ply];
        b->legalMoves(hand[cur], moves);
        int best;
        if (moves.empty()) {
            const int pen = R.emptyPenalty;
            if (passes) best = -pen + blockedMargin(cur);  // both stuck: the round is blocked
            else best = -pen - solve(1 - cur, 1, -(beta + pen), -(alpha + pen), ply + 1);
        } else {
            std::sort(moves.begin(), moves.end(), [](const Move& a, const Move& c) { return a.score > c.score; });
            best = -INF;
            for (size_t k = 0; k < moves.size(); ++k) {
                const Move m = moves[k];
                const int v = after(cur, m, alpha, beta, ply);
                if (aborted) return 0;
                if (v > best) best = v;
                if (best > alpha) alpha = best;
                if (alpha >= beta) break;
            }
        }
        if (!aborted) {
            Entry& w = tt[key & (tt.size() - 1)];
            w.key = key;
            w.val = (int16_t)best;
            w.gen = gen;
            w.flag = best <= alpha0 ? 3 : best >= beta ? 2 : 1;
        }
        return best;
    }
    // Best of the given legal moves for `cur`. Returns the exact value, or sets aborted.
    int root(int cur, const std::vector<Move>& moves, int* bestIdx) {
        int best = -INF;
        *bestIdx = 0;
        for (size_t k = 0; k < moves.size(); ++k) {
            const int v = after(cur, moves[k], best, INF, 0);
            if (aborted) return 0;
            if (v > best) { best = v; *bestIdx = (int)k; }
        }
        return best;
    }
    int exact(int cur, const Move& m) { return after(cur, m, -INF, INF, 0); }

    // Plain minimax with no pruning and no table, to check solve() on small positions.
    int brute(int cur, int passes) {
        std::vector<Move> moves;
        b->legalMoves(hand[cur], moves);
        if (moves.empty()) {
            if (passes) return -R.emptyPenalty + blockedMargin(cur);
            return -R.emptyPenalty - brute(1 - cur, 1);
        }
        int best = -INF;
        for (const Move& m : moves) {
            const int idx = m.handIdx, id = hand[cur][idx];
            const Board::PlaceUndo u = b->place(m);
            hand[cur][idx] = hand[cur].back();
            hand[cur].pop_back();
            const int v = hand[cur].empty() ? m.score + R.outBonus + handSum(1 - cur)
                                            : m.score - brute(1 - cur, 0);
            if ((size_t)idx == hand[cur].size()) hand[cur].push_back(id);
            else { hand[cur].push_back(hand[cur][idx]); hand[cur][idx] = id; }
            b->unplace(m, u);
            best = std::max(best, v);
        }
        return best;
    }
};

static int choose(Strategy s, const View& v, const std::vector<Move>& moves, std::mt19937_64& rng) {
    if (s == Strategy::Random) return (int)(rng() % moves.size());
    if (s == Strategy::Counter) return chooseCounter(v, moves, rng, false);
    if (s == Strategy::Inferrer) return chooseCounter(v, moves, rng, true);
    if (s == Strategy::Planner) return chooseCounter(v, moves, rng, true, gFlex);
    if (s == Strategy::Rollout) return chooseRollout(v, moves, rng);
    if (s == Strategy::Flexible) {
        // Play the tile with the fewest places to go, wherever it fits.
        int count[kMaxTiles + 1] = {0}, fewest = 1 << 30, ties = 0, pick = 0;
        for (const Move& m : moves) ++count[m.handIdx];
        for (const Move& m : moves) fewest = std::min(fewest, count[m.handIdx]);
        for (int k = 0; k < (int)moves.size(); ++k)
            if (count[moves[k].handIdx] == fewest && rng() % ++ties == 0) pick = k;
        return pick;
    }
    // Greedy: highest immediate score, ties broken at random.
    int best = -1, ties = 0, pick = 0;
    for (int k = 0; k < (int)moves.size(); ++k) {
        if (moves[k].score > best) { best = moves[k].score; ties = 1; pick = k; }
        else if (moves[k].score == best && rng() % ++ties == 0) pick = k;
    }
    return pick;
}

// ----------------------------------------------------------------- round ----
static uint64_t splitmix(uint64_t x) {
    x += 0x9E3779B97F4A7C15ull;
    x = (x ^ (x >> 30)) * 0xBF58476D1CE4E5B9ull;
    x = (x ^ (x >> 27)) * 0x94D049BB133111EBull;
    return x ^ (x >> 31);
}

struct Acc {  // running mean and standard error
    double sum = 0, sq = 0;
    long n = 0;
    void add(double x) { sum += x; sq += x * x; ++n; }
    void merge(const Acc& o) { sum += o.sum; sq += o.sq; n += o.n; }
    double mean() const { return n ? sum / n : 0; }
    double se() const { return n > 1 ? std::sqrt(std::max(0.0, sq / n - mean() * mean()) / (n - 1)) : 0; }
};

struct Stats {
    long rounds = 0, blocked = 0;
    long openerTop = 0;              // rounds where the opener had the best score
    Acc turns, tilesPlaced, hexes, bridges, twoSides, draws, passes;  // per round
    Acc openerScore, otherScore;
    long held[kMaxTiles] = {0};      // rounds in which the tile reached a hand
    long stuck[kMaxTiles] = {0};     // ...and was still there at the end
    long played[kMaxTiles] = {0};
    double pointsWhenPlayed[kMaxTiles] = {0};
};

static int tripleId(int n) {
    for (int id = 0; id < gNumTiles; ++id)
        if (gTiles[id].triple() && gTiles[id].n[0] == n) return id;
    return -1;
}

// Optional per-round experiment controls.
enum class TripleRule { None, Early, Late };
struct RoundOptions {
    int ruleSeat = -1;                 // seat whose play is constrained
    int ruleTriple = -1;               // which triple (0..5) the rule is about
    TripleRule rule = TripleRule::None;  // Early: play it as soon as legal.
                                         // Late: keep it while anything else is legal.
    int watchSeat = -1;                // seat to record choice points for
    bool verifySim = false;            // self-test: replay the round with the look-ahead simulator
    // Two players, points rules only. Once the pool is empty:
    bool endgameAnalysis = false;      // measure each move against perfect play
    int perfectSeats = 0;              // bit p set: seat p plays the endgame perfectly
};
// The first moment a player could play a given triple but had an alternative.
struct ChoicePoint {
    bool seen = false;
    bool support = false;  // also held a tile with two of that number
    int pool = 0;          // tiles left in the pool at that moment
};

struct RoundResult {
    ChoicePoint choice[6];        // for the watched seat
    int stuckTriples = 0;         // bit n set if the watched seat ended holding n-n-n
    // Endgame analysis (see RoundOptions).
    bool egReached = false;       // a decision was faced with the pool empty
    int egTiles = 0;              // tiles in both hands at that moment
    int egValue = 0;              // perfect-play margin for the player then to move
    bool egValueKnown = false;
    int egDecisions[2] = {0, 0};  // solved decisions with more than one legal move
    int egOptimal[2] = {0, 0};    // ...of which the move chosen was a best move
    int egLost[2] = {0, 0};       // points given up against perfect play
    int egUnsolved = 0;           // decisions that exceeded the node budget
    int egMover = 0, egMarginThen = 0;  // who was to move, and their margin so far, at that moment
    bool egBruteChecked = false, egBruteOk = true;  // self-test: solver agrees with plain minimax
    std::vector<int> simScore;    // verifySim: the simulator's final scores
    bool simRestored = true;      // verifySim: the board came back unchanged
    std::vector<int> score;
    std::vector<int> placements;   // tiles each player placed
    std::vector<int> forcedDraws;  // times the next player then had nothing to play
    int opener = 0;
    int outPlayer = -1;  // who emptied their hand, or -1 if the round was blocked
    bool blocked = false;
};

// One round. The seed fixes the shuffle, so the deal and every later draw are
// identical whatever the strategies do: replay a seed with the seats swapped
// to compare strategies on the same tiles.
static RoundResult playRound(uint64_t seed, const std::vector<Strategy>& strat, Stats* st,
                             bool check = false, const RoundOptions* opt = nullptr) {
    const int P = (int)strat.size();
    std::mt19937_64 dealRng(splitmix(seed));
    std::mt19937_64 playRng(splitmix(seed ^ 0xA5A5A5A5A5A5A5A5ull));

    std::vector<int> pool(gNumTiles);
    for (int k = 0; k < gNumTiles; ++k) pool[k] = k;
    for (int k = gNumTiles - 1; k > 0; --k) std::swap(pool[k], pool[dealRng() % (k + 1)]);

    std::vector<std::vector<int>> hand(P);
    std::vector<uint8_t> everHeld(gNumTiles, 0), seen(gNumTiles, 0);
    auto draw = [&](int p) {
        int id = pool.back();
        pool.pop_back();
        hand[p].push_back(id);
        everHeld[id] = 1;
    };
    for (int p = 0; p < P; ++p)
        for (int k = 0; k < handSize(P); ++k) draw(p);

    RoundResult res;
    res.score.assign(P, 0);
    res.placements.assign(P, 0);
    res.forcedDraws.assign(P, 0);
    static thread_local Board board;
    board.reset();
    std::vector<int> handSizes(P);
    std::vector<Move> moves;
    std::vector<std::vector<uint8_t>> ruledOut(P, std::vector<uint8_t>(gNumTiles, 0));
    std::vector<int> fresh(P, 0);

    // ---- opening: highest triple, else the highest-value tile ----
    int rHex = 0, rBridge = 0, rTwo = 0, rDraws = 0, rPasses = 0;
    auto commit = [&](int p, const Move& m, int points) {
        int id = hand[p][m.handIdx];
        board.place(m);
        seen[id] = 1;
        hand[p][m.handIdx] = hand[p].back();
        hand[p].pop_back();
        res.score[p] += points;
        ++res.placements[p];
        if (st) {
            ++st->played[id];
            st->pointsWhenPlayed[id] += points;
        }
        rHex += m.hexes;
        rBridge += m.bridge;
        rTwo += m.twoSide;
    };

    // ---- opening ----
    int opener = -1, openIdx = -1, openScore = 0;
    const Cell centre{(int16_t)kCentre, (int16_t)kCentre, true};
    if (R.opening == Opening::HighestTriple) {
        // Highest triple opens with a bonus, else the highest-value tile without.
        int bestTriple = -1;
        for (int p = 0; p < P; ++p)
            for (int h = 0; h < (int)hand[p].size(); ++h) {
                const Tile& t = gTiles[hand[p][h]];
                if (t.triple() && t.n[0] > bestTriple) { bestTriple = t.n[0]; opener = p; openIdx = h; }
            }
        if (opener >= 0) {
            openScore = tileValue(gTiles[hand[opener][openIdx]]) + R.openTripleBonus +
                        (bestTriple == 0 ? R.openZeroExtra : 0);
        } else {
            // Compare hands by their tile values, highest first.
            std::vector<int> bestKey;
            for (int p = 0; p < P; ++p) {
                std::vector<int> key;
                for (int id : hand[p]) key.push_back(gTiles[id].sum());
                std::sort(key.rbegin(), key.rend());
                if (opener < 0 || key > bestKey) { bestKey = key; opener = p; }
            }
            openIdx = 0;
            for (int h = 1; h < (int)hand[opener].size(); ++h)
                if (gTiles[hand[opener][h]].sum() > gTiles[hand[opener][openIdx]].sum()) openIdx = h;
            openScore = tileValue(gTiles[hand[opener][openIdx]]);
        }
        const Tile& t = gTiles[hand[opener][openIdx]];
        Move m;
        m.handIdx = openIdx;
        m.cell = centre;
        for (int k = 0; k < 3; ++k) m.v[k] = t.n[k];
        m.hexes = 0;
        m.bridge = m.twoSide = false;
        m.score = openScore;
        commit(opener, m, openScore);
    } else {
        // A random player opens with any tile of their choice, for its value.
        opener = (int)(dealRng() % P);
        moves.clear();
        for (int h = 0; h < (int)hand[opener].size(); ++h) {
            const Tile& t = gTiles[hand[opener][h]];
            Move m;
            m.handIdx = h;
            m.cell = centre;
            for (int k = 0; k < 3; ++k) m.v[k] = t.n[k];
            m.hexes = 0;
            m.bridge = m.twoSide = false;
            m.score = tileValue(t);
            moves.push_back(m);
        }
        for (int p = 0; p < P; ++p) handSizes[p] = (int)hand[p].size();
        View view{board, hand[opener], handSizes, seen, ruledOut, fresh, (int)pool.size(), opener};
        const Move m = moves[choose(strat[opener], view, moves, playRng)];
        commit(opener, m, m.score);
    }
    res.opener = opener;

    // ---- main loop ----
    int cur = (opener + 1) % P, passesInARow = 0, turns = 1, winner = -1, lastPlacer = opener;
    if (opt && opt->verifySim) {
        // Play the rest of the round in the simulator, on copies of the random
        // streams, then put the board back and let the real engine play it.
        static thread_local Board before;
        before = board;
        Sim sim;
        sim.b = &board;
        sim.hand = hand;
        sim.pool = pool;
        sim.score = res.score;
        sim.cur = cur;
        std::mt19937_64 playCopy = playRng, dealCopy = dealRng;
        Board::Mark mk = board.mark();
        simulate(sim, 0, playCopy, dealCopy);
        board.rollback(mk);
        board.journaling = false;
        res.simScore = sim.score;
        res.simRestored = !std::memcmp(before.point, board.point, sizeof board.point) &&
                          !std::memcmp(before.filled, board.filled, sizeof board.filled) &&
                          !std::memcmp(before.inFrontier, board.inFrontier, sizeof board.inFrontier) &&
                          before.frontier.size() == board.frontier.size() &&
                          before.tilesPlaced == board.tilesPlaced && board.journal.empty();
        for (size_t f = 0; res.simRestored && f < board.frontier.size(); ++f)
            res.simRestored = before.frontier[f].i == board.frontier[f].i &&
                              before.frontier[f].j == board.frontier[f].j &&
                              before.frontier[f].up == board.frontier[f].up;
    }
    while (true) {
        ++turns;
        board.legalMoves(hand[cur], moves);
        if (moves.empty()) {
            if (lastPlacer >= 0) ++res.forcedDraws[lastPlacer];
            // Everyone can see this player has nothing that fits. Whatever
            // they still hold after this turn fits nowhere on today's board.
            fresh[cur] = 0;
            static thread_local std::vector<std::array<int8_t, 3>> wants;
            wants.resize(board.frontier.size());
            for (size_t f = 0; f < board.frontier.size(); ++f) board.cornerValues(board.frontier[f], wants[f].data());
            for (int id = 0; id < gNumTiles; ++id) {
                ruledOut[cur][id] = 0;
                if (seen[id]) continue;
                for (const auto& w : wants)
                    if (Board::fitsSomeRotation(w.data(), gTiles[id])) { ruledOut[cur][id] = 1; break; }
            }
        }
        lastPlacer = -1;
        int drawn = 0;
        while (moves.empty() && (R.maxDraws == 0 || drawn < R.maxDraws) && !pool.empty()) {
            draw(cur);
            ++drawn;
            res.score[cur] -= R.drawPenalty;
            if (R.playAfterDraw) {
                board.legalMoves(hand[cur], moves);
            } else {
                ++fresh[cur];  // kept unseen: it may well fit
                if (R.maxDraws == 0) break;
            }
        }
        rDraws += drawn;
        if (moves.empty()) {
            res.score[cur] -= (R.maxDraws && drawn == R.maxDraws) ? R.failPenalty : R.emptyPenalty;
            ++rPasses;
            passesInARow = pool.empty() ? passesInARow + 1 : 0;
            if (passesInARow >= P) { res.blocked = true; break; }
        } else {
            passesInARow = 0;
            for (int p = 0; p < P; ++p) handSizes[p] = (int)hand[p].size();
            if (opt && cur == opt->watchSeat)
                for (int n = 0; n < 6; ++n) {
                    if (res.choice[n].seen) continue;
                    bool with = false, without = false;
                    for (const Move& mv : moves)
                        (hand[cur][mv.handIdx] == tripleId(n) ? with : without) = true;
                    if (!with || !without) continue;
                    res.choice[n].seen = true;
                    res.choice[n].pool = (int)pool.size();
                    for (int id : hand[cur]) {
                        const Tile& t = gTiles[id];
                        if (!t.triple() && (t.n[0] == n) + (t.n[1] == n) + (t.n[2] == n) == 2)
                            res.choice[n].support = true;
                    }
                }
            if (opt && cur == opt->ruleSeat && opt->rule != TripleRule::None) {
                const int tid = tripleId(opt->ruleTriple);
                const bool keepTriple = opt->rule == TripleRule::Early;
                std::vector<Move> kept;
                for (const Move& mv : moves)
                    if ((hand[cur][mv.handIdx] == tid) == keepTriple) kept.push_back(mv);
                if (!kept.empty()) moves.swap(kept);
            }
            View view{board, hand[cur], handSizes, seen, ruledOut, fresh, (int)pool.size(), cur};
            int pick = -1;
            const bool wantPerfect = opt && ((opt->perfectSeats >> cur) & 1);
            if (opt && P == 2 && !R.race && pool.empty() && (opt->endgameAnalysis || wantPerfect)) {
                static thread_local Endgame eg;
                eg.begin(board, hand[0], hand[1]);
                int bestIdx = 0;
                const int value = eg.root(cur, moves, &bestIdx);
                if (!res.egReached) {
                    res.egReached = true;
                    res.egTiles = (int)(hand[0].size() + hand[1].size());
                    res.egValueKnown = !eg.aborted;
                    res.egValue = value;
                    res.egMover = cur;
                    res.egMarginThen = res.score[cur] - res.score[1 - cur];
                    if (opt->verifySim && !eg.aborted && res.egTiles <= 9) {
                        res.egBruteChecked = true;
                        res.egBruteOk = eg.brute(cur, 0) == value;
                    }
                }
                if (eg.aborted) {
                    ++res.egUnsolved;
                } else {
                    if (wantPerfect) pick = bestIdx;
                    else pick = choose(strat[cur], view, moves, playRng);
                    if (moves.size() > 1) {
                        const int got = pick == bestIdx ? value : eg.exact(cur, moves[pick]);
                        ++res.egDecisions[cur];
                        res.egOptimal[cur] += got == value;
                        res.egLost[cur] += value - got;
                    }
                }
            }
            if (pick < 0) pick = choose(strat[cur], view, moves, playRng);
            const Move m = moves[pick];
            commit(cur, m, m.score);
            lastPlacer = cur;
            if (hand[cur].empty()) { winner = cur; res.outPlayer = cur; break; }
        }
        cur = (cur + 1) % P;
    }

    // ---- end of round ----
    (void)winner;
    settleRound(hand, res.score, res.blocked ? -1 : res.outPlayer, dealRng);

    if (opt && opt->watchSeat >= 0)
        for (int id : hand[opt->watchSeat])
            if (gTiles[id].triple()) res.stuckTriples |= 1 << gTiles[id].n[0];
    if (check) {
        int total = board.tilesPlaced + (int)pool.size();
        for (int p = 0; p < P; ++p) total += (int)hand[p].size();
        if (total != gNumTiles) { std::fprintf(stderr, "tile count broken\n"); std::abort(); }
    }
    if (st) {
        ++st->rounds;
        st->blocked += res.blocked;
        st->turns.add(turns);
        st->tilesPlaced.add(board.tilesPlaced);
        st->hexes.add(rHex);
        st->bridges.add(rBridge);
        st->twoSides.add(rTwo);
        st->draws.add(rDraws);
        st->passes.add(rPasses);
        int top = *std::max_element(res.score.begin(), res.score.end());
        st->openerTop += (res.score[opener] == top);
        for (int p = 0; p < P; ++p) (p == opener ? st->openerScore : st->otherScore).add(res.score[p]);
        for (int id = 0; id < gNumTiles; ++id) st->held[id] += everHeld[id];
        for (int p = 0; p < P; ++p)
            for (int id : hand[p]) ++st->stuck[id];
    }
    return res;
}

// ------------------------------------------------------------------ game ----
struct GameResult {
    std::vector<int> total;
    std::vector<double> win;  // 1 for the winner, shared on a tie
    std::vector<long> placements, forcedDraws;
    int rounds = 0;
    bool drawn = false;  // race only: nobody went out
    int opener = 0;      // opener of the last round
};

static GameResult playGame(uint64_t seed, const std::vector<Strategy>& strat, Stats* st) {
    const int P = (int)strat.size();
    GameResult g;
    g.total.assign(P, 0);
    g.placements.assign(P, 0);
    g.forcedDraws.assign(P, 0);
    bool done = false;
    while (!done) {
        RoundResult r = playRound(splitmix(seed) + (uint64_t)g.rounds, strat, st);
        ++g.rounds;
        g.opener = r.opener;
        if (R.race) {  // one round decides it
            g.win.assign(P, 0.0);
            g.drawn = r.outPlayer < 0;
            if (!g.drawn) g.win[r.outPlayer] = 1.0;
            for (int p = 0; p < P; ++p) {
                g.total[p] = r.score[p];
                g.placements[p] = r.placements[p];
                g.forcedDraws[p] = r.forcedDraws[p];
            }
            return g;
        }
        for (int p = 0; p < P; ++p) {
            g.total[p] += r.score[p];
            g.placements[p] += r.placements[p];
            g.forcedDraws[p] += r.forcedDraws[p];
            if (g.total[p] >= R.target) done = true;
        }
    }
    int top = *std::max_element(g.total.begin(), g.total.end());
    int tied = (int)std::count(g.total.begin(), g.total.end(), top);
    g.win.assign(P, 0.0);
    for (int p = 0; p < P; ++p)
        if (g.total[p] == top) g.win[p] = 1.0 / tied;
    return g;
}

static bool parseStrategy(const std::string& n, Strategy& out) {
    for (int k = 0; k < kNumStrategies; ++k)
        if (n == name((Strategy)k)) { out = (Strategy)k; return true; }
    return false;
}
// Label for the results file: the planner's settings are part of what it is.
static std::string label(Strategy s) {
    char buf[96];
    if (s == Strategy::Planner)
        std::snprintf(buf, sizeof buf, "planner(flex=%g;decay=%g)", gFlex, gDecay);
    else if (s == Strategy::Rollout)
        std::snprintf(buf, sizeof buf, "rollout(samples=%d;width=%d;horizon=%d)", gRollSamples, gRollWidth,
                      gRollHorizon);
    else
        return name(s);
    return buf;
}

// ------------------------------------------------------------- results ----
// Every reported figure is also appended to a CSV file with the full
// configuration, so any number can be traced back to the run that made it.
struct RunInfo {
    FILE* out = nullptr;
    std::string stamp;
    int players = 2;
    uint64_t seed = 1;
};
static RunInfo gRun;

static void logRow(const char* experiment, const std::string& metric, double value, double se, long n) {
    if (!gRun.out) return;
    std::fprintf(gRun.out, "%s,%s,\"%s\",%d,%d,%llu,%.2f,%s,%s,%.6f,%.6f,%ld\n", gRun.stamp.c_str(),
                 R.name.c_str(), R.overrides.c_str(), gNumTiles, gRun.players,
                 (unsigned long long)gRun.seed, gLambda, experiment, metric.c_str(), value, se, n);
}
// Mean of a per-round quantity when the samples are whole games of varying
// length: total points over total rounds, with a standard error from the
// per-game residuals.
struct Ratio {
    double st = 0, sr = 0, stt = 0, srr = 0, str = 0;
    long n = 0;
    void add(double t, double r) { st += t; sr += r; stt += t * t; srr += r * r; str += t * r; ++n; }
    double mean() const { return sr ? st / sr : 0; }
    double se() const {
        if (n < 2) return 0;
        const double rho = mean(), var = (stt - 2 * rho * str + rho * rho * srr) / (n - 1);
        return std::sqrt(std::max(0.0, var) / n) / (sr / n);
    }
};
static double binomSe(double p, long n) { return n > 0 ? std::sqrt(std::max(0.0, p * (1 - p)) / n) : 0; }

// ----------------------------------------------------------- experiments ----
static std::string tileName(int id) {
    const Tile& t = gTiles[id];
    char buf[16];
    std::snprintf(buf, sizeof buf, "%d-%d-%d", t.n[0], t.n[1], t.n[2]);
    return buf;
}

// One `hero` against a table of `field` players, every seating of every seed,
// so both strategies see the same tiles from the same seats.
// Threads for the ladder and duel (--threads; 0 = one per processor core).
static int gThreads = 0;

// Runs job(i) for every i in [0, n) on gThreads threads. Jobs are handed out
// one at a time, so the order they run in varies; callers must write each
// result to its own slot and combine them afterwards in index order, which
// keeps every figure independent of the number of threads.
template <class Job>
static void parallelFor(long n, const Job& job) {
    int T = gThreads > 0 ? gThreads : (int)std::thread::hardware_concurrency();
    T = (int)std::max(1L, std::min<long>(T, n));
    std::atomic<long> next{0};
    auto worker = [&]() {
        for (long i; (i = next.fetch_add(1)) < n;) job(i);
    };
    std::vector<std::thread> pool;
    for (int t = 1; t < T; ++t) pool.emplace_back(worker);
    worker();
    for (std::thread& t : pool) t.join();
}

static void skillExperiment(Strategy hero, Strategy field, long games, int P, uint64_t seed) {
    // Play every game first, in parallel; then add them up in the original
    // order (game by game, seat by seat), so the sums are the same to the bit.
    std::vector<GameResult> played((size_t)games * P);
    parallelFor(games * P, [&](long i) {
        const long g = i / P;
        const int seat = (int)(i % P);
        std::vector<Strategy> strat(P, field);
        strat[seat] = hero;
        played[(size_t)i] = playGame(seed + (uint64_t)g, strat, nullptr);
    });
    double win = 0;
    Ratio heroPts, fieldPts;  // points per round, one sample per game
    long rounds = 0, placed[2] = {0, 0}, forced[2] = {0, 0};
    for (long g = 0; g < games; ++g)
        for (int seat = 0; seat < P; ++seat) {
            const GameResult& r = played[(size_t)g * P + seat];
            rounds += r.rounds;
            win += r.win[seat];
            double other = 0;
            for (int p = 0; p < P; ++p) {
                int s = (p == seat);
                if (!s) other += r.total[p];
                placed[s] += r.placements[p];
                forced[s] += r.forcedDraws[p];
            }
            heroPts.add(r.total[seat], r.rounds);
            fieldPts.add(other / (P - 1), r.rounds);
        }
    const long total = games * P;
    const double w = win / total;
    const std::string tag = label(hero) + "_vs_" + label(field);
    std::printf("== Skill: 1 %s vs %d %s, %ld games ==\n", name(hero), P - 1, name(field), total);
    std::printf("  %-8s wins          %6.2f%% +/- %.2f   (pure luck would be %.2f%%)\n", name(hero),
                100.0 * w, 100.0 * binomSe(w, total), 100.0 / P);
    std::printf("  %-8s points/round  %7.2f +/- %.2f\n", name(hero), heroPts.mean(), heroPts.se());
    std::printf("  %-8s points/round  %7.2f +/- %.2f\n", name(field), fieldPts.mean(), fieldPts.se());
    const double f1 = (double)forced[1] / placed[1], f0 = (double)forced[0] / placed[0];
    std::printf("  next player has no play after a move by %-8s %5.2f%%\n", name(hero), 100.0 * f1);
    std::printf("  next player has no play after a move by %-8s %5.2f%%\n", name(field), 100.0 * f0);
    std::printf("  rounds per game      %7.2f\n\n", (double)rounds / total);
    logRow("skill", tag + ":hero_win_rate", w, binomSe(w, total), total);
    logRow("skill", tag + ":hero_points_per_round", heroPts.mean(), heroPts.se(), heroPts.n);
    logRow("skill", tag + ":field_points_per_round", fieldPts.mean(), fieldPts.se(), fieldPts.n);
    logRow("skill", tag + ":no_play_after_hero_move", f1, binomSe(f1, placed[1]), placed[1]);
    logRow("skill", tag + ":no_play_after_field_move", f0, binomSe(f0, placed[0]), placed[0]);
    logRow("skill", tag + ":rounds_per_game", (double)rounds / total, 0, total);
}

static void selfPlayExperiment(long games, int P, uint64_t seed) {
    Stats st;
    std::vector<Strategy> strat(P, Strategy::Greedy);
    for (long g = 0; g < games; ++g) playGame(seed + 0x1000000ull + (uint64_t)g, strat, &st);
    const long n = st.rounds;
    const double R_ = (double)n;
    std::printf("== All-greedy table, %d players, %ld rounds ==\n", P, n);
    auto line = [&](const char* label, const char* key, const Acc& a) {
        std::printf("  %-26s %7.3f +/- %.3f\n", label, a.mean(), a.se());
        logRow("selfplay", key, a.mean(), a.se(), a.n);
    };
    line("turns per round", "turns_per_round", st.turns);
    line("tiles placed per round", "tiles_placed_per_round", st.tilesPlaced);
    line("hexagons per round", "hexagons_per_round", st.hexes);
    line("bridges per round", "bridges_per_round", st.bridges);
    line("two-sided matches per round", "two_side_matches_per_round", st.twoSides);
    line("tiles drawn per round", "tiles_drawn_per_round", st.draws);
    line("failed turns per round", "failed_turns_per_round", st.passes);
    line("opener points per round", "opener_points_per_round", st.openerScore);
    line("other points per round", "other_points_per_round", st.otherScore);
    const double blocked = st.blocked / R_, top = st.openerTop / R_;
    std::printf("  blocked rounds             %6.2f%% +/- %.2f\n", 100 * blocked, 100 * binomSe(blocked, n));
    std::printf("  opener has top score       %6.2f%% +/- %.2f   (even odds would be %.2f%%)\n\n", 100 * top,
                100 * binomSe(top, n), 100.0 / P);
    logRow("selfplay", "blocked_round_rate", blocked, binomSe(blocked, n), n);
    logRow("selfplay", "opener_top_score_rate", top, binomSe(top, n), n);

    std::vector<int> order;
    for (int id = 0; id < gNumTiles; ++id) order.push_back(id);
    auto stuckRate = [&](int id) { return st.held[id] ? (double)st.stuck[id] / st.held[id] : 0.0; };
    std::sort(order.begin(), order.end(), [&](int a, int b) { return stuckRate(a) > stuckRate(b); });
    auto row = [&](int id) {
        std::printf("  %s   stuck %5.1f%%   avg points when played %6.2f\n", tileName(id).c_str(),
                    100.0 * stuckRate(id), st.played[id] ? st.pointsWhenPlayed[id] / st.played[id] : 0.0);
    };
    std::printf("== Triples (stuck = still in a hand at round end, of times held) ==\n");
    for (int id = 0; id < gNumTiles; ++id)
        if (gTiles[id].triple()) row(id);
    std::printf("== Five tiles most often stuck ==\n");
    for (int k = 0; k < 5; ++k) row(order[k]);
    std::printf("== Five tiles least often stuck ==\n");
    for (int k = 0; k < 5; ++k) row(order[gNumTiles - 1 - k]);
    std::printf("\n");
    for (int id = 0; id < gNumTiles; ++id) {  // the full per-tile table goes to the file
        logRow("selfplay", "stuck_rate:" + tileName(id), stuckRate(id), binomSe(stuckRate(id), st.held[id]),
               st.held[id]);
        logRow("selfplay", "points_when_played:" + tileName(id),
               st.played[id] ? st.pointsWhenPlayed[id] / st.played[id] : 0.0, 0, st.played[id]);
    }
}

static Strategy gHero = Strategy::Inferrer, gField = Strategy::Greedy;  // for duel, rounds and triples

// Round-level head-to-head for slow players. Each deal is played once with the
// hero in every seat against a table of the field; the hero's margin (own round
// score minus the opponents' average) is averaged over the seatings, so the luck
// of the deal largely cancels. Runs on two threads.
struct RoundDuel {
    Acc margin;          // one sample per deal
    Acc heroPts, fieldPts;
    long top = 0, n = 0; // rounds in which the hero had the best score (ties count half)
    double topShare = 0;
};
static void roundDuelWorker(uint64_t seed, long from, long to, int P, RoundDuel* out) {
    for (long g = from; g < to; ++g) {
        double d = 0;
        for (int seat = 0; seat < P; ++seat) {
            std::vector<Strategy> strat(P, gField);
            strat[seat] = gHero;
            RoundResult r = playRound(splitmix(seed ^ 0x51ED270Bull) + (uint64_t)g, strat, nullptr);
            double others = 0;
            int best = -(1 << 30), tied = 0;
            for (int p = 0; p < P; ++p) {
                if (p != seat) others += r.score[p];
                if (r.score[p] > best) { best = r.score[p]; tied = 1; }
                else if (r.score[p] == best) ++tied;
            }
            d += r.score[seat] - others / (P - 1);
            out->heroPts.add(r.score[seat]);
            out->fieldPts.add(others / (P - 1));
            if (r.score[seat] == best) out->topShare += 1.0 / tied;
            ++out->n;
        }
        out->margin.add(d / P);
    }
}
static void roundDuelExperiment(long rounds, int P, uint64_t seed) {
    RoundDuel part[2];
    std::thread t0(roundDuelWorker, seed, 0L, rounds / 2, P, &part[0]);
    std::thread t1(roundDuelWorker, seed, rounds / 2, rounds, P, &part[1]);
    t0.join();
    t1.join();
    RoundDuel& a = part[0];
    a.margin.merge(part[1].margin);
    a.heroPts.merge(part[1].heroPts);
    a.fieldPts.merge(part[1].fieldPts);
    a.topShare += part[1].topShare;
    a.n += part[1].n;
    const double top = a.topShare / a.n;
    const std::string tag = label(gHero) + "_vs_" + label(gField);
    std::printf("== Rounds: 1 %s vs %d %s, %ld deals x %d seatings ==\n", label(gHero).c_str(), P - 1,
                label(gField).c_str(), a.margin.n, P);
    std::printf("  hero margin per round   %+7.2f +/- %.2f\n", a.margin.mean(), a.margin.se());
    std::printf("  hero points per round   %7.2f      field %7.2f\n", a.heroPts.mean(), a.fieldPts.mean());
    std::printf("  hero has the top score  %6.2f%% +/- %.2f   (even odds would be %.2f%%)\n\n", 100 * top,
                100 * binomSe(top, a.n), 100.0 / P);
    logRow("rounds", tag + ":hero_margin_per_round", a.margin.mean(), a.margin.se(), a.margin.n);
    logRow("rounds", tag + ":hero_points_per_round", a.heroPts.mean(), a.heroPts.se(), a.heroPts.n);
    logRow("rounds", tag + ":field_points_per_round", a.fieldPts.mean(), a.fieldPts.se(), a.fieldPts.n);
    logRow("rounds", tag + ":hero_top_score_rate", top, binomSe(top, a.n), a.n);
}

// Endgame study (two players, points rules). Every deal is played twice from
// each seat: once normally, with each endgame move measured against perfect
// play, and once with the hero switching to perfect play when the pool empties.
struct EndgameStats {
    long rounds = 0, reached = 0, clean = 0, unsolved = 0, decisions = 0;
    Acc tiles, value;
    Acc lost[2];           // points given up per endgame: [0] field, [1] hero
    long dec[2] = {0, 0}, opt[2] = {0, 0};
    Acc gain, gainReached; // change in the hero's round margin from perfect endgame play
};
static void endgameWorker(uint64_t seed, long from, long to, EndgameStats* out) {
    for (long g = from; g < to; ++g) {
        double d = 0;
        for (int seat = 0; seat < 2; ++seat) {
            std::vector<Strategy> strat(2, gField);
            strat[seat] = gHero;
            const uint64_t rs = splitmix(seed ^ 0xE4D6A3E5ull) + (uint64_t)g;
            RoundOptions a;
            a.endgameAnalysis = true;
            const RoundResult base = playRound(rs, strat, nullptr, false, &a);
            ++out->rounds;
            if (!base.egReached) continue;  // identical without an endgame
            ++out->reached;
            out->tiles.add(base.egTiles);
            out->unsolved += base.egUnsolved;
            out->decisions += base.egDecisions[0] + base.egDecisions[1] + base.egUnsolved;
            if (base.egValueKnown) out->value.add(std::abs(base.egValue));
            if (base.egUnsolved == 0) {
                ++out->clean;
                for (int p = 0; p < 2; ++p) {
                    out->lost[p == seat].add(base.egLost[p]);
                    out->dec[p == seat] += base.egDecisions[p];
                    out->opt[p == seat] += base.egOptimal[p];
                }
            }
            RoundOptions b;
            b.perfectSeats = 1 << seat;
            const RoundResult perfect = playRound(rs, strat, nullptr, false, &b);
            const double delta = (perfect.score[seat] - perfect.score[1 - seat]) -
                                 (base.score[seat] - base.score[1 - seat]);
            out->gainReached.add(delta);
            d += delta;
        }
        out->gain.add(d / 2);
    }
}
static void endgameExperiment(long rounds, uint64_t seed) {
    EndgameStats part[2];
    std::thread t0(endgameWorker, seed, 0L, rounds / 2, &part[0]);
    std::thread t1(endgameWorker, seed, rounds / 2, rounds, &part[1]);
    t0.join();
    t1.join();
    EndgameStats& a = part[0];
    const EndgameStats& b = part[1];
    a.rounds += b.rounds; a.reached += b.reached; a.clean += b.clean;
    a.unsolved += b.unsolved; a.decisions += b.decisions;
    a.tiles.merge(b.tiles); a.value.merge(b.value); a.gain.merge(b.gain); a.gainReached.merge(b.gainReached);
    for (int k = 0; k < 2; ++k) { a.lost[k].merge(b.lost[k]); a.dec[k] += b.dec[k]; a.opt[k] += b.opt[k]; }
    const std::string hero = label(gHero), field = label(gField), tag = hero + "_vs_" + field;
    const double reach = (double)a.reached / a.rounds, uns = a.decisions ? (double)a.unsolved / a.decisions : 0;
    std::printf("== Endgame: %s vs %s, 2 players, %ld rounds ==\n", hero.c_str(), field.c_str(), a.rounds);
    std::printf("  rounds with an endgame decision   %6.2f%% +/- %.2f\n", 100 * reach, 100 * binomSe(reach, a.rounds));
    std::printf("  tiles in hand when it starts      %6.2f +/- %.2f\n", a.tiles.mean(), a.tiles.se());
    std::printf("  size of the perfect-play margin   %6.2f +/- %.2f points\n", a.value.mean(), a.value.se());
    std::printf("  decisions too large to solve      %6.2f%%   (budget %ld positions)\n", 100 * uns, gEndgameBudget);
    const char* who[2] = {"field", "hero"};
    const std::string names[2] = {field, hero};
    for (int k = 1; k >= 0; --k) {
        const double o = a.dec[k] ? (double)a.opt[k] / a.dec[k] : 0;
        std::printf("  %-5s %-28s gives up %5.2f +/- %.2f points per endgame; best move found %5.1f%% of the time\n",
                    who[k], names[k].c_str(), a.lost[k].mean(), a.lost[k].se(), 100 * o);
        logRow("endgame", tag + ":" + who[k] + "_points_lost_per_endgame", a.lost[k].mean(), a.lost[k].se(), a.lost[k].n);
        logRow("endgame", tag + ":" + who[k] + "_best_move_rate", o, binomSe(o, a.dec[k]), a.dec[k]);
    }
    std::printf("  hero switching to perfect endgame play gains\n");
    std::printf("      %+6.2f +/- %.2f points per round overall\n", a.gain.mean(), a.gain.se());
    std::printf("      %+6.2f +/- %.2f points per round that reaches an endgame\n\n", a.gainReached.mean(),
                a.gainReached.se());
    logRow("endgame", tag + ":endgame_reached_rate", reach, binomSe(reach, a.rounds), a.rounds);
    logRow("endgame", tag + ":tiles_at_start", a.tiles.mean(), a.tiles.se(), a.tiles.n);
    logRow("endgame", tag + ":abs_perfect_margin", a.value.mean(), a.value.se(), a.value.n);
    logRow("endgame", tag + ":unsolved_decision_rate", uns, binomSe(uns, a.decisions), a.decisions);
    logRow("endgame", tag + ":perfect_play_gain_per_round", a.gain.mean(), a.gain.se(), a.gain.n);
    logRow("endgame", tag + ":perfect_play_gain_per_endgame_round", a.gainReached.mean(), a.gainReached.se(),
           a.gainReached.n);
}

// Race variant: every pairing of the race players, both seats, same deals.
static void raceExperiment(long games, int P, uint64_t seed) {
    const Strategy ladder[] = {Strategy::Random, Strategy::Flexible, Strategy::Counter, Strategy::Inferrer,
                               Strategy::Planner};
    const int L = 5;
    std::printf("== Race: 1 hero vs %d of the field, %ld games per pairing ==\n", P - 1, games * P);
    std::printf("  %-9s %-9s  hero wins        draws    hero win share of decided games\n", "hero", "field");
    for (int a = 0; a < L; ++a)
        for (int b = 0; b < a; ++b) {
            double win = 0;
            long draws = 0, placed[2] = {0, 0}, forced[2] = {0, 0};
            Acc turns;
            for (long g = 0; g < games; ++g)
                for (int seat = 0; seat < P; ++seat) {
                    std::vector<Strategy> strat(P, ladder[b]);
                    strat[seat] = ladder[a];
                    GameResult r = playGame(seed + (uint64_t)g, strat, nullptr);
                    win += r.win[seat];
                    draws += r.drawn;
                    for (int p = 0; p < P; ++p) {
                        placed[p == seat] += r.placements[p];
                        forced[p == seat] += r.forcedDraws[p];
                    }
                }
            const long total = games * P, decided = total - draws;
            const double w = win / total, d = (double)draws / total, share = decided ? win / decided : 0;
            std::printf("  %-9s %-9s  %6.2f%% +/- %.2f  %6.2f%%  %6.2f%% +/- %.2f   (luck: %.2f%%)\n",
                        name(ladder[a]), name(ladder[b]), 100 * w, 100 * binomSe(w, total), 100 * d,
                        100 * share, 100 * binomSe(share, decided), 100.0 / P);
            const std::string tag = std::string(name(ladder[a])) + "_vs_" + name(ladder[b]);
            logRow("race", tag + ":hero_win_rate", w, binomSe(w, total), total);
            logRow("race", tag + ":draw_rate", d, binomSe(d, total), total);
            logRow("race", tag + ":hero_share_of_decided", share, binomSe(share, decided), decided);
            const double f1 = (double)forced[1] / placed[1], f0 = (double)forced[0] / placed[0];
            logRow("race", tag + ":no_play_after_hero_move", f1, binomSe(f1, placed[1]), placed[1]);
            logRow("race", tag + ":no_play_after_field_move", f0, binomSe(f0, placed[0]), placed[0]);
        }
    // How the game itself behaves when everyone plays the strongest race player.
    Stats st;
    long openerWins = 0, draws = 0, n = games * 2;
    std::vector<Strategy> strat(P, Strategy::Planner);
    for (long g = 0; g < n; ++g) {
        GameResult r = playGame(seed + 0x2000000ull + (uint64_t)g, strat, &st);
        draws += r.drawn;
        openerWins += !r.drawn && r.win[r.opener] > 0;
    }
    const double dr = (double)draws / n, ow = (double)openerWins / std::max(1L, n - draws);
    std::printf("\n== All-planner table, %d players, %ld games ==\n", P, n);
    std::printf("  drawn games               %6.2f%% +/- %.2f\n", 100 * dr, 100 * binomSe(dr, n));
    std::printf("  opener wins (of decided)  %6.2f%% +/- %.2f   (even odds would be %.2f%%)\n", 100 * ow,
                100 * binomSe(ow, n - draws), 100.0 / P);
    std::printf("  turns per game            %7.2f +/- %.2f\n", st.turns.mean(), st.turns.se());
    std::printf("  tiles placed per game     %7.2f +/- %.2f\n", st.tilesPlaced.mean(), st.tilesPlaced.se());
    std::printf("  tiles drawn per game      %7.2f +/- %.2f\n\n", st.draws.mean(), st.draws.se());
    logRow("race", "planner_selfplay:draw_rate", dr, binomSe(dr, n), n);
    logRow("race", "planner_selfplay:opener_win_share", ow, binomSe(ow, n - draws), n - draws);
    logRow("race", "planner_selfplay:turns_per_game", st.turns.mean(), st.turns.se(), st.turns.n);
    logRow("race", "planner_selfplay:tiles_placed_per_game", st.tilesPlaced.mean(), st.tilesPlaced.se(), n);
    logRow("race", "planner_selfplay:tiles_drawn_per_game", st.draws.mean(), st.draws.se(), n);
    std::printf("== Triples in the all-planner games (stuck = still in a hand at the end) ==\n");
    for (int id = 0; id < gNumTiles; ++id)
        if (gTiles[id].triple()) {
            const double sr = st.held[id] ? (double)st.stuck[id] / st.held[id] : 0;
            std::printf("  %s   stuck %5.1f%%\n", tileName(id).c_str(), 100 * sr);
            logRow("race", "planner_selfplay:stuck_rate:" + tileName(id), sr, binomSe(sr, st.held[id]), st.held[id]);
        }
    std::printf("\n");
}

// Does it pay to play a triple at once, or to hold it back?
// An inferrer plays a greedy opponent. Each deal is played three ways from
// each seat: normally, with the triple forced out at the first chance, and
// with the triple held until nothing else can be played. Only the rule
// differs, so the change in the round margin (own score minus opponent's) is
// the effect of the rule. Rounds where the choice never came up are skipped.
struct TripleStats {
    // [triple][rule: 0 early, 1 late][class: 0 all, 1 with support, 2 without,
    //                                        3 pool at least half full, 4 pool under half]
    Acc delta[6][2][5];
    long rounds = 0, stuckBase[6] = {0}, stuckLate[6] = {0}, choices[6] = {0};
};

static void tripleWorker(uint64_t seed, long from, long to, TripleStats* out) {
    const std::vector<Strategy> lineup[2] = {{gHero, gField}, {gField, gHero}};
    const int halfPool = (gNumTiles - 2 * handSize(2)) / 2;
    for (long g = from; g < to; ++g)
        for (int seat = 0; seat < 2; ++seat) {
            uint64_t rs = splitmix(seed) + (uint64_t)g;
            RoundOptions opt;
            opt.watchSeat = seat;
            RoundResult base = playRound(rs, lineup[seat], nullptr, false, &opt);
            const int baseMargin = base.score[seat] - base.score[1 - seat];
            ++out->rounds;
            for (int n = 0; n < 6; ++n) {
                if (!base.choice[n].seen) continue;
                ++out->choices[n];
                out->stuckBase[n] += (base.stuckTriples >> n) & 1;
                for (int r = 0; r < 2; ++r) {
                    opt.ruleSeat = seat;
                    opt.ruleTriple = n;
                    opt.rule = r == 0 ? TripleRule::Early : TripleRule::Late;
                    RoundResult v = playRound(rs, lineup[seat], nullptr, false, &opt);
                    const double d = (v.score[seat] - v.score[1 - seat]) - baseMargin;
                    if (r == 1) out->stuckLate[n] += (v.stuckTriples >> n) & 1;
                    out->delta[n][r][0].add(d);
                    out->delta[n][r][base.choice[n].support ? 1 : 2].add(d);
                    out->delta[n][r][base.choice[n].pool >= halfPool ? 3 : 4].add(d);
                }
            }
        }
}

static void tripleExperiment(long rounds, uint64_t seed) {
    TripleStats part[2];
    std::thread t0(tripleWorker, seed, 0L, rounds / 2, &part[0]);
    std::thread t1(tripleWorker, seed, rounds / 2, rounds, &part[1]);
    t0.join();
    t1.join();
    TripleStats& a = part[0];
    const TripleStats& b = part[1];
    a.rounds += b.rounds;
    for (int n = 0; n < 6; ++n) {
        a.choices[n] += b.choices[n];
        a.stuckBase[n] += b.stuckBase[n];
        a.stuckLate[n] += b.stuckLate[n];
        for (int r = 0; r < 2; ++r)
            for (int c = 0; c < 5; ++c) a.delta[n][r][c].merge(b.delta[n][r][c]);
    }
    std::printf("== Triple timing: %s (weight %.1f) vs %s, 2 players, %ld rounds ==\n", label(gHero).c_str(),
                gLambda, name(gField), a.rounds);
    std::printf("Figures are the change in round margin, in points, against normal play.\n\n");
    const char* cls[5] = {"all", "holding a matching double", "no matching double",
                          "pool at least half full", "pool under half full"};
    const char* key[5] = {"all", "with_double", "without_double", "pool_half_or_more", "pool_under_half"};
    for (int n = 0; n < 6; ++n) {
        std::printf("== %d-%d-%d: choice arose in %.1f%% of rounds (%ld) ==\n", n, n, n,
                    100.0 * a.choices[n] / a.rounds, a.choices[n]);
        const double sb = (double)a.stuckBase[n] / std::max(1L, a.choices[n]);
        const double sl = (double)a.stuckLate[n] / std::max(1L, a.choices[n]);
        std::printf("  ended stuck with it: normal %.1f%%, holding back %.1f%%\n", 100 * sb, 100 * sl);
        const std::string t = label(gHero) + "_vs_" + label(gField) + ":triple" + std::to_string(n);
        logRow("triples", t + ":choice_rate", (double)a.choices[n] / a.rounds, 0, a.rounds);
        logRow("triples", t + ":stuck_rate_normal", sb, binomSe(sb, a.choices[n]), a.choices[n]);
        logRow("triples", t + ":stuck_rate_hold_back", sl, binomSe(sl, a.choices[n]), a.choices[n]);
        for (int c = 0; c < 5; ++c) {
            std::printf("  %-26s play at once %+6.2f +/- %.2f   hold back %+6.2f +/- %.2f   (n=%ld)\n", cls[c],
                        a.delta[n][0][c].mean(), a.delta[n][0][c].se(), a.delta[n][1][c].mean(),
                        a.delta[n][1][c].se(), a.delta[n][0][c].n);
            logRow("triples", t + ":margin_change_play_at_once:" + key[c], a.delta[n][0][c].mean(),
                   a.delta[n][0][c].se(), a.delta[n][0][c].n);
            logRow("triples", t + ":margin_change_hold_back:" + key[c], a.delta[n][1][c].mean(),
                   a.delta[n][1][c].se(), a.delta[n][1][c].n);
        }
        std::printf("\n");
    }
}

// ------------------------------------------------------------- self-test ----
#define CHECK(cond, msg) \
    do { if (!(cond)) { std::printf("FAIL: %s\n", msg); return 1; } } while (0)

static int selfTest() {
    R = Rules::wikipedia();    // independent of the command-line default (D-024)
    gFlex = 5.0;
    gDecay = 0.5;
    buildTiles(true);
    CHECK(gNumTiles == 76, "76-tile count");
    buildTiles(false);
    CHECK(gNumTiles == 56, "56-tile count");
    // Geometry: neighbour k shares exactly the two corners other than corner k,
    // and every point is a corner of all six cells around it.
    for (int up = 0; up < 2; ++up) {
        Cell c{10, 10, (bool)up};
        Pt p[3], q[3];
        Cell nb[3];
        cornersOf(c, p);
        neighboursOf(c, nb);
        for (int k = 0; k < 3; ++k) {
            cornersOf(nb[k], q);
            CHECK(nb[k].up != c.up, "neighbour orientation");
            for (int a = 0; a < 3; ++a) {
                bool sharedCorner = false;
                for (int b = 0; b < 3; ++b) sharedCorner |= (p[a].i == q[b].i && p[a].j == q[b].j);
                CHECK(sharedCorner == (a != k), "neighbour geometry");
            }
        }
    }
    Cell around[6];
    cellsAround({10, 10}, around);
    for (int k = 0; k < 6; ++k) {
        Pt q[3];
        cornersOf(around[k], q);
        bool has = false;
        for (int b = 0; b < 3; ++b) has |= (q[b].i == 10 && q[b].j == 10);
        CHECK(has, "cellsAround");
    }
    // Scoring on a hand-built hexagon of fives, under two rule sets.
    for (int pass = 0; pass < 2; ++pass) {
        R = pass ? Rules::pressman() : Rules::wikipedia();
        static Board b;
        b.reset();
        auto fives = [](Cell c) {
            Move m;
            m.cell = c;
            m.handIdx = 0;
            for (int q = 0; q < 3; ++q) m.v[q] = 5;
            return m;
        };
        cellsAround({20, 20}, around);
        for (int k = 0; k < 5; ++k) {
            Move m = fives(around[k]);
            CHECK(b.evaluate(m, 15) && m.score == 15, "plain placement");
            b.place(m);
        }
        Move six = fives(around[5]);  // matches two sides and closes the hexagon
        CHECK(b.evaluate(six, 15) && six.hexes == 1 && !six.bridge && !six.twoSide && six.score == 65,
              "hexagon scoring");
        Move bad = six;
        bad.v[0] = 4;
        CHECK(!b.evaluate(bad, 14), "mismatch rejected");
        // Bridge: U(31,30) shares a side with D(30,30) and its far corner (32,30)
        // touches the otherwise separate tile U(32,29).
        b.place(fives({30, 30, true}));
        b.place(fives({30, 30, false}));
        b.place(fives({32, 29, true}));
        Move bridge = fives({31, 30, true});
        CHECK(b.evaluate(bridge, 15) && bridge.bridge && !bridge.twoSide && bridge.score == 15 + R.bridge,
              "bridge scoring");
        b.place(bridge);
        // Adding to the bridge: D(31,29) now matches two sides, no hexagon.
        Move two = fives({31, 29, false});
        CHECK(b.evaluate(two, 15) && two.twoSide && !two.bridge && two.hexes == 0 &&
                  two.score == 15 + R.twoSide, "two-sided scoring");
    }
    // Tile conservation and no crashes: every preset, both tile sets, 2-6 players.
    const char* presets[4] = {"wikipedia", "pressman", "goliath", "race"};
    for (int pr = 0; pr < 4; ++pr)
        for (int all = 0; all < 2; ++all) {
            Rules::preset(presets[pr], R);
            R.allTiles = all;
            buildTiles(all);
            for (int P = 2; P <= 6; ++P)
                for (uint64_t s = 0; s < 600; ++s) {
                    std::vector<Strategy> strat(P, s % 2 ? Strategy::Greedy : Strategy::Random);
                    if (s % 10 == 0) strat[s % P] = Strategy::Counter;
                    if (s % 10 == 5) strat[s % P] = Strategy::Inferrer;
                    if (s % 10 == 3) strat[s % P] = Strategy::Planner;
                    if (s % 10 == 7) strat[s % P] = Strategy::Flexible;
                    playRound(s, strat, nullptr, true);
                }
        }
    // The look-ahead simulator must agree with the real engine move for move,
    // and must hand the board back exactly as it found it.
    for (int pr = 0; pr < 4; ++pr) {
        Rules::preset(presets[pr], R);
        buildTiles(false);
        for (int P = 2; P <= 4; ++P)
            for (uint64_t s = 0; s < 400; ++s) {
                std::vector<Strategy> strat(P, Strategy::Greedy);
                RoundOptions opt;
                opt.verifySim = true;
                RoundResult r = playRound(s, strat, nullptr, true, &opt);
                CHECK(r.simRestored, "look-ahead restores the board");
                CHECK(r.simScore == r.score, "look-ahead simulator matches the engine");
            }
        gRollSamples = 3;
        gRollWidth = 3;
        for (uint64_t s = 0; s < 40; ++s) {
            std::vector<Strategy> strat{Strategy::Rollout, s % 2 ? Strategy::Planner : Strategy::Rollout};
            CHECK(playRound(s, strat, nullptr, true).score == playRound(s, strat, nullptr, true).score,
                  "rollout reproducible");
        }
        gRollSamples = 40;
        gRollWidth = 6;
    }
    // Endgame solver: agrees with plain minimax on small positions, and when
    // both players follow it the round ends on exactly the margin it promised.
    for (int pr = 0; pr < 3; ++pr) {
        Rules::preset(presets[pr], R);
        buildTiles(false);
        long brute = 0, promised = 0;
        for (uint64_t s = 0; s < 800; ++s) {
            std::vector<Strategy> strat(2, Strategy::Greedy);
            RoundOptions opt;
            opt.verifySim = true;
            opt.perfectSeats = 3;
            RoundResult r = playRound(s, strat, nullptr, true, &opt);
            if (!r.egReached) continue;
            if (r.egBruteChecked) { ++brute; CHECK(r.egBruteOk, "endgame solver matches plain minimax"); }
            if (r.egUnsolved == 0 && r.egValueKnown) {
                ++promised;
                const int m = r.egMover;
                CHECK((r.score[m] - r.score[1 - m]) - r.egMarginThen == r.egValue,
                      "perfect play delivers the solved margin");
            }
        }
        CHECK(brute > 5 && promised > 30, "endgame checks ran");
    }
    // Same seed, same result.
    R = Rules::wikipedia();
    buildTiles(false);
    std::vector<Strategy> c{Strategy::Inferrer, Strategy::Counter};
    CHECK(playRound(7, c, nullptr, true).score == playRound(7, c, nullptr, true).score, "reproducible");
    std::printf("self-test passed\n");
    return 0;
}

static void usage(const char* prog) {
    std::printf(
        "usage: %s [options]\n"
        "  --exp NAME       ladder | selfplay | triples | duel | rounds | endgame | all (ladder + selfplay;\n"
        "                   default). duel plays whole games; rounds plays single rounds on two\n"
        "                   threads and is the one to use for the slow rollout player\n"
        "  --hero NAME      for duel, rounds and triples: random greedy counter inferrer flexible\n"
        "                   planner rollout\n"
        "  --field NAME     the opponents in duel and triples (defaults: inferrer vs greedy)\n"
        "  --games N        games per seating for ladder/selfplay (default 5000)\n"
        "  --rounds N       deals for the rounds and triples experiments (default 100000)\n"
        "  --budget N       endgame: positions searched per decision before giving up\n"
        "                   (default 300000)\n"
        "  --samples N      rollout: possible deals imagined per decision (default 40)\n"
        "  --width N        rollout: candidate moves examined (default 6)\n"
        "  --horizon N      rollout: turns played forward after the move; 0 = to the end of\n"
        "                   the round (default 8)\n"
        "  --players N      2 to 6 (default 2; triples is always 2)\n"
        "  --seed S         base seed (default 1)\n"
        "  --threads N      threads for ladder and duel (default: one per core); results do\n"
        "                   not depend on it\n"
        "  --weight W       how much the counter values a point denied (default 1)\n"
        "  --flex W         how much the planner values each own tile that still fits\n"
        "                   (default 5 points; 1 tile in a race)\n"
        "  --decay D        planner: a tile with k places left counts 1 - D^k\n"
        "                   (default 0.5; 0 in a race)\n"
        "  --rules NAME     pressman (default) | wikipedia | goliath | race\n"
        "                   race: no points, first to empty their hand wins. It runs its\n"
        "                   own experiment; use --set draws=0 to draw until something fits\n"
        "  --tiles N        56 (default) or 76 (adds the mirror-image tiles)\n"
        "  --set KEY=VALUE  override one rule; may be repeated. Keys: draws drawPenalty\n"
        "                   failPenalty emptyPenalty bridge twoSide hex1 hex2 hex3 out target\n"
        "                   openBonus zeroExtra opening=triple|random\n"
        "                   blocked=difference|fewest|subtract\n"
        "  --out FILE       append results as CSV (default results.csv; 'none' to disable)\n"
        "  --selftest       run the built-in checks\n",
        prog);
}

int main(int argc, char** argv) {
    std::string exp = "all", outPath = "results.csv";
    long games = 5000, rounds = 100000;
    bool allTiles = false;
    std::vector<std::string> sets;
    R = Rules::pressman();     // the default rule set (D-024); --rules replaces it
    for (int a = 1; a < argc; ++a) {
        const std::string arg = argv[a];
        auto next = [&]() -> std::string {
            if (a + 1 >= argc) { usage(argv[0]); std::exit(1); }
            return argv[++a];
        };
        if (arg == "--selftest") return selfTest();
        else if (arg == "--help" || arg == "-h") { usage(argv[0]); return 0; }
        else if (arg == "--exp") exp = next();
        else if (arg == "--games") games = std::atol(next().c_str());
        else if (arg == "--rounds") rounds = std::atol(next().c_str());
        else if (arg == "--players") gRun.players = std::atoi(next().c_str());
        else if (arg == "--seed") gRun.seed = std::strtoull(next().c_str(), nullptr, 10);
        else if (arg == "--threads") gThreads = std::max(0, std::atoi(next().c_str()));
        else if (arg == "--weight") gLambda = std::atof(next().c_str());
        else if (arg == "--flex") gFlex = std::atof(next().c_str());
        else if (arg == "--decay") gDecay = std::atof(next().c_str());
        else if (arg == "--budget") gEndgameBudget = std::atol(next().c_str());
        else if (arg == "--samples") gRollSamples = std::max(1, std::atoi(next().c_str()));
        else if (arg == "--width") gRollWidth = std::max(1, std::atoi(next().c_str()));
        else if (arg == "--horizon") gRollHorizon = std::max(0, std::atoi(next().c_str()));
        else if (arg == "--hero") { if (!parseStrategy(next(), gHero)) { usage(argv[0]); return 1; } }
        else if (arg == "--field") { if (!parseStrategy(next(), gField)) { usage(argv[0]); return 1; } }
        else if (arg == "--tiles") allTiles = next() == "76";
        else if (arg == "--out") outPath = next();
        else if (arg == "--set") sets.push_back(next());
        else if (arg == "--rules") {
            if (!Rules::preset(next(), R)) { std::printf("unknown rules preset\n"); return 1; }
        } else { usage(argv[0]); return 1; }
    }
    for (const std::string& kv : sets) {
        size_t eq = kv.find('=');
        if (eq == std::string::npos || !R.set(kv.substr(0, eq), kv.substr(eq + 1))) {
            std::printf("bad --set %s\n", kv.c_str());
            return 1;
        }
    }
    R.allTiles = allTiles;
    buildTiles(allTiles);
    if (gFlex < 0) gFlex = R.race ? 1.0 : 5.0;
    if (gDecay < 0) gDecay = R.race ? 0.0 : 0.5;
    const bool known = exp == "all" || exp == "ladder" || exp == "selfplay" || exp == "triples" || exp == "duel" ||
                       exp == "rounds" || exp == "endgame";
    if (!known || games < 1 || rounds < 2 || gRun.players < 2 || gRun.players > 6) { usage(argv[0]); return 1; }
    if (exp == "triples" || exp == "endgame") gRun.players = 2;
    if (exp == "endgame" && R.race) { std::printf("the endgame study needs a points rule set\n"); return 1; }

    if (outPath != "none") {
        FILE* probe = std::fopen(outPath.c_str(), "r");
        const bool fresh = !probe;
        if (probe) std::fclose(probe);
        gRun.out = std::fopen(outPath.c_str(), "a");
        if (gRun.out && fresh)
            std::fprintf(gRun.out, "time_utc,rules,overrides,tiles,players,seed,weight,experiment,metric,value,stderr,n\n");
    }
    char stamp[32];
    std::time_t now = std::time(nullptr);
    std::strftime(stamp, sizeof stamp, "%Y-%m-%dT%H:%M:%SZ", std::gmtime(&now));
    gRun.stamp = stamp;

    std::printf("Triominoes simulator | %d players | seed %llu | weight %.2f\nRules: %s\n\n", gRun.players,
                (unsigned long long)gRun.seed, gLambda, R.describe().c_str());
    if (exp == "rounds" || exp == "endgame") {
        // handled below
    } else if (R.race) {
        raceExperiment(games, gRun.players, gRun.seed);
    } else if (exp == "all" || exp == "ladder") {
        skillExperiment(Strategy::Greedy, Strategy::Random, games, gRun.players, gRun.seed);
        skillExperiment(Strategy::Counter, Strategy::Greedy, games, gRun.players, gRun.seed);
        skillExperiment(Strategy::Inferrer, Strategy::Greedy, games, gRun.players, gRun.seed);
        skillExperiment(Strategy::Inferrer, Strategy::Counter, games, gRun.players, gRun.seed);
        skillExperiment(Strategy::Planner, Strategy::Greedy, games, gRun.players, gRun.seed);
        skillExperiment(Strategy::Planner, Strategy::Inferrer, games, gRun.players, gRun.seed);
    }
    if (!R.race && (exp == "all" || exp == "selfplay")) selfPlayExperiment(games, gRun.players, gRun.seed);
    if (!R.race && exp == "triples") tripleExperiment(rounds, gRun.seed);
    if (!R.race && exp == "duel") skillExperiment(gHero, gField, games, gRun.players, gRun.seed);
    if (exp == "rounds") roundDuelExperiment(rounds, gRun.players, gRun.seed);
    if (exp == "endgame") endgameExperiment(rounds, gRun.seed);
    if (gRun.out) {
        std::fclose(gRun.out);
        std::printf("Results appended to %s\n", outPath.c_str());
    }
    return 0;
}
