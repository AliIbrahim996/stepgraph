//! @copyright 2022-2026 Ali Ibrahim. Licensed under the MIT License (see LICENSE).
//! @author Ali Ibrahim

#include <cmath>
#include <sstream>

#include "stepgraph/Algorithms.h"

namespace stepgraph
{
	namespace
	{
		const int maxVertices = 200;

		const Option heuristicOption{ "heuristic", "Heuristic", {
			{ "euclidean", "Straight-line distance" },
			{ "manhattan", "Manhattan distance" },
			{ "zero", "h = 0 (no guidance)" } } };

		const Option strategyOption{ "strategy", "Augmenting path", {
			{ "bfs", "Shortest (BFS, Edmonds-Karp)" },
			{ "dfs", "Any (DFS, Ford-Fulkerson)" },
			{ "widest", "Widest path" } } };

		const Option sizeOption{ "size", "Board size", {
			{ "8", "8 \xC3\x97 8 (eight queens)" },
			{ "4", "4 \xC3\x97 4" },
			{ "5", "5 \xC3\x97 5" },
			{ "6", "6 \xC3\x97 6" },
			{ "7", "7 \xC3\x97 7" },
			{ "3", "3 \xC3\x97 3 (no solution)" } } };

		const Option methodOption{ "method", "Method", {
			{ "exact", "Exact: branch and bound" },
			{ "nearest", "Nearest neighbour (greedy)" },
			{ "2opt", "Nearest neighbour + 2-opt" } } };

		const int maxCities = 10;

		const int maxMessage = 60; //!< characters a cipher animates
		const int maxKey = 20;

		int hexDigit(char value)
		{
			if (value >= '0' && value <= '9') return value - '0';
			if (value >= 'A' && value <= 'F') return value - 'A' + 10;
			if (value >= 'a' && value <= 'f') return value - 'a' + 10;
			return -1;
		}

		const Option caesarModeOption{ "mode", "Mode", {
			{ "encrypt", "Encrypt" },
			{ "decrypt", "Decrypt" },
			{ "crack", "Crack it (letter frequency)" } } };

		const Option vigenereModeOption{ "mode", "Mode", {
			{ "encrypt", "Encrypt" },
			{ "decrypt", "Decrypt" } } };
		const Option xorModeOption{ "mode", "Mode", {
			{ "encrypt", "Encrypt" }, { "decrypt", "Decrypt" }, { "reuse", "Show a reused key attack" } } };
		const Option xorPadOption{ "pad", "Key style", {
			{ "pad", "One-time pad (generated key)" }, { "repeat", "Repeat a short key (weak)" } } };
		const Option xorSeedOption{ "seed", "New pad key", {
			{ "42", "Seed 42 (default)" }, { "73", "New key (seed 73)" }, { "101", "New key (seed 101)" } } };
		const Option shaModeOption{ "mode", "View", {
			{ "hash", "Hash a message" }, { "avalanche", "Show the avalanche effect" } } };
		const Option passwordAccountOption{ "account", "Verify account", {
			{ "alice", "Alice" }, { "bob", "Bob" }, { "carol", "Carol" }, { "dana", "Dana" } } };
		const Option passwordIterationsOption{ "iterations", "PBKDF2 iterations", {
			{ "4", "4 (default)" }, { "1", "1" }, { "2", "2" }, { "8", "8" } } };
		const Option hmacModeOption{ "mode", "Mode", {
			{ "tag", "Compute a tag" }, { "verify", "Verify a received message" } } };
		const Option rsaModeOption{ "mode", "Mode", {
			{ "number", "Encrypt and decrypt a number" }, { "word", "Encrypt a word letter by letter" } } };
		const Option rsaExponentOption{ "exponent", "Public exponent e", {
			{ "auto", "Automatic (65537 if it fits)" }, { "3", "3" }, { "5", "5" }, { "17", "17" }, { "257", "257" }, { "65537", "65537" } } };
		const Option dhModeOption{ "mode", "Mode", {
			{ "exchange", "Key exchange, Eve listens" }, { "mitm", "Man in the middle, Eve swaps messages" } } };
		const Option signatureModeOption{ "mode", "Mode", {
			{ "sign", "Sign and verify" }, { "tamper", "Eve changes the message" }, { "forge", "Eve forges a signature" } } };
		const Option aesModeOption{ "mode", "Mode", { { "encrypt", "Encrypt" }, { "decrypt", "Decrypt" } } };
		const Option aesDetailOption{ "rounds", "Detail", {
			{ "grouped", "One step per operation" }, { "detail", "First round byte by byte" } } };
		const Option merkleModeOption{ "mode", "Mode", {
			{ "prove", "Build and prove an item" }, { "tamper", "Change an item" } } };
		const Option merkleItemOption{ "item", "Item", {
			{ "3", "3" }, { "1", "1" }, { "2", "2" }, { "4", "4" }, { "5", "5" }, { "6", "6" }, { "7", "7" }, { "8", "8" } } };
		const Option kMeansDataOption{ "data", "Data", {
			{ "blobs", "Three clear groups" }, { "moons", "Two moons (hard for k-means)" }, { "noise", "No groups at all" }, { "custom", "Your own points" } } };
		const Option kMeansCountOption{ "k", "Clusters (k)", { { "3", "3" }, { "2", "2" }, { "4", "4" }, { "5", "5" }, { "6", "6" } } };
		const Option kMeansStartOption{ "init", "First centres", { { "plusplus", "k-means++ (spread out)" }, { "random", "Random points" } } };
		const Option kMeansSeedOption{ "seed", "Seed", { { "1", "1" }, { "2", "2" }, { "3", "3" }, { "4", "4" }, { "5", "5" }, { "6", "6" }, { "7", "7" }, { "8", "8" } } };
		const Option perceptronModeOption{ "mode", "Mode", { { "perceptron", "Perceptron: find a dividing line" }, { "descent", "Gradient descent: walk downhill" } } };
		const Option perceptronDataOption{ "data", "Data", {
			{ "separable", "Two separable groups" }, { "xor", "Crosswise corners (no line works)" }, { "custom", "Your own points" } }, { "perceptron" } };
		const Option learningRateOption{ "rate", "Learning rate", {
			{ "good", "0.05 (just right)" }, { "small", "0.005 (too small)" }, { "large", "0.14 (too large)" } }, { "descent" } };
		const Option minimaxModeOption{ "mode", "Method", { { "minimax", "Minimax (look at everything)" }, { "alphabeta", "Alpha-beta (skip what cannot matter)" } } };
		const Option minimaxDataOption{ "data", "Position", {
			{ "win", "Only one move wins" }, { "draw", "A draw at best" }, { "lost", "Already lost" }, { "custom", "Your own position" } } };
		const Option minimaxTurnOption{ "turn", "To move", { { "X", "X" }, { "O", "O" } }, {}, "data", "custom" };
		const Option networkTaskOption{ "data", "Learn", { { "xor", "XOR (needs hidden units)" }, { "and", "AND" }, { "or", "OR" } } };
		const Option networkSizeOption{ "k", "Hidden units", { { "3", "3" }, { "2", "2" }, { "4", "4" } } };
		const Option networkRateOption{ "rate", "Learning rate", { { "2", "2" }, { "1", "1" }, { "0.5", "0.5" } } };
		const Option networkExampleOption{ "item", "Example shown in detail", { { "3", "1, 0" }, { "1", "0, 0" }, { "2", "0, 1" }, { "4", "1, 1" } } };
		const Option worldOption{ "data", "Grid", {
			{ "room", "Room with two traps (4 \xC3\x97 4)" }, { "cliff", "Cliff walk (6 \xC3\x97 4)" }, { "maze", "Small maze (5 \xC3\x97 5)" }, { "custom", "Your own grid" } } };
		const Option alphaOption{ "alpha", "Learning rate (alpha)", { { "0.5", "0.5" }, { "0.1", "0.1" }, { "0.9", "0.9" } } };
		const Option gammaOption{ "gamma", "Discount (gamma)", { { "0.9", "0.9" }, { "0.5", "0.5" }, { "0.99", "0.99" } } };
		const Option epsilonOption{ "epsilon", "Random moves (epsilon)", { { "0.2", "20%" }, { "0.05", "5%" }, { "0.5", "50%" }, { "0", "0%" } } };
		const Option decisionDataOption{ "data", "Table", { { "tennis", "Play tennis? (14 days)" }, { "animals", "What animal is it?" }, { "custom", "Your own table" } } };
		const Option graphTypesModeOption{ "mode", "Mode", {
			{ "check", "Check my graph" }, { "tour", "Tour: an example of each type" } } };
		const Option treeTypesModeOption{ "mode", "Mode", {
			{ "check", "Check my tree" }, { "tour", "Tour: an example of each type" } } };
		const Option bucketsOption{ "size", "Buckets", { { "7", "7" }, { "5", "5" }, { "3", "3" }, { "2", "2" } } };
		const Option recursionModeOption{ "mode", "Work out", { { "factorial", "Factorial" }, { "fibonacci", "Fibonacci number" } } };
		const Option recursionSizeOption{ "item", "n =", { { "4", "4" }, { "1", "1" }, { "2", "2" }, { "3", "3" }, { "5", "5" } } };
		const Option pivotOption{ "mode", "Pivot", { { "last", "The last number" }, { "middle", "The middle number" } } };
		const Option moduloModeOption{ "mode", "Mode", { { "remainder", "Remainders" }, { "primes", "Primes up to 50" } } };
		const Option divisorOption{ "size", "Divide by", { { "12", "12 (a clock)" }, { "7", "7 (a week)" }, { "5", "5" }, { "8", "8" }, { "10", "10" } }, { "remainder" } };
		const Option neighboursOption{ "k", "Neighbours to ask (k)", { { "3", "3" }, { "1", "1" }, { "5", "5" } } };
		const Option correctionOption{ "rate", "Size of the corrections", { { "good", "0.1 (just right)" }, { "small", "0.02 (too small)" }, { "large", "0.5 (too large)" } } };
		const Option algorithmModeOption{ "mode", "Work out", {
			{ "largest", "The largest number" }, { "smallest", "The smallest number" }, { "sum", "The sum" } } };
		const Option bigOSizeOption{ "size", "Compare at n =", {
			{ "1000", "1,000" }, { "10", "10" }, { "100", "100" }, { "1000000", "1,000,000" } } };
		const Option arrayPlaceOption{ "item", "Position (counting from 0)", {
			{ "2", "2" }, { "0", "0" }, { "1", "1" }, { "3", "3" }, { "4", "4" }, { "5", "5" }, { "6", "6" }, { "7", "7" } } };
		const Option shaRoundsOption{ "rounds", "Round detail", {
			{ "grouped", "Group rounds 4–63 in eights" }, { "every", "Show every round" } } };
		Option xorCribOffsetOption()
		{
			Option option{ "cribAt", "Guess starts at byte", {} };
			for (int i = 0; i < 12; i++) option.choices.push_back({ std::to_string(i), std::to_string(i) });
			option.modes = { "reuse" };
			return option;
		}

