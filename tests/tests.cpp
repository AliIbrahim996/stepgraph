//! @copyright 2022-2026 Ali Ibrahim. Licensed under the MIT License (see LICENSE).
//! @author Ali Ibrahim
//!
//! Dependency-free checks of the algorithm results. Exit code 0 means everything passed.

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstdint>
#include <iomanip>
#include <sstream>
#include <string>
#include <utility>
#include <vector>

#include "stepgraph/Algorithms.h"
#include "stepgraph/NumberTheory.h"
#include "stepgraph/SmallNetwork.h"

using namespace stepgraph;

namespace
{
	int failures = 0;
	int checks = 0;

	void expect(const std::string& what, const std::string& actual, const std::string& expected)
	{
		checks++;
		if (actual != expected)
		{
			failures++;
			std::printf("FAIL  %s: expected '%s', got '%s'\n", what.c_str(), expected.c_str(), actual.c_str());
		}
	}

	struct E { int u, v; double w; };

	//! Vertices are named A, B, C, ... and placed at the given positions (or on a line).
	Graph makeGraph(int n, bool directed, const std::vector<E>& edges, const std::vector<std::pair<double, double>>& positions = {})
	{
		Graph g;
		g.directed = directed;
		for (int i = 0; i < n; i++)
		{
			const double x = i < static_cast<int>(positions.size()) ? positions[i].first : i * 100.0;
			const double y = i < static_cast<int>(positions.size()) ? positions[i].second : 0.0;
			g.addNode(std::string(1, static_cast<char>('A' + i)), x, y);
		}
		for (const E& e : edges) g.addEdge(e.u, e.v, e.w);
		return g;
	}

	Tracer simulate(const std::string& algorithm, const Graph& g, int source, int target,
		const std::string& strategy = "bfs", const std::string& heuristic = "euclidean")
	{
		Request request;
		request.algorithm = algorithm;
		request.graph = g;
		request.source = source;
		request.target = target;
		request.strategy = strategy;
		request.heuristic = heuristic;
		request.heuristicScale = 100;
		expect(algorithm + " validates", validate(request), "");
		Tracer tracer;
		for (const AlgorithmInfo& info : catalog())
		{
			if (info.id == algorithm) info.run(request, tracer);
		}
		checks++;
		if (tracer.stepCount() == 0)
		{
			failures++;
			std::printf("FAIL  %s recorded no steps\n", algorithm.c_str());
		}
		return tracer;
	}

	void testTraversal()
	{
		// A - B - D - E, A - C - E: the shortest A..E route has 2 edges.
		const Graph g = makeGraph(5, false, { {0,1,1}, {1,3,1}, {3,4,1}, {0,2,1}, {2,4,1} });
		Tracer bfs = simulate("bfs", g, 0, 4);
		expect("bfs distance", bfs.result("distance"), "2");
		expect("bfs path", bfs.result("path"), "A \xE2\x86\x92 C \xE2\x86\x92 E");

		Tracer dfs = simulate("dfs", g, 0, 4);
		expect("dfs found", dfs.result("found"), "true");
		expect("dfs path", dfs.result("path"), "A \xE2\x86\x92 B \xE2\x86\x92 D \xE2\x86\x92 E");

		const Graph apart = makeGraph(3, true, { {0,1,1} });
		expect("bfs unreachable", simulate("bfs", apart, 0, 2).result("found"), "false");
		expect("dfs unreachable", simulate("dfs", apart, 0, 2).result("found"), "false");
		expect("bfs full traversal", simulate("bfs", g, 0, -1).result("visited"), "5");
		expect("dfs full traversal", simulate("dfs", g, 0, -1).result("visited"), "5");
	}

	Tracer foundation(const std::string& algorithm, const std::string& mode, const Graph& g, int root = 0)
	{
		Request request;
		request.algorithm = algorithm;
		request.mode = mode;
		request.graph = g;
		request.source = root;
		expect(algorithm + " " + mode + " validates", validate(request), "");
		Tracer tracer;
		for (const AlgorithmInfo& info : catalog()) if (info.id == algorithm) info.run(request, tracer);
		return tracer;
	}

	//! A binary tree given level by level ("" for a free place), drawn with left children to the left.
	Graph binaryTree(const std::vector<std::string>& places)
	{
		Graph g;
		g.directed = false;
		std::vector<int> at(places.size(), -1);
		std::vector<double> x(places.size(), 512);
		std::vector<double> step(places.size(), 256);
		for (std::size_t i = 0; i < places.size(); i++)
		{
			if (i)
			{
				const std::size_t up = (i - 1) / 2;
				x[i] = x[up] + (i % 2 ? -step[up] : step[up]);
				step[i] = step[up] / 2;
			}
			if (places[i].empty()) continue;
			at[i] = g.addNode(places[i], x[i], 0);
			if (i) g.addEdge(at[(i - 1) / 2], at[i]);
		}
		return g;
	}

	void testFirstSteps()
	{
		const auto runs = [](const std::string& text) { return runFromText(text).rfind("{\"error\"", 0) != 0 ? "ok" : "error"; };
		const auto basics = [](const std::string& mode, const std::string& list)
		{
			Request request;
			request.algorithm = "algorithm-basics";
			request.mode = mode;
			request.message = list;
			Tracer tracer;
			runAlgorithmBasics(request, tracer);
			return tracer;
		};
		Tracer best = basics("largest", "12, 7, 25, 9, 31, 18");
		expect("largest number", best.result("answer") + " " + best.result("index") + " " + best.result("work") + " " + best.result("changes"), "31 4 5 2");
		expect("largest of negative numbers", basics("largest", "-5, -2, -9").result("answer"), "-2");
		expect("smallest number", basics("smallest", "12, 7, 25, 7").result("answer") + basics("smallest", "12, 7, 25, 7").result("index"), "71");
		expect("sum", basics("sum", "12, -7, 25").result("answer") + " " + basics("sum", "12, -7, 25").result("work"), "30 3");
		expect("algorithm needs two numbers", runs("algorithm algorithm-basics\nmode sum\nmessage 4\n"), "error");
		expect("algorithm takes only numbers", runs("algorithm algorithm-basics\nmode sum\nmessage 4, x\n"), "error");
		expect("algorithm rejects 13 numbers", runs("algorithm algorithm-basics\nmode sum\nmessage 1,2,3,4,5,6,7,8,9,10,11,12,13\n"), "error");
		expect("algorithm rejects an unknown task", runs("algorithm algorithm-basics\nmode median\nmessage 1,2\n"), "error");

		const auto growth = [](int size)
		{
			Request request;
			request.size = size;
			Tracer tracer;
			runBigO(request, tracer);
			return tracer.result("logarithmic") + " " + tracer.result("nlogn") + " " + tracer.result("quadratic");
		};
		expect("steps for 1000 items", growth(1000), "10 10000 1000000");
		expect("steps for a million items", growth(1000000), "20 20000000 1000000000000");
		expect("steps for 8 items", growth(8), "3 24 64");
		expect("big-o rejects a huge size", runs("algorithm big-o\nsize 1000001\n"), "error");

		const auto insert = [](const std::string& list, int place)
		{
			Request request;
			request.message = list;
			request.message2 = "Max";
			request.item = place;
			Tracer tracer;
			runArrays(request, tracer);
			return tracer.result("items") + " | " + tracer.result("moves") + " " + tracer.result("listVisits");
		};
		expect("insert in the middle", insert("Ann, Bob, Cat, Dan, Eve", 2), "Ann, Bob, Max, Cat, Dan, Eve | 3 3");
		expect("insert at the front", insert("Ann, Bob, Cat", 0), "Max, Ann, Bob, Cat | 3 1");
		expect("insert before the last", insert("Ann, Bob, Cat", 2), "Ann, Bob, Max, Cat | 1 3");
		expect("arrays reject a position past the end", runs("algorithm arrays\nmessage a,b,c\nmessage2 d\nitem 3\n"), "error");
		expect("arrays reject an empty item", runs("algorithm arrays\nmessage a,,c\nmessage2 d\nitem 1\n"), "error");
		expect("arrays need a new item", runs("algorithm arrays\nmessage a,b,c\nitem 1\n"), "error");

		const auto look = [](const std::string& list, const std::string& target)
		{
			Request request;
			request.message = list;
			request.key = target;
			Tracer tracer;
			runSearching(request, tracer);
			return tracer.result("found") + " " + tracer.result("linear") + " " + tracer.result("binary");
		};
		expect("search finds a number", look("42, 7, 61, 19, 88, 3, 34, 70, 12, 55, 25", "70"), "true 8 3");
		expect("search for a missing number", look("42, 7, 61, 19", "50"), "false 4 3");
		// Every number of every list length is found, and never with more looks than log2(n) + 1.
		bool allFound = true;
		for (int n = 2; n <= 12; n++)
		{
			std::string list;
			for (int i = 0; i < n; i++) list += (i ? "," : "") + std::to_string((i * 5) % 13);
			for (int i = 0; i < n; i++)
			{
				const std::string result = look(list, std::to_string((i * 5) % 13));
				const int looks = std::atoi(result.substr(result.rfind(' ')).c_str());
				allFound = allFound && result.rfind("true", 0) == 0 && (1 << (looks - 1)) <= n;
			}
		}
		expect("binary search always finds in time", allFound ? "true" : "false", "true");
		expect("search needs a number to look for", runs("algorithm searching\nmessage 1,2,3\n"), "error");
		expect("search rejects a word", runs("algorithm searching\nmessage 1,2,3\nkey two\n"), "error");
	}

	void testDataStructures()
	{
		const auto runs = [](const std::string& text) { return runFromText(text).rfind("{\"error\"", 0) != 0 ? "ok" : "error"; };
		const auto run = [](void (*algorithm)(const Request&, Tracer&), const std::string& list, const std::string& key = "", int size = 7)
		{
			Request request;
			request.message = list;
			request.key = key;
			request.size = size;
			Tracer tracer;
			algorithm(request, tracer);
			return tracer;
		};
		Tracer stack = run(runStack, "A, B, C, remove, D, remove, remove");
		expect("stack takes the last first", stack.result("taken") + " | " + stack.result("left") + " | " + stack.result("most"), "C, D, B | A | 3");
		expect("empty stack", run(runStack, "A, Remove, remove").result("misses"), "1");
		expect("stack is full", runs("algorithm stack\nmessage a,b,c,d,e,f,g\n"), "error");
		expect("stack rejects an empty entry", runs("algorithm stack\nmessage a,,b\n"), "error");
		expect("stack needs an item", runs("algorithm stack\nmessage remove,remove\n"), "error");
		expect("longest stack list", runs("algorithm stack\nmessage a,remove,a,remove,a,remove,a,remove,a,remove,a,remove,a,remove\n"), "ok");

		Tracer queue = run(runQueue, "Ann, Bob, Cat, remove, Dan, remove");
		expect("queue takes the first first", queue.result("taken") + " | " + queue.result("left"), "Ann, Bob | Cat, Dan");
		expect("empty queue", run(runQueue, "A, remove, remove, B").result("misses") + run(runQueue, "A, remove, remove, B").result("front"), "1B");
		expect("queue holds 8", runs("algorithm queue\nmessage a,b,c,d,e,f,g,h,i\n"), "error");

		Tracer heap = run(runHeap, "7, 4, 9, 2, 5, remove, remove");
		expect("heap takes the smallest first", heap.result("taken") + " | " + heap.result("heap"), "2, 4 | 5, 7, 9");
		expect("heap sorts", run(runHeap, "5, 3, 8, 1, 3, -2, 9, remove, remove, remove, remove, remove, remove, remove").result("taken"), "-2, 1, 3, 3, 5, 8, 9");
		expect("heap keeps its rule", run(runHeap, "10, 9, 8, 7, 6, 5, 4, 3, 2, 1").result("heap"), "1, 2, 5, 4, 3, 9, 6, 10, 7, 8");
		expect("empty heap", run(runHeap, "1, remove, remove").result("misses"), "1");
		expect("heap takes only numbers", runs("algorithm heap\nmessage 4, x\n"), "error");
		expect("heap holds 10", runs("algorithm heap\nmessage 1,2,3,4,5,6,7,8,9,10,11\n"), "error");

		Tracer table = run(runHashTable, "Ann, Bob, Cat, Dan, Eve, Max", "Dan");
		expect("hash table finds a word", table.result("found") + " " + table.result("bucket") + " " + table.result("looks") + " " + table.result("collisions"), "true 5 2 2");
		expect("hash table misses a word", run(runHashTable, "Ann, Bob", "Zoe").result("found"), "false");
		expect("hash table keeps a word once", run(runHashTable, "Ann, Ann, Bob", "Ann").result("count"), "2");
		expect("one long chain", run(runHashTable, "ab, ba, ab1, c, 3, 12, 21, 111", "111", 2).result("longest"), "7");
		expect("hash table takes only letters and digits", runs("algorithm hash-table\nsize 7\nmessage a!, b\nkey b\n"), "error");
		expect("hash table needs a word to look for", runs("algorithm hash-table\nsize 7\nmessage a, b\n"), "error");
		expect("hash table rejects 9 buckets", runs("algorithm hash-table\nsize 9\nmessage a, b\nkey b\n"), "error");
	}

