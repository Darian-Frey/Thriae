// triominoes_sim.cpp
// Monte Carlo simulator for the triangular tile game Triominoes (Tri-Ominos).
//
// Build:  g++ -O2 -std=c++17 -o triominoes_sim triominoes_sim.cpp
// Run:    ./triominoes_sim [games] [players] [seed]
//         ./triominoes_sim --selftest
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
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <random>
#include <string>
#include <vector>

// ----------------------------------------------------------------- rules ----
// Scoring follows the rules as summarised on Wikipedia. Editions differ, so
// everything is a named constant here.
namespace rules {
constexpr int kOpenTripleBonus = 10;   // opening with a triple: value + 10
constexpr int kOpenTripleZero  = 40;   // opening with 0-0-0: flat 40
constexpr int kDrawPenalty     = 5;    // per tile drawn
constexpr int kMaxDraws        = 3;
constexpr int kNoPlayPenalty   = 10;   // still cannot play after drawing
constexpr int kBridgeBonus     = 40;
constexpr int kHexBonus[4]     = {0, 50, 100, 150};  // 0..3 hexagons at once
constexpr int kOutBonus        = 25;   // for emptying your hand
constexpr int kTargetScore     = 400;  // a game runs until someone reaches this
inline int handSize(int players) { return players == 2 ? 9 : players <= 4 ? 7 : 6; }
}  // namespace rules

// ----------------------------------------------------------------- tiles ----
struct Tile {
    int8_t n[3];  // clockwise, n[0] <= n[1] <= n[2]
    int sum() const { return n[0] + n[1] + n[2]; }
    bool triple() const { return n[0] == n[2]; }
};

static std::vector<Tile> makeTiles() {
    std::vector<Tile> t;
    for (int a = 0; a <= 5; ++a)
        for (int b = a; b <= 5; ++b)
            for (int c = b; c <= 5; ++c) t.push_back({{(int8_t)a, (int8_t)b, (int8_t)c}});
    return t;  // 56 tiles
}
static const std::vector<Tile> kTiles = makeTiles();
constexpr int kNumTiles = 56;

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

    // Fills in hexes/bridge/score. Returns false if the placement is illegal.
    // Assumes the cell is empty and (unless the board is empty) on the frontier.
    bool evaluate(Move& m, int tileSum) const {
        Pt p[3];
        cornersOf(m.cell, p);
        for (int k = 0; k < 3; ++k) {
            int8_t cur = point[p[k].i][p[k].j];
            if (cur != UNSET && cur != m.v[k]) return false;
        }
        Cell nb[3];
        neighboursOf(m.cell, nb);
        int shared = 0, sharedIdx = -1;
        for (int k = 0; k < 3; ++k)
            if (isFilled(nb[k])) { ++shared; sharedIdx = k; }
        // Bridge: one matched side, and the opposite corner already touches a tile.
        m.bridge = (shared == 1 && point[p[sharedIdx].i][p[sharedIdx].j] != UNSET);
        m.hexes = 0;
        for (int k = 0; k < 3; ++k) {
            Cell around[6];
            cellsAround(p[k], around);
            int count = 0;
            for (int q = 0; q < 6; ++q) count += isFilled(around[q]);
            if (count == 5) ++m.hexes;  // this tile would be the sixth
        }
        m.score = tileSum + rules::kHexBonus[m.hexes] + (m.bridge ? rules::kBridgeBonus : 0);
        return true;
    }

    void place(const Move& m) {
        Cell c = m.cell;
        if (c.i < 2 || c.j < 2 || c.i > N - 4 || c.j > N - 4) {
            std::fprintf(stderr, "board overflow\n");
            std::abort();
        }
        Pt p[3];
        cornersOf(c, p);
        for (int k = 0; k < 3; ++k) point[p[k].i][p[k].j] = m.v[k];
        filled[c.i][c.j][c.up] = 1;
        ++tilesPlaced;
        if (inFrontier[c.i][c.j][c.up]) {
            inFrontier[c.i][c.j][c.up] = 0;
            for (size_t f = 0; f < frontier.size(); ++f)
                if (frontier[f].i == c.i && frontier[f].j == c.j && frontier[f].up == c.up) {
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
            }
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
    // Best score a tile could get in one cell, or -1 if it does not fit.
    int bestInCell(Cell c, const Tile& t) const {
        int best = -1, rotations = t.triple() ? 1 : 3;
        for (int r = 0; r < rotations; ++r) {
            Move m;
            m.cell = c;
            for (int k = 0; k < 3; ++k) m.v[k] = t.n[(k + r) % 3];
            if (evaluate(m, t.sum()) && m.score > best) best = m.score;
        }
        return best;
    }

    // Every legal move for a hand of tile ids.
    void legalMoves(const std::vector<int>& hand, std::vector<Move>& out) const {
        out.clear();
        for (const Cell& c : frontier) {
            Pt p[3];
            cornersOf(c, p);
            int8_t want[3];
            for (int k = 0; k < 3; ++k) want[k] = point[p[k].i][p[k].j];
            for (int h = 0; h < (int)hand.size(); ++h) {
                const Tile& t = kTiles[hand[h]];
                int rotations = t.triple() ? 1 : 3;
                for (int r = 0; r < rotations; ++r) {
                    Move m;
                    bool ok = true;
                    for (int k = 0; k < 3; ++k) {
                        m.v[k] = t.n[(k + r) % 3];
                        if (want[k] != UNSET && want[k] != m.v[k]) { ok = false; break; }
                    }
                    if (!ok) continue;
                    m.handIdx = h;
                    m.cell = c;
                    if (evaluate(m, t.sum())) out.push_back(m);
                }
            }
        }
    }
};

// --------------------------------------------------------------- players ----
enum class Strategy { Random, Greedy, Counter, Inferrer };

static const char* name(Strategy s) {
    static const char* names[] = {"random", "greedy", "counter", "inferrer"};
    return names[(int)s];
}

// How much the counter cares about the next player's result, relative to its
// own points. 1 = a point denied is worth a point scored.
static double gLambda = 1.0; static double gPred=0,gAct=0,gLastE=0; static long gCnt=0; static bool gHave=false;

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
    int poolSize;
    int self;
};