		Option shownInModes(Option option, std::vector<std::string> modes)
		{
			option.modes = std::move(modes);
			return option;
		}

		TextInput shownInModes(TextInput input, std::vector<std::string> modes)
		{
			input.modes = std::move(modes);
			return input;
		}

		TextInput shownForOption(TextInput input, const std::string& key, const std::string& value)
		{
			input.optionKey = key;
			input.optionValue = value;
			return input;
		}

		TextInput withInputUnit(TextInput input, const std::string& unit, std::vector<Choice> maxLengthByMode = {},
			std::vector<Choice> unitByMode = {})
		{
			input.unit = unit;
			input.maxLengthByMode = std::move(maxLengthByMode);
			input.unitByMode = std::move(unitByMode);
			return input;
		}

		Option shiftOption()
		{
			Option option{ "shift", "Shift", {} };
			for (int s = 1; s <= 25; s++)
			{
				const int at = s == 3 ? 0 : static_cast<int>(option.choices.size());
				option.choices.insert(option.choices.begin() + at, { std::to_string(s), std::to_string(s) + (s == 3 ? " (Caesar's own)" : "") });
			}
			return option;
		}

		AlgorithmInfo textAlgorithm(AlgorithmInfo info, std::vector<TextInput> inputs)
		{
			info.usesGraph = false;
			info.layout = "strip";
			info.inputs = std::move(inputs);
			return info;
		}

		//! A text algorithm drawn with another layout, such as "numbers" (one row per named value).
		AlgorithmInfo numberAlgorithm(AlgorithmInfo info, std::vector<TextInput> inputs, const std::string& layout = "numbers")
		{
			info = textAlgorithm(std::move(info), std::move(inputs));
			info.layout = layout;
			return info;
		}