	void testSorting()
	{
		const auto runs = [](const std::string& text) { return runFromText(text).rfind("{\"error\"", 0) != 0 ? "ok" : "error"; };
		const auto recursion = [](const std::string& mode, int n)
		{
			Request request;
			request.mode = mode;
			request.item = n;
			Tracer tracer;
			runRecursion(request, tracer);
			return tracer.result("answer") + " " + tracer.result("calls") + " " + tracer.result("depth") + " " + tracer.result("repeated");
		};
		expect("factorial of 5", recursion("factorial", 5), "120 5 5 0");
		expect("factorial of 1", recursion("factorial", 1), "1 1 1 0");
		expect("fibonacci of 5", recursion("fibonacci", 5), "5 15 5 9");
		expect("fibonacci of 2", recursion("fibonacci", 2), "1 3 2 0");
		expect("recursion rejects a large n", runs("algorithm recursion\nmode factorial\nitem 6\n"), "error");

		// Every sort agrees with std::sort on many lists, with repeated and negative numbers.
		const auto sorted = [](void (*algorithm)(const Request&, Tracer&), const std::string& list, const std::string& mode = "last")
		{
			Request request;
			request.message = list;
			request.mode = mode;
			Tracer tracer;
			algorithm(request, tracer);
			return tracer;
		};
		bool same = true;
		unsigned int seed = 7;
		for (int round = 0; round < 60; round++)
		{
			std::vector<int> numbers;
			std::string list;
			for (int i = 0; i < 2 + round % 7; i++)
			{
				seed = seed * 1103515245u + 12345u;
				numbers.push_back(static_cast<int>((seed >> 16) % 19u) - 9);
				list += (i ? ", " : "") + std::to_string(numbers.back());
			}
			std::sort(numbers.begin(), numbers.end());
			std::string right;
			for (int number : numbers) right += (right.empty() ? "" : ", ") + std::to_string(number);
			same = same && sorted(runInsertionSort, list).result("sorted") == right && sorted(runMergeSort, list).result("sorted") == right
				&& sorted(runQuicksort, list).result("sorted") == right && sorted(runQuicksort, list, "middle").result("sorted") == right;
		}
		expect("all sorts agree", same ? "true" : "false", "true");
		expect("insertion sort of a sorted list", sorted(runInsertionSort, "1, 2, 3, 4").result("comparisons") + " " + sorted(runInsertionSort, "1, 2, 3, 4").result("moves"), "3 0");
		expect("insertion sort of a reversed list", sorted(runInsertionSort, "4, 3, 2, 1").result("comparisons") + " " + sorted(runInsertionSort, "4, 3, 2, 1").result("moves"), "6 6");
		expect("merge sort", sorted(runMergeSort, "38, 27, 43, 3, 9, 82, 10").result("merges") + " " + sorted(runMergeSort, "38, 27, 43, 3, 9, 82, 10").result("levels"), "6 3");
		expect("quicksort of a sorted list", sorted(runQuicksort, "1, 2, 3, 4, 5").result("comparisons") + " " + sorted(runQuicksort, "1, 2, 3, 4, 5", "middle").result("comparisons"), "10 6");
		expect("insertion sort takes 10", runs("algorithm insertion-sort\nmessage 1,2,3,4,5,6,7,8,9,10,11\n"), "error");
		expect("merge sort takes 8", runs("algorithm merge-sort\nmessage 1,2,3,4,5,6,7,8,9\n"), "error");
		expect("quicksort needs a pivot rule", runs("algorithm quicksort\nmode first\nmessage 1,2\n"), "error");
		expect("sorts reject words", runs("algorithm quicksort\nmode last\nmessage 1,x\n"), "error");
	}

	void testNumbersAndLearning()
	{
		const auto runs = [](const std::string& text) { return runFromText(text).rfind("{\"error\"", 0) != 0 ? "ok" : "error"; };
		const auto run = [](void (*algorithm)(const Request&, Tracer&), const Request& request)
		{
			Tracer tracer;
			algorithm(request, tracer);
			return tracer;
		};
		bool same = true;
		for (int value = 0; value < 256; value++)
		{
			Request request;
			request.message = std::to_string(value);
			const Tracer tracer = run(runBinary, request);
			char hex[8];
			std::snprintf(hex, sizeof hex, "%02X", value);
			same = same && tracer.result("hex") == hex && std::stoi(tracer.result("bits"), nullptr, 2) == value && tracer.result("bits").size() == 8;
		}
		expect("bits and hex of every byte", same ? "true" : "false", "true");
		Request letter;
		letter.message = "M";
		expect("a letter is a number", run(runBinary, letter).result("number") + " " + run(runBinary, letter).result("bits") + " " + run(runBinary, letter).result("hex"), "77 01001101 4D");
		expect("a byte ends at 255", runs("algorithm binary\nmessage 256\n"), "error");
		expect("one character only", runs("algorithm binary\nmessage Mo\n"), "error");

		same = true;
		for (int n = 5; n <= 12; n++) for (int number = 0; number < 6 * n; number++)
		{
			Request request;
			request.mode = "remainder";
			request.size = n;
			request.message = std::to_string(number);
			const Tracer tracer = run(runModulo, request);
			same = same && tracer.result("remainder") == std::to_string(number % n) && tracer.result("quotient") == std::to_string(number / n);
		}
		expect("remainders", same ? "true" : "false", "true");
		expect("remainders fit the picture", runs("algorithm modulo\nmode remainder\nsize 5\nmessage 30\n"), "error");
		expect("remainders need a number", runs("algorithm modulo\nmode remainder\nsize 7\nmessage -1\n"), "error");
		Request sieve;
		sieve.mode = "primes";
		expect("primes up to 50", run(runModulo, sieve).result("count") + ": " + run(runModulo, sieve).result("primes"), "15: 2, 3, 5, 7, 11, 13, 17, 19, 23, 29, 31, 37, 41, 43, 47");

		const auto fruit = [&](const std::string& at, int k)
		{
			Request request;
			request.points = at;
			request.clusters = k;
			const Tracer tracer = run(runDataPoints, request);
			return tracer.result("answer") + " " + tracer.result("lemons") + " " + tracer.result("apples");
		};
		expect("one neighbour is misled", fruit("6 6", 1), "lemon 1 0");
		expect("three neighbours vote", fruit("6 6", 3), "apple 1 2");
		expect("a clear lemon", fruit("3 3", 5), "lemon 5 0");
		expect("one fruit only", runs("algorithm data-points\nk 3\npoints 1 1, 2 2\n"), "error");
		expect("a fruit inside the plot", runs("algorithm data-points\nk 3\npoints 11 2\n"), "error");

		const auto learn = [&](const std::string& rate)
		{
			Request request;
			request.rate = rate;
			const Tracer tracer = run(runLearning, request);
			return tracer.result("w") + " " + tracer.result("rounds") + " " + tracer.result("outcome");
		};
		expect("learning finds the price", learn("good"), "2.993 2 learned");
		expect("small corrections are slow", learn("small").substr(learn("small").size() - 6), "4 slow");
		expect("large corrections overshoot", learn("large").substr(learn("large").size() - 5), "worse");
	}

	void testFoundations()
	{
		const auto isError = [](const std::string& result) { return result.rfind("{\"error\"", 0) == 0 ? "error" : "ok"; };
		// Graph basics.
		const Graph house = makeGraph(5, false, { {0,1,1}, {1,2,1}, {2,0,1}, {2,3,1} });
		Tracer a = foundation("graph", "check", house);
		expect("graph vertices", a.result("vertices"), "5");
		expect("graph edges", a.result("edges"), "4");
		expect("graph busiest vertex", a.result("busiest") + a.result("degree"), "C3");
		expect("graph cycle", a.result("cycle"), "true");
		expect("graph pieces", a.result("pieces"), "2");
		expect("graph longest shortest path", a.result("path"), "A \xE2\x86\x92 C \xE2\x86\x92 D");
		expect("one vertex is a graph", foundation("graph", "check", makeGraph(1, true, {})).result("pieces"), "1");

		// Types of graphs.
		const auto graphTypes = [&](const Graph& g) { return foundation("graph-types", "check", g).result("types"); };
		expect("types of a mixed graph", graphTypes(house), "undirected, unweighted, disconnected, cyclic, not bipartite and not complete");
		expect("types of a DAG", graphTypes(makeGraph(4, true, { {0,1,2}, {0,2,1}, {1,3,1}, {2,3,1} })), "directed, weighted, connected, acyclic (a DAG), bipartite and not complete");
		expect("types of a triangle", graphTypes(makeGraph(3, false, { {0,1,1}, {1,2,1}, {2,0,1} })), "undirected, unweighted, connected, cyclic, not bipartite and complete");
		expect("types of a two-way street", graphTypes(makeGraph(2, true, { {0,1,1}, {1,0,1} })), "directed, unweighted, connected, cyclic, bipartite and complete");
		expect("types of a single vertex", graphTypes(makeGraph(1, false, {})), "undirected, unweighted, connected, acyclic, bipartite and complete");
		expect("graph cycle found", foundation("graph-types", "check", makeGraph(4, true, { {0,1,1}, {1,2,1}, {2,1,1}, {2,3,1} })).result("cycle"), "B \xE2\x86\x92 C \xE2\x86\x92 B");
		expect("graph tour", foundation("graph-types", "tour", house).result("examples"), "8");
		expect("graph types check without a mode", isError(runFromText("algorithm graph-types\nnode 0 0 A\n")), "ok");

		// Tree basics.
		const Graph tree = makeGraph(6, false, { {0,1,1}, {0,2,1}, {0,3,1}, {1,4,1}, {4,5,1} });
		Tracer t = foundation("tree", "check", tree);
		expect("tree found", t.result("tree"), "true");
		expect("tree height", t.result("height"), "3");
		expect("tree leaves", t.result("leafList"), "C, D, F");
		expect("tree path between leaves", t.result("path"), "C \xE2\x86\x92 A \xE2\x86\x92 B \xE2\x86\x92 E \xE2\x86\x92 F");
		expect("another root, another height", foundation("tree", "check", tree, 5).result("height"), "4");
		expect("a cycle is not a tree", foundation("tree", "check", makeGraph(3, false, { {0,1,1}, {1,2,1}, {2,0,1} })).result("reason"),
			"it has the cycle A \xE2\x86\x92 B \xE2\x86\x92 C \xE2\x86\x92 A");
		expect("two pieces are not a tree", foundation("tree", "check", makeGraph(4, false, { {0,1,1}, {2,3,1} })).result("reason"), "it is in 2 pieces");
		// Five vertices and four edges, yet no tree: the count alone does not decide.
		expect("right count, still not a tree", foundation("tree", "check", house).result("reason"),
			"it is in 2 pieces and it has the cycle A \xE2\x86\x92 B \xE2\x86\x92 C \xE2\x86\x92 A");
		expect("arrows into one vertex can still be a tree", foundation("tree", "check", makeGraph(3, true, { {0,1,1}, {2,1,1} })).result("height"), "2");
		expect("a single vertex is a tree", foundation("tree", "check", makeGraph(1, false, {})).result("height"), "0");
		expect("tree needs a root", isError(runFromText("algorithm tree\nnode 0 0 A\n")), "error");

		// Types of trees.
		const auto treeTypes = [&](const std::vector<std::string>& places) { return foundation("tree-types", "check", binaryTree(places)).result("types"); };
		expect("general tree", foundation("tree-types", "check", tree).result("types"), "general");
		expect("perfect search tree", treeTypes({ "4", "2", "6", "1", "3", "5", "7" }), "binary, full, complete, perfect, balanced and a search tree");
		expect("complete max-heap", treeTypes({ "9", "7", "8", "3", "6", "5" }), "binary, complete, balanced and a max-heap");
		expect("min-heap", treeTypes({ "1", "3", "2" }), "binary, full, complete, perfect, balanced and a min-heap");
		expect("full but uneven", treeTypes({ "A", "B", "C", "", "", "D", "E" }), "binary, full and balanced");
		expect("chain to the right", treeTypes({ "1", "", "2", "", "", "", "3" }), "binary and a search tree");
		expect("gap in the last level", treeTypes({ "A", "B", "C", "", "D" }), "binary and balanced");
		// 6 is a right child and larger than its parent 3, but it is left of 5.
		expect("a grandchild can break the order", foundation("tree-types", "check", binaryTree({ "5", "3", "8", "2", "6" })).result("search"), "false");
		expect("equal numbers are not a search tree", foundation("tree-types", "check", binaryTree({ "5", "5" })).result("search"), "false");
		expect("types of a non-tree", foundation("tree-types", "check", house).result("tree"), "false");
		expect("tree tour", foundation("tree-types", "tour", tree).result("examples"), "9");
	}

	void testCycles()
	{
		const Graph dag = makeGraph(4, true, { {0,1,1}, {0,2,1}, {1,3,1}, {2,3,1} });
		Tracer a = simulate("cycle", dag, -1, -1);
		expect("dag has no cycle", a.result("cycle"), "false");
		expect("dag topological order", a.result("topologicalOrder"), "A, C, B, D");

		const Graph loop = makeGraph(4, true, { {0,1,1}, {1,2,1}, {2,3,1}, {3,1,1} });
		Tracer b = simulate("cycle", loop, -1, -1);
		expect("directed cycle", b.result("cycle"), "true");
		expect("directed cycle length", b.result("length"), "3");

		// The same diamond is acyclic when directed but a 4-cycle when undirected.
		Tracer c = simulate("cycle", makeGraph(4, false, { {0,1,1}, {0,2,1}, {1,3,1}, {2,3,1} }), -1, -1);
		expect("undirected cycle", c.result("cycle"), "true");
		expect("undirected cycle length", c.result("length"), "4");

		expect("tree has no cycle", simulate("cycle", makeGraph(4, false, { {0,1,1}, {0,2,1}, {2,3,1} }), -1, -1).result("cycle"), "false");
	}

