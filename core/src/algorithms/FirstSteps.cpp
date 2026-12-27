//! @copyright 2022-2026 Ali Ibrahim. Licensed under the MIT License (see LICENSE).
//! @author Ali Ibrahim
//!
//! The first lessons of the course: what an algorithm is, how fast one is (Big-O), arrays and linked
//! lists, and linear and binary search.
//!
//! Lists are drawn with the "tree" layout: a row of boxes named by their index. A vertex whose name
//! starts with @ is a heading, drawn as text from its x. Boxes without a value and idle edges are hidden.

#include <algorithm>
#include <cmath>
#include <cstdlib>
#include <string>
#include <vector>

#include "Plot.h"
#include "stepgraph/Algorithms.h"

namespace stepgraph
{
	namespace
	{
		const std::size_t mostNumbers = 12, leastArrayItems = 3, mostArrayItems = 8, mostItemCharacters = 10;
		const double left = 10.0, width = 880.0;

		//! The middle of slot `i` when the canvas is split into `count` slots.
		double slotX(std::size_t i, std::size_t count) { return left + width / static_cast<double>(count) * (static_cast<double>(i) + 0.5); }

		std::string amount(std::size_t n, const std::string& one, const std::string& many) { return std::to_string(n) + " " + (n == 1 ? one : many); }

		//! 1234567 as "1,234,567".
		std::string grouped(long long value)
		{
			std::string text = std::to_string(value);
			for (int at = static_cast<int>(text.size()) - 3; at > 0; at -= 3) text.insert(static_cast<std::size_t>(at), ",");
			return text;
		}

		//! Read one whole number from -9999 to 9999.
		bool readNumber(const std::string& text, int& out)
		{
			char* end = nullptr;
			const long value = std::strtol(text.c_str(), &end, 10);
			if (text.empty() || *end != '\0' || value < -9999 || value > 9999) return false;
			out = static_cast<int>(value);
			return true;
		}

		//! Read a comma-separated list of 2 to 12 whole numbers.
		//! @returns "" when it was read, otherwise a message for the user.
		std::string readNumbers(const std::string& text, std::vector<int>& out)
		{
			out.clear();
			const std::vector<std::string> items = splitItems(text);
			if (items.size() < 2 || items.size() > mostNumbers) return "Type 2 to 12 numbers separated by commas; this list has " + std::to_string(items.size()) + ".";
			for (const std::string& item : items)
			{
				int value = 0;
				if (!readNumber(item, value)) return "Could not read \"" + item + "\". Type whole numbers from -9999 to 9999, separated by commas.";
				out.push_back(value);
			}
			return "";
		}

		std::string joined(const std::vector<std::string>& items)
		{
			std::string out;
			for (const std::string& item : items) out += (out.empty() ? "" : ", ") + item;
			return out;
		}

		//! How long `steps` steps take at a billion steps a second.
		std::string duration(double steps)
		{
			const double seconds = steps / 1e9;
			if (seconds < 0.001) return "less than a thousandth of a second";
			if (seconds < 1) return plotNumber(seconds * 1000, 0) + (seconds * 1000 < 1.5 ? " millisecond" : " milliseconds");
			if (seconds < 120) return plotNumber(seconds, 0) + (seconds < 1.5 ? " second" : " seconds");
			return "about " + plotNumber(seconds / 60, 0) + " minutes";
		}

		//! How often `n` can be halved until one item is left (rounded up); at least 1.
		int halvings(long long n)
		{
			int count = 0;
			for (long long reach = 1; reach < n; reach *= 2) count++;
			return std::max(1, count);
		}
	}

	// ---- What is an algorithm?

	std::string algorithmBasicsProblem(const Request& request)
	{
		if (request.mode != "largest" && request.mode != "smallest" && request.mode != "sum") return "Choose what to work out: the largest number, the smallest number or the sum.";
		std::vector<int> numbers;
		return readNumbers(request.message, numbers);
	}