		std::vector<AlgorithmInfo> buildCatalog()
		{
			return {
				numberAlgorithm({ "algorithm-basics", "What is an algorithm?", "Foundations",
					"An algorithm is a list of clear steps that turns an input into an output. Watch a very small one find the largest number in a list: "
					"it looks at one number after another and remembers only the best one so far.",
					"O(n): one look at every number", Need::No, Need::No, false, "", { algorithmModeOption }, &runAlgorithmBasics },
					{ { "message", "Numbers (2 to 12, separated by commas)", "12, 7, 25, 9, 31, 18", 80, {} } }, "tree"),
				numberAlgorithm({ "big-o", "How fast is it? (Big-O)", "Foundations",
					"Big-O says how the work of an algorithm grows when its input grows. See the five kinds you will meet most, from constant to quadratic, "
					"and compare how many steps they need for a small and a large input.",
					"O(1) < O(log n) < O(n) < O(n log n) < O(n\xC2\xB2)", Need::No, Need::No, false, "", { bigOSizeOption }, &runBigO }, {}, "plot"),
				numberAlgorithm({ "arrays", "Arrays and linked lists", "Foundations",
					"Two ways to store a list. An array keeps its items side by side, so any position can be read at once, but adding in the middle moves the rest. "
					"In a linked list every item points to the next one: adding is easy, finding a position takes a walk.",
					"Array: read O(1), insert O(n). Linked list: reach O(n), insert O(1)", Need::No, Need::No, false, "", { arrayPlaceOption }, &runArrays },
					{ { "message", "Items (3 to 8, separated by commas)", "Ann, Bob, Cat, Dan, Eve", 100, {} },
					  { "message2", "New item", "Max", 10, {} } }, "tree"),
				numberAlgorithm({ "searching", "Linear and binary search", "Foundations",
					"Two ways to find a number in a list. Linear search looks at every item in turn. Binary search needs a sorted list, looks at the middle, "
					"and throws away the half that cannot contain the number.",
					"Linear: O(n). Binary: O(log n)", Need::No, Need::No, false, "", {}, &runSearching },
					{ { "message", "Numbers (2 to 12, separated by commas)", "42, 7, 61, 19, 88, 3, 34, 70, 12, 55, 25", 80, {} },
					  { "key", "Look for", "70", 5, {} } }, "tree"),
				numberAlgorithm({ "stack", "Stack", "Foundations",
					"A stack is a pile: the item you add last is the first one you take off. Undo buttons, the Back button of a browser and depth-first search all use one.",
					"Push O(1), pop O(1)", Need::No, Need::No, false, "", {}, &runStack },
					{ { "message", "Items to add; write remove to take one off", "A, B, C, remove, D, remove, remove", 120, {} } }, "tree"),
				numberAlgorithm({ "queue", "Queue", "Foundations",
					"A queue is a waiting line: the item that came first leaves first. Printers, servers and breadth-first search all use one.",
					"Enqueue O(1), dequeue O(1)", Need::No, Need::No, false, "", {}, &runQueue },
					{ { "message", "Items to add; write remove to take one out", "Ann, Bob, Cat, remove, Dan, remove", 120, {} } }, "tree"),
				numberAlgorithm({ "heap", "Priority queue (heap)", "Foundations",
					"A priority queue hands out the smallest number first, whenever it was added. A heap does this quickly: it is a tree in which no parent is larger than its children. "
					"Dijkstra's algorithm uses one to pick the closest place.",
					"Add O(log n), remove the smallest O(log n), look at it O(1)", Need::No, Need::No, false, "", {}, &runHeap },
					{ { "message", "Numbers to add; write remove to take the smallest", "7, 4, 9, 2, 5, remove, remove", 120, {} } }, "tree"),
				numberAlgorithm({ "hash-table", "Hash table", "Foundations",
					"A hash table finds a word almost at once, however many words it holds. The letters of the word are turned into a number, and that number says in which bucket to look.",
					"Add and find O(1) on average, O(n) at worst", Need::No, Need::No, false, "", { bucketsOption }, &runHashTable },
					{ { "message", "Words (2 to 8, separated by commas)", "Ann, Bob, Cat, Dan, Eve, Max", 90, {} },
					  { "key", "Look for", "Dan", 10, {} } }, "tree"),
				numberAlgorithm({ "recursion", "Recursion", "Foundations",
					"A recursive function calls itself with a smaller problem until the problem is so small that the answer is known. Watch the calls go down and the answers come back up.",
					"Factorial: O(n) calls. Fibonacci: about 1.6\xE2\x81\xBF calls", Need::No, Need::No, false, "", { recursionModeOption, recursionSizeOption }, &runRecursion }, {}, "tree"),
				numberAlgorithm({ "insertion-sort", "Insertion sort", "Foundations",
					"Sorts a list the way many people sort playing cards: take one number after another and put it into its place among those already sorted.",
					"O(n\xC2\xB2), O(n) if almost sorted", Need::No, Need::No, false, "", {}, &runInsertionSort },
					{ { "message", "Numbers (2 to 10, separated by commas)", "7, 3, 9, 4, 6", 70, {} } }, "tree"),
				numberAlgorithm({ "merge-sort", "Merge sort", "Foundations",
					"Splits the list into halves until only single numbers are left, then merges sorted pieces into larger sorted pieces. It is just as quick for every list.",
					"O(n log n) time, O(n) space", Need::No, Need::No, false, "", {}, &runMergeSort },
					{ { "message", "Numbers (2 to 8, separated by commas)", "38, 27, 43, 3, 9, 82, 10", 60, {} } }, "tree"),
				numberAlgorithm({ "quicksort", "Quicksort", "Foundations",
					"Chooses one number, the pivot, and puts smaller numbers to its left and the others to its right. Then it does the same with each side.",
					"O(n log n) on average, O(n\xC2\xB2) at worst", Need::No, Need::No, false, "", { pivotOption }, &runQuicksort },
					{ { "message", "Numbers (2 to 10, separated by commas)", "8, 3, 7, 1, 9, 2, 5", 70, {} } }, "tree"),
				{ "graph", "Graph basics", "Foundations",
					"A graph is a set of things, the vertices, and the links between them, the edges. Learn the words every graph algorithm uses: "
					"neighbour, degree, path, cycle and connected, shown one by one on the graph you draw.",
					"O(V + E) time, O(V) space", Need::No, Need::No, false, "", {}, &runGraphBasics },
				{ "graph-types", "Types of graphs", "Foundations",
					"Graphs come in types: directed or undirected, weighted or not, connected, cyclic or acyclic, bipartite, complete. "
					"Check which ones your own drawing is, or take a tour with a small example of each.",
					"O(V\xC2\xB2 + E): a few searches, then every pair", Need::No, Need::No, true, "weight", { graphTypesModeOption }, &runGraphTypes },
				{ "tree", "Tree basics", "Foundations",
					"A tree is a connected graph without a cycle. Pick a root and it gets levels: parents, children, leaves and a height. "
					"Checks that your drawing is a tree, and says why when it is not.",
					"O(V + E) time, O(V) space", Need::Required, Need::No, false, "", {}, &runTreeBasics },
				{ "tree-types", "Types of trees", "Foundations",
					"Trees come in types: general, binary, full, complete, perfect, balanced, search tree and heap. "
					"Check which ones your own tree is, or take a tour with a small example of each.",
					"O(V + E) time, O(V) space", Need::Required, Need::No, false, "", { treeTypesModeOption }, &runTreeTypes },
				numberAlgorithm({ "binary", "Bits, bytes and hex", "Foundations",
					"Computers store everything as bits: zeros and ones. See how a number or a letter becomes eight bits, one byte, and how hex writes it with just two signs.",
					"O(1) for one byte", Need::No, Need::No, false, "", {}, &runBinary },
					{ { "message", "A number from 0 to 255, or one letter", "M", 3, {} } }, "tree"),
				numberAlgorithm({ "modulo", "Remainders and primes", "Foundations",
					"What is left over after dividing is the remainder. Primes are the numbers that nothing divides evenly except 1 and themselves. Modern encryption is built on these two ideas.",
					"Remainder: O(1). Primes up to n: O(n log log n)", Need::No, Need::No, false, "", { moduloModeOption, divisorOption }, &runModulo },
					{ shownInModes({ "message", "Number", "29", 3, {} }, { "remainder" }) }, "tree"),
				numberAlgorithm({ "data-points", "Data points and features", "Foundations",
					"AI needs numbers. Every fruit becomes a point with two features, its size and its sweetness. A new fruit is recognised by asking its nearest neighbours.",
					"O(n) for n examples", Need::No, Need::No, false, "", { neighboursOption }, &runDataPoints },
					{ { "points", "New fruit: size and sweetness (0 to 10)", "6 6", 12, {} } }, "plot"),
				numberAlgorithm({ "learning", "Learning from mistakes", "Foundations",
					"How does a machine learn? It guesses, measures its mistake and corrects itself a little, again and again. Watch a tiny model find the price of a taxi kilometre.",
					"O(n) per round over n examples", Need::No, Need::No, false, "", { correctionOption }, &runLearning }, {}, "plot"),
				{ "bfs", "Breadth-first search", "Traversal",
					"Explores the graph in rings around the source: first every vertex one edge away, then two edges away, and so on. "
					"A queue keeps the vertices in the order they were discovered, which is why BFS finds the path with the fewest edges.",
					"O(V + E) time, O(V) space", Need::Required, Need::Optional, false, "", {}, &runBfs },
				{ "dfs", "Depth-first search", "Traversal",
					"Follows one path as deep as it can and only backtracks when it is stuck. The discovery/finish times it stamps on "
					"vertices classify every edge as tree, back, forward or cross, which is the basis of cycle detection, topological "
					"sorting and strongly connected components.",
					"O(V + E) time, O(V) space", Need::Required, Need::Optional, false, "", {}, &runDfs },
				{ "cycle", "Cycle detection", "Traversal",
					"Runs a depth-first search with three colours: white (untouched), grey (on the current path) and black (finished). "
					"An edge into a grey vertex returns to the path being explored, so it closes a cycle. If that never happens a directed "
					"graph is a DAG and the reversed finish order is a topological order.",
					"O(V + E) time, O(V) space", Need::No, Need::No, false, "", {}, &runCycleDetection },
				{ "dijkstra", "Dijkstra's shortest paths", "Shortest path",
					"Grows a set of vertices whose shortest distance is final. Each round it takes the closest vertex not yet in the set "
					"and relaxes its outgoing edges. It needs non-negative weights: only then can a vertex taken from the queue never be "
					"improved later.",
					"O((V + E) log V) with a binary heap", Need::Required, Need::Optional, true, "weight", {}, &runDijkstra },
				{ "astar", "A* search", "Shortest path",
					"Dijkstra with a sense of direction. Vertices are ordered by f = g + h: the cost already paid plus a heuristic estimate "
					"of the cost still to go. If h never overestimates (it is admissible) the first path found is optimal, usually after "
					"expanding far fewer vertices than Dijkstra. Here h is measured on the canvas, so drag vertices to change it.",
					"O((V + E) log V) worst case; depends on the heuristic", Need::Required, Need::Required, true, "weight", { heuristicOption }, &runAStar },
				{ "greedy", "Greedy best-first (heuristic search)", "Shortest path",
					"Trusts the heuristic completely: it always expands the vertex that looks closest to the target and ignores the cost "
					"paid so far. It is fast and often good enough, but it can be led down a path that looks promising and turns out long. "
					"Compare its result with A* on the same graph.",
					"O((V + E) log V) worst case; not optimal", Need::Required, Need::Required, true, "weight", { heuristicOption }, &runGreedyBestFirst },
				{ "maxflow", "Maximum flow", "Network flow",
					"Edge weights are capacities. The Ford-Fulkerson method repeatedly finds a path from source to sink that still has "
					"spare capacity in the residual graph and pushes as much as the path's bottleneck allows. Walking an edge backwards "
					"undoes earlier flow. When no such path is left the flow is maximum, and the full edges leaving the source side form a "
					"minimum cut of the same value.",
					"O(V E\xC2\xB2) with BFS (Edmonds-Karp); O(E \xC2\xB7 maxflow) with DFS", Need::Required, Need::Required, true, "capacity", { strategyOption }, &runMaxFlow },
				{ "vdp", "Vertex-disjoint paths", "Network flow",
					"How many routes lead from s to t without sharing any intermediate vertex? Split every vertex into an entrance and an "
					"exit joined by an edge of capacity 1, give every edge capacity 1, and compute a maximum flow: each unit of flow is one "
					"path and no two units can squeeze through the same vertex. By Menger's theorem the answer also equals the fewest "
					"vertices whose removal disconnects s from t (when s and t are not adjacent).",
					"O(V E) with augmenting paths", Need::Required, Need::Required, false, "", { strategyOption }, &runVertexDisjointPaths },
				{ "queens", "Eight queens (backtracking)", "Combinatorial search",
					"Place N queens on an N \xC3\x97 N board so that no two share a row, a column or a diagonal. Backtracking fills the "
					"board one row at a time and tries each column in turn. When no column in a row is safe, it removes the previous "
					"queen and moves that one to its next column. Most of the possible boards are never looked at.",
					"O(N!) worst case", Need::No, Need::No, false, "", { sizeOption }, &runEightQueens, false, {}, "board" },
				{ "tsp", "Travelling salesman (TSP)", "Combinatorial search",
					"Find the shortest round trip that visits every city exactly once and returns to the start, using the roads you "
					"drew. The problem is NP-hard: branch and bound finds the optimum but may explore a huge number of partial tours, "
					"while nearest neighbour is fast but can be far off. 2-opt then improves a tour by swapping pairs of edges until "
					"no swap makes it shorter.",
					"Exact: O(n!) worst case; nearest neighbour: O(n\xC2\xB2); 2-opt: O(n\xC2\xB2) per pass", Need::Required, Need::No, true, "distance", { methodOption }, &runTravellingSalesman },
				textAlgorithm({ "caesar", "Caesar cipher", "Security",
					"Shifts every letter a fixed number of places along the alphabet: with shift 3, A becomes D and Z wraps round to C. "
					"Decrypting shifts back. There are only 25 possible keys, and letter frequencies survive the shift, so counting "
					"letters and comparing with English cracks it. A teaching example, never a way to protect data.",
					"O(n) to encrypt or decrypt; cracking tries 26 shifts: O(26 n)", Need::No, Need::No, false, "",
					{ caesarModeOption, shiftOption() }, &runCaesar },
					{ { "message", "Message", "Meet me at the old bridge at seven.", maxMessage,
						{ { "crack", "Aol aylhzbyl pz opkklu bukly aol aopyk ayll vu aol slma." } } } }),
				textAlgorithm({ "vigenere", "Vigen\xC3\xA8re cipher", "Security",
					"A Caesar shift that changes with every letter: the repeating key word says how far to move each one (A = 0, "
					"B = 1, \xE2\x80\xA6). The same letter no longer always encrypts the same way, which defeated simple letter "
					"counting for three centuries, until Kasiski showed how to find the key length. A teaching example, never a way "
					"to protect data.",
					"O(n)", Need::No, Need::No, false, "", { vigenereModeOption }, &runVigenere },
					{ { "message", "Message", "Attack at dawn!", maxMessage,
						{ { "decrypt", "Lxfopv ef rnhr!" } } },
					  { "key", "Key", "LEMON", maxKey, {} } }),
				textAlgorithm({ "xor", "XOR cipher and one-time pad", "Security",
					"XOR each message byte with a key byte. A random key as long as the message can be unbreakable when used once, but reusing it leaks information. A teaching implementation, never a way to protect real data.",
					"O(n) time and space", Need::No, Need::No, false, "", { xorModeOption, shownInModes(xorPadOption, { "encrypt", "decrypt" }),
						shownInModes(xorSeedOption, { "encrypt", "decrypt" }), xorCribOffsetOption() }, &runXor },
					{ withInputUnit({ "message", "Message (max 12 UTF-8 bytes; ciphertext hex when decrypting)", "Meet", 12,
						{ { "decrypt", "2B D6 39 7A" }, { "reuse", "the cat" } } }, "bytes", { { "decrypt", "36" } }, { { "decrypt", "characters" } }),
					shownInModes(shownForOption({ "key", "Key (repeating mode)", "key", 12, {} }, "pad", "repeat"), { "encrypt", "decrypt" }),
					shownInModes({ "message2", "Second message (reuse mode)", "a map", 12, {} }, { "reuse" }),
					shownInModes({ "crib", "Word guessed in first message", "the ", 12, {} }, { "reuse" }) }),
				textAlgorithm({ "sha256", "SHA-256 hash", "Security",
					"See how SHA-256 pads a message, expands its words and mixes them into a 256-bit fingerprint. A teaching implementation for learning, not for protecting real data.",
					"O(n) time and O(1) working space", Need::No, Need::No, false, "", { shaModeOption, shaRoundsOption }, &runSha256 },
					{ withInputUnit({ "message", "Message (max 119 UTF-8 bytes)", "abc", 119, {} }, "bytes") }),
				textAlgorithm({ "password-hashing", "Password hashing", "Security",
					"See why plain password hashes are easy to guess, how a unique salt defeats lookup tables, and how PBKDF2-HMAC-SHA-256 makes each guess take more work. This teaching implementation is not for protecting real data.",
					"O(accounts × iterations) hash work", Need::No, Need::No, false, "",
					{ passwordAccountOption, passwordIterationsOption }, &runPasswordHashing },
					{ withInputUnit({ "message", "Shared weak password (max 32 UTF-8 bytes)", "password", 32, {} }, "bytes"),
					  withInputUnit({ "key", "Password entered at login (max 32 UTF-8 bytes)", "password", 32, {} }, "bytes") }),
				textAlgorithm({ "hmac", "HMAC (message authentication)", "Security",
					"See how HMAC-SHA-256 mixes a shared key into two hashes to make a tag, and how the receiver checks it. A changed message or a wrong key gives a different tag. A teaching implementation, not for protecting real data.",
					"O(n) time: two SHA-256 passes", Need::No, Need::No, false, "", { hmacModeOption }, &runHmac },
					{ withInputUnit({ "key", "Shared key (max 80 UTF-8 bytes)", "Jefe", 80, {} }, "bytes"),
					  withInputUnit({ "message", "Message (max 100 UTF-8 bytes)", "what do ya want for nothing?", 100, {} }, "bytes"),
					  shownInModes(withInputUnit({ "message2", "Message received (max 100 UTF-8 bytes)", "what do ya want for nothing!", 100, {} }, "bytes"), { "verify" }),
					  shownInModes(withInputUnit({ "key2", "Receiver's key (max 80 UTF-8 bytes)", "Jefe", 80, {} }, "bytes"), { "verify" }) }),
				numberAlgorithm({ "rsa", "RSA encryption", "Security",
					"Pick two primes, multiply them into n, find e and d with the extended Euclidean algorithm, then encrypt and decrypt "
					"by square and multiply. Anyone can encrypt with the public key (n, e); only d undoes it. With tiny primes every number "
					"fits on screen. A teaching implementation, never a way to protect real data.",
					"O(log e) multiplications to encrypt, O(log d) to decrypt", Need::No, Need::No, false, "",
					{ rsaModeOption, rsaExponentOption }, &runRsa },
					{ { "p", "Prime p (2 to 46340)", "61", 5, {} },
					  { "q", "Prime q (2 to 46340)", "53", 5, {} },
					  { "message", "Message: a number below n, or a short word", "65", 10, { { "word", "HELLO" } },
						{}, {}, {}, "characters", { { "word", "8" } } } }),
				numberAlgorithm({ "diffie-hellman", "Diffie-Hellman key exchange", "Security",
					"Alice and Bob agree on a shared key over a channel everyone can read. Each sends g raised to a secret number, mod p, and "
					"raises what arrives to that same secret; both get the same key. Then see how Eve breaks in when nobody checks who sent what. "
					"A teaching implementation, never a way to protect real data.",
					"O(log p) multiplications per power", Need::No, Need::No, false, "",
					{ dhModeOption }, &runDiffieHellman },
					{ { "p", "Public prime p (5 to 46340)", "23", 5, {} },
					  { "g", "Public base g (2 to p - 1)", "5", 5, {} },
					  { "a", "Alice's secret a (2 to p - 2)", "6", 5, {} },
					  { "b", "Bob's secret b (2 to p - 2)", "15", 5, {} },
					  shownInModes({ "e", "Eve's secret e (2 to p - 2)", "13", 5, {} }, { "mitm" }) }, "pipeline"),
				numberAlgorithm({ "signatures", "Digital signatures", "Security",
					"Alice hashes a message and turns the hash into a signature with her private key. Anyone can check it with her public key: if the "
					"message changes, or someone else signs it, the check fails. A teaching implementation with tiny keys, never a way to protect real data.",
					"One hash and O(log d) multiplications to sign, O(log e) to verify", Need::No, Need::No, false, "",
					{ signatureModeOption }, &runSignatures },
					{ { "message", "Message (max 32 characters)", "Pay Bob 10 euros", 32, { { "forge", "Pay Eve 90 euros" } } },
					  shownInModes({ "message2", "Message Bob receives (max 32 characters)", "Pay Bob 90 euros", 32, {} }, { "tamper" }),
					  shownInModes({ "e", "Eve's guess for d", "1234", 10, {} }, { "forge" }),
					  { "p", "Prime p (2 to 46340)", "61", 5, {} },
					  { "q", "Prime q (2 to 46340)", "53", 5, {} } }, "pipeline"),
				numberAlgorithm({ "aes", "AES encryption", "Security",
					"The cipher behind most encrypted traffic. It writes 16 bytes into a 4 by 4 grid and repeats four simple operations for ten rounds: "
					"swap bytes through a table, shift the rows, mix the columns and XOR in a round key. Decryption undoes them in reverse. "
					"A teaching implementation of one block, never a way to protect real data.",
					"O(1) per block: always ten rounds for a 128-bit key", Need::No, Need::No, false, "",
					{ aesModeOption, aesDetailOption }, &runAes },
					{ { "message", "Block: 16 letters or 32 hex digits", "Meet me at eight", 47, { { "decrypt", "7f16dba6b8140b7cebd466092990e617" } } },
					  { "key", "Key: 16 letters or 32 hex digits", "my secret key 16", 47, {} } }, "grids"),
				numberAlgorithm({ "merkle", "Merkle tree", "Security",
					"Hash items in pairs, then pairs of hashes, until one root hash stands for them all. A few neighbouring hashes then prove "
					"that an item belongs to the set, and changing any item changes the root. A teaching implementation, never a way to protect real data.",
					"O(n) hashes to build, O(log n) to prove or check an item", Need::No, Need::No, false, "",
					{ merkleModeOption, merkleItemOption }, &runMerkleTree },
					{ { "message", "Items (4 to 8, separated by commas)", "Ann, Bob, Cat, Dan, Eve, Fay, Gus, Hal", 150, {} },
					  shownInModes({ "message2", "New text for that item", "Max", 16, {} }, { "tamper" }) }, "tree"),
				numberAlgorithm({ "kmeans", "K-means clustering", "AI",
					"Finds groups in points without labels. Place k centres, let every point join the nearest one, move each centre to the middle "
					"of its points, and repeat until nothing changes. It is quick and popular, but the answer depends on where the centres start.",
					"O(n \xC2\xB7 k) per round", Need::No, Need::No, false, "",
					{ kMeansDataOption, kMeansCountOption, kMeansStartOption, kMeansSeedOption }, &runKMeans },
					{ shownForOption({ "points", "Points (x y, x y, ...)", "15 10, 20 14, 18 20, 60 35, 66 40, 70 33", 480, {} }, "data", "custom") }, "plot"),
				numberAlgorithm({ "perceptron", "Perceptron and gradient descent", "AI",
					"The two oldest ideas behind neural networks. A perceptron learns a line that separates two groups of points and moves it every "
					"time it gets one wrong. Gradient descent finds the bottom of a loss curve with small steps downhill, and shows why the size of the steps matters.",
					"O(n) per pass over n points", Need::No, Need::No, false, "",
					{ perceptronModeOption, perceptronDataOption, learningRateOption }, &runPerceptron },
					{ shownInModes(shownForOption({ "points", "Points (x y +, x y -, ...)", "1 2 +, 3 1 +, 2 3 +, -2 1 -, -1 -2 -, 0 -3 -", 200, {} }, "data", "custom"), { "perceptron" }) }, "plot"),
				numberAlgorithm({ "minimax", "Minimax and alpha-beta", "AI",
					"How a program plays tic-tac-toe or chess. It tries every move, assumes the other side answers as well as possible, and carries the "
					"scores back up the tree. Alpha-beta pruning finds the same move but skips branches that cannot change the decision.",
					"O(b^d) positions for b moves and depth d; about O(b^(d/2)) with good pruning", Need::No, Need::No, false, "",
					{ minimaxModeOption, minimaxDataOption, minimaxTurnOption }, &runMinimax },
					{ shownForOption({ "board", "Board, row by row (X, O and . for free)", "XO. .X. O.O", 24, {} }, "data", "custom") }, "tree"),
				numberAlgorithm({ "network", "Tiny neural network", "AI",
					"A network with two inputs, a few hidden units and one output learns XOR, which a single perceptron cannot. Watch numbers flow forward, "
					"the error flow back to every weight (backpropagation), and the loss fall as it trains.",
					"O(weights) per example, forward and backward", Need::No, Need::No, false, "",
					{ networkTaskOption, networkSizeOption, networkRateOption, kMeansSeedOption, networkExampleOption }, &runNeuralNetwork },
					{}, "network"),
				numberAlgorithm({ "qlearning", "Q-learning", "AI",
					"An agent learns by trial and error. In a small grid it tries moves, gets rewards, and keeps a table of how good each move is in each "
					"square. Good values spread back from the goal, until the arrows show the way. Nobody ever tells it the map.",
					"O(1) per move; the table holds squares \xC3\x97 moves", Need::No, Need::No, false, "",
					{ worldOption, alphaOption, gammaOption, epsilonOption, kMeansSeedOption }, &runQLearning },
					{ shownForOption({ "map", "Grid rows (S start, G goal, T trap, # wall, . free)", "S... .#.T .... T..G", 48, {} }, "data", "custom") }, "world"),
				numberAlgorithm({ "dtree", "Decision tree learning", "AI",
					"Learns a list of questions from examples. For every column of a table it measures how much the answer would tell us (the information gain), "
					"asks the best question first, and repeats that for each answer. The result is a tree that anyone can read and follow.",
					"O(rows \xC3\x97 columns) for each question in the tree", Need::No, Need::No, false, "",
					{ decisionDataOption }, &runDecisionTree },
					{ shownForOption({ "table", "Table (rows separated by ; and values by commas, result last)", "Light, Paper, WiFi, Fix; off, ok, ok, Plug in; off, jam, ok, Plug in; off, ok, lost, Plug in; on, jam, ok, Clear jam; on, jam, lost, Clear jam; on, empty, ok, Add paper; on, empty, lost, Add paper; on, ok, lost, Reconnect", 900, {} }, "data", "custom"),
					  { "example", "New example (values separated by commas; empty for a ready one)", "", 80, {} } }, "table") };
		}