// Expected result of the next player's turn, assuming they play greedily and
// that their hand is a random draw from the n tiles they could be holding.
// `scores` holds the best score of each of those tiles that fits somewhere.
// If they hold nothing playable they draw from the other `outside` unseen
// tiles, of which `kOut` are playable with total best score `sumOut`.
static double expectedReply(std::vector<int>& scores, int n, int h, int outside, int kOut,
                            double sumOut, int pool) {
    std::sort(scores.rbegin(), scores.rend());
    const int k = (int)scores.size();
    double pNone = 1.0, e = 0.0;
    for (int r = 0; r < k; ++r) {  // their best tile is the r-th best overall
        e += pNone * h / (double)(n - r) * scores[r];
        pNone *= std::max(0, n - h - r) / (double)(n - r);
    }
    if (pNone <= 0.0) return e;
    // They hold nothing playable: draw up to three, 5 points each.
    const int m = outside, D = std::min(rules::kMaxDraws, pool);
    const double mean = kOut ? sumOut / kOut : 0.0;
    double q = 1.0, blocked = 0.0;
    for (int d = 1; d <= D && m - (d - 1) > 0; ++d) {
        blocked += q * kOut / (double)(m - (d - 1)) * (mean - rules::kDrawPenalty * d);
        q *= std::max(0, m - kOut - (d - 1)) / (double)(m - (d - 1));
    }
    blocked += q * -(rules::kDrawPenalty * D + rules::kNoPlayPenalty);
    return e + pNone * blocked;
}

