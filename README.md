# Stepgraph

Draw a graph, pick an algorithm, and watch it run one step at a time. Every step highlights the
vertices and edges involved, the pseudocode line being executed, the queue / stack / open set, and
a sentence explaining what just happened and why.

The algorithms are written in **C++17** and compiled to **WebAssembly**, so the tool runs in any
browser with nothing to install. The page is only an editor and a player: it sends the graph to
the C++ core and plays back the steps the core returns.

The site opens on a landing page (`web/index.html`) that explains Stepgraph with a small animated
town where breadth-first search finds the way and a car drives it; the simulator itself is
`web/app.html`. Old links to the simulator's tabs or to a shared scenario are forwarded there.
Stepgraph is made by Tech with Ali (@techWithAli) and uses its brand colours and fonts.

### Arabic

The whole site is also in Arabic, right to left, under `/ar/`: the landing page, the simulator,
the real-world demos and every Learn page and lesson. The EN / العربية switch in the header keeps
you on the same page. Algorithm and vertex names on the canvas, the pseudocode, hex bytes and the
step-by-step messages the C++ core writes stay in English.

Interface text is written in English in the scripts as `t('…')` or `tn(n, '…', '…')`
(`web/js/i18n.js`); its Arabic is in `web/js/ar.js` and, for the demos, `web/js/ar-demos.js`. The
Arabic of the Learn pages, lessons and landing page is in `tools/ar/`, with a glossary of the terms
in `tools/ar/glossary.md`. `node tools/build-site.js` writes the Arabic pages and stops when any
English text has no Arabic, when an Arabic entry is no longer used, or when English is left on an
Arabic page; `node tests/demos.js` also runs every demo in Arabic.

### Search and answer engines (SEO, AEO, GEO)

`web/learn/` has one static page per algorithm that reads fine without JavaScript: a direct
answer first, when to use it, the steps, the pseudocode the simulator runs, real-world uses and a
FAQ, with `LearningResource`, `FAQPage` and `BreadcrumbList` structured data. The landing page
carries `WebSite`, `WebApplication` and `FAQPage` data and a visible FAQ; every page has a
canonical URL and social cards (`web/og.png`). `web/sitemap.xml`, `web/robots.txt` (every
crawler, AI ones included, is allowed) and `web/llms.txt` are there for crawlers. Every page
has an Arabic twin under `web/ar/`, linked both ways with `hreflang`, and both are in the sitemap.

These files are generated: edit `tools/learn-content.js` (the words) or `tools/site.json` (the
site address, FAQ and description) and run `node tools/build-site.js` (needs the wasm build). CI
fails when they are out of date. The same command stamps local CSS and JS links with a content hash (`?v=`), so after editing a script or stylesheet rerun it; browsers then never pair a new page with a cached old script. For a custom domain, change `url` in `tools/site.json` and rerun.
`tools/cards/` holds the pages the social card and touch icon were rendered from.

This repository started as a solver for the vertex-disjoint path problem. That solver is still
here, now as one of twenty-seven simulations.

## Algorithms

The menu, the home page and the Learn pages group them into three tracks: **Graphs**, **Security** and
**AI**. The track comes from the catalogue category (see `trackOf` in `core/src/Registry.cpp`).

