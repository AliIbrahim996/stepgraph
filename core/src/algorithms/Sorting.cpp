//! @copyright 2022-2026 Ali Ibrahim. Licensed under the MIT License (see LICENSE).
//! @author Ali Ibrahim
//!
//! Recursion, insertion sort, merge sort and quicksort, drawn as boxes (see Basics.h).

#include <algorithm>
#include <string>
#include <vector>

#include "Basics.h"
#include "stepgraph/Algorithms.h"

namespace stepgraph
{
	namespace
	{
		const std::size_t mostSorted = 10, mostMerged = 8;

		void row(Graph& view, std::vector<int>& cells, std::size_t count, int y)
		{
			for (std::size_t i = 0; i < count; i++) cells.push_back(view.addNode(std::to_string(i), static_cast<int>(slotX(i, count)), y));
		}
	}

	// ---- Recursion

	std::string recursionProblem(const Request& request)
	{
		if (request.mode != "factorial" && request.mode != "fibonacci") return "Choose what to work out: the factorial or the Fibonacci number.";
		return request.item < 1 || request.item > 5 ? "Choose n from 1 to 5." : "";
	}

	void runRecursion(const Request& request, Tracer& tr)
	{
		const bool factorial = request.mode == "factorial";
		const std::string name = factorial ? "fact" : "fib";

		// Every call, in the order in which it is made.
		struct Call
		{
			int n, parent, depth;
			double x;
			std::vector<int> children;
			int box{ -1 }, link{ -1 };
			long long value{ 0 };
		};
		std::vector<Call> calls;
		int leaves = 0;
		const auto plan = [&](const auto& self, int n, int parent, int depth) -> int
		{
			const int id = static_cast<int>(calls.size());
			calls.push_back({ n, parent, depth, 0, {} });
			if (n > 1)
			{
				const int first = self(self, n - 1, id, depth + 1);
				calls[static_cast<std::size_t>(id)].children.push_back(first);
				if (!factorial)
				{
					const int second = self(self, n - 2, id, depth + 1);
					calls[static_cast<std::size_t>(id)].children.push_back(second);
				}
			}
			Call& call = calls[static_cast<std::size_t>(id)];
			if (call.children.empty()) call.x = leaves++ + 0.5;
			else call.x = (calls[static_cast<std::size_t>(call.children.front())].x + calls[static_cast<std::size_t>(call.children.back())].x) / 2;
			return id;
		};
		plan(plan, request.item, -1, 0);

		Graph view;
		view.directed = false;
		for (Call& call : calls) call.box = view.addNode(name + "(" + std::to_string(call.n) + ")", static_cast<int>(10 + 880 * call.x / leaves), 60 + 98 * call.depth);
		for (Call& call : calls) if (call.parent >= 0) call.link = view.addEdge(calls[static_cast<std::size_t>(call.parent)].box, call.box);
		tr.addView("Calls", view, -1, -1, false, "tree");
		if (factorial) tr.setPseudocode({ "fact(n):", "    if n = 1: return 1", "    return n \xC3\x97 fact(n - 1)" });
		else tr.setPseudocode({ "fib(n):", "    if n = 0 or n = 1: return n", "    return fib(n - 1) + fib(n - 2)" });
		tr.nodeLegend("current", "Running now");
		tr.nodeLegend("frontier", "Waiting for an answer");
		tr.nodeLegend("visited", "Finished");
		tr.nodeLegend("path", "Has just answered");
		tr.edgeLegend("tree", "Call");
		tr.edgeLegend("path", "Answer going back");

		std::vector<std::string> open;
		std::size_t deepest = 0;
		const auto called = [&](const Call& call) { return name + "(" + std::to_string(call.n) + ")"; };
		const auto showOpen = [&]()
		{
			tr.clearPanels();
			tr.panel("Open calls (a stack)", open);
		};
		const auto visit = [&](const auto& self, int id) -> void
		{
			Call& call = calls[static_cast<std::size_t>(id)];
			const std::string me = called(call);
			open.push_back(me);
			deepest = std::max(deepest, open.size());
			showOpen();
			tr.nodeLabel(call.box, "?");
			tr.node(call.box, NodeState::Current);
			if (call.link >= 0) tr.edge(call.link, EdgeState::Tree);
			const std::string n = std::to_string(call.n), less = std::to_string(call.n - 1);
			const std::string sum = factorial ? n + " \xC3\x97 fact(" + less + ")" : "fib(" + less + ") + fib(" + std::to_string(call.n - 2) + ")";
			if (call.children.empty())
			{
				call.value = call.n;
				tr.nodeLabel(call.box, std::to_string(call.value));
				tr.step(1, "Call " + me + ". This is the simplest case: the answer is " + n + ", with no further call.");
			}
			else
			{
				tr.step(0, "Call " + me + ". It needs " + sum + ", so it has to call itself with " + (factorial ? "a smaller number" : "smaller numbers") + ".");
				tr.node(call.box, NodeState::Frontier);
				for (int child : call.children) self(self, child);
				const long long a = calls[static_cast<std::size_t>(call.children[0])].value;
				const long long b = factorial ? call.n : calls[static_cast<std::size_t>(call.children[1])].value;
				call.value = factorial ? a * b : a + b;
				for (int child : call.children)
				{
					tr.node(calls[static_cast<std::size_t>(child)].box, NodeState::Path);
					tr.edge(calls[static_cast<std::size_t>(child)].link, EdgeState::Path);
				}
				tr.node(call.box, NodeState::Current);
				tr.nodeLabel(call.box, std::to_string(call.value));
				tr.step(2, "Back in " + me + ": " + (factorial ? n + " \xC3\x97 " + std::to_string(a) : std::to_string(a) + " + " + std::to_string(b)) + " = " + std::to_string(call.value) + "."
					+ (call.parent >= 0 ? " It gives this answer back to " + called(calls[static_cast<std::size_t>(call.parent)]) + "." : ""));
				for (int child : call.children)
				{
					tr.node(calls[static_cast<std::size_t>(child)].box, NodeState::Visited);
					tr.edge(calls[static_cast<std::size_t>(child)].link, EdgeState::Tree);
				}
			}
			tr.node(call.box, NodeState::Visited);
			open.pop_back();
			showOpen();
		};
		tr.step(-1, std::string("A function that calls itself is recursive. It solves a problem by solving a smaller one of the same kind first. ")
			+ (factorial ? "The factorial of n is n times all whole numbers below it: fact(3) = 3 \xC3\x97 2 \xC3\x97 1." : "Every Fibonacci number is the sum of the two before it: 0, 1, 1, 2, 3, 5."));
		visit(visit, 0);
		tr.node(calls[0].box, NodeState::Path);
		std::size_t repeated = 0;
		for (std::size_t i = 0; i < calls.size(); i++)
			for (std::size_t j = 0; j < i; j++) if (calls[j].n == calls[i].n)
			{
				repeated++;
				break;
			}
		const std::string answer = std::to_string(calls[0].value);
		tr.step(-1, called(calls[0]) + " = " + answer + ", after " + amount(calls.size(), "call", "calls") + ". Every recursion needs a simplest case that stops it; without one it would never end."
			+ (repeated ? " Here " + amount(repeated, "call", "calls") + " worked out something that was already known. Remembering answers instead is called memoization." : ""), true);
		tr.setSummary(called(calls[0]) + " = " + answer + ", with " + amount(calls.size(), "call", "calls") + ", at most " + std::to_string(deepest) + " open at a time.");
		tr.result("answer", answer);
		tr.result("calls", std::to_string(calls.size()));
		tr.result("depth", std::to_string(deepest));
		tr.result("repeated", std::to_string(repeated));
		tr.result("n", std::to_string(request.item));
	}