// Counter: counts the unseen tiles and looks one turn ahead. Each move is
// valued as its own score minus the expected result of the next player's turn.
// Inferrer: the same, but it also leaves out of the next player's possible
// hand every tile their earlier draws prove they cannot be holding.
static int chooseCounter(const View& v, const std::vector<Move>& moves, std::mt19937_64& rng,
                         bool infer) {
    Board& b = v.board;
    const int P = (int)v.handSizes.size();
    bool mine[kNumTiles] = {false};
    for (int id : v.hand) mine[id] = true;
    int unseen[kNumTiles], n = 0, unseenSum = 0;
    for (int id = 0; id < kNumTiles; ++id)
        if (!v.seen[id] && !mine[id]) { unseen[n++] = id; unseenSum += kTiles[id].sum(); }
    const int next = (v.self + 1) % P;
    int nCand = 0;  // unseen tiles the next player could be holding
    bool cand[kNumTiles];
    for (int u = 0; u < n; ++u) nCand += cand[u] = !(infer && v.ruledOut[next][unseen[u]]);
    const int h = std::min(v.handSizes[next], nCand);
    const int F = (int)b.frontier.size();

    // Base table: best score of each unseen tile in each frontier cell.
    static std::vector<int16_t> base;
    static int16_t frontIdx[N][N][2];
    static bool init = false;
    if (!init) { std::memset(frontIdx, -1, sizeof frontIdx); init = true; }
    base.assign((size_t)n * F, -1);
    for (int f = 0; f < F; ++f) {
        const Cell& c = b.frontier[f];
        frontIdx[c.i][c.j][c.up] = (int16_t)f;
        for (int u = 0; u < n; ++u) base[(size_t)u * F + f] = (int16_t)b.bestInCell(c, kTiles[unseen[u]]);
    }

    double bestValue = -1e18; double pickE=0;
    int pick = 0, ties = 0;
    std::vector<int> scores;
    std::vector<uint8_t> skip(F);
    for (int k = 0; k < (int)moves.size(); ++k) {
        const Move& m = moves[k];
        double value;
        if (v.hand.size() == 1 || n == 0) {
            // Going out: 25 plus whatever the others are left holding.
            int oppTiles = 0;
            for (int p = 0; p < P; ++p)
                if (p != v.self) oppTiles += v.handSizes[p];
            value = m.score + (v.hand.size() == 1 ? rules::kOutBonus + (n ? unseenSum * (double)oppTiles / n : 0.0) : 0.0);
        } else {
            Board::Undo undo = b.tempPlace(m);
            // Only cells touching one of the new tile's corners can change.
            std::fill(skip.begin(), skip.end(), 0);
            skip[frontIdx[m.cell.i][m.cell.j][m.cell.up]] = 1;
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
                    if (f >= 0) skip[f] = 1;
                    Cell nb[3];
                    neighboursOf(c, nb);
                    if (b.isFilled(nb[0]) || b.isFilled(nb[1]) || b.isFilled(nb[2])) live[nLive++] = c;
                }
            }
            scores.clear();
            int kAll = 0;
            double sumAll = 0;
            for (int u = 0; u < n; ++u) {
                int best = -1;
                const int16_t* row = &base[(size_t)u * F];
                for (int f = 0; f < F; ++f)
                    if (!skip[f] && row[f] > best) best = row[f];
                for (int q = 0; q < nLive; ++q) best = std::max(best, b.bestInCell(live[q], kTiles[unseen[u]]));
                if (best < 0) continue;
                ++kAll;
                sumAll += best;
                if (cand[u]) scores.push_back(best);
            }
            b.undo(m, undo);
            // If they hold nothing playable, every playable tile is outside their hand.
            double E = expectedReply(scores, nCand, h, n - h, kAll, sumAll, v.poolSize); value = m.score - gLambda * E; if (value > bestValue + 1e-9) pickE = E;
        }
        if (value > bestValue + 1e-9) { bestValue = value; ties = 1; pick = k; }
        else if (value > bestValue - 1e-9 && rng() % ++ties == 0) pick = k;
    }
    for (const Cell& c : b.frontier) frontIdx[c.i][c.j][c.up] = -1;
    gLastE=pickE; gHave = (ties==1 && v.hand.size()>1);
    return pick;
}

