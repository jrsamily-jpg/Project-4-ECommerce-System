# AI208 Project 4 · Campus Store
**[Open the Campus Store dashboard](https://jrsamily-jpg.github.io/Project-4-ECommerce-System/)**

Try inventory, checkout, customer history and recommendations directly in your browser. The GitHub Pages edition runs the project’s C++ engine as WebAssembly. Changes stay in your browser tab across reloads.

A full-stack campus store by Jayden Shamily. The browser dashboard calls a C++17 HTTP backend that uses the project's custom data structures. SQLite stores the catalog changes, FIFO order queue, receipts and co-purchase history between launches.

## Open the dashboard

On macOS, double-click **Start Campus Store.command**. It builds the server and opens the store in your browser. Keep its terminal window open while using the dashboard. macOS needs the Xcode Command Line Tools (C++ compiler and Make).

On macOS or Linux, run **make serve** in this folder and open **http://127.0.0.1:8765**. Linux also needs SQLite 3 development headers. Press Ctrl+C to stop the server. To select a different port or database, run `make dashboard` followed by `./dashboard 8766 data/alternate.sqlite3`. The server binds to this computer's loopback interface.

## Five-minute dashboard demonstration

1. In **Overview**, inspect gross sales, best sellers and low-stock counts. Initially the store contains 30 active products, 10 customers and 10 purchases.
2. In **Inventory**, search for Notebook. Choose **Edit**, set stock to 5, and save. The default low-stock threshold is 5.
3. Choose **New order** and select Alex. Add one Notebook and two Gel Pens as distinct basket lines. Choose **Queue order**.
4. In **Orders**, choose **Process next order**. Overview now shows the notebook with four units remaining. In **Customers**, Alex's latest receipt totals $8.00.
5. In **Recommendations**, select Notebook. Gel Pen appears with 11 points from direct and two-hop connections. Inspect its four shared baskets and the BFS/DFS traversal results.
6. Restart with the same database to continue the session. For repeat demonstrations use a fresh database filename.

## Backend and storage

The first launch imports data/campus.txt in one SQLite transaction. The server records validated commands in data/store.sqlite3, replays them into the C++ store per request, and uses SQLite transactions to serialize writes. Request IDs deduplicate submitted changes. A failed fulfillment removes that basket from the queue without changing inventory or purchase history. Replay suits classroom datasets and adds work proportional to the event history. The benchmark measures the in-memory algorithms separately.

The browser uses GET /api/state?sort=name (also price, stock and sales), GET /api/related?id=1, and POST /api/actions. Writes carry a plain-text store command and a unique X-Request-ID. dashboard.cpp handles HTTP and SQLite, snapshot.h serializes store data, and web/ contains the interface. To run the restart and duplicate-request checks, use `make dashboard-test` with Python 3 installed.

## Command-line simulator
Open a terminal in this folder. Use a C++17 compiler (Clang or GCC) and Make.

    make
    ./store

Type `help` for the command list and `quit` to exit. Without Make, compile with
`c++ -std=c++17 -O2 main.cpp commands.cpp -o store`. Run from this directory so the default
dataset can be found. On Windows use a C++17 toolchain and run the resulting
executable with the same arguments.

## Demonstrate and verify
- `make demo` runs the scripted demonstration. The fixture starts with a notebook at 9 units and 3 sold. An admin counts 5 units, then a purchase reduces stock to 4 and triggers a low-stock alert.
- `make test` checks the two CLI transcripts against their expected outputs using diff. Success has exit status 0.
- `make bench` rebuilds and runs the C++ timing experiment. The original measurements are in performance.csv and the technical report.
- Read the PowerPoint presentation alongside the live demo. Pause after the stock alert, the buyer's history, and the first recommendation.
- `./store --empty` starts an empty store. `./store path/to/file` replays an alternate command file before accepting input. All changes last for one process. Each new standard launch reloads data/campus.txt.

## Command reference
| Command | Behavior |
|---|---|
| add ID CENTS STOCK NAME | Create an item. IDs are positive and unique across the session. Prices use integer cents. Names may contain spaces. |
| update ID CENTS STOCK NAME | Replace current price, on-hand count and name. Sales persist. |
| remove ID | Retire an ID and remove active links. Prior purchases retain their original name and price. |
| find ID / name NAME | Retrieve by ID or all exact, case-sensitive name matches. |
| catalog / sort KEY | List in name order or sort by price ascending, stock descending or sales descending. Ties use ascending ID. |
| view ID / recent | Record a view or pop the most recent surviving product. |
| customer ID NAME | Register a customer. |
| order CUSTOMER ID QTY [ID QTY ...] | Queue a basket of distinct products. Quantities must be positive. |
| process / history CUSTOMER | Process the oldest order or display the customer's completed baskets. Failed orders are discarded. Stock and prices are checked at processing time. |
| low / threshold N | Print inventory below the threshold, or set a nonnegative threshold and rescan. Default is 5. |
| top K / recommend ID K | Rank by units sold or by direct and two-hop co-purchase evidence. Only recommendations filter out-of-stock candidates. |
| pairs ID / bfs ID / dfs ID | Show basket counts for direct neighbors or explore the connected component. |

## Project files
main.cpp runs the CLI. commands.cpp parses commands for both interfaces. store.h implements domain classes, transactions and graph logic.
structures.h implements the indexes, queue, stack, heap and merge sort. benchmark.cpp
runs the experiments. tests/ contains sample inputs and expected outputs for the live
demo and failure cases. data/campus.txt is the editable sample dataset.