	void runAlgorithmBasics(const Request& request, Tracer& tr)
	{
		std::vector<int> numbers;
		readNumbers(request.message, numbers);
		const bool sum = request.mode == "sum", largest = request.mode == "largest";
		const std::string name = sum ? "total" : largest ? "largest" : "smallest";
		const std::string wanted = sum ? "the sum of all numbers" : "the " + name + " number";

		Graph view;
		view.directed = false;
		view.addNode("@Input: a list of numbers", static_cast<int>(left), 110);
		std::vector<int> cells, links;
		for (std::size_t i = 0; i < numbers.size(); i++) cells.push_back(view.addNode(std::to_string(i), static_cast<int>(slotX(i, numbers.size())), 170));
		const int memory = view.addNode(name, 450, 390);
		view.addNode("@What the algorithm remembers", static_cast<int>(left), 390);
		for (int cell : cells) links.push_back(view.addEdge(cell, memory));
		tr.addView("A list of numbers", view, -1, -1, false, "tree");
		if (sum) tr.setPseudocode({ "total \xE2\x86\x90 0", "for each number x in the list:", "    total \xE2\x86\x90 total + x", "output total" });
		else tr.setPseudocode({ name + " \xE2\x86\x90 the first number", "for each other number x in the list:", std::string("    if x ") + (largest ? ">" : "<") + " " + name + ":",
			"        " + name + " \xE2\x86\x90 x", "output " + name });
		tr.nodeLegend("current", "Number being looked at");
		tr.nodeLegend("visited", "Already looked at");
		tr.nodeLegend("frontier", "Remembered value");
		tr.nodeLegend("path", "The output");
		tr.edgeLegend("considering", sum ? "Added to the total" : "Compared");
		tr.edgeLegend("path", "Taken over");

		for (std::size_t i = 0; i < numbers.size(); i++) tr.nodeLabel(cells[i], std::to_string(numbers[i]));
		tr.step(-1, "An algorithm is a list of clear steps that turns an input into an output. The input here is " + amount(numbers.size(), "number", "numbers")
			+ ". The output will be " + wanted + ".");

		long long value = sum ? 0 : numbers[0];
		std::size_t work = 0, changes = 0, answerAt = 0, start = sum ? 0 : 1;
		tr.nodeLabel(memory, std::to_string(value));
		tr.node(memory, NodeState::Frontier);
		if (!sum)
		{
			tr.node(cells[0], NodeState::Current);
			tr.edge(links[0], EdgeState::Path);
		}
		tr.step(0, sum ? "Start with a total of 0. The algorithm needs to remember only this one number."
			: "Remember the first number, " + std::to_string(numbers[0]) + ", as the " + name + " so far. The algorithm needs to remember only this one number.");
		if (!sum)
		{
			tr.node(cells[0], NodeState::Visited);
			tr.edge(links[0], EdgeState::Idle);
		}
		for (std::size_t i = start; i < numbers.size(); i++)
		{
			const std::string x = std::to_string(numbers[i]), old = std::to_string(value);
			work++;
			tr.node(cells[i], NodeState::Current);
			if (sum)
			{
				value += numbers[i];
				tr.edge(links[i], EdgeState::Considering);
				tr.nodeLabel(memory, std::to_string(value));
				tr.step(2, "Add " + x + ": " + old + (numbers[i] < 0 ? " + (" + x + ")" : " + " + x) + " = " + std::to_string(value) + ".");
			}
			else if (largest ? numbers[i] > value : numbers[i] < value)
			{
				value = numbers[i];
				answerAt = i;
				changes++;
				tr.edge(links[i], EdgeState::Path);
				tr.nodeLabel(memory, x);
				tr.step(3, "Is " + x + (largest ? " larger" : " smaller") + " than " + old + "? Yes, so remember " + x + " instead.");
			}
			else
			{
				tr.edge(links[i], EdgeState::Considering);
				tr.step(2, "Is " + x + (largest ? " larger" : " smaller") + " than " + old + "? No, so keep " + old + ".");
			}
			tr.node(cells[i], NodeState::Visited);
			tr.edge(links[i], EdgeState::Idle);
		}
		tr.node(memory, NodeState::Path);
		if (!sum) tr.node(cells[answerAt], NodeState::Path);
		const std::string done = amount(work, sum ? "addition" : "comparison", sum ? "additions" : "comparisons");
		tr.step(sum ? 3 : 4, "No numbers are left, so the output is " + std::to_string(value) + ". It took " + done + " for " + amount(numbers.size(), "number", "numbers")
			+ ". The same steps work for any list, short or long: that is what makes them an algorithm.", true);
		tr.setSummary("Input: " + amount(numbers.size(), "number", "numbers") + ". Output: " + std::to_string(value) + ", " + wanted + ", after " + done + ".");
		tr.result("answer", std::to_string(value));
		tr.result("index", sum ? "" : std::to_string(answerAt));
		tr.result("work", std::to_string(work));
		tr.result("changes", std::to_string(changes));
		tr.result("count", std::to_string(numbers.size()));
	}