	void testShortestPaths()
	{
		// CLRS figure 24.6.
		const Graph g = makeGraph(5, true, {
			{0,1,10}, {0,2,5}, {1,2,2}, {1,3,1}, {2,1,3}, {2,3,9}, {2,4,2}, {3,4,4}, {4,3,6}, {4,0,7} });
		Tracer d = simulate("dijkstra", g, 0, 3);
		expect("dijkstra cost", d.result("cost"), "9");
		expect("dijkstra path", d.result("path"), "A \xE2\x86\x92 C \xE2\x86\x92 B \xE2\x86\x92 D");
		expect("dijkstra all targets", simulate("dijkstra", g, 0, -1).result("expanded"), "5");

		// A map where the road that heads straight for the goal ends in an expensive edge.
		//   A(0,0) --1-- B(100,0) --10-- D(200,0)        A --1.5-- C(100,100) --1.5-- D
		const Graph fixed = makeGraph(4, false, { {0,1,1}, {1,3,10}, {0,2,1.5}, {2,3,1.5} },
			{ {0,0}, {100,0}, {100,100}, {200,0} });

		Tracer astar = simulate("astar", fixed, 0, 3);
		expect("a* cost", astar.result("cost"), "3");
		expect("a* optimal", astar.result("optimal"), "true");
		expect("a* admissible", astar.result("admissible"), "true");

		Tracer greedy = simulate("greedy", fixed, 0, 3);
		expect("greedy takes the tempting road", greedy.result("path"), "A \xE2\x86\x92 B \xE2\x86\x92 D");
		expect("greedy cost", greedy.result("cost"), "11");
		expect("greedy not optimal", greedy.result("optimal"), "false");

		Tracer blind = simulate("astar", fixed, 0, 3, "bfs", "zero");
		expect("a* with h=0 equals dijkstra", blind.result("cost"), "3");

		// An overestimating heuristic (Manhattan on a diagonal shortcut) must be reported.
		const Graph diagonal = makeGraph(3, false, { {0,1,1.5}, {0,2,1}, {2,1,1} }, { {0,0}, {100,100}, {100,0} });
		expect("inadmissible heuristic is flagged", simulate("astar", diagonal, 0, 1, "bfs", "manhattan").result("admissible"), "false");
	}

	void testMaxFlow()
	{
		// CLRS figure 26.6: s=A, v1=B, v2=C, v3=D, v4=E, t=F. Maximum flow 23.
		const Graph g = makeGraph(6, true, {
			{0,1,16}, {0,2,13}, {1,3,12}, {2,1,4}, {2,4,14}, {3,2,9}, {3,5,20}, {4,3,7}, {4,5,4} });
		for (const std::string strategy : { "bfs", "dfs", "widest" })
		{
			Tracer f = simulate("maxflow", g, 0, 5, strategy);
			expect("max flow (" + strategy + ")", f.result("maxFlow"), "23");
			expect("min cut (" + strategy + ")", f.result("minCut"), "23");
		}

		// The textbook case where DFS must cancel flow on the middle edge.
		const Graph cancel = makeGraph(4, true, { {0,1,1}, {0,2,1}, {1,2,1}, {1,3,1}, {2,3,1} });
		expect("flow with cancellation", simulate("maxflow", cancel, 0, 3, "dfs").result("maxFlow"), "2");

		const Graph undirected = makeGraph(4, false, { {0,1,3}, {0,2,2}, {1,2,5}, {1,3,2}, {2,3,3} });
		Tracer u = simulate("maxflow", undirected, 0, 3);
		expect("undirected max flow", u.result("maxFlow"), "5");
		expect("undirected min cut", u.result("minCut"), "5");

		expect("no route", simulate("maxflow", makeGraph(3, true, { {0,1,4} }), 0, 2).result("maxFlow"), "0");
	}

	void testVertexDisjointPaths()
	{
		// Two edge-disjoint routes that both need C: only one vertex-disjoint path.
		const Graph bottleneck = makeGraph(6, true, { {0,1,1}, {0,2,1}, {1,2,1}, {2,3,1}, {2,4,1}, {3,5,1}, {4,5,1}, {1,3,1} });
		expect("paths through a cut vertex", simulate("vdp", makeGraph(5, true, { {0,1,1}, {0,2,1}, {1,3,1}, {2,3,1}, {3,4,1} }), 0, 4).result("paths"), "1");
		expect("two disjoint paths", simulate("vdp", bottleneck, 0, 5).result("paths"), "2");

		// K4 (undirected): direct edge plus one path through each of the two other vertices.
		const Graph k4 = makeGraph(4, false, { {0,1,1}, {0,2,1}, {0,3,1}, {1,2,1}, {1,3,1}, {2,3,1} });
		for (const std::string strategy : { "bfs", "dfs", "widest" })
		{
			expect("K4 (" + strategy + ")", simulate("vdp", k4, 0, 3, strategy).result("paths"), "3");
		}

		// A 3x3 grid, corner to corner: two paths (the corner has only two neighbours).
		std::vector<E> grid;
		for (int r = 0; r < 3; r++)
		{
			for (int c = 0; c < 3; c++)
			{
				if (c < 2) grid.push_back({ r * 3 + c, r * 3 + c + 1, 1 });
				if (r < 2) grid.push_back({ r * 3 + c, r * 3 + c + 3, 1 });
			}
		}
		expect("grid corner to corner", simulate("vdp", makeGraph(9, false, grid), 0, 8).result("paths"), "2");
		expect("unreachable target", simulate("vdp", makeGraph(3, true, { {0,1,1} }), 0, 2).result("paths"), "0");

		// Parallel copies of an edge are one route, not several.
		expect("parallel s-t edges", simulate("vdp", makeGraph(2, true, { {0,1,1}, {0,1,1} }), 0, 1).result("paths"), "1");
		expect("parallel inner edges", simulate("vdp", makeGraph(3, false, { {0,1,1}, {0,1,1}, {1,2,1}, {2,1,1} }), 0, 2).result("paths"), "1");
	}

	Tracer queens(int size)
	{
		Request request;
		request.algorithm = "queens";
		request.size = size;
		expect("queens validates", validate(request), "");
		Tracer tracer;
		runEightQueens(request, tracer);
		return tracer;
	}

	void testEightQueens()
	{
		// Row-by-row backtracking with columns tried left to right finds these first.
		expect("4 queens", queens(4).result("columns"), "2 4 1 3");
		Tracer eight = queens(8);
		expect("8 queens", eight.result("columns"), "1 5 8 6 3 7 2 4");
		expect("8 queens placements", eight.result("placements"), "876");
		expect("3 queens has no solution", queens(3).result("solved"), "false");
		expect("2 queens has no solution", queens(2).result("solved"), "false");
		expect("1 queen", queens(1).result("columns"), "1");

		// The puzzle needs no graph, but the board size is checked.
		expect("queens via text", runFromText("algorithm queens\nsize 5\n").find("\"solved\":\"true\"") != std::string::npos ? "ok" : "missing", "ok");
		expect("queens size checked", runFromText("algorithm queens\nsize 11\n").rfind("{\"error\"", 0) == 0 ? "error" : "ok", "error");
	}

	//! Run a cipher from the request text format and return one of its results ("" on an error).
	std::string cipher(const std::string& request, const std::string& key = "output")
	{
		const std::string json = runFromText(request);
		if (json.rfind("{\"error\"", 0) == 0) return "error";
		const std::string marker = "\"" + key + "\":\"";
		const std::size_t at = json.find(marker, json.find("\"result\":"));
		if (at == std::string::npos) return "missing";
		const std::size_t from = at + marker.size();
		return json.substr(from, json.find('"', from) - from);
	}

	void testCiphers()
	{
		expect("caesar encrypt", cipher("algorithm caesar\nmode encrypt\nshift 3\nmessage HELLO\n"), "KHOOR");
		expect("caesar keeps case and punctuation", cipher("algorithm caesar\nshift 3\nmessage Hello, World! xyz\n"), "Khoor, Zruog! abc");
		expect("caesar decrypt", cipher("algorithm caesar\nmode decrypt\nshift 3\nmessage Khoor, Zruog! abc\n"), "Hello, World! xyz");
		expect("caesar keeps leading spaces", cipher("algorithm caesar\nshift 3\nmessage   hi\n"), "  kl");
		expect("caesar shift 25", cipher("algorithm caesar\nshift 25\nmessage ABC\n"), "ZAB");
		// Characters outside A-Z pass through whole, including multi-byte UTF-8 (Arabic).
		expect("caesar keeps arabic", cipher("algorithm caesar\nshift 1\nmessage \xD9\x85\xD8\xB1\xD8\xAD\xD8\xA8\xD8\xA7 Ali\n"),
			"\xD9\x85\xD8\xB1\xD8\xAD\xD8\xA8\xD8\xA7 Bmj");

		// The textbook Vigenère example; the key advances only on letters.
		expect("vigenere encrypt", cipher("algorithm vigenere\nmessage ATTACKATDAWN\nkey LEMON\n"), "LXFOPVEFRNHR");
		expect("vigenere skips non-letters", cipher("algorithm vigenere\nmessage Attack at dawn!\nkey lemon\n"), "Lxfopv ef rnhr!");
		expect("vigenere decrypt", cipher("algorithm vigenere\nmode decrypt\nmessage Lxfopv ef rnhr!\nkey LEMON\n"), "Attack at dawn!");
		expect("vigenere key letters only", cipher("algorithm vigenere\nmessage ATTACKATDAWN\nkey L-E M0ON\n", "key"), "LEMON");

		// Cracking finds the shift from letter frequencies on an ordinary English sentence.
		expect("crack shift", cipher("algorithm caesar\nmode crack\nmessage Aol aylhzbyl pz opkklu bukly aol aopyk ayll vu aol slma.\n", "shift"), "7");
		expect("crack text", cipher("algorithm caesar\nmode crack\nmessage Aol aylhzbyl pz opkklu bukly aol aopyk ayll vu aol slma.\n"),
			"The treasure is hidden under the third tree on the left.");

		expect("empty message", cipher("algorithm caesar\nmessage \n"), "error");
		expect("message too long", cipher("algorithm caesar\nmessage " + std::string(61, 'a') + "\n"), "error");
		expect("shift out of range", cipher("algorithm caesar\nshift 26\nmessage abc\n"), "error");
		expect("crack needs letters", cipher("algorithm caesar\nmode crack\nmessage 1234\n"), "error");
		expect("vigenere needs a key letter", cipher("algorithm vigenere\nmessage abc\nkey 123\n"), "error");
		expect("no crack for vigenere", cipher("algorithm vigenere\nmode crack\nmessage abc\nkey k\n"), "error");
	}

	void testXor()
	{
		expect("xor official byte example", cipher("algorithm xor\nmode encrypt\npad repeat\nmessage A\nkey *\n", "hex"), "6B");
		expect("xor decrypt", cipher("algorithm xor\nmode decrypt\npad repeat\nmessage 6B\nkey *\n"), "A");
		expect("xor seed 42 known answer", cipher("algorithm xor\nmode encrypt\npad pad\nseed 42\nmessage Meet\n", "hex"), "2B D6 39 7A");
		expect("xor decrypts its generated ciphertext", cipher("algorithm xor\nmode decrypt\npad pad\nseed 42\nmessage 2B D6 39 7A\n"), "Meet");
		const std::string helloCipher = cipher("algorithm xor\nmode encrypt\npad pad\nseed 42\nmessage Hello there!\n", "hex");
		expect("xor decrypts all 12 bytes from a full hex box", cipher("algorithm xor\nmode decrypt\npad pad\nseed 42\nmessage " + helloCipher + "\n"), "Hello there!");
		std::vector<unsigned char> parsedHex;
		checks++;
		if (!parseHexBytes("2BD6 397A", parsedHex) || parsedHex.size() != 4 || parsedHex[0] != 0x2B || parsedHex[3] != 0x7A)
		{
			failures++;
			std::printf("FAIL  shared hex parser did not decode compact bytes\n");
		}
		checks++;
		if (parseHexBytes("6B 4G", parsedHex) || !parsedHex.empty())
		{
			failures++;
			std::printf("FAIL  shared hex parser did not reject and clear invalid input\n");
		}
		const std::string xorCatalog = catalogJson();
		checks++;
		if (xorCatalog.find("\"unit\":\"bytes\",\"maxLengthByMode\":{\"decrypt\":36},\"unitByMode\":{\"decrypt\":\"characters\"}") == std::string::npos
			|| xorCatalog.find("\"key\":\"key\",\"label\":\"Key (repeating mode)\"") == std::string::npos)
		{
			failures++;
			std::printf("FAIL  xor catalogue is missing byte unit or mode length metadata\n");
		}
		expect("xor key reuse leak", cipher("algorithm xor\nmode reuse\nmessage the cat\nmessage2 a map\ncrib the \n", "revealed"), "a ma");
		expect("xor reuse shows exact leak", cipher("algorithm xor\nmode reuse\nmessage the cat\nmessage2 a map\ncrib the \n", "leakHex"), "15 48 08 41 13");
		const std::string arabicCribTrace = runFromText("algorithm xor\nmode reuse\nmessage \xD9\x85\xD8\xB1\xD8\xAD\xD8\xA8\xD8\xA7\nmessage2 \xD8\xA3\xD9\x87\xD9\x84\xD8\xA7\ncrib \xD9\x85\n");
		checks++;
		if (arabicCribTrace.find("Guess byte 0 as hex D9") == std::string::npos || arabicCribTrace.find("reveals hex") == std::string::npos)
		{
			failures++;
			std::printf("FAIL  xor Arabic crib step text did not describe bytes as hex\n");
		}
		const std::string fixedPad = "algorithm xor\nmode encrypt\npad pad\nseed 73\nmessage repeat\n";
		const std::string firstRun = runFromText(fixedPad), secondRun = runFromText(fixedPad);
		checks++;
		if (firstRun != secondRun || firstRun.find("\"hex\":\"\"") != std::string::npos)
		{
			failures++;
			std::printf("FAIL  xor fixed seed did not repeat a ciphertext\n");
		}
		expect("xor empty input", cipher("algorithm xor\nmessage \n"), "error");
		expect("xor missing repeating key", cipher("algorithm xor\npad repeat\nmessage hi\nkey \n"), "error");
		expect("xor oversized input", cipher("algorithm xor\nmessage " + std::string(13, 'a') + "\n"), "error");
		expect("xor rejects multi-byte text over byte cap", cipher("algorithm xor\nmessage \xD9\x85\xD8\xB1\xD8\xAD\xD8\xA8\xD8\xA7\xD8\xA8\xD8\xA7\n"), "error");
		expect("xor decrypt rejects malformed hex", cipher("algorithm xor\nmode decrypt\nmessage 6B 4G\n"), "error");
		expect("xor decrypt rejects odd hex digits", cipher("algorithm xor\nmode decrypt\nmessage 6B F\n"), "error");
		expect("xor reuse missing second message", cipher("algorithm xor\nmode reuse\nmessage hello\nmessage2 \ncrib he\n"), "error");
	}

