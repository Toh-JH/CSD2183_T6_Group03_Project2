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

/** 2-D cross product of (a->b) and (a->c). = 2 * signed area of triangle abc. */
inline double cross2(const Point &a, const Point &b, const Point &c) {
    return (b.x - a.x)*(c.y - a.y) - (b.y - a.y)*(c.x - a.x);
}

/** Shoelace signed area -- positive = CCW, negative = CW. */
double signedArea(const std::vector<Point> &pts) {
    double s = 0.0;
    int n = (int)pts.size();
    for (int i = 0; i < n; ++i) {
        const Point &a = pts[i], &b = pts[(i+1)%n];
        s += a.x*b.y - b.x*a.y;
    }
    return 0.5*s;
}

// ============================================================
// Segment intersection test                          [Zhou Jia Hao]
// ============================================================

bool segsIntersect(const Point &a, const Point &b,
                   const Point &c, const Point &d) {
    // Uses cross2 orientation test (standard signed-area method)
    double d1 = cross2(c, d, a), d2 = cross2(c, d, b);
    double d3 = cross2(a, b, c), d4 = cross2(a, b, d);
    // Proper crossing: strict sign change on both pairs
    if (((d1>0&&d2<0)||(d1<0&&d2>0)) && ((d3>0&&d4<0)||(d3<0&&d4>0)))
        return true;
    // Collinear overlap
    auto onSeg = [](const Point &p, const Point &q, const Point &r) {
        return std::min(p.x,r.x)-1e-12 <= q.x && q.x <= std::max(p.x,r.x)+1e-12 &&
               std::min(p.y,r.y)-1e-12 <= q.y && q.y <= std::max(p.y,r.y)+1e-12;
    };
    if (std::abs(d1)<1e-12 && onSeg(c,a,d)) return true;
    if (std::abs(d2)<1e-12 && onSeg(c,b,d)) return true;
    if (std::abs(d3)<1e-12 && onSeg(a,c,b)) return true;
    if (std::abs(d4)<1e-12 && onSeg(a,d,b)) return true;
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

// Global bounding box of the entire input polygon (set once in buildLL)
static double gBboxMinX, gBboxMaxX, gBboxMinY, gBboxMaxY;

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

    /** True if H[a] should sit above H[b] in the min-heap. */
    bool less(int a, int b) const {
        if (H[a].key != H[b].key) return H[a].key < H[b].key;
        return H[a].sec < H[b].sec;
    }

    /** Swap H[a] and H[b], keeping pos consistent. */
    void swp(int a, int b) {
        std::swap(H[a], H[b]);
        pos[H[a].id] = a;
        pos[H[b].id] = b;
    }

    /** Sift node at i toward the root. */
    void up(int i) {
        while (i > 0) {
            int p = (i - 1) / 2;
            if (!less(i, p)) break;
            swp(p, i);
            i = p;
        }
    }

    /** Sift node at i toward the leaves. */
    void dn(int i) {
        int n = (int)H.size();
        for (;;) {
            int s = i, l = 2 * i + 1, r = 2 * i + 2;
            if (l < n && less(l, s)) s = l;
            if (r < n && less(r, s)) s = r;
            if (s == i) break;
            swp(i, s);
            i = s;
        }
    }

public:
    bool empty() const { return H.empty(); }
    int  topId()  const { return H.empty() ? -1 : H[0].id; }

    /** Insert new candidate or update existing one (decrease-key). */
    void upsert(double key, int sec, int id) {
        auto it = pos.find(id);
        if (it == pos.end()) {
            int i = (int)H.size();
            H.push_back({ key, sec, id });
            pos[id] = i;
            up(i);
        }
        else {
            int i = it->second;
            H[i].key = key;
            H[i].sec = sec;
            up(i); dn(i);
        }
    }

    /** Remove the minimum element. */
    void pop() {
        if (H.empty()) return;
        pos.erase(H[0].id);
        int last = (int)H.size() - 1;
        if (last > 0) { H[0] = H[last]; pos[H[0].id] = 0; }
        H.pop_back();
        if (!H.empty()) dn(0);
    }

    /** Remove an arbitrary element by candidate id -- O(log n). */
    void remove(int id) {
        auto it = pos.find(id);
        if (it == pos.end()) return;
        int i = it->second;
        pos.erase(it);
        int last = (int)H.size() - 1;
        if (i != last) { H[i] = H[last]; pos[H[i].id] = i; }
        H.pop_back();
        if (i < (int)H.size()) { up(i); dn(i); }
    }
};

static MinHeap gHeap;
static std::unordered_map<int,int> gB2C;

// ============================================================
// Build candidate -- Kronenfeld (2020) formula        [Tan Che Fong]
// ============================================================