		//! The top level of the menu: "foundations", "graphs", "security" or "ai".
		std::string trackOf(const std::string& category)
		{
			return category == "Foundations" ? "foundations" : category == "Security" ? "security" : category == "AI" ? "ai" : "graphs";
		}

		const char* needName(Need need)
		{
			switch (need)
			{
			case Need::Optional: return "optional";
			case Need::Required: return "required";
			default: return "no";
			}
		}

		const AlgorithmInfo* find(const std::string& id)
		{
			for (const AlgorithmInfo& info : catalog())
			{
				if (info.id == id) return &info;
			}
			return nullptr;
		}

		std::string errorJson(const std::string& message)
		{
			return "{\"error\":" + jsonString(message) + "}";
		}
	}

	const std::vector<AlgorithmInfo>& catalog()
	{
		static const std::vector<AlgorithmInfo> entries = buildCatalog();
		return entries;
	}

	bool parseHexBytes(const std::string& text, std::vector<unsigned char>& out)
	{
		std::vector<unsigned char> parsed;
		int high = -1;
		for (char value : text)
		{
			if (value == ' ' || value == '\t' || value == '\r' || value == '\n') continue;
			const int digit = hexDigit(value);
			if (digit < 0) { out.clear(); return false; }
			if (high < 0) high = digit;
			else
			{
				parsed.push_back(static_cast<unsigned char>((high << 4) | digit));
				high = -1;
			}
		}
		if (high >= 0 || parsed.empty()) { out.clear(); return false; }
		out = std::move(parsed);
		return true;
	}