	// ---- Insertion sort

	std::string insertionSortProblem(const Request& request)
	{
		std::vector<int> numbers;
		return readNumbers(request.message, numbers, mostSorted);
	}

	void runInsertionSort(const Request& request, Tracer& tr)
	{
		std::vector<int> list;
		readNumbers(request.message, list, mostSorted);
		const std::vector<int> before = list;
		const std::size_t n = list.size();

		Graph view;
		view.directed = false;
		view.addNode("@The list", 10, 105);
		std::vector<int> cells, held;
		row(view, cells, n, 170);
		view.addNode("@Number in hand", 10, 285);
		row(view, held, n, 350);
		tr.addView("Insertion sort", view, -1, -1, false, "tree");
		tr.setPseudocode({ "for each number x, from the second on:", "    take x out of the list", "    while the number to the left is larger than x:", "        move it one place right", "    put x into the gap" });
		tr.nodeLegend("current", "Number in hand");
		tr.nodeLegend("visited", "Sorted part");
		tr.nodeLegend("frontier", "Compared with it");
		tr.nodeLegend("path", "Put in place");

		std::size_t comparisons = 0, moves = 0;
		const auto paint = [&](std::size_t sorted)
		{
			for (std::size_t i = 0; i < n; i++)
			{
				tr.nodeLabel(cells[i], std::to_string(list[i]));
				tr.node(cells[i], i < sorted ? NodeState::Visited : NodeState::Idle);
				tr.nodeLabel(held[i], "");
			}
		};
		paint(0);
		tr.step(-1, "Insertion sort works the way many people sort playing cards: take one card after another and put each into its place among the cards you already hold.");
		paint(1);
		tr.step(0, "The first number, " + std::to_string(list[0]) + ", is a sorted list of one. Now the others join it, one by one.");
		for (std::size_t i = 1; i < n; i++)
		{
			const int x = list[i];
			const std::string text = std::to_string(x);
			std::size_t gap = i;
			const auto hold = [&]()
			{
				paint(i + 1);
				tr.nodeLabel(cells[gap], "");
				tr.nodeLabel(held[gap], text);
				tr.node(held[gap], NodeState::Current);
			};
			hold();
			tr.step(1, "Take " + text + " out of the list. The numbers to its left are already sorted.");
			while (gap > 0)
			{
				const std::string left = std::to_string(list[gap - 1]);
				comparisons++;
				if (list[gap - 1] <= x)
				{
					hold();
					tr.node(cells[gap - 1], NodeState::Frontier);
					tr.step(2, left + " is not larger than " + text + ", so the gap is in the right place.");
					break;
				}
				list[gap] = list[gap - 1];
				gap--;
				moves++;
				hold();
				tr.node(cells[gap + 1], NodeState::Frontier);
				tr.step(3, left + " is larger than " + text + ", so it moves one place right.");
			}
			list[gap] = x;
			paint(i + 1);
			tr.node(cells[gap], NodeState::Path);
			tr.step(4, "Put " + text + " into the gap" + (gap ? "." : " at the front.") + " The first " + std::to_string(i + 1) + " numbers are sorted.");
		}
		for (int cell : cells) tr.node(cell, NodeState::Path);
		const std::string work = amount(comparisons, "comparison", "comparisons") + " and " + amount(moves, "move", "moves");
		tr.step(-1, "Sorted, with " + work + ". A list that is almost sorted is quick: O(n). In the worst case every number moves past all the others: O(n\xC2\xB2). So it is good for short lists and slow for long ones.", true);
		tr.setSummary("Sorted: " + joined(list) + ". " + work + ".");
		tr.result("sorted", joined(list));
		tr.result("before", joined(before));
		tr.result("comparisons", std::to_string(comparisons));
		tr.result("moves", std::to_string(moves));
		tr.result("count", std::to_string(n));
	}