	std::string hexBytes(const std::uint8_t* bytes, std::size_t length)
	{
		std::ostringstream out;
		out << std::hex << std::setfill('0');
		for (std::size_t i = 0; i < length; i++) out << std::setw(2) << static_cast<unsigned>(bytes[i]);
		return out.str();
	}

	std::string digestHex(const std::array<std::uint8_t, 32>& digest)
	{
		return hexBytes(digest.data(), digest.size());
	}

	void testSha256()
	{
		expect("SHA-256 abc vector", digestHex(sha256("abc")),
			"ba7816bf8f01cfea414140de5dae2223b00361a396177a9cb410ff61f20015ad");
		expect("SHA-256 empty vector", digestHex(sha256("")),
			"e3b0c44298fc1c149afbf4c8996fb92427ae41e4649b934ca495991b7852b855");
		expect("SHA-256 two-block vector", digestHex(sha256("abcdbcdecdefdefgefghfghighijhijkijkljklmklmnlmnomnopnopq")),
			"248d6a61d20638b8e5c026930c3e6039a33ce45964ff2167f6ecedd419db06c1");

		Request request;
		request.algorithm = "sha256";
		request.mode = "avalanche";
		request.message = "abc";
		Tracer avalanche;
		runSha256(request, avalanche);
		const int changed = std::stoi(avalanche.result("changedBits"));
		checks++;
		if (changed < 100 || changed > 156)
		{
			failures++;
			std::printf("FAIL  SHA-256 avalanche changed %d bits, expected 100-156\n", changed);
		}

		request.mode = "hash";
		request.rounds = "grouped";
		Tracer grouped;
		runSha256(request, grouped);
		const std::string digestStep = "Join H0-H7 into the 256-bit digest: " + grouped.result("digest") + ".";
		checks++;
		if (grouped.toJson("sha256").find(digestStep) == std::string::npos)
		{
			failures++;
			std::printf("FAIL  SHA-256 final playback step does not show the digest\n");
		}
		request.rounds = "every";
		Tracer everyRound;
		runSha256(request, everyRound);
		expect("SHA-256 every-round digest", everyRound.result("digest"), grouped.result("digest"));
		checks++;
		if (everyRound.stepCount() <= grouped.stepCount())
		{
			failures++;
			std::printf("FAIL  SHA-256 every-round mode did not show additional steps\n");
		}

		request.mode = "avalanche";
		request.message = std::string(119, 'a');
		request.rounds = "every";
		Tracer cappedAvalanche;
		runSha256(request, cappedAvalanche);
		checks++;
		if (cappedAvalanche.stepCount() > 400)
		{
			failures++;
			std::printf("FAIL  119-byte every-round avalanche has %zu steps, expected at most 400\n", cappedAvalanche.stepCount());
		}
		checks++;
		const std::string digestGrid = avalanche.toJson("sha256");
		if (digestGrid.find("{\"label\":\"Before\",\"x\":-1,") == std::string::npos
			|| digestGrid.find("{\"label\":\"After\",\"x\":-1,") == std::string::npos)
		{
			failures++;
			std::printf("FAIL  SHA-256 avalanche digest row labels are missing\n");
		}
	}

	void testPasswordHashing()
	{
		const std::string rfcKey(20, static_cast<char>(0x0b));
		expect("HMAC-SHA-256 RFC 4231 case 1", digestHex(hmacSha256(rfcKey, "Hi There")),
			"b0344c61d8db38535ca8afceaf0bf12b881dc200c9833da726e9376c2e32cff7");
		expect("HMAC-SHA-256 RFC 4231 case 2", digestHex(hmacSha256("Jefe", "what do ya want for nothing?")),
			"5bdcc146bf60754e6a042426089575c75a003f089d2739839dec58b964ec3843");
		const auto pbkdfVector = pbkdf2HmacSha256("passwd", "salt", 1, 64);
		expect("PBKDF2-HMAC-SHA-256 RFC vector prefix", hexBytes(pbkdfVector.data(), 16),
			"55ac046e56e3089fec1691c22544b605");

		Request request;
		request.algorithm = "password-hashing";
		request.message = "password";
		request.key = "password";
		request.account = "alice";
		request.iterations = 4;
		expect("password hashing default validates", validate(request), "");
		Tracer correct;
		runPasswordHashing(request, correct);
		expect("password hashing accepts matching login", correct.result("verified"), "true");
		expect("password hashing reports guess cost", correct.result("guessHmacs"), "4");
		checks++;
		if (correct.stepCount() < 15 || correct.stepCount() > 80)
		{
			failures++;
			std::printf("FAIL  password hashing default has %zu steps, expected 15-80\n", correct.stepCount());
		}
		const std::string correctJson = correct.toJson("password-hashing");
		checks++;
		if (correctJson.find("Alice | password | ") == std::string::npos
			|| correctJson.find("Bob | password | ") == std::string::npos)
		{
			failures++;
			std::printf("FAIL  password hashing table does not show two equal-password accounts\n");
		}
		checks++;
		if (correctJson.find("Account rows") != std::string::npos || correctJson.find(" | \"") != std::string::npos
			|| correctJson.find("Bob | password | not stored yet") == std::string::npos
			|| correctJson.find("not salted yet | not stored yet") == std::string::npos)
		{
			failures++;
			std::printf("FAIL  password hashing account table is not built row by row\n");
		}
		checks++;
		if (correctJson.find("Alice | leaked unsalted table: no match") == std::string::npos
			|| correctJson.find("It is the same hash as Alice's") == std::string::npos)
		{
			failures++;
			std::printf("FAIL  password hashing lookup or shared-password text is wrong\n");
		}
		Request unknownAccount = request;
		unknownAccount.account = "nobody";
		Tracer fallback;
		runPasswordHashing(unknownAccount, fallback);
		expect("password hashing falls back to the first account", fallback.result("account"), "alice");

		request.key = "wrong";
		Tracer denied;
		runPasswordHashing(request, denied);
		expect("password hashing denies wrong login", denied.result("verified"), "false");
		request.key = "password";
		request.iterations = 1;
		Tracer oneRound;
		runPasswordHashing(request, oneRound);
		expect("password hashing reports one guess iteration", oneRound.result("guessHmacs"), "1");
		request.iterations = 8;
		Tracer eightRounds;
		runPasswordHashing(request, eightRounds);
		expect("password hashing reports eight guess iterations", eightRounds.result("guessHmacs"), "8");
		checks++;
		if (eightRounds.stepCount() <= oneRound.stepCount())
		{
			failures++;
			std::printf("FAIL  password hashing iteration count did not add visible work\n");
		}
		request.iterations = 4;
		request.message = "\xD9\x83\xD9\x84\xD9\x85\xD8\xA9";
		request.key = request.message;
		expect("password hashing preserves UTF-8 input", validate(request), "");
	}

	void testRsa()
	{
		// The shared helpers.
		expect("modPow exponent 0 is 1", std::to_string(modPow(7, 0, 13)), "1");
		expect("modPow mod 1 is 0", std::to_string(modPow(7, 5, 1)), "0");
		expect("modPow textbook", std::to_string(modPow(65, 17, 3233)), "2790");
		const ExtendedGcd euclid = extendedGcd(17, 3120);
		expect("extended gcd", std::to_string(euclid.gcd) + " " + std::to_string(17 * euclid.x + 3120 * euclid.y), "1 1");
		expect("negative inverse is normalised", std::to_string(modInverse(17, 3120)), "2753");
		expect("no inverse when gcd is not 1", std::to_string(modInverse(6, 3120)), "-1");
		expect("primes", std::string(isPrime(2) ? "y" : "n") + (isPrime(61) ? "y" : "n") + (isPrime(1) ? "y" : "n") + (isPrime(91) ? "y" : "n")
			+ (isPrime(46337) ? "y" : "n"), "yynny");

		// The textbook example: p = 61, q = 53, e = 17, m = 65.
		Request request;
		request.algorithm = "rsa";
		request.mode = "number";
		request.primeP = "61";
		request.primeQ = "53";
		request.exponent = "17";
		request.message = "65";
		expect("RSA textbook validates", validate(request), "");
		Tracer textbook;
		runRsa(request, textbook);
		expect("RSA n", textbook.result("n"), "3233");
		expect("RSA phi", textbook.result("phi"), "3120");
		expect("RSA d", textbook.result("d"), "2753");
		expect("RSA c", textbook.result("c"), "2790");
		expect("RSA decrypts", textbook.result("decrypted"), "65");
		checks++;
		if (textbook.stepCount() < 15 || textbook.stepCount() > 80)
		{
			failures++;
			std::printf("FAIL  RSA textbook run has %zu steps, expected 15-80\n", textbook.stepCount());
		}
		const std::string json = textbook.toJson("rsa");
		checks++;
		if (json.find("\"layout\":\"numbers\"") == std::string::npos || json.find("teaching implementation") == std::string::npos)
		{
			failures++;
			std::printf("FAIL  RSA run misses the numbers layout or the teaching note\n");
		}

		// Automatic e: 65537 is too big for phi = 3120, so the first small one that fits (3 shares a factor, 5 too, 17 works).
		request.exponent = "auto";
		Tracer automatic;
		runRsa(request, automatic);
		expect("RSA automatic e", automatic.result("e"), "17");
		request.primeP = "46337";
		request.primeQ = "46327";
		request.message = "2146654000";
		expect("RSA largest primes validate", validate(request), "");
		Tracer big;
		runRsa(request, big);
		expect("RSA big e is 65537", big.result("e"), "65537");
		expect("RSA big round trip", big.result("decrypted"), "2146654000");
		checks++;
		if (big.stepCount() > 300)
		{
			failures++;
			std::printf("FAIL  RSA largest run has %zu steps, expected at most 300\n", big.stepCount());
		}

		// A word, letter by letter: the two Ls give the same ciphertext.
		request.primeP = "61";
		request.primeQ = "53";
		request.exponent = "17";
		request.mode = "word";
		request.message = "HELLO";
		expect("RSA word validates", validate(request), "");
		Tracer word;
		runRsa(request, word);
		expect("RSA word round trip", word.result("decrypted"), "HELLO");
		expect("RSA word mode names its leak state", word.toJson("rsa").find("Leaks a pattern") == std::string::npos ? "missing" : "named", "named");
		expect("RSA word codes", word.result("c"), std::to_string(modPow('H', 17, 3233)) + " " + std::to_string(modPow('E', 17, 3233)) + " "
			+ std::to_string(modPow('L', 17, 3233)) + " " + std::to_string(modPow('L', 17, 3233)) + " " + std::to_string(modPow('O', 17, 3233)));
		request.message = "\xD8\xB3\xD9\x84\xD8\xA7\xD9\x85"; // سلام: code points up to 1605, below n = 3233
		expect("RSA Arabic word validates", validate(request), "");
		Tracer arabic;
		runRsa(request, arabic);
		expect("RSA Arabic word round trip", arabic.result("decrypted"), request.message);

		// Every problem gets a friendly message.
		const auto problem = [&](const std::string& p, const std::string& q, const std::string& e, const std::string& mode, const std::string& m)
		{
			Request r;
			r.algorithm = "rsa";
			r.primeP = p; r.primeQ = q; r.exponent = e; r.mode = mode; r.message = m;
			return validate(r);
		};
		const auto fails = [&](const std::string& name, const std::string& message, const std::string& part)
		{
			checks++;
			if (message.find(part) == std::string::npos)
			{
				failures++;
				std::printf("FAIL  RSA %s: got \"%s\"\n", name.c_str(), message.c_str());
			}
		};
		fails("p not prime", problem("51", "53", "auto", "number", "65"), "not prime");
		fails("p = q", problem("61", "61", "auto", "number", "65"), "different");
		fails("p not a number", problem("6x", "53", "auto", "number", "65"), "whole number");
		fails("p empty", problem("", "53", "auto", "number", "65"), "whole number");
		fails("p too big", problem("46349", "53", "auto", "number", "65"), "46340");
		fails("m too big", problem("61", "53", "auto", "number", "3233"), "smaller than n");
		fails("m not a number", problem("61", "53", "auto", "number", "abc"), "whole number");
		fails("e not coprime", problem("61", "53", "3", "number", "65"), "factor");
		fails("e too big", problem("61", "53", "65537", "number", "65"), "smaller than");
		fails("tiny primes", problem("2", "3", "auto", "number", "1"), "too small");
		fails("word too long", problem("61", "53", "17", "word", "ABCDEFGHI"), "at most 8");
		fails("word empty", problem("61", "53", "17", "word", ""), "word");
		fails("letter code too big", problem("5", "7", "auto", "word", "A"), "bigger primes");
		fails("bad mode", problem("61", "53", "17", "other", "65"), "number or a word");
	}