	std::string catalogJson()
	{
		std::string out{ "[" };
		bool first = true;
		for (const AlgorithmInfo& info : catalog())
		{
			if (!first) out += ',';
			first = false;
			out += "{\"id\":" + jsonString(info.id);
			out += ",\"name\":" + jsonString(info.name);
			out += ",\"category\":" + jsonString(info.category);
			out += ",\"description\":" + jsonString(info.description);
			out += ",\"complexity\":" + jsonString(info.complexity);
			out += ",\"source\":" + jsonString(needName(info.source));
			out += ",\"target\":" + jsonString(needName(info.target));
			out += ",\"usesWeights\":" + std::string(info.usesWeights ? "true" : "false");
			out += ",\"usesGraph\":" + std::string(info.usesGraph ? "true" : "false");
			out += ",\"weightName\":" + jsonString(info.weightName);
			out += ",\"options\":[";
			for (std::size_t o = 0; o < info.options.size(); o++)
			{
				const Option& option = info.options[o];
				if (o) out += ',';
				out += "{\"key\":" + jsonString(option.key) + ",\"label\":" + jsonString(option.label) + ",\"modes\":[";
				for (std::size_t m = 0; m < option.modes.size(); m++) { if (m) out += ','; out += jsonString(option.modes[m]); }
				out += "],\"optionKey\":" + jsonString(option.optionKey) + ",\"optionValue\":" + jsonString(option.optionValue) + ",\"choices\":[";
				for (std::size_t c = 0; c < option.choices.size(); c++)
				{
					if (c) out += ',';
					out += "{\"id\":" + jsonString(option.choices[c].id) + ",\"label\":" + jsonString(option.choices[c].label) + "}";
				}
				out += "]}";
			}
			out += "],\"inputs\":[";
			for (std::size_t t = 0; t < info.inputs.size(); t++)
			{
				const TextInput& input = info.inputs[t];
				if (t) out += ',';
				out += "{\"key\":" + jsonString(input.key) + ",\"label\":" + jsonString(input.label)
					+ ",\"default\":" + jsonString(input.defaultValue) + ",\"maxLength\":" + std::to_string(input.maxLength) + ",\"byMode\":{";
				for (std::size_t m = 0; m < input.byMode.size(); m++)
				{
					if (m) out += ',';
					out += jsonString(input.byMode[m].id) + ":" + jsonString(input.byMode[m].label);
				}
				out += "},\"modes\":[";
				for (std::size_t m = 0; m < input.modes.size(); m++) { if (m) out += ','; out += jsonString(input.modes[m]); }
				out += "],\"optionKey\":" + jsonString(input.optionKey) + ",\"optionValue\":" + jsonString(input.optionValue)
					+ ",\"unit\":" + jsonString(input.unit) + ",\"maxLengthByMode\":{";
				for (std::size_t m = 0; m < input.maxLengthByMode.size(); m++)
				{
					if (m) out += ',';
					out += jsonString(input.maxLengthByMode[m].id) + ":" + input.maxLengthByMode[m].label;
				}
				out += "},\"unitByMode\":{";
				for (std::size_t m = 0; m < input.unitByMode.size(); m++)
				{
					if (m) out += ',';
					out += jsonString(input.unitByMode[m].id) + ":" + jsonString(input.unitByMode[m].label);
				}
				out += "}}";
			}
			out += "],\"layout\":" + jsonString(info.layout) + ",\"track\":" + jsonString(trackOf(info.category)) + "}";
		}
		out += "]";
		return out;
	}

