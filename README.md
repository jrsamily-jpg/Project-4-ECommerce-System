# AI208 Project 4 — E-Commerce Product Recommendation and Inventory Management
Jayden Shamily | December 8, 2026

## Build and run
Requires a C++17 compiler. Open this directory in VS Code, then run in its terminal:

```sh
g++ -std=c++17 -O2 -Wall -Wextra main.cpp -o ecommerce
./ecommerce
./ecommerce --test
./ecommerce --bench > performance.csv
```
On macOS, `clang++` can replace `g++`. On Windows use `ecommerce.exe` after compilation. No external libraries or network connection required. The entire implementation is in main.cpp; no separate headers are needed.

The application initializes 30 fictional products, 10 customers, 20 seeded undirected relationships, and 10 completed purchases. All changes are in memory and reset when the program restarts. Product names are single tokens; exact name search is case-sensitive. Prices are illustrative doubles, not production-grade currency storage.

## Demonstration
1. Catalog (1); search ID 1 (2), or enter 0 and Product_1 for name search.
2. Sort (6): 0 price ascending, 1 sales descending, 2 stock descending.
3. Top products (7); recommendations (8), enter 1. Direct related edges and weights are displayed.
4. Add (3): `31 Test 10 1`; update (4): `31 2 1`; low stock (11).
5. Order (9): `1 2 1 2`; history (10): `1`. Try `1 2 31 31` to demonstrate rejection without stock mutation.
6. BFS/DFS (12): `1 1` then `1 0`; viewed history (13); remove (5): `31`; exit (0).

The queue processes orders immediately through the menu; rejected orders are removed from the queue. The stack uses vector push_back and reverse display. The heap ranks by sales (ties favor larger IDs). Recommendation score: direct neighbor 10 + edge weight, second-hop neighbor 1. Edge weights include seeded relationships plus co-purchase counts, not exclusively transaction counts. Recommendations can include unavailable products. The catalog hash uses 101 buckets; benchmark hash tables use 2n+1 buckets. The unbalanced BST indexes (price, ID). No persistence or graphical UI is provided.

## Files
- main.cpp: complete C++17 implementation, seed data, assertions, and benchmarks.
- performance.csv: actual local benchmark measurements (nanoseconds per lookup, milliseconds per merge sort).
- TEST_CASES.md: expected behavior and verification scope.
- Project_Report.pdf: technical report.
- Presentation.pptx: 15-minute presentation, 14 slides.

Review and run on your own machine before submitting. Measurements vary by hardware/compiler; check course policy on AI assistance and disclose it if required.