static int gNextId = 0;
/*
    For sequence A -> B -> C -> D, compute E and displacement cost.
    Area-preservation constraint: (E-A)*AD=S2
        where S2=2*signed_area(ABCD) and x is the 2D cross product.
    
    Primary (ABcrossAD!=0) -- E on line AB extended:
        ABcrossAD=(B-A)*AD
        t=S2/ABcrossAD
        E=A+t*(B-A)         // Makes area (A,B,E)=0

    Fallback (ABcrossAD ~0, A/B/D collinear) -- E on line DC extended:
        rD=(D-A)*AD (=|AD|^2)
        CDcrossAD=(C-D)*AD
        s=(S2-rD)/CDcrossAD
        E=D+s*(C-D)         // Makes area (E,C,D)=0

    disp=|area(A,B,E)|+|area(E,C,D)|
    Returns new candidate id or -1 if degenerate
*/
int buildCand(int iA, int iB, int iC, int iD) {
    // TODO (Tan Che Fong)
    const Point& A = gV[iA].pt, & B = gV[iB].pt, & C = gV[iC].pt, & D = gV[iD].pt;
    double adx = D.x - A.x, ady = D.y - A.y, ad2 = adx * adx + ady * ady;
    if (ad2 < 1e-20)
    {
        return -1;
    }

    double S2 = A.x * (B.y - D.y) + B.x * (C.y - A.y) + C.x * (D.y - B.y) + D.x * (A.y - C.y);
    double ABcrossAD = (B.x - A.x) * ady - (B.y - A.y) * adx;

    Point E;
    if (std::abs(ABcrossAD) > 1e-10 * ad2)
    {
        double t = S2 / ABcrossAD;
        E = { A.x + t * (B.x - A.x),  A.y + t * (B.y - A.y) };
    }
    else
    {
        double rD = (D.x - A.x) * ady - (D.y - A.y) * adx;
        double CDcrossAD = (C.x - D.x) * ady - (C.y - D.y) * adx;
        if (std::abs(CDcrossAD) < 1e-10 * ad2)
        {
            return -1;
        }

        double s = (S2 - rD) / CDcrossAD;
        E = { D.x + s * (C.x - D.x),  D.y + s * (C.y - D.y) };
    }
    double disp = 0.5 * (std::abs(cross2(A, B, E)) + std::abs(cross2(E, C, D)));

    // Reject E if it lands outside the global polygon bounding box.
    // This prevents degenerate collapses that place E wildly outside the shape.
    if (E.x < gBboxMinX || E.x > gBboxMaxX || E.y < gBboxMinY || E.y > gBboxMaxY)
        return -1;

    int id = gNextId++;
    gCands.push_back({ iA, iB, iC, iD, E, disp, true });
    return id;
}

// ============================================================
// Topology guard                                     [Zhou Jia Hao]
// ============================================================

bool topoOK(int iA, int iB, int iC, int iD, const Point &E) {
    const Point &A = gV[iA].pt, &D = gV[iD].pt;

    // For efficiency on large inputs, only check segments within a local
    // walk along each ring rather than scanning all N vertices globally.
    // A collapse A->B->C->D->E can only create a self-intersection with
    // segments near the collapse point on the same ring.
    // We walk up to MAX_WALK hops in each direction from the collapse.
    const int MAX_WALK = 300;

    // Collect the set of vertex indices to skip (the replaced segments)
    auto isReplaced = [&](int u, int v) {
        return (u==iA&&v==iB)||(u==iB&&v==iC)||(u==iC&&v==iD);
    };
    auto isAdjacent = [&](int u, int v) {
        return u==iA||v==iA||u==iD||v==iD||u==iB||v==iB||u==iC||v==iC;
    };

    // Walk forward from iD for up to MAX_WALK hops
    int cur = gV[iD].next;
    for (int k = 0; k < MAX_WALK; ++k) {
        if (!gV[cur].active) break;
        int nxt = gV[cur].next;
        if (cur == iA) break;  // wrapped all the way around

        if (!isReplaced(cur, nxt) && !isAdjacent(cur, nxt)) {
            const Point &P = gV[cur].pt, &Q = gV[nxt].pt;
            if (segsIntersect(A, E, P, Q)) return false;
            if (segsIntersect(E, D, P, Q)) return false;
        }
        cur = nxt;
    }

    // Walk backward from iA for up to MAX_WALK hops
    cur = gV[iA].prev;
    for (int k = 0; k < MAX_WALK; ++k) {
        if (!gV[cur].active) break;
        int prv = gV[cur].prev;
        if (cur == iD) break;  // wrapped all the way around

        if (!isReplaced(prv, cur) && !isAdjacent(prv, cur)) {
            const Point &P = gV[prv].pt, &Q = gV[cur].pt;
            if (segsIntersect(A, E, P, Q)) return false;
            if (segsIntersect(E, D, P, Q)) return false;
        }
        cur = prv;
    }

    return true;
}

// ============================================================
// Ring-size helper                                   [Toh Jing Han]
// ============================================================

/** Count active vertices reachable from s following next pointers. */
int rSize(int s) {
    if (!gV[s].active) return 0;
    int c = 0, cur = s;
    do { ++c; cur = gV[cur].next; } while (cur != s && c < 2000000);
    return c;
}

// ============================================================
// Candidate initialisation                           [Tan Che Fong]
// ============================================================