| Algorithm | What the simulation shows |
| --- | --- |
| What is an algorithm? | input, steps and output: finding the largest number, the smallest number or the sum of a list |
| How fast is it? (Big-O) | the growth curves from O(1) to O(n²), and the steps each needs for up to a million items |
| Arrays and linked lists | reading and adding an item in both, side by side |
| Linear and binary search | both searches on the same numbers, with the parts binary search rules out |
| Stack | pushing and popping your own items, with the empty stack |
| Queue | joining at the back and leaving at the front |
| Priority queue (heap) | adding numbers and taking the smallest, as a tree and as an array |
| Hash table | words in 2 to 7 buckets, collisions, and finding a word |
| Recursion | factorial and Fibonacci calls going down and answers coming back, with the open calls |
| Insertion sort | every comparison and move |
| Merge sort | splits and merges, level by level |
| Quicksort | pivot and partition, with the last or the middle number as pivot |
| Bits, bytes and hex | a number or a letter as eight bits and two hex digits |
| Remainders and primes | counting in rows, and finding the primes up to 50 |
| Data points and features | fruits as points, and a new one recognised by its nearest neighbours |
| Learning from mistakes | a one-number model that learns a price, with a choice of correction sizes |
| Graph basics | vertices, edges, neighbours, degrees, a path, a cycle and connected pieces, on the graph you draw |
| Types of graphs | which types your graph is (directed, weighted, connected, cyclic, DAG, bipartite, complete), or a tour with an example of each |
| Tree basics | whether your drawing is a tree and why not, then root, parents, children, leaves, height and subtrees |
| Types of trees | which types your tree is (binary, full, complete, perfect, balanced, search tree, heap), or a tour with an example of each |
| Breadth-first search | the queue, distance layers, the BFS tree, the fewest-edges path |
| Depth-first search | the call stack, discovery/finish times, tree / back / forward / cross edges |
| Cycle detection | white-grey-black colouring, the cycle found, or a topological order if there is none |
| Dijkstra | the priority queue, each relaxation, the shortest-path tree |
| A\* | `g + h = f` on every vertex, and whether the heuristic is admissible on your graph |
| Greedy best-first (heuristic search) | how following `h` alone can miss the optimum, with the true optimum for comparison |
| Maximum flow | augmenting paths (BFS, DFS or widest path), bottlenecks, rerouted flow, the minimum cut |
| Vertex-disjoint paths | the vertex-splitting reduction to max-flow, then the resulting paths on the original graph |
| Eight queens (N-queens, 3–8) | backtracking on a chessboard: attacked squares, conflicts, and every queen that gets taken back |
| Travelling salesman | exact branch and bound (with pruning by a lower bound), nearest neighbour, and 2-opt repair, compared with the optimum |
| Caesar cipher | each letter shifted along the alphabet (encrypt and decrypt), and cracking by scoring all 26 shifts against English letter frequencies |
| Vigenère cipher | a repeating key written under the message, each letter shifted by its own key letter |
| XOR cipher and one-time pad | message, key and result bits; ciphertext in hex; why reusing a pad leaks information |
| AES encryption | key expansion, then SubBytes, ShiftRows, MixColumns and AddRoundKey over ten rounds on a 4 by 4 grid of bytes, and decryption |
| RSA encryption | primes p and q, n and φ(n), e, d from the extended Euclidean algorithm, and square-and-multiply encryption and decryption; a word letter by letter shows why unpadded RSA leaks |
| Diffie-Hellman key exchange | a paint-mixing intro, the public numbers, both messages crossing the channel, the shared key, and Eve swapping the messages (man in the middle) |
| Digital signatures | hashing, signing with the private key, checking with the public key, a message changed on the way, and a forgery attempt |
| SHA-256 hash | padded blocks, message schedule, compression rounds, final digest and the avalanche effect |
| HMAC | padded key, ipad and opad, the inner and outer SHA-256 hashes, and a constant-time tag check |
| Password hashing | equal plain hashes, unique salts, PBKDF2-HMAC-SHA-256 work and login verification |
| Merkle tree | hashing items in pairs up to one root, a short proof that an item belongs to the set, and a changed item altering every hash above it |
| K-means clustering | k centres (random or k-means++), every point joining the nearest, the centres moving to the mean, and how a bad start gets stuck |
| Perceptron and gradient descent | a dividing line that moves with every mistake (and crosswise points it can never separate), and steps down a loss curve with three learning rates |
| Minimax and alpha-beta | the game tree of the last tic-tac-toe moves, scores carried back up, and the branches alpha-beta skips |
| Tiny neural network | one example forward and backward with every number, the update of the weights, the loss curve of the training, and the four answers |
| Q-learning | an agent in a grid with traps and walls, its first episode move by move, the arrows after more and more episodes, the reward curve, and the walk it learned |
| Decision tree learning | entropy, the information gain of every column, a tree that grows question by question, and a new example that walks down it |

The ciphers are teaching implementations, not a way to protect real data. Caesar and Vigenère
shift only letters A–Z; XOR, SHA-256 and HMAC work on UTF-8 bytes. The SHA-256, HMAC, AES, RSA, Diffie-Hellman and signature pages are teaching implementations, not a way to protect real data. RSA uses primes below 46341, so every number fits in 64-bit arithmetic.