	void testDiffieHellman()
	{
		expect("smallest factor", std::to_string(smallestFactor(91)) + " " + std::to_string(smallestFactor(23)), "7 0");
		expect("binary digits", binaryDigits(6) + " " + binaryDigits(0), "110 0");

		// The textbook example: p = 23, g = 5, a = 6, b = 15.
		Request request;
		request.algorithm = "diffie-hellman";
		request.mode = "exchange";
		request.primeP = "23";
		request.dhBase = "5";
		request.dhAlice = "6";
		request.dhBob = " 15 ";
		request.dhEve = "13";
		expect("DH textbook validates", validate(request), "");
		Tracer textbook;
		runDiffieHellman(request, textbook);
		expect("DH A and B", textbook.result("A") + " " + textbook.result("B"), "8 19");
		expect("DH shared key", textbook.result("keyAlice") + " " + textbook.result("keyBob"), "2 2");
		expect("DH generator", textbook.result("generator"), "true");
		const auto steps = [&](const std::string& name, const Tracer& tracer, std::size_t most)
		{
			checks++;
			if (tracer.stepCount() < 15 || tracer.stepCount() > most)
			{
				failures++;
				std::printf("FAIL  DH %s has %zu steps, expected 15-%zu\n", name.c_str(), tracer.stepCount(), most);
			}
		};
		steps("textbook run", textbook, 80);
		const std::string json = textbook.toJson("diffie-hellman");
		expect("DH layout and note", json.find("\"layout\":\"pipeline\"") != std::string::npos
			&& json.find("teaching implementation") != std::string::npos ? "ok" : "missing", "ok");

		// Eve in the middle shares one key with each side.
		request.mode = "mitm";
		expect("DH attack validates", validate(request), "");
		Tracer attack;
		runDiffieHellman(request, attack);
		expect("DH Eve's value", attack.result("E"), "21");
		expect("DH Eve has Alice's key", attack.result("eveWithAlice"), attack.result("keyAlice"));
		expect("DH Eve has Bob's key", attack.result("eveWithBob"), attack.result("keyBob"));
		expect("DH the two keys differ", attack.result("keyAlice") == attack.result("keyBob") ? "same" : "differ", "differ");
		steps("attack run", attack, 80);

		// The biggest prime and secrets, and a base that is not a generator.
		request.mode = "exchange";
		request.primeP = "46337";
		request.dhBase = "46336";
		request.dhAlice = "46335";
		request.dhBob = "46334";
		expect("DH largest values validate", validate(request), "");
		Tracer big;
		runDiffieHellman(request, big);
		expect("DH largest keys agree", big.result("keyAlice"), big.result("keyBob"));
		expect("DH weak base is reported", big.result("generator"), "false");
		steps("largest run", big, 100);

		const auto problem = [&](const std::string& p, const std::string& g, const std::string& a, const std::string& b,
			const std::string& e, const std::string& mode, const std::string& part)
		{
			Request r;
			r.algorithm = "diffie-hellman";
			r.primeP = p; r.dhBase = g; r.dhAlice = a; r.dhBob = b; r.dhEve = e; r.mode = mode;
			const std::string message = validate(r);
			expect("DH error: " + part, message.find(part) == std::string::npos ? message : part, part);
		};
		problem("21", "5", "6", "15", "", "exchange", "not prime");
		problem("3", "2", "2", "2", "", "exchange", "from 5 to 46340");
		problem("", "5", "6", "15", "", "exchange", "Type p");
		problem("46349", "5", "6", "15", "", "exchange", "Type p");
		problem("23", "1", "6", "15", "", "exchange", "Type g");
		problem("23", "23", "6", "15", "", "exchange", "Type g");
		problem("23", "5", "1", "15", "", "exchange", "Alice's secret");
		problem("23", "5", "22", "15", "", "exchange", "Alice's secret");
		problem("23", "5", "6", "x", "", "exchange", "Bob's secret");
		problem("23", "5", "6", "15", "", "mitm", "Eve's secret");
		problem("23", "5", "6", "15", "13", "other", "man-in-the-middle");
	}

	void testSignatures()
	{
		Request request;
		request.algorithm = "signatures";
		request.mode = "sign";
		request.primeP = "61";
		request.primeQ = "53";
		request.message = "Pay Bob 10 euros";
		request.message2 = "Pay Bob 90 euros";
		request.dhEve = "1234";
		const auto runOnce = [&]()
		{
			expect("signature request validates (" + request.mode + ")", validate(request), "");
			Tracer tracer;
			runSignatures(request, tracer);
			checks++;
			if (tracer.stepCount() < 15 || tracer.stepCount() > 90)
			{
				failures++;
				std::printf("FAIL  signatures %s has %zu steps, expected 15-90\n", request.mode.c_str(), tracer.stepCount());
			}
			return tracer;
		};
		const Tracer good = runOnce();
		expect("signature keys", good.result("n") + " " + good.result("e") + " " + good.result("d"), "3233 17 2753");
		expect("signature verifies", good.result("valid"), "true");
		expect("signature is h^d", good.result("signature"), std::to_string(modPow(std::stoull(good.result("h")), 2753, 3233)));
		expect("signature opens to h", good.result("openedHash"), good.result("h"));
		const std::string json = good.toJson("signatures");
		expect("signature layout and note", json.find("\"layout\":\"pipeline\"") != std::string::npos
			&& json.find("teaching implementation") != std::string::npos ? "ok" : "missing", "ok");

		request.mode = "tamper";
		const Tracer changed = runOnce();
		expect("changed message fails", changed.result("valid"), "false");
		expect("changed message keeps the signature", changed.result("signature"), good.result("signature"));
		request.message2 = request.message;
		expect("unchanged message still verifies", runOnce().result("valid"), "true");

		request.mode = "forge";
		expect("forged signature fails", runOnce().result("valid"), "false");
		request.dhEve = "2753";
		const Tracer lucky = runOnce();
		expect("guessing d itself verifies", lucky.result("valid"), "true");
		checks++;
		if (lucky.summary().find("her guess works like d") == std::string::npos)
		{
			failures++;
			std::printf("FAIL  a lucky forgery is not explained: %s\n", lucky.summary().c_str());
		}

		// The largest keys, and text outside A-Z.
		request.mode = "sign";
		request.primeP = "46337";
		request.primeQ = "46327";
		request.message = "\xD8\xB3\xD9\x84\xD8\xA7\xD9\x85 \xF0\x9F\x91\x8B";
		expect("largest keys verify", runOnce().result("valid"), "true");

		const auto problem = [&](const std::string& mode, const std::string& message, const std::string& message2, const std::string& guess,
			const std::string& p, const std::string& part)
		{
			Request r;
			r.algorithm = "signatures";
			r.mode = mode; r.message = message; r.message2 = message2; r.dhEve = guess; r.primeP = p; r.primeQ = "53";
			const std::string found = validate(r);
			expect("signature error: " + part, found.find(part) == std::string::npos ? found : part, part);
		};
		problem("other", "a", "b", "1", "61", "forge a signature");
		problem("sign", "", "", "", "61", "Type a message");
		problem("sign", std::string(33, 'a'), "", "", "61", "at most 32");
		problem("tamper", "a", "", "", "61", "Bob receives");
		problem("tamper", "a", std::string(33, 'a'), "", "61", "received message of at most 32");
		problem("forge", "a", "", "", "61", "guess for d");
		problem("forge", "a", "", "3233", "61", "n - 1 = 3232");
		problem("sign", "a", "", "", "60", "not prime");
		problem("sign", "a", "", "", "53", "different");
	}

	void testAes()
	{
		Request request;
		request.algorithm = "aes";
		request.rounds = "grouped";
		const auto runOnce = [&](const std::string& mode, const std::string& message, const std::string& key)
		{
			request.mode = mode;
			request.message = message;
			request.key = key;
			expect("AES request validates (" + mode + " " + message + ")", validate(request), "");
			Tracer tracer;
			runAes(request, tracer);
			return tracer;
		};
		// FIPS-197 appendix C.1 and appendix B.
		const std::string keyC = "000102030405060708090a0b0c0d0e0f", keyB = "2b7e151628aed2a6abf7158809cf4f3c";
		const Tracer c1 = runOnce("encrypt", "00112233445566778899aabbccddeeff", keyC);
		expect("AES FIPS-197 C.1", c1.result("output"), "69c4e0d86a7b0430d8cdb78070b4c55a");
		expect("AES FIPS-197 C.1 last round key", c1.result("lastRoundKey"), "13111d7fe3944a17f307a78b4d2b30c5");
		expect("AES FIPS-197 C.1 decrypts", runOnce("decrypt", "69c4e0d86a7b0430d8cdb78070b4c55a", keyC).result("output"), "00112233445566778899aabbccddeeff");
		const Tracer b = runOnce("encrypt", "32 43 f6 a8 88 5a 30 8d 31 31 98 a2 e0 37 07 34", keyB);
		expect("AES FIPS-197 B", b.result("output"), "3925841d02dc09fbdc118597196a0b32");
		expect("AES FIPS-197 B decrypts", runOnce("decrypt", "3925841D02DC09FBDC118597196A0B32", keyB).result("output"), "3243f6a8885a308d313198a2e0370734");

		// Text in, text back out; the untraced block functions agree with the traced run.
		const Tracer text = runOnce("encrypt", "Meet me at eight", "my secret key 16");
		const Tracer back = runOnce("decrypt", text.result("output"), "my secret key 16");
		expect("AES text round trip", back.result("text"), "Meet me at eight");
		std::array<std::uint8_t, 16> block{}, key{};
		const std::string plain = "Meet me at eight", secret = "my secret key 16";
		for (std::size_t i = 0; i < 16; i++) { block[i] = static_cast<std::uint8_t>(plain[i]); key[i] = static_cast<std::uint8_t>(secret[i]); }
		const auto sealed = aesEncryptBlock(block, key);
		std::ostringstream sealedHex;
		for (std::uint8_t byte : sealed) sealedHex << std::hex << std::setw(2) << std::setfill('0') << static_cast<int>(byte);
		expect("AES block function matches the trace", sealedHex.str(), text.result("output"));
		expect("AES block function decrypts", aesDecryptBlock(sealed, key) == block ? "yes" : "no", "yes");
		expect("AES wrong key gives no text", runOnce("decrypt", text.result("output"), "my secret key 17").result("text"), "");
		const std::string arabic = "\xD8\xB3\xD9\x84\xD8\xA7\xD9\x85\xD8\xB3\xD9\x84\xD8\xA7\xD9\x85"; // 8 letters, 16 bytes
		const std::string arabicSealed = runOnce("encrypt", arabic, keyC).result("output");
		expect("AES Arabic round trip", runOnce("decrypt", arabicSealed, keyC).result("text"), arabic);

		const auto steps = [&](const Tracer& tracer, std::size_t most, const std::string& name)
		{
			checks++;
			if (tracer.stepCount() < 40 || tracer.stepCount() > most)
			{
				failures++;
				std::printf("FAIL  AES %s has %zu steps, expected 40-%zu\n", name.c_str(), tracer.stepCount(), most);
			}
		};
		steps(c1, 60, "encrypt run");
		steps(back, 60, "decrypt run");
		request.rounds = "detail";
		steps(runOnce("encrypt", "Meet me at eight", "my secret key 16"), 80, "detailed run");
		expect("AES detail gives the same result", runOnce("decrypt", text.result("output"), "my secret key 16").result("text"), "Meet me at eight");
		request.rounds = "grouped";
		const std::string json = text.toJson("aes");
		expect("AES layout and note", json.find("\"layout\":\"grids\"") != std::string::npos
			&& json.find("teaching implementation") != std::string::npos ? "ok" : "missing", "ok");

		const auto problem = [&](const std::string& mode, const std::string& message, const std::string& secretKey, const std::string& part)
		{
			Request r;
			r.algorithm = "aes";
			r.mode = mode; r.rounds = "grouped"; r.message = message; r.key = secretKey;
			const std::string found = validate(r);
			expect("AES error: " + part, found.find(part) == std::string::npos ? found : part, part);
		};
		problem("other", plain, secret, "encrypt or decrypt");
		problem("encrypt", "", secret, "has 0 bytes");
		problem("encrypt", "short", secret, "has 5 bytes");
		problem("encrypt", "00112233445566778899aabbccddeef", secret, "32 hex digits");
		problem("encrypt", plain, "short", "The key must be 16 bytes");
		problem("encrypt", plain, "", "The key must be 16 bytes");
		problem("decrypt", plain, secret, "ciphertext as 32 hex digits");
	}