static int choose(Strategy s, const View& v, const std::vector<Move>& moves, std::mt19937_64& rng) {
    if (s == Strategy::Random) return (int)(rng() % moves.size());
    if (s == Strategy::Counter) return chooseCounter(v, moves, rng, false);
    if (s == Strategy::Inferrer) return chooseCounter(v, moves, rng, true);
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

struct Stats {
    long rounds = 0, blocked = 0, turns = 0, tilesPlaced = 0;
    long hexes = 0, bridges = 0, draws = 0, passes = 0;
    long openerTop = 0;              // rounds where the opener had the best score
    double openerScore = 0, otherScore = 0;
    long held[kNumTiles] = {0};      // rounds in which the tile reached a hand
    long stuck[kNumTiles] = {0};     // ...and was still there at the end
    long played[kNumTiles] = {0};
    double pointsWhenPlayed[kNumTiles] = {0};
};

struct RoundResult {
    std::vector<int> score;
    std::vector<int> placements;   // tiles each player placed
    std::vector<int> forcedDraws;  // times the next player then had nothing to play
    int opener = 0;
    bool blocked = false;
};

// One round. The seed fixes the shuffle, so the deal and every later draw are
// identical whatever the strategies do: replay a seed with the seats swapped
// to compare strategies on the same tiles.
static RoundResult playRound(uint64_t seed, const std::vector<Strategy>& strat, Stats* st,
                             bool check = false) {
    const int P = (int)strat.size();
    std::mt19937_64 dealRng(splitmix(seed));
    std::mt19937_64 playRng(splitmix(seed ^ 0xA5A5A5A5A5A5A5A5ull));

    std::vector<int> pool(kNumTiles);
    for (int k = 0; k < kNumTiles; ++k) pool[k] = k;
    for (int k = kNumTiles - 1; k > 0; --k) std::swap(pool[k], pool[dealRng() % (k + 1)]);

    std::vector<std::vector<int>> hand(P);
    std::vector<uint8_t> everHeld(kNumTiles, 0), seen(kNumTiles, 0);
    auto draw = [&](int p) {
        int id = pool.back();
        pool.pop_back();
        hand[p].push_back(id);
        everHeld[id] = 1;
    };
    for (int p = 0; p < P; ++p)
        for (int k = 0; k < rules::handSize(P); ++k) draw(p);

    RoundResult res;
    res.score.assign(P, 0);
    res.placements.assign(P, 0);
    res.forcedDraws.assign(P, 0);
    static Board board;
    board.reset();
    std::vector<int> handSizes(P);
    std::vector<Move> moves;
    std::vector<std::vector<uint8_t>> ruledOut(P, std::vector<uint8_t>(kNumTiles, 0));

    // ---- opening: highest triple, else the highest-value tile ----
    int opener = -1, openIdx = -1, bestTriple = -1;
    for (int p = 0; p < P; ++p)
        for (int h = 0; h < (int)hand[p].size(); ++h) {
            const Tile& t = kTiles[hand[p][h]];
            if (t.triple() && t.n[0] > bestTriple) { bestTriple = t.n[0]; opener = p; openIdx = h; }
        }
    int openScore;
    if (opener >= 0) {
        openScore = bestTriple == 0 ? rules::kOpenTripleZero
                                    : 3 * bestTriple + rules::kOpenTripleBonus;
    } else {
        // Compare hands by their tile values, highest first.
        std::vector<int> bestKey;
        for (int p = 0; p < P; ++p) {
            std::vector<int> key;
            for (int id : hand[p]) key.push_back(kTiles[id].sum());
            std::sort(key.rbegin(), key.rend());
            if (opener < 0 || key > bestKey) { bestKey = key; opener = p; }
        }
        openIdx = 0;
        for (int h = 1; h < (int)hand[opener].size(); ++h)
            if (kTiles[hand[opener][h]].sum() > kTiles[hand[opener][openIdx]].sum()) openIdx = h;
        openScore = kTiles[hand[opener][openIdx]].sum();
    }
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
            st->hexes += m.hexes;
            st->bridges += m.bridge;
        }
    };
    {
        const Tile& t = kTiles[hand[opener][openIdx]];
        Move m;
        m.handIdx = openIdx;
        m.cell = {(int16_t)kCentre, (int16_t)kCentre, true};
        for (int k = 0; k < 3; ++k) m.v[k] = t.n[k];
        m.hexes = 0;
        m.bridge = false;
        m.score = openScore;
        commit(opener, m, openScore);
    }
    res.opener = opener;

    // ---- main loop ----
    int cur = (opener + 1) % P, passesInARow = 0, turns = 1, winner = -1, lastPlacer = opener;
    while (true) {
        ++turns;
        int before = res.score[cur]; bool measure = gHave; double predE = gLastE; gHave=false;
        board.legalMoves(hand[cur], moves);
        if (moves.empty()) {
            if (lastPlacer >= 0) ++res.forcedDraws[lastPlacer];
            // Everyone can see this player has nothing that fits. Whatever
            // they still hold after this turn fits nowhere on today's board.
            for (int id = 0; id < kNumTiles; ++id) {
                ruledOut[cur][id] = 0;
                if (seen[id]) continue;
                for (const Cell& c : board.frontier)
                    if (board.bestInCell(c, kTiles[id]) >= 0) { ruledOut[cur][id] = 1; break; }
            }
        }
        lastPlacer = -1;
        int drawn = 0;
        while (moves.empty() && drawn < rules::kMaxDraws && !pool.empty()) {
            draw(cur);
            ++drawn;
            res.score[cur] -= rules::kDrawPenalty;
            board.legalMoves(hand[cur], moves);
        }
        if (st) st->draws += drawn;
        if (moves.empty()) {
            res.score[cur] -= rules::kNoPlayPenalty;
            if (st) ++st->passes;
            if (measure && strat[cur]==Strategy::Greedy) { gPred+=predE; gAct+=res.score[cur]-before; ++gCnt; }
            passesInARow = pool.empty() ? passesInARow + 1 : 0;
            if (passesInARow >= P) { res.blocked = true; break; }
        } else {
            passesInARow = 0;
            for (int p = 0; p < P; ++p) handSizes[p] = (int)hand[p].size();
            View view{board, hand[cur], handSizes, seen, ruledOut, (int)pool.size(), cur};
            const Move& m = moves[choose(strat[cur], view, moves, playRng)];
            commit(cur, m, m.score);
            lastPlacer = cur;
            if (measure && strat[cur]==Strategy::Greedy) { gPred+=predE; gAct+=m.score - 5*drawn; ++gCnt; }
            if (hand[cur].empty()) { winner = cur; break; }
        }
        cur = (cur + 1) % P;
    }

    // ---- end of round ----
    std::vector<int> left(P, 0);
    for (int p = 0; p < P; ++p)
        for (int id : hand[p]) left[p] += kTiles[id].sum();
    if (!res.blocked) {
        res.score[winner] += rules::kOutBonus;
        for (int p = 0; p < P; ++p) res.score[winner] += left[p];
    } else {
        // Lowest hand collects the difference from each opponent.
        // Ties: fewest tiles, then a coin flip.
        std::vector<int> order(P);
        for (int p = 0; p < P; ++p) order[p] = p;
        for (int k = P - 1; k > 0; --k) std::swap(order[k], order[dealRng() % (k + 1)]);
        winner = order[0];
        for (int p : order)
            if (left[p] < left[winner] ||
                (left[p] == left[winner] && hand[p].size() < hand[winner].size()))
                winner = p;
        for (int p = 0; p < P; ++p) res.score[winner] += left[p] - left[winner];
    }

    if (check) {
        int total = board.tilesPlaced + (int)pool.size();
        for (int p = 0; p < P; ++p) total += (int)hand[p].size();
        if (total != kNumTiles) { std::fprintf(stderr, "tile count broken\n"); std::abort(); }
    }
    if (st) {
        ++st->rounds;
        st->blocked += res.blocked;
        st->turns += turns;
        st->tilesPlaced += board.tilesPlaced;
        int top = *std::max_element(res.score.begin(), res.score.end());
        st->openerTop += (res.score[opener] == top);
        for (int p = 0; p < P; ++p)
            (p == opener ? st->openerScore : st->otherScore) += res.score[p];
        for (int id = 0; id < kNumTiles; ++id) st->held[id] += everHeld[id];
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
        for (int p = 0; p < P; ++p) {
            g.total[p] += r.score[p];
            g.placements[p] += r.placements[p];
            g.forcedDraws[p] += r.forcedDraws[p];
            if (g.total[p] >= rules::kTargetScore) done = true;
        }
    }
    int top = *std::max_element(g.total.begin(), g.total.end());
    int tied = (int)std::count(g.total.begin(), g.total.end(), top);
    g.win.assign(P, 0.0);
    for (int p = 0; p < P; ++p)
        if (g.total[p] == top) g.win[p] = 1.0 / tied;
    return g;
}