	// ---- How fast is it? (Big-O)

	std::string bigOProblem(const Request& request)
	{
		return request.size < 2 || request.size > 1000000 ? "Choose an input size from 2 to 1,000,000." : "";
	}

	void runBigO(const Request& request, Tracer& tr)
	{
		struct Growth
		{
			std::string name;
			double (*steps)(double);
			std::string text;
		};
		const double widest = 20, highest = 60;
		const std::vector<Growth> all{
			{ "O(1)", [](double) { return 1.0; }, "O(1), constant: the work stays the same, however large the input is. Reading one item of an array is like this." },
			{ "O(log n)", [](double n) { return std::log2(n); }, "O(log n), logarithmic: twice the input costs just one more step. Binary search is like this, because every step throws half of the list away." },
			{ "O(n)", [](double n) { return n; }, "O(n), linear: twice the input, twice the work. Finding the largest number is like this, because you have to look at every number once." },
			{ "O(n log n)", [](double n) { return n * std::log2(n); }, "O(n log n): a little more than linear. Good sorting algorithms, such as merge sort, are like this." },
			{ "O(n\xC2\xB2)", [](double n) { return n * n; }, "O(n\xC2\xB2), quadratic: twice the input, four times the work. Comparing every item with every other one is like this. The curve leaves the picture very early." },
		};
		PlotView plot(0, widest, 0, highest, "input size n", "steps");
		const int marker = plot.line("n");
		std::vector<int> curves;
		for (const Growth& growth : all) curves.push_back(plot.curve(growth.name));
		plot.addTo(tr, "Steps for growing inputs");
		tr.setPseudocode({ "O(1)        read one item of an array", "O(log n)    binary search", "O(n)        find the largest number", "O(n log n)  merge sort",
			"O(n\xC2\xB2)       compare every pair of items" });
		tr.nodeLegend("current", "Chosen input size");

		const auto counts = [&](long long n)
		{
			const long long log = halvings(n);
			return std::vector<long long>{ 1, log, n, n * log, n * n };
		};
		const auto showCounts = [&](long long n)
		{
			std::vector<std::string> rows;
			const std::vector<long long> values = counts(n);
			for (std::size_t i = 0; i < all.size(); i++) rows.push_back(all[i].name + ": " + grouped(values[i]));
			tr.clearPanels();
			tr.panel("Steps for n = " + grouped(n), rows);
		};

		tr.step(-1, "How fast is an algorithm? Seconds depend on the computer, so we count steps instead, and ask how the count grows when the input grows. "
			"To the right the input gets larger, upwards the work grows.");
		for (std::size_t i = 0; i < all.size(); i++)
		{
			std::vector<PlotPoint> points;
			for (double n = 1; n <= widest; n += 0.5) points.push_back({ n, all[i].steps(n) });
			tr.nodeLabel(curves[i], plotCurve(points));
			tr.node(curves[i], nodePathColour(static_cast<int>(i)));
			tr.step(static_cast<int>(i), all[i].text);
		}
		tr.node(marker, NodeState::Current);
		for (const int n : { 4, 8, 16 })
		{
			tr.nodeLabel(marker, plotLine({ static_cast<double>(n), 0 }, { static_cast<double>(n), highest }));
			showCounts(n);
			const std::vector<long long> values = counts(n);
			tr.step(-1, (n == 4 ? "Take an input of 4 items. The five kinds need " : "Double it to " + std::to_string(n) + " items: ")
				+ std::to_string(values[0]) + ", " + std::to_string(values[1]) + ", " + std::to_string(values[2]) + ", " + std::to_string(values[3]) + " and " + std::to_string(values[4]) + " steps."
				+ (n == 4 ? " With so few items it hardly matters which one you have." : n == 8 ? " O(log n) grew by one step, O(n\xC2\xB2) became four times as large." : " The gap keeps growing."));
		}
		tr.nodeLabel(marker, "");
		const long long size = request.size;
		const std::vector<long long> values = counts(size);
		showCounts(size);
		tr.step(-1, "Now an input of " + grouped(size) + " items, far outside the picture. O(log n) needs about " + amount(static_cast<std::size_t>(values[1]), "step", "steps") + ", O(n) needs " + grouped(size)
			+ " and O(n\xC2\xB2) needs " + grouped(values[4]) + ". A computer that does a billion steps a second finishes O(n) in " + duration(static_cast<double>(size))
			+ " and O(n\xC2\xB2) in " + duration(static_cast<double>(values[4])) + ".", true);
		tr.step(-1, "Big-O keeps only the part that grows fastest. 3n + 5 steps are still O(n): for large inputs the shape of the curve decides, not the 3 or the 5.", true);
		tr.setSummary("For " + grouped(size) + " items: O(1) 1 step, O(log n) about " + grouped(values[1]) + ", O(n) " + grouped(values[2]) + ", O(n log n) about " + grouped(values[3])
			+ ", O(n\xC2\xB2) " + grouped(values[4]) + ".");
		tr.result("size", std::to_string(size));
		tr.result("logarithmic", std::to_string(values[1]));
		tr.result("linear", std::to_string(values[2]));
		tr.result("nlogn", std::to_string(values[3]));
		tr.result("quadratic", std::to_string(values[4]));
	}