Password hashing is also a teaching implementation. Its PBKDF2 iteration counts are intentionally
small and the per-user salts are repeatable, so the steps can be compared. Real services should use
Argon2id, scrypt, bcrypt, or PBKDF2 with a high work factor.

The heuristics of A\* and greedy search are measured on the canvas (straight-line or Manhattan
distance to the target), so dragging a vertex changes the heuristic. "Weights = lengths" sets every
edge weight to its length on the canvas, which makes the straight-line heuristic admissible.

## Using it

1. Choose an algorithm. A fitting example graph is loaded.
2. Change the graph with the tools above the canvas: move, add vertex, add edge, delete, and
   name & model. Click an edge to edit its weight or capacity.
3. Choose the source and target, then press **Run simulation**.
4. Step with Back / Next on the step card, the player buttons, or the keys `←` `→` (step) and
   `space` (play/pause). The ribbon under the canvas has one bar per step, coloured by the
   pseudocode line it ran; click or drag it to jump. Stepping forward animates what changed: a
   pulse runs along each edge the algorithm used, vertices pop as they change state, and numbers
   count to their new value. The moon button switches between the dark and light theme.

## Your own scenarios

Draw your own real-world scenario and run any graph algorithm on it:

- **Objects** (the strip above the canvas) holds 56 3D objects in groups: town, transport,
  water and power, indoors, people and work, games, nature and obstacles. Click one and then the
  canvas, or drag it straight onto the canvas. Every object becomes a vertex, already named
  ("Warehouse", "Warehouse 2", …), so the algorithm can use it. Clicking a vertex with an object
  chosen turns that vertex into the object. **Add edge** connects them.
- **Scene → Connections** says what the edges are: roads, pipes, corridors, aisles, paths or plain
  links, and with them what moves along a flow or drives a found route.
- **Scene → Look** gives the whole graph a look: city and roads, water network, building,
  warehouse, game map, or people and tasks. It sets the default 3D model of a vertex, the edge
  style (roads, pipes, corridors, …), what runs along edges with flow in max flow (trucks, water
  drops, people), and what drives a found route or tour (a car, a robot, a hero).
- **Name & model** (or a double-click on a vertex, with any tool but Delete) opens a panel to rename the vertex and pick its
  model from the look's set, or from all ~40 models.
- Props that come with a demo (walls, shelves, city blocks, …) stay behind the graph; Move drags
  them and Delete removes them.
- A demo from the Real-world uses tab becomes your own scenario as soon as you change its look,
  so a demo is a quick starting point.

The scenario you work on (once you place an object, pick a look or a model, or rename a vertex) is kept in
this browser; the simulator opens on a clean example, and "My saved scenario" in the Example menu brings it back
after you try another graph. Trying an example, a demo or Random does not replace it, and neither
does opening a file or a link until you change what you opened. **Download** saves the scenario as
a JSON file, **Open file** loads one, and **Share link** copies a link that opens it. The scenario travels in
the part of the link after `#`, which browsers do not send to the server. Files and links are
checked before they are used: labels are kept to one line, numbers are clamped and unknown
models are dropped.

## Real-world uses

The **Real-world uses** tab shows where an algorithm is used outside the classroom, each with a
demo that loads into the simulator and runs. Each demo draws the scenario as small 3D models
(a port and road junctions, pumps and houses, shelves and a robot, …) on plates that keep the
algorithm's state colours. In the max-flow demos, trucks, water drops or people move along every
edge that carries flow. In the A* demos, a car, hero or robot drives the route once it is found.

**Maximum flow:**

| Field | Demo | What the flow or the cut means |
| --- | --- | --- |
| Transportation & logistics | freight from a port to a hub | trucks per hour, and the bottleneck roads |
| Bipartite matching | applicants to open positions | who gets which job |
| Image segmentation | separating an object from its background | which pixels are the object |
| Disaster management | evacuating a building | people per minute, and the minutes needed |
| Project selection | choosing profitable projects | the projects to take on and the best profit |
| Water & power distribution | supplying a city with water | which district goes short, and why |
| Sports analytics | is a team mathematically eliminated? | the answer, with a proof from the cut |
| Airline scheduling | assigning crews to flights | the roster and the unstaffed flights |