	bool parseRequest(const std::string& text, Request& request, std::string& error)
	{
		std::istringstream input{ text };
		std::string line;
		int lineNumber = 0;
		while (std::getline(input, line))
		{
			lineNumber++;
			if (!line.empty() && line.back() == '\r') line.pop_back();
			std::istringstream fields{ line };
			std::string keyword;
			if (!(fields >> keyword) || keyword[0] == '#')
			{
				continue;
			}

			bool ok = true;
			if (keyword == "algorithm") ok = static_cast<bool>(fields >> request.algorithm);
			else if (keyword == "heuristic") ok = static_cast<bool>(fields >> request.heuristic);
			else if (keyword == "strategy") ok = static_cast<bool>(fields >> request.strategy);
			else if (keyword == "method") ok = static_cast<bool>(fields >> request.method);
			else if (keyword == "rounds") ok = static_cast<bool>(fields >> request.rounds);
			else if (keyword == "size") ok = static_cast<bool>(fields >> request.size);
			else if (keyword == "source") ok = static_cast<bool>(fields >> request.source);
			else if (keyword == "target") ok = static_cast<bool>(fields >> request.target);
			else if (keyword == "scale") ok = static_cast<bool>(fields >> request.heuristicScale);
			else if (keyword == "mode") ok = static_cast<bool>(fields >> request.mode);
			else if (keyword == "account") ok = static_cast<bool>(fields >> request.account);
			else if (keyword == "iterations") ok = static_cast<bool>(fields >> request.iterations);
			else if (keyword == "shift") ok = static_cast<bool>(fields >> request.shift);
			else if (keyword == "message" || keyword == "key" || keyword == "message2" || keyword == "crib" || keyword == "key2")
			{
				// The text is the rest of the line after one separating space, kept exactly as typed.
				std::string text;
				std::getline(fields, text);
				if (!text.empty() && (text[0] == ' ' || text[0] == '\t')) text.erase(0, 1);
				if (keyword == "message") request.message = text;
				else if (keyword == "key") request.key = text;
				else if (keyword == "message2") request.message2 = text;
				else if (keyword == "key2") request.key2 = text;
				else request.crib = text;
			}
			else if (keyword == "p" || keyword == "q" || keyword == "g" || keyword == "a" || keyword == "b" || keyword == "e")
			{
				// Kept as typed; validate() explains what is wrong with it.
				std::string text;
				std::getline(fields, text);
				if (keyword == "p") request.primeP = text;
				else if (keyword == "q") request.primeQ = text;
				else if (keyword == "g") request.dhBase = text;
				else if (keyword == "a") request.dhAlice = text;
				else if (keyword == "b") request.dhBob = text;
				else request.dhEve = text;
			}
			else if (keyword == "item") ok = static_cast<bool>(fields >> request.item);
			else if (keyword == "data") ok = static_cast<bool>(fields >> request.data);
			else if (keyword == "k") ok = static_cast<bool>(fields >> request.clusters);
			else if (keyword == "init") ok = static_cast<bool>(fields >> request.init);
			else if (keyword == "points") std::getline(fields, request.points);
			else if (keyword == "rate") ok = static_cast<bool>(fields >> request.rate);
			else if (keyword == "board") std::getline(fields, request.board);
			else if (keyword == "turn") ok = static_cast<bool>(fields >> request.turn);
			else if (keyword == "map") std::getline(fields, request.map);
			else if (keyword == "alpha") ok = static_cast<bool>(fields >> request.alpha);
			else if (keyword == "gamma") ok = static_cast<bool>(fields >> request.gamma);
			else if (keyword == "epsilon") ok = static_cast<bool>(fields >> request.epsilon);
			else if (keyword == "table") std::getline(fields, request.table);
			else if (keyword == "example") std::getline(fields, request.example);
			else if (keyword == "exponent") ok = static_cast<bool>(fields >> request.exponent);
			else if (keyword == "pad") ok = static_cast<bool>(fields >> request.pad);
			else if (keyword == "seed") ok = static_cast<bool>(fields >> request.seed);
			else if (keyword == "cribAt") ok = static_cast<bool>(fields >> request.cribAt);
			else if (keyword == "directed")
			{
				int flag = 0;
				ok = static_cast<bool>(fields >> flag);
				request.graph.directed = flag != 0;
			}
			else if (keyword == "node")
			{
				double x = 0, y = 0;
				std::string label;
				ok = static_cast<bool>(fields >> x >> y);
				std::getline(fields >> std::ws, label);
				if (label.empty()) label = std::to_string(request.graph.size());
				if (ok) request.graph.addNode(label, x, y);
			}
			else if (keyword == "edge")
			{
				int u = 0, v = 0;
				double weight = 1;
				ok = static_cast<bool>(fields >> u >> v);
				// The weight is optional (default 1), but if present it must be a number.
				if (ok && !(fields >> std::ws).eof()) ok = static_cast<bool>(fields >> weight);
				if (ok) request.graph.addEdge(u, v, weight);
			}
			else
			{
				error = "Line " + std::to_string(lineNumber) + ": unknown keyword '" + keyword + "'.";
				return false;
			}

			if (!ok)
			{
				error = "Line " + std::to_string(lineNumber) + ": could not read '" + keyword + "'.";
				return false;
			}
		}
		return true;
	}