	// ---- Arrays and linked lists

	std::string arraysProblem(const Request& request)
	{
		const std::vector<std::string> items = splitItems(request.message);
		if (items.size() < leastArrayItems || items.size() > mostArrayItems) return "Type 3 to 8 items separated by commas; this list has " + std::to_string(items.size()) + ".";
		for (std::size_t i = 0; i < items.size(); i++)
		{
			if (items[i].empty()) return "Item " + std::to_string(i) + " is empty. Put some text between the commas.";
			if (characterCount(items[i]) > mostItemCharacters) return "Item " + std::to_string(i) + " is too long. Use at most 10 characters for each item.";
		}
		const std::vector<std::string> added = splitItems(request.message2);
		if (added.size() != 1 || added[0].empty()) return "Type the new item, without a comma.";
		if (characterCount(added[0]) > mostItemCharacters) return "Use at most 10 characters for the new item.";
		if (request.item < 0 || request.item >= static_cast<int>(items.size())) return "Choose a position from 0 to " + std::to_string(items.size() - 1) + ".";
		return "";
	}

	void runArrays(const Request& request, Tracer& tr)
	{
		std::vector<std::string> items = splitItems(request.message);
		const std::string added = splitItems(request.message2)[0];
		const std::size_t n = items.size(), k = static_cast<std::size_t>(request.item), slots = n + 1;
		const std::string at = std::to_string(k), wanted = items[k];

		Graph view;
		view.directed = false;
		view.addNode("@Array: items side by side in memory", static_cast<int>(left), 60);
		view.addNode("@Linked list: every item points to the next one", static_cast<int>(left), 260);
		std::vector<int> cells, nodes, next;
		for (std::size_t i = 0; i < slots; i++) cells.push_back(view.addNode(std::to_string(i), static_cast<int>(slotX(i, slots)), 120));
		for (std::size_t i = 0; i < n; i++) nodes.push_back(view.addNode("node " + std::to_string(i), static_cast<int>(slotX(i, slots)), 320));
		const double newX = k == 0 ? slotX(0, slots) : (slotX(k - 1, slots) + slotX(k, slots)) / 2;
		const int fresh = view.addNode("new node", static_cast<int>(newX), 460);
		for (std::size_t i = 0; i + 1 < n; i++) next.push_back(view.addEdge(nodes[i], nodes[i + 1]));
		const int freshToNext = view.addEdge(fresh, nodes[k]);
		const int previousToFresh = k ? view.addEdge(nodes[k - 1], fresh) : -1;
		tr.addView("Array and linked list", view, -1, -1, false, "tree");
		tr.setPseudocode({
			"array: item k sits at start + k",
			"array insert: move items n - 1 down to k one place right",
			"array insert: write the new item at place k",
			"list: start at the first node",
			"list: follow the arrow k times",
			"list insert: the new node points to node k",
			"list insert: node k - 1 points to the new node" });
		tr.nodeLegend("current", "In use now");
		tr.nodeLegend("frontier", "Moved or passed");
		tr.nodeLegend("path", "Item found or added");
		tr.edgeLegend("tree", "Arrow to the next node");
		tr.edgeLegend("considering", "Arrow being followed");
		tr.edgeLegend("path", "New arrow");

		for (std::size_t i = 0; i < n; i++)
		{
			tr.nodeLabel(cells[i], items[i]);
			tr.nodeLabel(nodes[i], items[i]);
		}
		tr.nodeLabel(cells[n], "free");
		const auto calm = [&]()
		{
			for (int cell : cells) tr.node(cell, NodeState::Idle);
			for (int node : nodes) tr.node(node, NodeState::Idle);
			for (int edge : next) tr.edge(edge, EdgeState::Tree);
		};
		calm();
		tr.step(-1, "The same " + std::to_string(n) + " items, stored in two ways. An array keeps them side by side. A linked list lets each item lie anywhere in memory and point to the next one. Counting starts at 0.");

		// Read item k.
		tr.node(cells[k], NodeState::Path);
		tr.step(0, "Read item " + at + " of the array. Its place is known: start + " + at + ". The computer jumps straight to " + wanted + ". One step, O(1), however long the array is.");
		calm();
		for (std::size_t i = 0; i <= k; i++)
		{
			tr.node(nodes[i], i == k ? NodeState::Path : NodeState::Current);
			if (i) tr.edge(next[i - 1], EdgeState::Considering);
			tr.step(i ? 4 : 3, i == 0 ? "Read item " + at + " of the linked list. Only the first node is known, so start there, at " + items[0] + (k ? "." : ". It is the item we want.")
				: "Follow the arrow to node " + std::to_string(i) + ", " + items[i] + (i == k ? ". Found, after visiting " + std::to_string(k + 1) + " nodes. Reaching an item takes O(n) steps." : "."));
			tr.node(nodes[i], NodeState::Frontier);
			if (i) tr.edge(next[i - 1], EdgeState::Tree);
		}
		calm();

		// Insert into the array.
		for (std::size_t i = n; i > k; i--)
		{
			tr.nodeLabel(cells[i], items[i - 1]);
			tr.nodeLabel(cells[i - 1], "free");
			tr.node(cells[i], NodeState::Current);
			tr.step(1, (i == n ? "Now add " + added + " at place " + at + " of the array. There is no gap, so make one, starting at the end: move " : "Move ") + items[i - 1] + " from place " + std::to_string(i - 1)
				+ " to place " + std::to_string(i) + ".");
			tr.node(cells[i], NodeState::Frontier);
		}
		tr.nodeLabel(cells[k], added);
		tr.node(cells[k], NodeState::Path);
		tr.step(2, "Write " + added + " into place " + at + ". " + amount(n - k, "item", "items") + " had to move. Adding at the front moves every item, so this is O(n).");
		calm();

		// Insert into the list.
		tr.nodeLabel(fresh, added);
		tr.node(fresh, NodeState::Path);
		tr.edge(freshToNext, EdgeState::Path);
		tr.step(5, "Add " + added + " to the linked list. The new node can lie anywhere. Let it point to node " + at + ", " + wanted + ".");
		const std::string noMoves = " No other item moved: once you are at the right node, adding is O(1).";
		if (k)
		{
			tr.edge(freshToNext, EdgeState::Tree);
			tr.edge(next[k - 1], EdgeState::Idle);
			tr.edge(previousToFresh, EdgeState::Path);
			tr.step(6, "Then let node " + std::to_string(k - 1) + ", " + items[k - 1] + ", point to " + added + " instead of " + wanted + "." + noMoves);
			tr.edge(previousToFresh, EdgeState::Tree);
		}
		else
		{
			tr.edge(freshToNext, EdgeState::Tree);
			tr.step(6, added + " is the first node now, so the list starts there." + noMoves);
		}
		tr.node(cells[k], NodeState::Path);
		tr.step(-1, "Both hold the same items now. An array is best when you read by position. A linked list is best when you often add or remove items at a place you already know.", true);
		items.insert(items.begin() + static_cast<std::ptrdiff_t>(k), added);
		tr.setSummary("Reading item " + at + ": 1 step in the array, " + amount(k + 1, "node", "nodes") + " visited in the linked list. Adding " + added + " there: "
			+ amount(n - k, "item", "items") + " moved in the array, none in the linked list.");
		tr.result("items", joined(items));
		tr.result("listVisits", std::to_string(k + 1));
		tr.result("moves", std::to_string(n - k));
		tr.result("position", at);
		tr.result("added", added);
		tr.result("wanted", wanted);
	}