**A\* search:** each explanation also runs Dijkstra on the same map to show how much the heuristic saved.

| Field | Demo | What it shows |
| --- | --- | --- |
| Navigation apps | driving directions across town | the shortest route while skipping the part of town behind you |
| Video games | a character walking around walls | Manhattan distance on a tile grid |
| Robotics & warehouses | a robot avoiding a busy aisle | weights as time: the detour is faster |
| Puzzles & mazes | getting out of a maze | A\* backing out of a tempting dead end |
| Ride hailing & delivery | a taxi in a grid city with roadworks | a closer heuristic means less searching |
| Route planning pitfalls | travel time on a motorway | a heuristic in the wrong unit overestimates and misses the fastest route |

**Every other algorithm** has one demo:

| Algorithm | Demo |
| --- | --- |
| What is an algorithm? | finding the cheapest offer |
| How fast is it? (Big-O) | why did the app become slow? |
| Arrays and linked lists | adding a song to the playlist |
| Linear and binary search | finding a book by its number |
| Stack | how does Undo work? |
| Queue | whose document is printed next? |
| Priority queue (heap) | who is treated first in the emergency room? |
| Hash table | how does your phone find a contact at once? |
| Recursion | in how many orders can friends stand for a photo? |
| Insertion sort | sorting the cards in your hand |
| Merge sort | sorting exam papers as a team |
| Quicksort | sorting a shop by price |
| Bits, bytes and hex | why is an orange written #F2A541? |
| Remainders and primes | which day of the week is it in 40 days? |
| Data points and features | how does a self-checkout recognise fruit? |
| Learning from mistakes | how does a taxi app estimate the price? |
| Graph basics | reading a metro map |
| Types of graphs | can these courses be taken in some order? |
| Tree basics | the folders on your disk |
| Types of trees | guess my number in four questions |
| Breadth-first search | the shortest chain of friends between two people |
| Depth-first search | finding memory a program no longer needs (garbage collection) |
| Cycle detection | tasks that wait for each other forever (deadlock) |
| Dijkstra | the fastest way to the hospital |
| Greedy best-first | a quick path for a crowd of monsters, straight through a swamp |
| Vertex-disjoint paths | how many routers can fail before two data centres lose each other |
| Eight queens | placing sensors that must not see each other |
| Travelling salesman | a courier's daily round |
| Caesar | hiding a spoiler with ROT13 |
| Vigenère | a field telegram in the 1860s |
| XOR | rebuilding a broken disk from its parity |
| AES | a thief opens a stolen laptop |
| SHA-256 | checking that a download is the real file |
| Password hashing | a thief with a stolen user database |
| HMAC | is this payment message real? |
| RSA | sending a code only the bank can read |
| Diffie-Hellman | starting a private chat |
| Digital signatures | is this update really from the maker? |
| Merkle tree | getting a big file from strangers, piece by piece |
| K-means | which kinds of customers does a shop have? |
| Perceptron | is this mango ripe? |
| Minimax | the phone game that never loses |
| Neural network | one light, two switches |
| Q-learning | a robot vacuum finds its charger |
| Decision tree | what is wrong with my printer? |

Each demo explains its result in real-world terms. The explanation is computed from the finished
run, so it stays right when you edit the graph, as each demo's "Try this" suggests.

## Building