	// ---- Merge sort

	std::string mergeSortProblem(const Request& request)
	{
		std::vector<int> numbers;
		return readNumbers(request.message, numbers, mostMerged);
	}

	void runMergeSort(const Request& request, Tracer& tr)
	{
		std::vector<int> list;
		readNumbers(request.message, list, mostMerged);
		const std::size_t n = list.size();
		std::size_t levels = 1;
		for (std::size_t reach = 1; reach < n; reach *= 2) levels++;

		// Pieces drift apart level by level, so that they can be told from each other.
		struct Piece
		{
			std::size_t level, from, to;
			int left{ -1 }, right{ -1 };
		};
		std::vector<Piece> pieces;
		std::vector<std::vector<double>> shift(levels, std::vector<double>(n, 0));
		const auto split = [&](const auto& self, std::size_t level, std::size_t from, std::size_t to) -> int
		{
			const int id = static_cast<int>(pieces.size());
			pieces.push_back({ level, from, to });
			if (to - from < 2) return id;
			const std::size_t middle = (from + to + 1) / 2;
			for (std::size_t below = level + 1; below < levels; below++)
				for (std::size_t i = middle; i < n; i++) shift[below][i] += 1;
			const int left = self(self, level + 1, from, middle), right = self(self, level + 1, middle, to);
			pieces[static_cast<std::size_t>(id)].left = left;
			pieces[static_cast<std::size_t>(id)].right = right;
			return id;
		};
		split(split, 0, 0, n);

		Graph view;
		view.directed = false;
		const double gap = 16, cell = (880 - gap * static_cast<double>(n - 1)) / static_cast<double>(n);
		std::vector<std::vector<int>> cells(levels, std::vector<int>(n, -1));
		for (const Piece& piece : pieces)
			for (std::size_t i = piece.from; i < piece.to; i++)
			{
				const double unused = gap * (static_cast<double>(n - 1) - shift[piece.level][n - 1]) / 2;
				cells[piece.level][i] = view.addNode(std::to_string(i), static_cast<int>(10 + unused + cell * (static_cast<double>(i) + 0.5) + gap * shift[piece.level][i]), 60 + 120 * static_cast<int>(piece.level));
			}
		tr.addView("Merge sort", view, -1, -1, false, "tree");
		tr.setPseudocode({ "sort(list):", "    if the list has one number: it is sorted", "    split it into two halves", "    sort(left half), sort(right half)", "    merge: again and again, take the smaller of the two front numbers" });
		tr.nodeLegend("current", "Being split");
		tr.nodeLegend("frontier", "Front of a half");
		tr.nodeLegend("visited", "Sorted piece");
		tr.nodeLegend("path", "Taken into the merged list");

		std::size_t comparisons = 0, merges = 0;
		const auto paint = [&](const Piece& piece, NodeState state)
		{
			for (std::size_t i = piece.from; i < piece.to; i++) tr.node(cells[piece.level][i], state);
		};
		const auto text = [&](const Piece& piece) { return joined(std::vector<int>(list.begin() + static_cast<std::ptrdiff_t>(piece.from), list.begin() + static_cast<std::ptrdiff_t>(piece.to))); };
		const auto sort = [&](const auto& self, int id) -> void
		{
			const Piece piece = pieces[static_cast<std::size_t>(id)];
			if (piece.left < 0)
			{
				paint(piece, NodeState::Visited);
				return;
			}
			const Piece left = pieces[static_cast<std::size_t>(piece.left)], right = pieces[static_cast<std::size_t>(piece.right)];
			paint(piece, NodeState::Current);
			for (const Piece& half : { left, right })
				for (std::size_t i = half.from; i < half.to; i++)
				{
					tr.nodeLabel(cells[half.level][i], std::to_string(list[i]));
					tr.node(cells[half.level][i], NodeState::Idle);
				}
			tr.step(2, "Split " + text(piece) + " into " + text(left) + " and " + text(right) + "." + (piece.to - piece.from == 2 ? " A single number is always sorted." : ""));
			paint(piece, NodeState::Idle);
			self(self, piece.left);
			self(self, piece.right);

			merges++;
			std::vector<int> merged;
			std::size_t a = left.from, b = right.from;
			for (std::size_t i = piece.from; i < piece.to; i++) tr.nodeLabel(cells[piece.level][i], "");
			const auto fronts = [&]()
			{
				paint(left, NodeState::Visited);
				paint(right, NodeState::Visited);
				for (std::size_t i = left.from; i < a; i++) tr.nodeLabel(cells[left.level][i], "");
				for (std::size_t i = right.from; i < b; i++) tr.nodeLabel(cells[right.level][i], "");
				if (a < left.to) tr.node(cells[left.level][a], NodeState::Frontier);
				if (b < right.to) tr.node(cells[right.level][b], NodeState::Frontier);
				paint(piece, NodeState::Visited);
			};
			while (a < left.to || b < right.to)
			{
				const bool both = a < left.to && b < right.to, fromLeft = b == right.to || (a < left.to && list[a] <= list[b]);
				comparisons += both;
				const int taken = fromLeft ? list[a] : list[b], other = both ? (fromLeft ? list[b] : list[a]) : 0;
				(fromLeft ? a : b)++;
				merged.push_back(taken);
				fronts();
				const int target = cells[piece.level][piece.from + merged.size() - 1];
				tr.nodeLabel(target, std::to_string(taken));
				tr.node(target, NodeState::Path);
				const std::string number = std::to_string(taken);
				tr.step(4, both ? (merged.size() == 1 ? "Merge the two halves. Compare their front numbers: " : "Compare the front numbers: ") + number + (taken == other ? " and " + std::to_string(other) + " are equal, so take the left one."
					: " is smaller than " + std::to_string(other) + ", so take " + number + ".") : "One half is empty, so " + number + " follows without a comparison.");
			}
			std::copy(merged.begin(), merged.end(), list.begin() + static_cast<std::ptrdiff_t>(piece.from));
			paint(piece, NodeState::Visited);
		};
		for (std::size_t i = 0; i < n; i++) tr.nodeLabel(cells[0][i], std::to_string(list[i]));
		tr.step(-1, "Merge sort divides the work: split the list into halves until only single numbers are left, then join sorted pieces into larger sorted pieces.");
		sort(sort, 0);
		paint(pieces[0], NodeState::Path);
		tr.step(-1, "Sorted, with " + amount(comparisons, "comparison", "comparisons") + ". A list of n numbers is halved about log n times, and each level of merging looks at every number once. That makes O(n log n), however mixed up the list is. It needs extra room for the merged pieces.", true);
		tr.setSummary("Sorted: " + joined(list) + ". " + amount(comparisons, "comparison", "comparisons") + " in " + amount(merges, "merge", "merges") + ".");
		tr.result("sorted", joined(list));
		tr.result("comparisons", std::to_string(comparisons));
		tr.result("merges", std::to_string(merges));
		tr.result("levels", std::to_string(levels - 1));
		tr.result("count", std::to_string(n));
	}

