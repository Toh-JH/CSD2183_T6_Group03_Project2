/**
 * simplify.cpp  --  Area-Preserving Segment Collapse (APSC)
 * Kronenfeld et al. (2020), Int. Journal of Cartography 6(1), pp. 22-46.
 *
 * Build:  make
 * Run:    ./simplify <input.csv> <target_vertices>
 *
 * All functions are stubbed. Each person fills in their section.
 */

#include <algorithm>
#include <cmath>
#include <cstdlib>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <sstream>
#include <stdexcept>
#include <string>
#include <unordered_map>
#include <vector>

// ============================================================
// Geometry primitives                                [Toh Jing Han]
// ============================================================

struct Point { double x, y; };

inline double cross2(const Point &a, const Point &b, const Point &c) {
    // TODO (Toh Jing Han)
    (void)a; (void)b; (void)c;
    return 0.0;
}

double signedArea(const std::vector<Point> &pts) {
    // TODO (Toh Jing Han)
    (void)pts;
    return 0.0;
}

// ============================================================
// Segment intersection test                          [Zhou Jia Hao]
// ============================================================

bool segsIntersect(const Point &a, const Point &b,
                   const Point &c, const Point &d) {
    // TODO (Zhou Jia Hao)
    (void)a; (void)b; (void)c; (void)d;
    return false;
}

// ============================================================
// Vertex pool -- circular doubly-linked list          [Toh Jing Han]
// ============================================================

struct Vertex {
    Point pt;
    int   ringId;
    int   prev, next;   // indices into gV (circular)
    bool  active;
};

static std::vector<Vertex> gV;
static std::vector<int>    gAnchor;    // one active vertex per ring
static std::vector<int>    gOrigSize;  // original size of each ring

// ============================================================
// Collapse candidate                                 [Toh Jing Han]
// ============================================================

struct Cand {
    int    iA, iB, iC, iD;
    Point  E;
    double disp;
    bool   valid;
};

static std::vector<Cand> gCands;

// ============================================================
// Binary min-heap with decrease-key                  [Yang Hao Peng]
// ============================================================

class MinHeap {
    struct Node { double key; int sec; int id; };
    std::vector<Node>            H;
    std::unordered_map<int,int>  pos;

    bool less(int a, int b) const {
        // TODO (Yang Hao Peng)
        (void)a; (void)b;
        return false;
    }
    void swp(int a, int b) {
        // TODO (Yang Hao Peng)
        (void)a; (void)b;
    }
    void up(int i) {
        // TODO (Yang Hao Peng)
        (void)i;
    }
    void dn(int i) {
        // TODO (Yang Hao Peng)
        (void)i;
    }

public:
    bool empty() const { return H.empty(); }
    int  topId()  const { return H.empty() ? -1 : H[0].id; }

    void upsert(double key, int sec, int id) {
        // TODO (Yang Hao Peng)
        (void)key; (void)sec; (void)id;
    }
    void pop() {
        // TODO (Yang Hao Peng)
    }
    void remove(int id) {
        // TODO (Yang Hao Peng)
        (void)id;
    }
};

static MinHeap gHeap;
static std::unordered_map<int,int> gB2C;

// ============================================================
// Build candidate -- Kronenfeld (2020) formula        [Tan Che Fong]
// ============================================================

static int gNextId = 0;

int buildCand(int iA, int iB, int iC, int iD) {
    // TODO (Tan Che Fong)
    (void)iA; (void)iB; (void)iC; (void)iD;
    return -1;
}

// ============================================================
// Topology guard                                     [Zhou Jia Hao]
// ============================================================

bool topoOK(int iA, int iB, int iC, int iD, const Point &E) {
    // TODO (Zhou Jia Hao)
    (void)iA; (void)iB; (void)iC; (void)iD; (void)E;
    return true;
}

// ============================================================
// Ring-size helper                                   [Toh Jing Han]
// ============================================================

int rSize(int s) {
    // TODO (Toh Jing Han)
    (void)s;
    return 0;
}

// ============================================================
// Candidate initialisation                           [Tan Che Fong]
// ============================================================

void initCands() {
    // TODO (Tan Che Fong)
}

// ============================================================
// Post-collapse rebuild                              [Tan Che Fong]
// ============================================================

void rebuildAround(int iE) {
    // TODO (Tan Che Fong)
    (void)iE;
}

struct Ring { int id; std::vector<Point> pts; };