// ----------------------------------------------------------- experiments ----
static std::string tileName(int id) {
    const Tile& t = kTiles[id];
    char buf[16];
    std::snprintf(buf, sizeof buf, "%d-%d-%d", t.n[0], t.n[1], t.n[2]);
    return buf;
}

// One `hero` against a table of `field` players, every seating of every seed,
// so both strategies see the same tiles from the same seats.
static void skillExperiment(Strategy hero, Strategy field, long games, int P, uint64_t seed) {
    double win = 0, pts[2] = {0, 0};
    long seats[2] = {0, 0}, rounds = 0, placed[2] = {0, 0}, forced[2] = {0, 0};
    for (long g = 0; g < games; ++g)
        for (int seat = 0; seat < P; ++seat) {
            std::vector<Strategy> strat(P, field);
            strat[seat] = hero;
            GameResult r = playGame(seed + (uint64_t)g, strat, nullptr);
            rounds += r.rounds;
            win += r.win[seat];
            for (int p = 0; p < P; ++p) {
                int s = (p == seat);
                pts[s] += r.total[p];
                seats[s] += r.rounds;
                placed[s] += r.placements[p];
                forced[s] += r.forcedDraws[p];
            }
        }
    long total = games * P;
    double se = 100.0 * std::sqrt((win / total) * (1 - win / total) / total);
    std::printf("== Skill: 1 %s vs %d %s, %ld games ==\n", name(hero), P - 1, name(field), total);
    std::printf("  %-7s wins          %6.2f%% +/- %.2f   (pure luck would be %.2f%%)\n", name(hero),
                100.0 * win / total, se, 100.0 / P);
    std::printf("  %-7s points/round  %7.2f\n", name(hero), pts[1] / seats[1]);
    std::printf("  %-7s points/round  %7.2f\n", name(field), pts[0] / seats[0]);
    std::printf("  next player left with no play after a %-7s move  %5.2f%%\n", name(hero),
                100.0 * forced[1] / placed[1]);
    std::printf("  next player left with no play after a %-7s move  %5.2f%%\n", name(field),
                100.0 * forced[0] / placed[0]);
    std::printf("  rounds per game      %7.2f\n\n", (double)rounds / total);
}