	void testMerkleTree()
	{
		const auto raw = [](const std::array<std::uint8_t, 32>& hash) { return std::string(hash.begin(), hash.end()); };
		const auto hexOf = [](const std::string& bytes)
		{
			std::ostringstream out;
			for (char c : bytes) out << std::hex << std::setw(2) << std::setfill('0') << static_cast<int>(static_cast<unsigned char>(c));
			return out.str();
		};
		Request request;
		request.algorithm = "merkle";
		request.mode = "prove";
		request.message = "a, b,c ,d";
		const auto runOnce = [&]()
		{
			expect("Merkle request validates (" + request.message + ")", validate(request), "");
			Tracer tracer;
			runMerkleTree(request, tracer);
			return tracer;
		};
		const std::string h1 = raw(sha256("a")), h2 = raw(sha256("b")), h3 = raw(sha256("c")), h4 = raw(sha256("d"));
		const std::string root = hexOf(raw(sha256(raw(sha256(h1 + h2)) + raw(sha256(h3 + h4)))));
		for (int item = 1; item <= 4; item++)
		{
			request.item = item;
			const Tracer tracer = runOnce();
			expect("Merkle root of 4 items", tracer.result("root"), root);
			expect("Merkle proof verifies", tracer.result("valid"), "true");
			expect("Merkle proof length", tracer.result("proofLength"), "2");
		}
		// Five items: the last hash pairs with itself on two levels.
		request.message = "a,b,c,d,e";
		const std::string h5 = raw(sha256("e")), top5 = raw(sha256(h5 + h5));
		const std::string left = raw(sha256(raw(sha256(h1 + h2)) + raw(sha256(h3 + h4))));
		for (int item = 1; item <= 5; item++)
		{
			request.item = item;
			const Tracer tracer = runOnce();
			expect("Merkle root of 5 items", tracer.result("root"), hexOf(raw(sha256(left + raw(sha256(top5 + top5))))));
			expect("Merkle proof with an odd count verifies", tracer.result("valid"), "true");
		}
		request.mode = "tamper";
		for (const char* list : { "a,b,c,d", "a,b,c,d,e", "a,b,c,d,e,f", "a,b,c,d,e,f,g", "a,b,c,d,e,f,g,h" })
		{
			request.message = list;
			for (int item = 1; item <= static_cast<int>(splitItems(list).size()); item++)
			{
				request.item = item;
				request.message2 = "x";
				const Tracer tracer = runOnce();
				expect("Merkle change alters the root", tracer.result("newRoot") == tracer.result("root") ? "same" : "changed", "changed");
				expect("Merkle old proof fails", tracer.result("valid"), "false");
			}
		}
		request.item = 1;
		request.message2 = "a";
		expect("Merkle same text keeps the proof", runOnce().result("valid"), "true");

		const auto problem = [&](const std::string& mode, const std::string& list, int item, const std::string& changed, const std::string& part)
		{
			Request r;
			r.algorithm = "merkle";
			r.mode = mode; r.message = list; r.item = item; r.message2 = changed;
			const std::string found = validate(r);
			expect("Merkle error: " + part, found.find(part) == std::string::npos ? found : part, part);
		};
		problem("other", "a,b,c,d", 1, "x", "prove an item");
		problem("prove", "a,b,c", 1, "x", "has 3");
		problem("prove", "", 1, "x", "has 1");
		problem("prove", "a,b,c,d,e,f,g,h,i", 1, "x", "has 9");
		problem("prove", "a,,c,d", 1, "x", "Item 2 is empty");
		problem("prove", "a,b,c,12345678901234567", 1, "x", "Item 4 is too long");
		problem("prove", "a,b,c,d", 5, "x", "from 1 to 4");
		problem("tamper", "a,b,c,d", 1, "", "new text");
		problem("tamper", "a,b,c,d", 1, "x,y", "without a comma");
	}

	void testKMeans()
	{
		Request request;
		request.algorithm = "kmeans";
		request.data = "blobs";
		request.seed = 1;
		const auto runOnce = [&]()
		{
			expect("k-means request validates", validate(request), "");
			Tracer tracer;
			runKMeans(request, tracer);
			std::istringstream totals(tracer.result("totals"));
			double last = 1e300, total = 0;
			bool falling = true;
			while (totals >> total) { if (total > last + 1e-9) falling = false; last = total; }
			expect("k-means total never goes up", falling ? "yes" : "no", "yes");
			expect("k-means settles", tracer.result("settled"), "true");
			checks++;
			if (tracer.stepCount() < 15 || tracer.stepCount() > 110)
			{
				failures++;
				std::printf("FAIL  k-means has %zu steps, expected 15-110\n", tracer.stepCount());
			}
			return tracer;
		};
		// Three clear groups of 8: k-means++ usually finds them, but it is still random.
		request.init = "plusplus";
		int found = 0;
		for (int seed = 1; seed <= 8; seed++)
		{
			request.seed = seed;
			if (runOnce().result("sizes") == "8 8 8") found++;
		}
		expect("k-means++ finds the three groups with at least 7 of 8 seeds", found >= 7 ? "yes" : std::to_string(found), "yes");
		request.seed = 1;
		const Tracer again = runOnce();
		expect("k-means same seed, same run", again.toJson("kmeans") == runOnce().toJson("kmeans") ? "same" : "different", "same");
		request.init = "random";
		int poor = 0;
		for (int seed = 1; seed <= 8; seed++)
		{
			request.seed = seed;
			const Tracer tracer = runOnce();
			if (std::stod(tracer.result("total")) > std::stod(tracer.result("otherTotal")) * 1.5) poor++;
		}
		expect("some random starts are poor", poor > 0 && poor < 8 ? "yes" : std::to_string(poor), "yes");
		for (const char* data : { "moons", "noise" })
		{
			request.data = data;
			for (request.clusters = 2; request.clusters <= 6; request.clusters++) for (request.seed = 1; request.seed <= 8; request.seed++) runOnce();
		}
		// Typed points: two pairs, so the centres are their middles.
		request.data = "custom";
		request.clusters = 2;
		request.seed = 1;
		request.init = "plusplus";
		request.points = " 10 10, 12 10 ,80 40,82 44,";
		const std::string centres = [&] { Tracer t; runKMeans(request, t); return t.result("centres"); }();
		expect("k-means centres are the means", centres == "11 10; 81 42" || centres == "81 42; 11 10" ? "yes" : centres, "yes");

		const auto problem = [&](const std::string& points, int clusters, const std::string& part)
		{
			Request r;
			r.algorithm = "kmeans";
			r.data = "custom"; r.points = points; r.clusters = clusters;
			const std::string found = validate(r);
			expect("k-means error: " + part, found.find(part) == std::string::npos ? found : part, part);
		};
		problem("", 3, "Click the plot");
		problem("1 2, 3", 2, "Could not read");
		problem("1 2 3, 4 5", 2, "Could not read");
		problem("nan 2, 4 5", 2, "Could not read");
		problem("1 2, 95 5", 2, "outside the plot");
		problem("1 2, 1 2, 1 2", 2, "different places");
		problem("1 2, 3 4", 7, "2 to 6 clusters");
		std::string lots;
		for (int i = 0; i < 41; i++) lots += std::to_string(i) + " 5,";
		problem(lots, 3, "at most 40 points");
	}

	void testPerceptron()
	{
		Request request;
		request.algorithm = "perceptron";
		request.mode = "perceptron";
		request.data = "separable";
		const auto runOnce = [&]()
		{
			expect("perceptron request validates", validate(request), "");
			Tracer tracer;
			runPerceptron(request, tracer);
			checks++;
			if (tracer.stepCount() < 10 || tracer.stepCount() > 90)
			{
				failures++;
				std::printf("FAIL  perceptron has %zu steps, expected 10-90\n", tracer.stepCount());
			}
			return tracer;
		};
		const Tracer line = runOnce();
		expect("perceptron separates the preset", line.result("separated"), "true");
		// The rule again, separately: the same number of corrections and the same weights.
		const double data[10][3] = { { 2.5, -3.5, -1 }, { -3, 2, -1 }, { -2, -0.5, -1 }, { 4.5, -2, 1 }, { 0.5, -1, -1 }, { 4.5, 1.5, 1 }, { -3, 0.5, -1 }, { 2, 1, 1 }, { 0.5, 1.5, 1 }, { 2.5, 2.5, 1 } };
		double w1 = 0, w2 = 0, b = 0;
		int updates = 0;
		for (int pass = 0; pass < 20; pass++) for (const auto& p : data) if ((w1 * p[0] + w2 * p[1] + b) * p[2] <= 0) { w1 += p[2] * p[0]; w2 += p[2] * p[1]; b += p[2]; updates++; }
		expect("perceptron corrections", line.result("updates"), std::to_string(updates));
		expect("perceptron weights", std::fabs(std::stod(line.result("w1")) - w1) + std::fabs(std::stod(line.result("w2")) - w2) + std::fabs(std::stod(line.result("b")) - b) < 1e-3 ? "same" : "different", "same");
		request.data = "xor";
		const Tracer corners = runOnce();
		expect("perceptron cannot do XOR", corners.result("separated"), "false");
		checks++;
		if (corners.summary().find("No straight line") == std::string::npos) { failures++; std::printf("FAIL  XOR is not explained: %s\n", corners.summary().c_str()); }
		request.data = "custom";
		request.points = "1 2 +, 3 1+ , 2 3 +, -2 1 -, -1 -2 -,";
		expect("perceptron typed points", runOnce().result("separated"), "true");

		request.mode = "descent";
		for (const auto& [rate, outcome] : std::vector<std::pair<std::string, std::string>>{ { "good", "converged" }, { "small", "slow" }, { "large", "diverged" } })
		{
			request.rate = rate;
			const Tracer walk = runOnce();
			expect("gradient descent with the " + rate + " rate", walk.result("outcome"), outcome);
			expect("least-squares slope", walk.result("best"), "1.99");
			if (rate == "good") expect("gradient descent is within 0.001", std::fabs(std::stod(walk.result("w")) - 1.99) < 1e-3 ? "yes" : walk.result("w"), "yes");
		}

		const auto problem = [&](const std::string& mode, const std::string& points, const std::string& rate, const std::string& part)
		{
			Request r;
			r.algorithm = "perceptron";
			r.mode = mode; r.data = "custom"; r.points = points; r.rate = rate;
			const std::string found = validate(r);
			expect("perceptron error: " + part, found.find(part) == std::string::npos ? found : part, part);
		};
		problem("other", "", "", "Choose the perceptron");
		problem("descent", "", "huge", "learning rate");
		problem("perceptron", "", "", "at least one + point");
		problem("perceptron", "1 2 +, 2 3 +", "", "at least one + point");
		problem("perceptron", "1 2, 2 3 -", "", "Could not read");
		problem("perceptron", "1 +, 2 3 -", "", "Could not read");
		problem("perceptron", "1 2 3 +, 2 3 -", "", "Could not read");
		problem("perceptron", "1 9 +, 2 3 -", "", "outside the plot");
		problem("perceptron", "1 1 +,1 1 +,1 1 +,1 1 +,1 1 +,1 1 +,1 1 +,1 1 +,1 1 +,1 1 +,1 1 +,1 1 +,1 1 -", "", "at most 12");
	}

	void testMinimax()
	{
		Request request;
		request.algorithm = "minimax";
		const auto runOnce = [&](const std::string& mode, const std::string& board, const std::string& turn)
		{
			request.mode = mode;
			request.data = board.size() > 5 ? "custom" : board;
			request.board = board;
			request.turn = turn;
			expect("minimax request validates (" + board + ")", validate(request), "");
			Tracer tracer;
			runMinimax(request, tracer);
			return tracer;
		};
		const Tracer win = runOnce("minimax", "win", "X");
		expect("minimax finds the only winning move", win.result("move") + " " + win.result("value"), "5 1");
		expect("minimax looks at every position", win.result("visited"), win.result("positions"));
		expect("forced draw scores 0", runOnce("minimax", "draw", "X").result("value"), "0");
		expect("lost position scores -1", runOnce("minimax", "lost", "X").result("value"), "-1");
		// An immediate win is taken, for X and for O.
		expect("X takes the win", runOnce("minimax", "XX. OO. .O.", "X").result("move"), "3");
		expect("O takes the win", runOnce("minimax", "XX. OO. X..", "O").result("move") + " " + runOnce("minimax", "XX. OO. X..", "O").result("value"), "6 -1");

		// Every position with 1 to 4 free squares: alpha-beta agrees with minimax and never looks at more.
		int positions = 0, differ = 0, more = 0, fewer = 0, longest = 0;
		for (int code = 0; code < 19683; code++)
		{
			std::string board;
			for (int i = 0, rest = code; i < 9; i++, rest /= 3) board += ".XO"[rest % 3];
			if (code % 7) continue; // a sample keeps the test quick
			for (const char* turn : { "X", "O" })
			{
				request.data = "custom";
				request.board = board;
				request.turn = turn;
				request.mode = "minimax";
				if (!validate(request).empty()) continue;
				positions++;
				Tracer plain, pruned;
				runMinimax(request, plain);
				request.mode = "alphabeta";
				runMinimax(request, pruned);
				if (plain.result("move") != pruned.result("move") || plain.result("value") != pruned.result("value")) differ++;
				if (std::stoi(pruned.result("visited")) > std::stoi(plain.result("visited"))) more++;
				if (std::stoi(pruned.result("visited")) < std::stoi(plain.result("visited"))) fewer++;
				longest = std::max(longest, static_cast<int>(plain.stepCount()));
			}
		}
		expect("alpha-beta and minimax agree", positions > 200 && differ == 0 && more == 0 && fewer > positions / 2 ? "yes"
			: std::to_string(positions) + " " + std::to_string(differ) + " " + std::to_string(more) + " " + std::to_string(fewer), "yes");
		expect("minimax runs stay short", longest <= 130 ? "yes" : std::to_string(longest), "yes");
		const Tracer pruned = runOnce("alphabeta", "win", "X");
		expect("alpha-beta saves work on the default position", std::stoi(pruned.result("visited")) < std::stoi(win.result("visited")) ? "yes" : "no", "yes");

		const auto problem = [&](const std::string& board, const std::string& turn, const std::string& part)
		{
			Request r;
			r.algorithm = "minimax";
			r.mode = "minimax"; r.data = "custom"; r.board = board; r.turn = turn;
			const std::string found = validate(r);
			expect("minimax error: " + part, found.find(part) == std::string::npos ? found : part, part);
		};
		problem("", "X", "nine squares");
		problem("XO. .X. O.Z", "X", "nine squares");
		problem("XXX OO. ...", "O", "already won");
		problem("XOX XOO OXX", "O", "The board is full");
		problem("XO. .X. O..", "X", "5 free");
		problem("XXX XX. O..", "X", "as many marks");
		problem("XO. .X. O.O", "Z", "whose turn");
	}