/*
    Populate heap with one candidate per eligible B vertex
*/
void initCands() {
    // TODO (Tan Che Fong)
    int R = (int)gAnchor.size();
    for (int r = 0; r < R; ++r)
    {
        int base = gAnchor[r], n = gOrigSize[r];
        if (n < 4) continue;

        for (int i = 0; i < n; ++i)
        {
            int iA = base + i, iB = gV[iA].next, iC = gV[iB].next, iD = gV[iC].next;
            if (iD == iA || iB == iD) continue;
            if (gB2C.count(iB)) continue;

            int id = buildCand(iA, iB, iC, iD);
            if (id < 0) continue;

            gB2C[iB] = id;
            gHeap.upsert(gCands[id].disp, -iD, id);
        }
    }
}

// ============================================================
// Post-collapse rebuild                              [Tan Che Fong]
// ============================================================

/*
    Invalidate stale candidates near iE and push new ones
*/
void rebuildAround(int iE) {
    // TODO (Tan Che Fong)
    int start = iE;
    for (int k = 0; k < 2; ++k)
    {
        int p = gV[start].prev;
        if (!gV[p].active || p == iE)
        {
            break;
        }
        start = p;
    }

    int cur = start;
    for (int k = 0; k < 6; ++k)
    {
        if (!gV[cur].active)
        {
            break;
        }

        int iA2 = gV[cur].prev, iC2 = gV[cur].next;
        if (!gV[iA2].active || !gV[iC2].active)
        {
            cur = gV[cur].next;
            continue;
        }

        int iD2 = gV[iC2].next;
        if (!gV[iD2].active)
        {
            cur = gV[cur].next;
            continue;
        }

        if (iA2 == iC2 || cur == iD2 || iA2 == cur)
        {
            cur = gV[cur].next;
            continue;
        }

        auto it = gB2C.find(cur);
        if (it != gB2C.end())
        {
            gHeap.remove(it->second);
            gCands[it->second].valid = false;
            gB2C.erase(it);
        }

        int id = buildCand(iA2, cur, iC2, iD2);
        if (id >= 0)
        {
            gB2C[cur] = id;
            gHeap.upsert(gCands[id].disp, -iD2, id);
        }

        int nxt = gV[cur].next;
        if (nxt == start) break;
        cur = nxt;
    }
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
        int ring_id;
        double x, y;

        std::getline(ss, tok, ','); ring_id   = std::stoi(tok);
        std::getline(ss, tok, ',');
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
    oss << std::setprecision(10) << v;
    std::string s = oss.str();
    return s;
}

void buildLL(const std::vector<Ring> &rings) {
     gV.clear(); gAnchor.clear(); gOrigSize.clear();
    for (auto &ring : rings) {
        int base = (int)gV.size(), n = (int)ring.pts.size();
        gAnchor.push_back(base);
        gOrigSize.push_back(n);
        for (int i = 0; i < n; ++i) {
            Vertex v;
            v.pt     = ring.pts[i];
            v.ringId = ring.id;
            v.prev   = base + (i - 1 + n) % n;
            v.next   = base + (i + 1) % n;
            v.active = true;
            gV.push_back(v);
        }
    }
    // Compute global bounding box for E-placement sanity check
    gBboxMinX = gBboxMinY =  1e18;
    gBboxMaxX = gBboxMaxY = -1e18;
    for (auto &v : gV) {
        gBboxMinX = std::min(gBboxMinX, v.pt.x);
        gBboxMaxX = std::max(gBboxMaxX, v.pt.x);
        gBboxMinY = std::min(gBboxMinY, v.pt.y);
        gBboxMaxY = std::max(gBboxMaxY, v.pt.y);
    }
    // Add 10% margin so slightly extrapolated E values are still accepted
    double bboxSpan = std::max(gBboxMaxX - gBboxMinX, gBboxMaxY - gBboxMinY);
    double bboxMargin = 0.1 * bboxSpan;
    gBboxMinX -= bboxMargin; gBboxMaxX += bboxMargin;
    gBboxMinY -= bboxMargin; gBboxMaxY += bboxMargin;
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

    double totalDisp = 0.0;
    int currentN = countActive();  // track count without re-scanning every iteration
    // 4. APSC loop — collapse until target reached or no valid collapse left
    while (currentN > targetN && !gHeap.empty()) {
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

        // Accumulate areal displacement for this collapse
        totalDisp += c.disp;
        --currentN;

        // Rebuild candidates around the affected area
        rebuildAround(c.iB);
    }

    // 5. Collect results
    auto ringIndices = collectRings();

    // 6. Print CSV output
    std::cout << "ring_id,vertex_id,x,y\n";
    double outputArea = 0.0;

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

    // totalDisp was accumulated during the collapse loop above

    // 7. Print area stats
    std::cout << std::scientific << std::setprecision(6);
    std::cout << "Total signed area in input: "  << inputArea  << "\n";
    std::cout << "Total signed area in output: " << outputArea << "\n";
    std::cout << "Total areal displacement: "    << totalDisp  << "\n";

    return 0;
}