static void selfPlayExperiment(long games, int P, uint64_t seed) {
    Stats st;
    std::vector<Strategy> strat(P, Strategy::Greedy);
    for (long g = 0; g < games; ++g) playGame(seed + 0x1000000ull + (uint64_t)g, strat, &st);
    double R = (double)st.rounds;
    std::printf("== All-greedy table, %d players, %ld rounds ==\n", P, st.rounds);
    std::printf("  turns per round        %6.2f\n", st.turns / R);
    std::printf("  tiles placed per round %6.2f of 56\n", st.tilesPlaced / R);
    std::printf("  hexagons per round     %6.3f\n", st.hexes / R);
    std::printf("  bridges per round      %6.3f\n", st.bridges / R);
    std::printf("  tiles drawn per round  %6.2f\n", st.draws / R);
    std::printf("  blocked rounds         %6.2f%%\n", 100.0 * st.blocked / R);
    std::printf("  opener has top score   %6.2f%%   (even odds would be %.2f%%)\n",
                100.0 * st.openerTop / R, 100.0 / P);
    std::printf("  opener points/round    %6.2f   others %6.2f\n\n", st.openerScore / R,
                st.otherScore / (R * (P - 1)));

    std::vector<int> order;
    for (int id = 0; id < kNumTiles; ++id) order.push_back(id);
    auto stuckRate = [&](int id) { return st.held[id] ? (double)st.stuck[id] / st.held[id] : 0.0; };
    std::sort(order.begin(), order.end(), [&](int a, int b) { return stuckRate(a) > stuckRate(b); });
    auto row = [&](int id) {
        std::printf("  %s   stuck %5.1f%%   avg points when played %6.2f\n", tileName(id).c_str(),
                    100.0 * stuckRate(id),
                    st.played[id] ? st.pointsWhenPlayed[id] / st.played[id] : 0.0);
    };
    std::printf("== Triples (stuck = still in a hand at round end, of times held) ==\n");
    for (int id = 0; id < kNumTiles; ++id)
        if (kTiles[id].triple()) row(id);
    std::printf("== Five tiles most often stuck ==\n");
    for (int k = 0; k < 5; ++k) row(order[k]);
    std::printf("== Five tiles least often stuck ==\n");
    for (int k = 0; k < 5; ++k) row(order[kNumTiles - 1 - k]);
}