std::vector<Ring> readCSV(const std::string &fn) {
    std::ifstream file(fn);
    if (!file.is_open())
        throw std::runtime_error("Cannot open file: " + fn);

    std::unordered_map<int, Ring> ringMap;
    std::string line;

    std::getline(file, line); // skip header

    while (std::getline(file, line)) {
        if (line.empty()) continue;

        std::stringstream ss(line);
        std::string tok;
        int ring_id, vertex_id;
        double x, y;

        std::getline(ss, tok, ','); ring_id   = std::stoi(tok);
        std::getline(ss, tok, ','); vertex_id = std::stoi(tok);
        std::getline(ss, tok, ','); x         = std::stod(tok);
        std::getline(ss, tok, ','); y         = std::stod(tok);

        if (ringMap.find(ring_id) == ringMap.end()) {
            ringMap[ring_id].id = ring_id;
        }
        ringMap[ring_id].pts.push_back({x, y});
    }

    // Convert map to sorted vector (ring 0 first, then 1, 2, ...)
    std::vector<Ring> rings;
    for (auto &[id, ring] : ringMap)
        rings.push_back(ring);
    std::sort(rings.begin(), rings.end(),
              [](const Ring &a, const Ring &b){ return a.id < b.id; });

    return rings;
}

int countActive() {
    int count = 0;
    for (const auto &v : gV)
        if (v.active) count++;
    return count;
}

std::vector<std::vector<int>> collectRings() {
     std::vector<std::vector<int>> result(gAnchor.size());

    for (int r = 0; r < (int)gAnchor.size(); r++) {
        int start = gAnchor[r];
        int cur   = start;
        do {
            result[r].push_back(cur);
            cur = gV[cur].next;
        } while (cur != start);
    }

    return result;
}

std::string fmtCoord(double v) {
    std::ostringstream oss;
    oss << std::setprecision(15) << v;  // enough precision, no trailing zeros
    std::string s = oss.str();
    return s;
}

void buildLL(const std::vector<Ring> &rings) {
    // TODO (Toh Jing Han)
    (void)rings;
}

// ============================================================
// Main                                               [Carl Jameson Zabala Padilla]
// ============================================================

int main(int argc, char *argv[]) {
    if (argc < 3) {
        std::cerr << "Usage: " << argv[0] << " <input.csv> <target_vertices>\n";
        return 1;
    }

    // 1. Parse arguments
    std::string inputFile = argv[1];
    int targetN = std::stoi(argv[2]);

    // 2. Read input
    std::vector<Ring> rings;
    try {
        rings = readCSV(inputFile);
    } catch (const std::exception &e) {
        std::cerr << "Error reading CSV: " << e.what() << "\n";
        return 1;
    }

    // 3. Build linked list and initialise candidates
    buildLL(rings);
    double inputArea = 0.0;
    for (int r = 0; r < (int)gAnchor.size(); r++) {
        std::vector<Point> pts;
        int start = gAnchor[r], cur = start;
        do { pts.push_back(gV[cur].pt); cur = gV[cur].next; } while (cur != start);
        inputArea += signedArea(pts);
    }
    initCands();

    // 4. APSC loop — collapse until target reached or no valid collapse left
    while (countActive() > targetN && !gHeap.empty()) {
        int cid = gHeap.topId();
        gHeap.pop();

        if (cid < 0 || cid >= (int)gCands.size()) continue;
        Cand &c = gCands[cid];
        if (!c.valid) continue;

        // Skip if any vertex in this candidate has been deactivated
        if (!gV[c.iA].active || !gV[c.iB].active ||
            !gV[c.iC].active || !gV[c.iD].active) continue;

        // Topology check before committing
        if (!topoOK(c.iA, c.iB, c.iC, c.iD, c.E)) continue;

        // Commit the collapse: replace B and C with E, deactivate C
        gV[c.iB].pt     = c.E;
        gV[c.iB].next   = c.iD;
        gV[c.iD].prev   = c.iB;
        gV[c.iC].active = false;
        c.valid         = false;

        // Update anchor if needed
        int ring = gV[c.iB].ringId;
        if (gAnchor[ring] == c.iC)
            gAnchor[ring] = c.iB;

        // Rebuild candidates around the affected area
        rebuildAround(c.iB);
    }

    // 5. Collect results
    auto ringIndices = collectRings();

    // 6. Print CSV output
    std::cout << "ring_id,vertex_id,x,y\n";
    double outputArea = 0.0;
    double totalDisp  = 0.0;

    for (int r = 0; r < (int)ringIndices.size(); r++) {
        std::vector<Point> pts;
        for (int idx : ringIndices[r])
            pts.push_back(gV[idx].pt);

        outputArea += signedArea(pts);

        for (int v = 0; v < (int)ringIndices[r].size(); v++) {
            int idx = ringIndices[r][v];
            std::cout << r << "," << v << ","
                      << fmtCoord(gV[idx].pt.x) << ","
                      << fmtCoord(gV[idx].pt.y) << "\n";
        }
    }

    // Compute total areal displacement from all candidates
    for (const auto &c : gCands)
        if (c.valid) totalDisp += c.disp;

    // 7. Print area stats
    std::cout << std::scientific << std::setprecision(6);
    std::cout << "Total signed area in input: "  << inputArea  << "\n";
    std::cout << "Total signed area in output: " << outputArea << "\n";
    std::cout << "Total areal displacement: "    << totalDisp  << "\n";

    return 0;
}