	void testNeuralNetwork()
	{
		// Backpropagation against finite differences, for every weight and shift.
		double worst = 0;
		for (int seed = 1; seed <= 5; seed++)
		{
			const SmallNetwork network(3, seed);
			const SmallNetwork::Input x{ 0.7, -1.3 };
			const double wanted = 1, h = 1e-5;
			const SmallNetwork::Pass p = network.pass(x, wanted);
			const auto slope = [&](double SmallNetwork::* shift, std::vector<double> SmallNetwork::* list, std::size_t i, int input)
			{
				SmallNetwork up = network, down = network;
				double& a = shift ? up.*shift : input >= 0 ? up.in[i][static_cast<std::size_t>(input)] : (up.*list)[i];
				double& b = shift ? down.*shift : input >= 0 ? down.in[i][static_cast<std::size_t>(input)] : (down.*list)[i];
				a += h;
				b -= h;
				return (up.pass(x, wanted).loss - down.pass(x, wanted).loss) / (2 * h);
			};
			const auto compare = [&](double gradient, double estimate) { worst = std::max(worst, std::fabs(gradient - estimate)); };
			compare(p.outputDelta, slope(&SmallNetwork::outShift, nullptr, 0, -1));
			for (std::size_t i = 0; i < 3; i++)
			{
				compare(p.outputDelta * p.hidden[i], slope(nullptr, &SmallNetwork::out, i, -1));
				compare(p.hiddenDelta[i], slope(nullptr, &SmallNetwork::hiddenShift, i, -1));
				for (int k = 0; k < 2; k++) compare(p.hiddenDelta[i] * x[static_cast<std::size_t>(k)], slope(nullptr, nullptr, i, k));
			}
		}
		expect("backpropagation matches finite differences", worst < 1e-6 ? "yes" : std::to_string(worst), "yes");

		Request request;
		request.algorithm = "network";
		request.data = "xor";
		request.rate = "2";
		request.seed = 1;
		request.item = 3;
		const auto runOnce = [&]()
		{
			expect("network request validates", validate(request), "");
			Tracer tracer;
			runNeuralNetwork(request, tracer);
			checks++;
			if (tracer.stepCount() < 20 || tracer.stepCount() > 45)
			{
				failures++;
				std::printf("FAIL  network has %zu steps, expected 20-45\n", tracer.stepCount());
			}
			expect("one update lowers the loss", std::stod(tracer.result("secondLoss")) < std::stod(tracer.result("firstLoss")) ? "yes" : "no", "yes");
			return tracer;
		};
		const Tracer learned = runOnce();
		// The loss curve has its own axes: "0,<rounds>,0,<loss>|...".
		expect("the loss plot has axes", learned.toJson("network").find("\"0," + learned.result("epochs") + ",0,") != std::string::npos ? "yes" : "no", "yes");
		expect("the default network learns XOR", learned.result("learned") + " " + learned.result("right"), "true 4");
		expect("same seed, same training", learned.toJson("network") == runOnce().toJson("network") ? "same" : "different", "same");
		int good = 0, runs = 0;
		for (const char* task : { "xor", "and", "or" })
		{
			for (request.clusters = 2; request.clusters <= 4; request.clusters++)
			{
				for (request.seed = 1; request.seed <= 8; request.seed++)
				{
					request.data = task;
					request.item = request.seed % 4 + 1;
					const Tracer tracer = runOnce();
					if (std::string(task) != "xor") expect("AND and OR are always learned", tracer.result("right"), "4");
					else { runs++; good += tracer.result("learned") == "true"; }
				}
			}
		}
		expect("most XOR runs succeed", good * 10 >= runs * 7 ? "yes" : std::to_string(good) + " of " + std::to_string(runs), "yes");
		const auto problem = [&](const std::string& data, int units, const std::string& rate, int item, const std::string& part)
		{
			Request r;
			r.algorithm = "network";
			r.data = data; r.clusters = units; r.rate = rate; r.item = item;
			const std::string found = validate(r);
			expect("network error: " + part, found.find(part) == std::string::npos ? found : part, part);
		};
		problem("nand", 3, "1", 1, "should learn");
		problem("xor", 5, "1", 1, "2 to 4 hidden units");
		problem("xor", 3, "9", 1, "learning rate");
		problem("xor", 3, "1", 5, "four examples");
	}

	void testQLearning()
	{
		Request request;
		request.algorithm = "qlearning";
		const auto runOnce = [&]()
		{
			expect("Q-learning request validates (" + request.data + ")", validate(request), "");
			Tracer tracer;
			runQLearning(request, tracer);
			checks++;
			if (tracer.stepCount() < 12 || tracer.stepCount() > 70)
			{
				failures++;
				std::printf("FAIL  Q-learning has %zu steps, expected 12-70\n", tracer.stepCount());
			}
			return tracer;
		};
		// A corridor: straight to the goal, and the last move is worth about the goal's reward.
		request.data = "custom";
		request.map = "S..G #### #### ####";
		request.seed = 1;
		const Tracer corridor = runOnce();
		expect("Q-learning walks the corridor", corridor.result("route"), "a1 \xE2\x86\x92 b1 \xE2\x86\x92 c1 \xE2\x86\x92 d1");
		expect("the move into the goal is worth its reward", std::fabs(std::stod(corridor.result("goalMove")) - 10) < 0.01 ? "yes" : corridor.result("goalMove"), "yes");
		// From the start: -1 + 0.9 (-1 + 0.9 * 10) = 6.2.
		expect("the start is worth the discounted rewards", std::fabs(std::stod(corridor.result("startValue")) - 6.2) < 0.05 ? "yes" : corridor.result("startValue"), "yes");
		expect("Q-learning same seed, same run", corridor.toJson("qlearning") == runOnce().toJson("qlearning") ? "same" : "different", "same");
		int solved = 0, runs = 0;
		for (const char* world : { "room", "cliff", "maze" })
		{
			request.data = world;
			for (request.seed = 1; request.seed <= 8; request.seed++)
			{
				const Tracer tracer = runOnce();
				runs++;
				if (tracer.result("solved") == "true")
				{
					solved++;
					expect("no walk beats the shortest", std::stoi(tracer.result("moves")) >= std::stoi(tracer.result("shortest")) ? "yes" : "no", "yes");
				}
			}
		}
		expect("the presets are learned with every seed", std::to_string(solved), std::to_string(runs));

		const auto problem = [&](const std::string& map, double alpha, const std::string& part)
		{
			Request r;
			r.algorithm = "qlearning";
			r.data = "custom"; r.map = map; r.alpha = alpha;
			const std::string found = validate(r);
			expect("Q-learning error: " + part, found.find(part) == std::string::npos ? found : part, part);
		};
		problem("", 0.5, "4 to 6 rows");
		problem("S..G .... ....", 0.5, "there are 3");
		problem("S..G .... ... ....", 0.5, "same length");
		problem("S..G ..x. .... ....", 0.5, "Use only S");
		problem("S... .... .... ....", 0.5, "one goal G");
		problem("SS.G .... .... ....", 0.5, "one start S");
		problem("S#.G ##.. .... ....", 0.5, "cannot be reached");
		problem("S..G .... .... ....", 0, "learning rate");
	}

	void testDecisionTree()
	{
		Request request;
		request.algorithm = "dtree";
		const auto runOnce = [&](const std::string& data, const std::string& table, const std::string& example)
		{
			request.data = data;
			request.table = table;
			request.example = example;
			expect("decision tree request validates (" + data + ")", validate(request), "");
			Tracer tracer;
			runDecisionTree(request, tracer);
			return tracer;
		};
		// The textbook table: Outlook first (0.2467 bits), then Humidity for Sunny and Wind for Rain.
		const Tracer tennis = runOnce("tennis", "", "");
		expect("tennis root", tennis.result("root"), "Outlook");
		expect("tennis gains", tennis.result("gains"), "0.2467 0.0292 0.1518 0.0481");
		expect("tennis questions", tennis.result("questions"), "Outlook; Sunny: Humidity; Rain: Wind");
		expect("tennis example is No", tennis.result("prediction") + " " + tennis.result("route"), "No Outlook = Sunny \xE2\x86\x92 Humidity = High");
		expect("tennis tree fits its rows", tennis.result("right") + " " + tennis.result("leaves"), "14 5");
		checks++;
		if (tennis.stepCount() < 15 || tennis.stepCount() > 60)
		{
			failures++;
			std::printf("FAIL  decision tree has %zu steps, expected 15-60\n", tennis.stepCount());
		}
		expect("tennis typed example", runOnce("tennis", "", " Rain, Hot ,High,Weak").result("prediction"), "Yes");
		const Tracer strange = runOnce("tennis", "", "Snow, Hot, High, Weak");
		expect("an answer never seen falls back", strange.result("unknown") + " " + strange.result("prediction"), "true Yes");
		expect("animals", runOnce("animals", "", "scales, no, yes").result("prediction"), "fish");
		// Rows that contradict each other end in the most common result; one result needs no question.
		const Tracer mixed = runOnce("custom", "A, R; x, 1; x, 1; x, 2", "x");
		expect("contradictions take the most common result", mixed.result("prediction") + " " + mixed.result("right") + " " + mixed.result("root"), "1 2 ");
		expect("one result needs no question", runOnce("custom", "A, R; x, 1; y, 1", "y").result("leaves"), "1");
		// XOR: no column helps alone, so the learner stops at once. That is a known limit of the method.
		expect("XOR gives no gain", runOnce("custom", "A, B, R; 0, 0, n; 0, 1, y; 1, 0, y; 1, 1, n", "0, 1").result("leaves"), "1");

		const auto problem = [&](const std::string& table, const std::string& example, const std::string& part)
		{
			Request r;
			r.algorithm = "dtree";
			r.data = "custom"; r.table = table; r.example = example;
			const std::string found = validate(r);
			expect("decision tree error: " + part, found.find(part) == std::string::npos ? found : part, part);
		};
		problem("", "", "Type a table");
		problem("A, B, C, D, E, F, R; 1,1,1,1,1,1,1; 1,1,1,1,1,1,1", "", "at most 5 columns");
		problem("A, ; 1, 2; 1, 3", "", "Column 2 has no name");
		problem("A, R; x, 1", "", "there are 1");
		problem("A, R; x, 1; y", "", "Row 2 has 1 values");
		problem("A, R; x, 1; , 2", "", "empty value");
		problem("A, R; averyverylongone, 1; y, 2", "", "too long");
		problem("A, R; 1, 1; 2, 1; 3, 1; 4, 1; 5, 2", "", "too many different values");
		problem("A, B, R; x, y, 1; y, y, 2", "x", "needs 2 values");
	}