	std::string validate(const Request& request)
	{
		const AlgorithmInfo* info = find(request.algorithm);
		if (!info)
		{
			return "Unknown algorithm '" + request.algorithm + "'.";
		}
		if (!info->usesGraph)
		{
			if (info->id == "queens" && (request.size < 1 || request.size > 10))
			{
				return "The board size must be between 1 and 10.";
			}
			if (info->id == "sha256")
			{
				if (request.mode != "hash" && request.mode != "avalanche") return "Choose hash or avalanche mode.";
				if (request.rounds != "grouped" && request.rounds != "every") return "Choose grouped or every-round detail.";
				if (request.message.size() > 119) return "Use at most 119 UTF-8 bytes so the padded message fits in two blocks.";
				if (request.mode == "avalanche" && request.message.empty()) return "Type at least one byte to flip in avalanche mode.";
			}
			if (info->id == "algorithm-basics")
			{
				const std::string problem = algorithmBasicsProblem(request);
				if (!problem.empty()) return problem;
			}
			if (info->id == "big-o")
			{
				const std::string problem = bigOProblem(request);
				if (!problem.empty()) return problem;
			}
			if (info->id == "arrays")
			{
				const std::string problem = arraysProblem(request);
				if (!problem.empty()) return problem;
			}
			if (info->id == "searching")
			{
				const std::string problem = searchingProblem(request);
				if (!problem.empty()) return problem;
			}
			if (info->id == "stack")
			{
				const std::string problem = stackProblem(request);
				if (!problem.empty()) return problem;
			}
			if (info->id == "queue")
			{
				const std::string problem = queueProblem(request);
				if (!problem.empty()) return problem;
			}
			if (info->id == "heap")
			{
				const std::string problem = heapProblem(request);
				if (!problem.empty()) return problem;
			}
			if (info->id == "hash-table")
			{
				const std::string problem = hashTableProblem(request);
				if (!problem.empty()) return problem;
			}
			if (info->id == "recursion")
			{
				const std::string problem = recursionProblem(request);
				if (!problem.empty()) return problem;
			}
			if (info->id == "insertion-sort")
			{
				const std::string problem = insertionSortProblem(request);
				if (!problem.empty()) return problem;
			}
			if (info->id == "merge-sort")
			{
				const std::string problem = mergeSortProblem(request);
				if (!problem.empty()) return problem;
			}
			if (info->id == "quicksort")
			{
				const std::string problem = quicksortProblem(request);
				if (!problem.empty()) return problem;
			}
			if (info->id == "binary")
			{
				const std::string problem = binaryProblem(request);
				if (!problem.empty()) return problem;
			}
			if (info->id == "modulo")
			{
				const std::string problem = moduloProblem(request);
				if (!problem.empty()) return problem;
			}
			if (info->id == "data-points")
			{
				const std::string problem = dataPointsProblem(request);
				if (!problem.empty()) return problem;
			}
			if (info->id == "rsa")
			{
				const std::string problem = rsaProblem(request);
				if (!problem.empty()) return problem;
			}
			if (info->id == "diffie-hellman")
			{
				const std::string problem = diffieHellmanProblem(request);
				if (!problem.empty()) return problem;
			}
			if (info->id == "signatures")
			{
				const std::string problem = signatureProblem(request);
				if (!problem.empty()) return problem;
			}
			if (info->id == "aes")
			{
				const std::string problem = aesProblem(request);
				if (!problem.empty()) return problem;
			}
			if (info->id == "merkle")
			{
				const std::string problem = merkleProblem(request);
				if (!problem.empty()) return problem;
			}
			if (info->id == "kmeans")
			{
				const std::string problem = kMeansProblem(request);
				if (!problem.empty()) return problem;
			}
			if (info->id == "perceptron")
			{
				const std::string problem = perceptronProblem(request);
				if (!problem.empty()) return problem;
			}
			if (info->id == "minimax")
			{
				const std::string problem = minimaxProblem(request);
				if (!problem.empty()) return problem;
			}
			if (info->id == "network")
			{
				const std::string problem = neuralNetworkProblem(request);
				if (!problem.empty()) return problem;
			}
			if (info->id == "qlearning")
			{
				const std::string problem = qLearningProblem(request);
				if (!problem.empty()) return problem;
			}
			if (info->id == "dtree")
			{
				const std::string problem = decisionTreeProblem(request);
				if (!problem.empty()) return problem;
			}
			if (info->id == "hmac")
			{
				const bool verify = request.mode == "verify";
				if (request.mode != "tag" && !verify) return "Choose to compute a tag or to verify a message.";
				const auto printable = [](const std::string& text)
				{
					for (unsigned char value : text) if (value < 0x20 || value == 0x7f) return false;
					return true;
				};
				if (request.key.empty()) return "Type a shared key first.";
				if (request.message.empty()) return "Type a message first.";
				if (request.key.size() > 80) return "Use a key of at most 80 UTF-8 bytes.";
				if (request.message.size() > 100) return "Use a message of at most 100 UTF-8 bytes.";
				if (!printable(request.key) || !printable(request.message)) return "The key and message cannot contain control characters.";
				if (verify)
				{
					if (request.key2.empty()) return "Type the receiver's key.";
					if (request.message2.empty()) return "Type the message the receiver got.";
					if (request.key2.size() > 80) return "Use a receiver's key of at most 80 UTF-8 bytes.";
					if (request.message2.size() > 100) return "Use a received message of at most 100 UTF-8 bytes.";
					if (!printable(request.key2) || !printable(request.message2)) return "The key and message cannot contain control characters.";
				}
			}
			if (info->id == "password-hashing")
			{
				if (request.message.empty()) return "Type a shared password first.";
				if (request.key.empty()) return "Type a password to check at login.";
				if (request.message.size() > 32 || request.key.size() > 32) return "Use passwords of at most 32 UTF-8 bytes.";
				const auto printable = [](const std::string& text)
				{
					for (unsigned char value : text) if (value < 0x20 || value == 0x7f) return false;
					return true;
				};
				if (!printable(request.message) || !printable(request.key)) return "Passwords cannot contain control characters.";
				if (request.account != "alice" && request.account != "bob" && request.account != "carol" && request.account != "dana")
					return "Choose Alice, Bob, Carol, or Dana for the login check.";
				if (request.iterations != 1 && request.iterations != 2 && request.iterations != 4 && request.iterations != 8)
					return "Choose 1, 2, 4, or 8 PBKDF2 iterations.";
			}
			if (info->id == "caesar" || info->id == "vigenere" || info->id == "xor")
			{
				const bool crack = info->id == "caesar" && request.mode == "crack";
				const bool reuse = info->id == "xor" && request.mode == "reuse";
				const bool decrypt = info->id == "xor" && request.mode == "decrypt";
				if (request.mode != "encrypt" && request.mode != "decrypt" && !crack && !reuse) return "Choose encrypt, decrypt, or the key reuse attack.";
				if (info->id == "xor")
				{
					if (request.message.empty()) return decrypt ? "Enter ciphertext as hex bytes first." : "Type a message first.";
					if (decrypt)
					{
						std::vector<unsigned char> parsed;
						if (!parseHexBytes(request.message, parsed)) return "Enter ciphertext as pairs of hex digits, separated by spaces.";
						if (parsed.size() > 12) return "Use at most 12 ciphertext bytes, so every step stays watchable.";
					}
					else if (request.message.size() > 12) return "Use at most 12 UTF-8 bytes, so every step stays watchable.";
					if (request.pad != "pad" && request.pad != "repeat") return "Choose a one-time pad or repeating key.";
					if (request.seed < 1 || request.seed > 1000000) return "Choose a pad seed from 1 to 1000000.";
					if (request.cribAt < 0 || request.cribAt > 11) return "The crib position must be from 0 to 11.";
					if (reuse)
					{
						if (request.message2.empty()) return "Type a second message for the reuse attack.";
						if (request.message2.size() > 12) return "Use at most 12 UTF-8 bytes in the second message.";
						if (request.crib.empty()) return "Type a word to guess in the first message.";
						if (request.crib.size() > 12) return "Use a guess of at most 12 UTF-8 bytes.";
						if (request.cribAt + static_cast<int>(request.crib.size()) > static_cast<int>(request.message.size())) return "The guessed word must fit inside the first message.";
						if (request.cribAt + static_cast<int>(request.crib.size()) > static_cast<int>(request.message2.size())) return "The guessed word must fit inside the second message.";
					}
					else if (request.pad == "repeat" && request.key.empty()) return "Type a key for repeating mode.";
					else if (request.pad == "repeat" && request.key.size() > 12) return "Use a repeating key of at most 12 UTF-8 bytes.";
				}
				else
				{
					const std::size_t length = characterCount(request.message);
					if (length == 0) return "Type a message first.";
					if (length > static_cast<std::size_t>(maxMessage)) return "Use at most " + std::to_string(maxMessage) + " characters, so every step stays watchable.";
				}
				if (crack && !hasEnglishLetter(request.message)) return "There are no letters A\xE2\x80\x93Z to count. Paste an English ciphertext.";
				if (info->id == "caesar" && (request.shift < 1 || request.shift > 25)) return "The shift must be between 1 and 25.";
				if (info->id == "vigenere")
				{
					if (!hasEnglishLetter(request.key)) return "The key needs at least one letter A\xE2\x80\x93Z.";
					if (characterCount(request.key) > static_cast<std::size_t>(maxKey)) return "Use a key of at most " + std::to_string(maxKey) + " characters.";
				}
			}
			return {};
		}
		const Graph& g = request.graph;
		const int n = g.size();
		if (n == 0)
		{
			return "The graph is empty. Add some vertices first.";
		}
		if (n > maxVertices)
		{
			return "The graph is too large to animate (limit: " + std::to_string(maxVertices) + " vertices).";
		}
		for (const Edge& e : g.edges)
		{
			if (e.u < 0 || e.u >= n || e.v < 0 || e.v >= n)
			{
				return "An edge refers to a vertex that does not exist.";
			}
			if (info->usesWeights && !(e.weight >= 0 && std::isfinite(e.weight)))
			{
				return "Edge " + g.nodes[e.u].label + " \xE2\x86\x92 " + g.nodes[e.v].label + " has a negative " + info->weightName
					+ ". " + info->name + " needs non-negative values.";
			}
		}
		if (info->source == Need::Required && (request.source < 0 || request.source >= n))
		{
			return "Choose a source vertex.";
		}
		if (info->target == Need::Required && (request.target < 0 || request.target >= n))
		{
			return "Choose a target vertex.";
		}
		if (request.target >= n)
		{
			return "The target vertex does not exist.";
		}
		if (info->category == "Network flow" && request.source == request.target)
		{
			return "The source and the target must be different vertices.";
		}
		if (info->id == "tsp")
		{
			if (g.directed) return "The travelling salesman problem here uses two-way roads. Untick \"Directed edges\".";
			if (n < 3) return "Add at least three cities.";
			if (n > maxCities) return "Use at most " + std::to_string(maxCities) + " cities: the exact search grows factorially.";
			if (request.method != "exact" && request.method != "nearest" && request.method != "2opt") return "Unknown TSP method.";
		}
		return {};
	}

	std::string run(const Request& original)
	{
		const std::string problem = validate(original);
		if (!problem.empty())
		{
			return errorJson(problem);
		}
		const AlgorithmInfo* info = find(original.algorithm);
		Request request = original;
		if (info->source == Need::No) request.source = -1;
		if (info->target == Need::No || request.target < 0) request.target = -1;

		Tracer tracer;
		info->run(request, tracer);
		return tracer.toJson(info->id);
	}

	std::string runFromText(const std::string& text)
	{
		Request request;
		std::string error;
		if (!parseRequest(text, request, error))
		{
			return errorJson(error);
		}
		return run(request);
	}
}