	// ---- Linear and binary search

	std::string searchingProblem(const Request& request)
	{
		std::vector<int> numbers;
		const std::string problem = readNumbers(request.message, numbers);
		if (!problem.empty()) return problem;
		int target = 0;
		const std::vector<std::string> wanted = splitItems(request.key);
		return wanted.size() == 1 && readNumber(wanted[0], target) ? "" : "Type the number to look for: one whole number from -9999 to 9999.";
	}

	void runSearching(const Request& request, Tracer& tr)
	{
		std::vector<int> numbers;
		readNumbers(request.message, numbers);
		int target = 0;
		readNumber(splitItems(request.key)[0], target);
		std::vector<int> sorted = numbers;
		std::sort(sorted.begin(), sorted.end());
		const std::size_t n = numbers.size();
		const std::string wanted = std::to_string(target);

		Graph view;
		view.directed = false;
		view.addNode("@Linear search: any order", static_cast<int>(left), 110);
		view.addNode("@Binary search: sorted", static_cast<int>(left), 310);
		std::vector<int> top, bottom;
		for (std::size_t i = 0; i < n; i++) top.push_back(view.addNode(std::to_string(i), static_cast<int>(slotX(i, n)), 170));
		for (std::size_t i = 0; i < n; i++) bottom.push_back(view.addNode(std::to_string(i), static_cast<int>(slotX(i, n)), 370));
		tr.addView("Two ways to search", view, -1, -1, false, "tree");
		tr.setPseudocode({
			"linear: for each item, from left to right:",
			"    if it is the target: found",
			"binary: low \xE2\x86\x90 0, high \xE2\x86\x90 n - 1   (sorted list)",
			"    mid \xE2\x86\x90 the middle of low \xE2\x80\xA6 high",
			"    item[mid] = target: found",
			"    item[mid] < target: low \xE2\x86\x90 mid + 1",
			"    item[mid] > target: high \xE2\x86\x90 mid - 1",
			"    low > high: not in the list" });
		tr.nodeLegend("current", "Item being looked at");
		tr.nodeLegend("frontier", "Target can still be here");
		tr.nodeLegend("cutside", "Ruled out");
		tr.nodeLegend("path", "Found");

		for (std::size_t i = 0; i < n; i++) tr.nodeLabel(top[i], std::to_string(numbers[i]));
		tr.step(-1, "Is " + wanted + " in this list of " + std::to_string(n) + " numbers? Linear search simply looks at one after another.");
		std::size_t linear = 0;
		bool found = false;
		for (std::size_t i = 0; i < n && !found; i++)
		{
			linear++;
			found = numbers[i] == target;
			tr.node(top[i], found ? NodeState::Path : NodeState::Current);
			tr.step(found ? 1 : 0, "Look at " + std::to_string(numbers[i]) + (found ? ". Found it, after " + amount(linear, "look", "looks") + "." : ". Not " + wanted + ", go on."));
			if (!found) tr.node(top[i], NodeState::CutSide);
		}
		if (!found) tr.step(1, wanted + " is not in the list. Linear search had to look at all " + std::to_string(n) + " numbers to be sure.");

		for (std::size_t i = 0; i < n; i++)
		{
			tr.nodeLabel(bottom[i], std::to_string(sorted[i]));
			tr.node(bottom[i], NodeState::Frontier);
		}
		tr.step(2, "Binary search needs the list sorted, from small to large. Then one look at the middle tells you which half to forget.");
		std::size_t binary = 0;
		int low = 0, high = static_cast<int>(n) - 1;
		bool hit = false;
		while (low <= high && !hit)
		{
			const int mid = (low + high) / 2, value = sorted[static_cast<std::size_t>(mid)];
			const std::string text = std::to_string(value);
			binary++;
			hit = value == target;
			tr.node(bottom[static_cast<std::size_t>(mid)], hit ? NodeState::Path : NodeState::Current);
			if (hit)
			{
				tr.step(4, "Look at the middle, " + text + ". Found it, after " + amount(binary, "look", "looks") + ".");
				break;
			}
			tr.step(3, "Look at the middle, " + text + ". " + wanted + " is " + (value < target ? "larger" : "smaller") + ", so it can only be on the " + (value < target ? "right." : "left."));
			const int from = value < target ? low : mid, to = value < target ? mid : high;
			for (int i = from; i <= to; i++) tr.node(bottom[static_cast<std::size_t>(i)], NodeState::CutSide);
			(value < target ? low : high) = value < target ? mid + 1 : mid - 1;
			if (low <= high)
			{
				tr.step(value < target ? 5 : 6, "Forget the " + std::string(value < target ? "left" : "right") + " part. " + amount(static_cast<std::size_t>(high - low + 1), "number is", "numbers are") + " left.");
			}
			else tr.step(7, "Nothing is left, so " + wanted + " is not in the list. That took only " + amount(binary, "look", "looks") + ".");
		}
		const long long million = 1000000;
		tr.step(-1, "Linear search took " + amount(linear, "look", "looks") + ", binary search " + std::to_string(binary) + ". In a sorted list of " + grouped(million)
			+ " numbers, linear search may need " + grouped(million) + " looks and binary search at most " + std::to_string(halvings(million)) + ". Sorting costs time too, so it pays off when you search often.", true);
		tr.setSummary(wanted + (found ? " is in the list." : " is not in the list.") + " Linear search: " + amount(linear, "look", "looks") + ", O(n). Binary search: " + amount(binary, "look", "looks") + ", O(log n).");
		tr.result("found", found ? "true" : "false");
		tr.result("linear", std::to_string(linear));
		tr.result("binary", std::to_string(binary));
		tr.result("count", std::to_string(n));
		tr.result("target", wanted);
	}
}