	void testHmac()
	{
		Request request;
		request.algorithm = "hmac";
		request.mode = "tag";
		request.key = "Jefe";
		request.message = "what do ya want for nothing?";
		expect("HMAC default validates", validate(request), "");
		Tracer tag;
		runHmac(request, tag);
		expect("HMAC traced tag is RFC 4231 case 2", tag.result("tag"),
			"5bdcc146bf60754e6a042426089575c75a003f089d2739839dec58b964ec3843");
		expect("HMAC short key is not hashed", tag.result("keyHashed"), "false");
		checks++;
		if (tag.stepCount() < 15 || tag.stepCount() > 80)
		{
			failures++;
			std::printf("FAIL  HMAC tag run has %zu steps, expected 15-80\n", tag.stepCount());
		}
		const std::string tagJson = tag.toJson("hmac");
		checks++;
		if (tagJson.find("\"layout\":\"strip\"") == std::string::npos
			|| tagJson.find("Why not SHA-256(key || message)?") == std::string::npos
			|| tagJson.find("teaching implementation") == std::string::npos)
		{
			failures++;
			std::printf("FAIL  HMAC run misses the strip layout, the length-extension panel or the teaching note\n");
		}

		// RFC 4231 case 6: a 131-byte key is hashed first. Here, a printable 80-byte key must match the untraced code.
		request.key = std::string(80, 'k');
		Tracer longKey;
		runHmac(request, longKey);
		expect("HMAC long key is hashed", longKey.result("keyHashed"), "true");
		expect("HMAC long key matches untraced HMAC", longKey.result("tag"),
			digestHex(hmacSha256(std::string(80, 'k'), request.message)));
		request.key = std::string(64, 'k');
		Tracer exactKey;
		runHmac(request, exactKey);
		expect("HMAC 64-byte key is not hashed", exactKey.result("keyHashed"), "false");
		expect("HMAC 64-byte key matches untraced HMAC", exactKey.result("tag"),
			digestHex(hmacSha256(std::string(64, 'k'), request.message)));

		request.key = "Jefe";
		request.mode = "verify";
		request.key2 = "Jefe";
		request.message2 = request.message;
		expect("HMAC verify validates", validate(request), "");
		Tracer same;
		runHmac(request, same);
		expect("HMAC verify accepts the same message and key", same.result("verified"), "true");
		expect("HMAC verify counts no differing bytes", same.result("differentBytes"), "0");
		request.message2 = "what do ya want for nothing!";
		Tracer changed;
		runHmac(request, changed);
		expect("HMAC verify rejects a changed message", changed.result("verified"), "false");
		request.message2 = request.message;
		request.key2 = "Jeff";
		Tracer wrongKey;
		runHmac(request, wrongKey);
		expect("HMAC verify rejects a wrong key", wrongKey.result("verified"), "false");
		checks++;
		if (wrongKey.toJson("hmac").find("The receiver's key is not the sender's key.") == std::string::npos)
		{
			failures++;
			std::printf("FAIL  HMAC verify does not explain a wrong key\n");
		}

		request.key2 = "";
		expect("HMAC verify needs a receiver key", validate(request).empty() ? "ok" : "error", "error");
		request.key2 = "Jefe";
		request.message = std::string(101, 'a');
		expect("HMAC rejects a long message", validate(request).empty() ? "ok" : "error", "error");
		request.message = "tab\there";
		expect("HMAC rejects control characters", validate(request).empty() ? "ok" : "error", "error");
		request.message = "\xD9\x83\xD9\x84\xD9\x85\xD8\xA9";
		request.message2 = request.message;
		expect("HMAC accepts UTF-8 text", validate(request), "");
		Tracer arabic;
		runHmac(request, arabic);
		expect("HMAC verifies UTF-8 text", arabic.result("verified"), "true");
	}

	//! Complete graph on points of a line, weight = distance.
	Graph lineCities(const std::vector<double>& positions)
	{
		std::vector<E> edges;
		const int n = static_cast<int>(positions.size());
		for (int a = 0; a < n; a++)
		{
			for (int b = a + 1; b < n; b++) edges.push_back({ a, b, std::fabs(positions[a] - positions[b]) });
		}
		std::vector<std::pair<double, double>> points;
		for (const double p : positions) points.push_back({ p * 100 + 400, 200 });
		return makeGraph(n, false, edges, points);
	}

	void testTravellingSalesman()
	{
		// Cities at 0, 1, -2 and 4. Any optimal tour sweeps out and back: 2 * (4 - -2) = 12.
		// Nearest neighbour from A goes to B, then (tie at 3) to C, then D: 1 + 3 + 6 + 4 = 14.
		const Graph line = lineCities({ 0, 1, -2, 4 });
		const auto tsp = [](const Graph& g, const std::string& method)
		{
			Request request;
			request.algorithm = "tsp";
			request.graph = g;
			request.source = 0;
			request.method = method;
			expect("tsp validates (" + method + ")", validate(request), "");
			Tracer tracer;
			runTravellingSalesman(request, tracer);
			return tracer;
		};
		expect("tsp exact", tsp(line, "exact").result("cost"), "12");
		Tracer nearest = tsp(line, "nearest");
		expect("tsp nearest neighbour", nearest.result("cost"), "14");
		expect("tsp nearest not optimal", nearest.result("optimal"), "false");
		expect("tsp nearest knows the optimum", nearest.result("optimalCost"), "12");
		Tracer twoOpt = tsp(line, "2opt");
		expect("tsp 2-opt repairs it", twoOpt.result("cost"), "12");
		expect("tsp 2-opt swaps", twoOpt.result("swaps"), "1");

		// A square with both diagonals: the perimeter (4) beats any tour using a diagonal.
		const Graph square = makeGraph(4, false, { {0,1,1}, {1,2,1}, {2,3,1}, {3,0,1}, {0,2,1.5}, {1,3,1.5} });
		expect("tsp square", tsp(square, "exact").result("cost"), "4");

		// A star has no tour at all.
		const Graph star = makeGraph(4, false, { {0,1,1}, {0,2,1}, {0,3,1} });
		expect("tsp star exact", tsp(star, "exact").result("found"), "false");
		expect("tsp star nearest", tsp(star, "nearest").result("found"), "false");

		// Missing roads: tours may only use drawn edges. The only tour here is A-B-C-D-E-A (13).
		const Graph sparse = makeGraph(5, false, { {0,1,1}, {1,2,1}, {2,3,5}, {0,4,3}, {3,4,3}, {1,3,9} });
		expect("tsp sparse exact", tsp(sparse, "exact").result("cost"), "13");
		expect("tsp sparse nearest", tsp(sparse, "nearest").result("cost"), "13");

		// Nearest neighbour can paint itself into a corner: from A it takes the cheap road to B,
		// then C, and C's only other road leads back to A. Branch and bound finds A-C-B-D-A.
		const Graph corner = makeGraph(4, false, { {0,1,1}, {1,2,1}, {0,2,5}, {1,3,4}, {0,3,4} });
		expect("tsp corner nearest stuck", tsp(corner, "nearest").result("found"), "false");
		expect("tsp corner exact", tsp(corner, "exact").result("cost"), "14");

		// A 10-city instance runs to completion even though only part of it is animated.
		std::vector<double> ten;
		for (int i = 0; i < 10; i++) ten.push_back((i * 7) % 10);
		Tracer big = tsp(lineCities(ten), "exact");
		expect("tsp 10 cities", big.result("cost"), "18");

		// Every city has a free road to city A, so "cheapest road out" is 0 everywhere and the lower
		// bound is just the cost so far: it prunes very little and the search is long, mostly past
		// the step limit. It must still finish, find the optimum and report the skipped steps.
		// A tour uses exactly two free roads (into and out of A), so the optimum is the cheapest
		// path through B..J using roads of weight 10 + (a * b) % 7: 88 (checked by brute force).
		std::vector<E> weak;
		for (int a = 0; a < 10; a++)
		{
			for (int b = a + 1; b < 10; b++) weak.push_back({ a, b, a == 0 ? 0.0 : 10.0 + (a * b) % 7 });
		}
		Tracer flat = tsp(makeGraph(10, false, weak), "exact");
		expect("tsp weak bound", flat.result("cost"), "88");
		checks++;
		if (flat.stepCount() > 3002 || flat.skippedSteps() == 0)
		{
			failures++;
			std::printf("FAIL  tsp step limit: %zu steps kept, %zu skipped\n", flat.stepCount(), flat.skippedSteps());
		}

		const auto isError = [](const std::string& result) { return result.rfind("{\"error\"", 0) == 0 ? "error" : "ok"; };
		expect("tsp rejects directed", isError(runFromText("algorithm tsp\ndirected 1\nsource 0\nnode 0 0 A\nnode 1 0 B\nnode 2 0 C\n")), "error");
		expect("tsp needs three cities", isError(runFromText("algorithm tsp\nsource 0\nnode 0 0 A\nnode 1 0 B\nedge 0 1 1\n")), "error");
	}

	void testRequests()
	{
		const std::string text =
			"algorithm dijkstra\ndirected 0\nsource 0\ntarget 2\n"
			"node 0 0 A\nnode 100 0 B\nnode 200 0 C\n"
			"edge 0 1 2\nedge 1 2 3\n";
		const std::string json = runFromText(text);
		checks++;
		if (json.find("\"cost\":\"5\"") == std::string::npos)
		{
			failures++;
			std::printf("FAIL  text request did not produce cost 5\n");
		}

		const auto isError = [](const std::string& result) { return result.rfind("{\"error\"", 0) == 0 ? "error" : "ok"; };
		expect("unknown algorithm", isError(runFromText("algorithm nope\nnode 0 0 A\n")), "error");
		expect("missing source", isError(runFromText("algorithm bfs\nnode 0 0 A\n")), "error");
		expect("bad edge", isError(runFromText("algorithm cycle\nnode 0 0 A\nedge 0 7\n")), "error");
		expect("negative weight", isError(runFromText("algorithm dijkstra\nsource 0\nnode 0 0 A\nnode 1 1 B\nedge 0 1 -2\n")), "error");
		expect("same source and sink", isError(runFromText("algorithm maxflow\nsource 0\ntarget 0\nnode 0 0 A\n")), "error");
		expect("garbage", isError(runFromText("hello world\n")), "error");
		expect("bad edge weight", isError(runFromText("algorithm maxflow\nsource 0\ntarget 1\nnode 0 0 A\nnode 1 1 B\nedge 0 1 abc\n")), "error");
		expect("missing weight defaults to 1", isError(runFromText("algorithm maxflow\nsource 0\ntarget 1\nnode 0 0 A\nnode 1 1 B\nedge 0 1   \n")), "ok");

		// The largest graph the core accepts, shaped to make every recursive search go 200 deep,
		// sent as text the way the browser sends it.
		std::string chain = "directed 1\nsource 0\ntarget 199\n";
		for (int i = 0; i < 200; i++) chain += "node " + std::to_string(i) + " 0 Vertex" + std::to_string(i) + "\n";
		for (int i = 0; i < 199; i++) chain += "edge " + std::to_string(i) + " " + std::to_string(i + 1) + " 1\n";
		chain += "edge 199 0 1\n";
		for (const std::string algorithm : { "dfs", "cycle", "maxflow", "vdp" })
		{
			const std::string extra = algorithm == "maxflow" || algorithm == "vdp" ? "strategy dfs\n" : "";
			expect("200-vertex chain (" + algorithm + ")", isError(runFromText("algorithm " + algorithm + "\n" + extra + chain)), "ok");
		}
		expect("catalog size", std::to_string(catalog().size()), "47");
		const std::string menu = catalogJson();
		const auto inTrack = [&](const std::string& track)
		{
			int count = 0;
			for (std::size_t at = 0; (at = menu.find("\"track\":\"" + track + "\"", at)) != std::string::npos; at++) count++;
			return std::to_string(count);
		};
		expect("algorithms in each track", inTrack("foundations") + " " + inTrack("graphs") + " " + inTrack("security") + " " + inTrack("ai"), "20 10 11 6");
		Request emptyHash;
		emptyHash.algorithm = "sha256";
		emptyHash.mode = "hash";
		expect("SHA-256 empty input accepted", validate(emptyHash), "");
		emptyHash.mode = "avalanche";
		expect("SHA-256 empty avalanche input rejected", isError(runFromText("algorithm sha256\nmode avalanche\nmessage \n")), "error");
		const std::string tooLong = runFromText("algorithm sha256\nmode hash\nmessage " + std::string(120, 'a') + "\n");
		expect("SHA-256 cap rejects 120 bytes", isError(tooLong), "error");
		checks++;
		if (tooLong.find("119 UTF-8 bytes") == std::string::npos)
		{
			failures++;
			std::printf("FAIL  SHA-256 over-limit input did not report the 119-byte cap\n");
		}
		const std::string maxLength = runFromText("algorithm sha256\nmode hash\nmessage " + std::string(119, 'a') + "\n");
		expect("SHA-256 accepts 119 bytes", isError(maxLength), "ok");
		checks++;
		if (maxLength.find("\"digest\":\"") == std::string::npos)
		{
			failures++;
			std::printf("FAIL  SHA-256 119-byte input produced no digest\n");
		}

		Request passwordHash;
		passwordHash.algorithm = "password-hashing";
		passwordHash.message = "password";
		passwordHash.key = "password";
		expect("password hashing valid input", validate(passwordHash), "");
		passwordHash.message.clear();
		expect("password hashing rejects empty password", validate(passwordHash), "Type a shared password first.");
		passwordHash.message = std::string(33, 'a');
		expect("password hashing rejects oversized password", validate(passwordHash), "Use passwords of at most 32 UTF-8 bytes.");
		passwordHash.message = std::string("bad\x01" "input");
		expect("password hashing rejects control characters", validate(passwordHash), "Passwords cannot contain control characters.");
		passwordHash.message = "password";
		passwordHash.account = "nobody";
		expect("password hashing rejects unknown account", validate(passwordHash), "Choose Alice, Bob, Carol, or Dana for the login check.");
		passwordHash.account = "alice";
		passwordHash.iterations = 3;
		expect("password hashing rejects unsupported iterations", validate(passwordHash), "Choose 1, 2, 4, or 8 PBKDF2 iterations.");
	}
}

int main()
{
	testTraversal();
	testCycles();
	testFirstSteps();
	testDataStructures();
	testSorting();
	testNumbersAndLearning();
	testFoundations();
	testShortestPaths();
	testMaxFlow();
	testVertexDisjointPaths();
	testEightQueens();
	testCiphers();
	testXor();
	testSha256();
	testPasswordHashing();
	testHmac();
	testRsa();
	testDiffieHellman();
	testSignatures();
	testAes();
	testDecisionTree();
	testQLearning();
	testNeuralNetwork();
	testMinimax();
	testPerceptron();
	testKMeans();
	testMerkleTree();
	testTravellingSalesman();
	testRequests();
	std::printf("%d checks, %d failed\n", checks, failures);
	return failures == 0 ? 0 : 1;
}
