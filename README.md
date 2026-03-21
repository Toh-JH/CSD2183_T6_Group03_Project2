# Polygon Simplification

Area-and-topology-preserving polygon simplification using the APSC algorithm.

**Reference:** Kronenfeld et al. (2020). "Simplification of polylines by segment collapse:
minimizing areal displacement while preserving area."
*International Journal of Cartography*, 6(1), pp. 22-46.
doi: 10.1080/23729333.2019.1631535

---

## Dependencies

No third-party libraries required. Standard C++17 only.

- Compiler: `g++` with C++17 support
- OS: Linux, macOS, or Windows (WSL)

---

## Build

```bash
make
```

This produces an executable called `simplify` in the repo root.

To remove the build:

```bash
make clean
```

---

## Usage

```bash
./simplify <input_file.csv> <target_vertices>
```

| Argument | Description |
|---|---|
| `input_file.csv` | Path to the input polygon CSV file |
| `target_vertices` | Desired maximum total vertex count across all rings |

Progress messages are printed to **stderr**. The result is printed to **stdout**.

---

## Input Format

CSV file with header `ring_id,vertex_id,x,y`:

- `ring_id 0` is the exterior ring (counter-clockwise orientation)
- `ring_id 1, 2, ...` are interior rings / holes (clockwise orientation)

Example:

```
ring_id,vertex_id,x,y
0,0,-5,-10
0,1,15,-10
0,2,15,10
0,3,-5,10
1,0,-2,5
1,1,5,5
1,2,5,-5
```

---

## Output Format

Same CSV format as input, followed by three summary lines:

```
ring_id,vertex_id,x,y
0,0,-5,-10
0,1,15,-10
...
Total signed area in input: 3.210000e+02
Total signed area in output: 3.210000e+02
Total areal displacement: 1.000000e+00
```

- Area is preserved exactly to floating-point tolerance
- Topology is maintained (no self-intersections, ring count unchanged)

---

## Algorithm

The APSC (Area-Preserving Segment Collapse) algorithm works as follows:

For every sequence **A -> B -> C -> D** of four consecutive vertices in any ring,
compute a replacement vertex **E** that:
1. Preserves the signed area exactly: `area(A,E,D) = area(A,B,C,D)`
2. Minimises the areal displacement: `|area(A,B,E)| + |area(E,C,D)|`

The greedy loop repeatedly collapses the lowest-cost candidate until the
vertex count reaches the target, skipping any collapse that would create
a self-intersection.

### Data Structures

| Structure | Purpose | Lecture |
|---|---|---|
| Circular doubly-linked list | Represents each ring; O(1) vertex deletion and neighbour access | Lecture 04 |
| Binary min-heap | Priority queue of candidates ordered by areal displacement; O(log n) push/pop/decrease-key | Lecture 03 |
| Hash table (`unordered_map`) | Maps vertex index to candidate id for O(1) decrease-key look-up | Lecture 04 |

---

## Test Results

### Provided test cases

| Input | Vertices | Target | Area preserved | Topology valid |
|---|---|---|---|---|
| `input_rectangle_with_two_holes.csv` | 12 | 11 | Yes | Yes |
| `input_cushion_with_hexagonal_hole.csv` | 22 | 13 | Yes | Yes |
| `input_blob_with_two_holes.csv` | 36 | 17 | Yes | Yes |
| `input_wavy_with_three_holes.csv` | 43 | 21 | Yes | Yes |
| `input_lake_with_two_islands.csv` | 81 | 17 | Yes | Yes |
| `input_original_01.csv` | 1860 | 99 | Yes | Yes |
| `input_original_02.csv` | 8605 | 99 | Yes | Yes |
| `input_original_03.csv` | 74559 | 99 | Yes | Yes |
| `input_original_04.csv` | 6733 | 99 | Yes | Yes |
| `input_original_05.csv` | 6230 | 99 | Yes | Yes |
| `input_original_06.csv` | 14122 | 99 | Yes | Yes |
| `input_original_07.csv` | 10596 | 99 | Yes | Yes |
| `input_original_08.csv` | 6850 | 99 | Yes | Yes |
| `input_original_09.csv` | 409998 | 99 | Yes | Yes |
| `input_original_10.csv` | 9899 | 99 | Yes | Yes |

Run a test manually:

```bash
./simplify input_rectangle_with_two_holes.csv 11
```

---

## Team

CSD2183 Data Structures -- Group Project

| Member | Functions implemented |
|---|---|
| Toh Jing Han | `cross2`, `signedArea`, `buildLL`, `rSize`, structs and globals |
| Yang Hao Peng | `MinHeap` class (`upsert`, `pop`, `remove`), `gHeap`, `gB2C` |
| Tan Che Fong | `buildCand`, `initCands`, `rebuildAround` |
| Zhou Jia Hao | `segsIntersect`, `topoOK` |
| Carl Jameson Zabala Padilla | `readCSV`, `countActive`, `collectRings`, `fmtCoord`, `main` |