	// ---- Quicksort

	std::string quicksortProblem(const Request& request)
	{
		if (request.mode != "last" && request.mode != "middle") return "Choose the pivot: the last or the middle number.";
		std::vector<int> numbers;
		return readNumbers(request.message, numbers, mostSorted);
	}

	void runQuicksort(const Request& request, Tracer& tr)
	{
		std::vector<int> list;
		readNumbers(request.message, list, mostSorted);
		const std::size_t n = list.size();

		Graph view;
		view.directed = false;
		view.addNode("@The list", 10, 185);
		std::vector<int> cells;
		row(view, cells, n, 250);
		tr.addView("Quicksort", view, -1, -1, false, "tree");
		tr.setPseudocode({ "sort(part of the list):", "    if it has at most one number: done", "    choose a pivot and put it at the end", "    for each other number x:", "        if x < pivot: swap x to the left side",
			"    put the pivot between the two sides", "    sort(left side), sort(right side)" });
		tr.nodeLegend("current", "Number being compared");
		tr.nodeLegend("cycle", "Pivot");
		tr.nodeLegend("frontier", "Smaller than the pivot");
		tr.nodeLegend("visited", "Not smaller than the pivot");
		tr.nodeLegend("path", "In its final place");
		tr.nodeLegend("cutside", "Waits for its turn");

		std::vector<bool> done(n, false);
		std::size_t comparisons = 0, swaps = 0, depth = 0;
		const auto paint = [&](std::size_t from, std::size_t to)
		{
			for (std::size_t i = 0; i < n; i++)
			{
				tr.nodeLabel(cells[i], std::to_string(list[i]));
				tr.node(cells[i], done[i] ? NodeState::Path : i >= from && i < to ? NodeState::Idle : NodeState::CutSide);
			}
		};
		const auto swap = [&](std::size_t a, std::size_t b)
		{
			if (a == b) return;
			std::swap(list[a], list[b]);
			swaps++;
		};
		const auto sort = [&](const auto& self, std::size_t from, std::size_t to, std::size_t level) -> void
		{
			if (from >= to) return;
			depth = std::max(depth, level);
			if (to - from == 1)
			{
				done[from] = true;
				paint(from, to);
				tr.step(1, std::to_string(list[from]) + " is alone in its part, so it is already in its place.");
				return;
			}
			const std::size_t chosen = request.mode == "last" ? to - 1 : from + (to - from - 1) / 2, last = to - 1;
			const int pivot = list[chosen];
			const std::string p = std::to_string(pivot);
			swap(chosen, last);
			paint(from, to);
			tr.node(cells[last], NodeState::Cycle);
			tr.step(2, "Sort " + joined(std::vector<int>(list.begin() + static_cast<std::ptrdiff_t>(from), list.begin() + static_cast<std::ptrdiff_t>(to))) + ". The pivot is " + p
				+ (chosen == last ? ", the last number." : ", the middle number. It waits at the end.") + " Smaller numbers go to the left side, the others to the right.");
			std::size_t border = from;
			const auto sides = [&](std::size_t seen)
			{
				paint(from, to);
				for (std::size_t i = from; i < seen; i++) tr.node(cells[i], i < border ? NodeState::Frontier : NodeState::Visited);
				tr.node(cells[last], NodeState::Cycle);
			};
			for (std::size_t i = from; i < last; i++)
			{
				const std::string x = std::to_string(list[i]);
				comparisons++;
				if (list[i] < pivot)
				{
					const bool moves = i != border;
					const std::string other = std::to_string(list[border]);
					swap(i, border);
					border++;
					sides(i + 1);
					tr.node(cells[border - 1], NodeState::Current);
					tr.step(4, x + " is smaller than " + p + (moves ? ": it swaps places with " + other + " and joins the left side." : ": it stays on the left side."));
				}
				else
				{
					sides(i + 1);
					tr.node(cells[i], NodeState::Current);
					tr.step(3, x + " is not smaller than " + p + ": it stays on the right side.");
				}
			}
			swap(border, last);
			done[border] = true;
			paint(from, to);
			for (std::size_t i = from; i < to; i++) if (i != border) tr.node(cells[i], i < border ? NodeState::Frontier : NodeState::Visited);
			tr.step(5, "Put the pivot " + p + " between the two sides. It is in its final place and never moves again.");
			self(self, from, border, level + 1);
			self(self, border + 1, to, level + 1);
		};
		paint(0, n);
		tr.step(-1, "Quicksort chooses one number, the pivot, and puts everything smaller to its left and the rest to its right. Then it does the same with each side.");
		sort(sort, 0, n, 1);
		tr.step(-1, "Sorted, with " + amount(comparisons, "comparison", "comparisons") + ". If the pivot often lands near the middle, quicksort needs about n log n steps and no extra list. If it always lands at an edge, as the last number of a sorted list does, it needs O(n\xC2\xB2).", true);
		tr.setSummary("Sorted: " + joined(list) + ". " + amount(comparisons, "comparison", "comparisons") + " and " + amount(swaps, "swap", "swaps") + ".");
		tr.result("sorted", joined(list));
		tr.result("comparisons", std::to_string(comparisons));
		tr.result("swaps", std::to_string(swaps));
		tr.result("depth", std::to_string(depth));
		tr.result("count", std::to_string(n));
	}
}