You need [Emscripten](https://emscripten.org/docs/getting_started/downloads.html) and CMake 3.16+.

```bash
emcmake cmake -S . -B build/wasm
cmake --build build/wasm
ctest --test-dir build/wasm --output-on-failure
```

This writes `web/wasm/stepgraph.js` (the WebAssembly module is embedded in that one file). Then serve
the `web` folder and open http://localhost:8000:

```bash
python -m http.server 8000 --directory web
```

The core has no dependencies and also builds natively, which is the quickest way to run the tests
while working on an algorithm:

```bash
cmake -S . -B build/native
cmake --build build/native
ctest --test-dir build/native --output-on-failure
```

The workflow in `.github/workflows/build.yml` builds, tests, and publishes `web/` to GitHub Pages
on every push to `master` (enable it once under *Settings → Pages → Source: GitHub Actions*).

## Layout

```
core/include/stepgraph/   public headers: Graph, Tracer, FlowNetwork, Algorithms
core/src/               implementation; one file per algorithm in core/src/algorithms/
wasm/api.cpp            the two functions exported to JavaScript
tests/tests.cpp         dependency-free tests of the algorithm results
tests/demos.js          runs every real-world demo through the wasm build, and checks the
                        scenario file format (node tests/demos.js)
web/                    index.html + landing.css + js/landing.js: the landing page;
                        the simulator: app.html, style.css, js/app.js, js/samples.js,
                        js/applications.js (the real-world uses and their demos),
                        js/models.js (the 3D models the demos are drawn with),
                        js/scenes.js (scenario looks, and the file and share-link format),
                        js/request.js (request text, shared with tests/demos.js),
                        js/i18n.js + js/ar.js + js/ar-demos.js (the Arabic interface)
web/ar/                 the Arabic pages, generated by tools/build-site.js
tools/ar/               the Arabic of the Learn pages, lessons and landing page
```

### How the two halves talk

The page calls two exported functions:

- `stepgraph_catalog()` returns the list of algorithms as JSON: name, description, complexity,
  whether a source / target is needed, and the options to offer.
- `stepgraph_run(request)` takes a request in a small line-based format and returns the trace as JSON.

```
algorithm maxflow
directed 1
source 0
target 3
strategy bfs
node 140 260 S
node 440 110 A
node 440 410 B
node 740 260 T
edge 0 1 3
edge 0 2 2
edge 1 3 2
edge 2 3 3
```

A trace contains the pseudocode, one or more *views* (graphs to draw) and a list of *steps*. Each
step is a full snapshot: the state of every vertex and edge, their labels, the side-panel lists,
the pseudocode line and the explanation. Full snapshots are what make stepping backwards trivial.

### Adding an algorithm

1. Write `void runMyAlgorithm(const Request&, Tracer&)` in `core/src/algorithms/`. Describe what
   happens through the tracer: `tracer.node(v, NodeState::Current)`, `tracer.edge(e, EdgeState::Tree)`,
   `tracer.panel("Queue", items)`, then `tracer.step(line, "explanation")` to take a snapshot.
2. Declare it in `Algorithms.h` and add an entry to the catalogue in `core/src/Registry.cpp`.
3. Add the source file to `CMakeLists.txt` and a test to `tests/tests.cpp`.
4. Add its Arabic name, description and complexity to `catalog` in `web/js/ar.js`, any new option
   or input labels to `ui` there, its Learn page to `tools/ar/learn.js` and its lesson to
   `tools/ar/lessons.js`. The site build lists whatever is missing.

The page picks the new algorithm up from the catalogue; no JavaScript changes are needed.

### Adding a real-world demo

Real-world uses live in `web/js/applications.js`, grouped by algorithm id. Each one has the card
text, how the problem maps onto the graph, a graph in the same format as `samples.js`, and an
`explain(outcome)` function that turns the finished run into a plain-language answer. The
`outcome` comes from `STEPGRAPH_OUTCOMES[algorithm](trace, run)`, which reads the trace (and may use `run` to
run the same graph with another algorithm for comparison); the first demos for a
new algorithm need an entry there too. Add the expected answer to `tests/demos.js`. Write every
text in `t('…')` and add its Arabic to `web/js/ar-demos.js`. An algorithm without a graph (queens,
ciphers, hashes, keys) leaves out `graph` and sets its text boxes and drop-downs in `options`.
The tests fail when an algorithm has no demo.

A demo's `look` says how it is drawn: which model each vertex label gets (`'*'` for the rest, and
`source` / `target` for the run's endpoints), the edge style (`road`, `pipe`, `corridor`, `lane`,
`path` or `link`), the `tokens` that run along edges with flow or the `traveller` that drives the
found route, and `scenery` drawn behind the graph. Models are keyed by label, so they stay right
when the graph is edited; a vertex the user adds gets the `'*'` model, or a plain prism if the look
has none. The models themselves are in `web/js/models.js`.

## License

MIT. See [LICENSE](LICENSE).