static int selfTest() {
    if ((int)kTiles.size() != kNumTiles) { std::printf("FAIL: tile count\n"); return 1; }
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
            if (nb[k].up == c.up) { std::printf("FAIL: neighbour orientation\n"); return 1; }
            for (int a = 0; a < 3; ++a) {
                bool sharedCorner = false;
                for (int b = 0; b < 3; ++b) sharedCorner |= (p[a].i == q[b].i && p[a].j == q[b].j);
                if (sharedCorner != (a != k)) { std::printf("FAIL: neighbour geometry\n"); return 1; }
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
        if (!has) { std::printf("FAIL: cellsAround\n"); return 1; }
    }
    // A hand-built hexagon of fives around one point: the sixth tile must score
    // 50 + its value, and a lone tile touching a far corner must be a bridge.
    Board b;
    b.reset();
    cellsAround({20, 20}, around);
    for (int k = 0; k < 5; ++k) {
        Move m;
        m.cell = around[k];
        m.handIdx = 0;
        for (int q = 0; q < 3; ++q) m.v[q] = 5;
        if (!b.evaluate(m, 15)) { std::printf("FAIL: hexagon build\n"); return 1; }
        b.place(m);
    }
    Move six;
    six.cell = around[5];
    for (int q = 0; q < 3; ++q) six.v[q] = 5;
    if (!b.evaluate(six, 15) || six.hexes != 1 || six.score != 65 || six.bridge) {
        std::printf("FAIL: hexagon scoring\n");
        return 1;
    }
    Move bad = six;
    bad.v[0] = 4;
    if (b.evaluate(bad, 14)) { std::printf("FAIL: mismatch accepted\n"); return 1; }
    // Tile conservation and no crashes over many random and greedy rounds.
    for (int P = 2; P <= 6; ++P)
        for (uint64_t s = 0; s < 3000; ++s) {
            std::vector<Strategy> strat(P, s % 2 ? Strategy::Greedy : Strategy::Random);
            if (s % 10 == 0) strat[s % P] = Strategy::Counter;
            if (s % 10 == 5) strat[s % P] = Strategy::Inferrer;
            playRound(s, strat, nullptr, true);
        }
    // The counter's incremental look-ahead must leave the board untouched.
    {
        std::vector<Strategy> c{Strategy::Counter, Strategy::Counter};
        if (playRound(7, c, nullptr, true).score != playRound(7, c, nullptr, true).score) {
            std::printf("FAIL: counter not reproducible\n");
            return 1;
        }
    }
    // Same seed, same result.
    std::vector<Strategy> strat{Strategy::Greedy, Strategy::Random};
    if (playRound(42, strat, nullptr).score != playRound(42, strat, nullptr).score) {
        std::printf("FAIL: not reproducible\n");
        return 1;
    }
    std::printf("self-test passed\n");
    return 0;
}

int main(int argc, char** argv) {
    if (argc > 1 && std::string(argv[1]) == "--selftest") return selfTest();
    long games = argc > 1 ? std::atol(argv[1]) : 5000;
    int players = argc > 2 ? std::atoi(argv[2]) : 2;
    uint64_t seed = argc > 3 ? std::strtoull(argv[3], nullptr, 10) : 1;
    if (argc > 4) gLambda = std::atof(argv[4]);
    if (games < 1 || players < 2 || players > 6) {
        std::printf("usage: %s [games] [players 2-6] [seed] [lambda]\n       %s --selftest\n", argv[0],
                    argv[0]);
        return 1;
    }
    std::printf("Triominoes simulator: %ld games per seating, %d players, seed %llu, lambda %.2f\n\n",
                games, players, (unsigned long long)seed, gLambda);
    skillExperiment(Strategy::Inferrer, Strategy::Greedy, games, players, seed);
    std::printf("calib: pred %.3f actual %.3f n=%ld\n", gPred/gCnt, gAct/gCnt, gCnt);
    return 0;
}
