//! @copyright 2022-2026 Ali Ibrahim. Licensed under the MIT License (see LICENSE).
//! @author Ali Ibrahim
//!
//! Stack, queue, heap (priority queue) and hash table, drawn as boxes (see Basics.h).
//! The first three follow a typed list: every item is added, and the word "remove" takes one out.

#include <algorithm>
#include <cctype>
#include <string>
#include <vector>

#include "Basics.h"
#include "stepgraph/Algorithms.h"

namespace stepgraph
{
	namespace
	{
		const std::size_t mostActions = 14, mostCharacters = 10;
		const std::size_t stackRoom = 6, queueRoom = 8, heapRoom = 10, mostWords = 8;

		bool isRemove(const std::string& text)
		{
			std::string lower;
			for (char c : text) lower += static_cast<char>(std::tolower(static_cast<unsigned char>(c)));
			return lower == "remove";
		}

		//! @returns "" when the list can be shown, otherwise a message for the user.
		std::string actionsProblem(const std::string& text, bool numbers)
		{
			const std::vector<std::string> actions = splitItems(text);
			if (actions.size() < 2 || actions.size() > mostActions) return "Type 2 to 14 entries separated by commas; this list has " + std::to_string(actions.size()) + ".";
			bool any = false;
			for (const std::string& action : actions)
			{
				int value = 0;
				if (action.empty()) return "There is an empty entry. Put an item or the word remove between the commas.";
				if (isRemove(action)) continue;
				any = true;
				if (numbers && !readNumber(action, value)) return "Could not read \"" + action + "\". Type whole numbers from -9999 to 9999, or the word remove.";
				if (characterCount(action) > mostCharacters) return "\"" + action + "\" is too long. Use at most 10 characters for each item.";
			}
			return any ? "" : "Add at least one item before you remove one.";
		}

		std::string orNone(const std::vector<std::string>& items) { return items.empty() ? "nothing" : joined(items); }
	}

	// ---- Stack

	std::string stackProblem(const Request& request)
	{
		const std::string problem = actionsProblem(request.message, false);
		if (!problem.empty()) return problem;
		std::size_t height = 0;
		for (const std::string& action : splitItems(request.message))
		{
			if (!isRemove(action)) height++;
			else if (height) height--;
			if (height > stackRoom) return "The picture has room for 6 items on the stack. Remove one before you add more.";
		}
		return "";
	}

	void runStack(const Request& request, Tracer& tr)
	{
		const int stackX = 230, outX = 650;
		Graph view;
		view.directed = false;
		view.addNode("@Stack", stackX - 85, 35);
		view.addNode("@Taken out, first to last", outX - 85, 35);
		std::vector<int> places, out;
		for (std::size_t i = 0; i < stackRoom; i++) places.push_back(view.addNode(std::to_string(i), stackX, 470 - 66 * static_cast<int>(i)));
		for (std::size_t i = 0; i < mostActions / 2; i++) out.push_back(view.addNode(std::to_string(i + 1), outX, 74 + 66 * static_cast<int>(i)));
		tr.addView("Stack", view, -1, -1, false, "tree");
		tr.setPseudocode({ "push(x): put x on top of the stack", "pop():   if the stack is empty: there is nothing to take", "         take the top item off and return it" });
		tr.nodeLegend("current", "Just added");
		tr.nodeLegend("frontier", "Top of the stack");
		tr.nodeLegend("path", "Just taken out");

		std::vector<std::string> stack, taken;
		std::size_t pushes = 0, most = 0, misses = 0;
		const auto paint = [&](bool added)
		{
			for (std::size_t i = 0; i < places.size(); i++)
			{
				tr.nodeLabel(places[i], i < stack.size() ? stack[i] : "");
				tr.node(places[i], i + 1 != stack.size() ? NodeState::Idle : added ? NodeState::Current : NodeState::Frontier);
			}
			for (int id : out) tr.node(id, NodeState::Idle);
		};
		tr.step(-1, "A stack is like a pile of plates: you put things on top and you take them from the top. Adding is called push, taking one off is called pop.");
		for (const std::string& action : splitItems(request.message))
		{
			if (!isRemove(action))
			{
				stack.push_back(action);
				pushes++;
				most = std::max(most, stack.size());
				paint(true);
				tr.step(0, "Push " + action + ". " + (stack.size() == 1 ? "It is the only item, so it is the top." : "It goes on top of " + stack[stack.size() - 2] + "."));
				continue;
			}
			if (stack.empty())
			{
				misses++;
				paint(false);
				tr.step(1, "Pop: the stack is empty, so there is nothing to take. A program has to check this first.");
				continue;
			}
			const std::string item = stack.back();
			stack.pop_back();
			paint(false);
			tr.nodeLabel(out[taken.size()], item);
			tr.node(out[taken.size()], NodeState::Path);
			taken.push_back(item);
			tr.step(2, "Pop: take " + item + ", the item that was added last. " + (stack.empty() ? "The stack is empty now." : "Now " + stack.back() + " is the top."));
		}
		paint(false);
		tr.step(-1, "Last in, first out: the item added last always leaves first. Push and pop only touch the top, so each takes one step, O(1), however tall the stack is.", true);
		tr.setSummary("Taken out: " + orNone(taken) + ". Still on the stack: " + orNone(stack) + ".");
		tr.result("taken", joined(taken));
		tr.result("left", joined(stack));
		tr.result("top", stack.empty() ? "" : stack.back());
		tr.result("added", std::to_string(pushes));
		tr.result("removed", std::to_string(taken.size()));
		tr.result("most", std::to_string(most));
		tr.result("misses", std::to_string(misses));
	}

	// ---- Queue

	std::string queueProblem(const Request& request)
	{
		const std::string problem = actionsProblem(request.message, false);
		if (!problem.empty()) return problem;
		std::size_t added = 0;
		for (const std::string& action : splitItems(request.message)) added += !isRemove(action);
		return added > queueRoom ? "The picture has room for 8 items in all. Add fewer items." : "";
	}

	void runQueue(const Request& request, Tracer& tr)
	{
		Graph view;
		view.directed = false;
		view.addNode("@Queue: new items join on the right", 10, 95);
		view.addNode("@Taken out, first to last", 10, 315);
		std::vector<int> places, out;
		for (std::size_t i = 0; i < queueRoom; i++) places.push_back(view.addNode(std::to_string(i), static_cast<int>(slotX(i, queueRoom)), 160));
		for (std::size_t i = 0; i < queueRoom; i++) out.push_back(view.addNode(std::to_string(i + 1), static_cast<int>(slotX(i, queueRoom)), 380));
		tr.addView("Queue", view, -1, -1, false, "tree");
		tr.setPseudocode({ "enqueue(x): put x at the back of the queue", "dequeue():  if the queue is empty: there is nothing to take", "            take the front item and return it" });
		tr.nodeLegend("current", "Just added");
		tr.nodeLegend("frontier", "Front of the queue");
		tr.nodeLegend("cutside", "Has left");
		tr.nodeLegend("path", "Just taken out");

		std::vector<std::string> items, taken;
		std::size_t front = 0, misses = 0;
		const auto paint = [&]()
		{
			for (std::size_t i = 0; i < items.size(); i++) tr.node(places[i], i < front ? NodeState::CutSide : i == front ? NodeState::Frontier : NodeState::Idle);
			for (int id : out) tr.node(id, NodeState::Idle);
		};
		tr.step(-1, "A queue is like the line at a checkout: new people join at the back, and whoever is at the front is served next. Joining is called enqueue, leaving is called dequeue.");
		for (const std::string& action : splitItems(request.message))
		{
			if (!isRemove(action))
			{
				tr.nodeLabel(places[items.size()], action);
				items.push_back(action);
				paint();
				tr.node(places[items.size() - 1], NodeState::Current);
				tr.step(0, "Enqueue " + action + ". " + (items.size() - front == 1 ? "Nobody else is waiting, so it is at the front." : "It waits behind " + items[items.size() - 2] + "."));
				continue;
			}
			paint();
			if (front == items.size())
			{
				misses++;
				tr.step(1, "Dequeue: the queue is empty, so there is nothing to take. A program has to check this first.");
				continue;
			}
			const std::string item = items[front++];
			paint();
			tr.nodeLabel(out[taken.size()], item);
			tr.node(out[taken.size()], NodeState::Path);
			taken.push_back(item);
			tr.step(2, "Dequeue: take " + item + ", which has waited longest. " + (front == items.size() ? "The queue is empty now." : "Now " + items[front] + " is at the front.") + " Nobody has to move: the program only remembers where the front is.");
		}
		paint();
		tr.step(-1, "First in, first out: items leave in the order in which they came. Both ends are known, so joining and leaving each take one step, O(1). A real program reuses the places that became free.", true);
		const std::vector<std::string> waiting(items.begin() + static_cast<std::ptrdiff_t>(front), items.end());
		tr.setSummary("Taken out: " + orNone(taken) + ". Still waiting: " + orNone(waiting) + ".");
		tr.result("taken", joined(taken));
		tr.result("left", joined(waiting));
		tr.result("front", waiting.empty() ? "" : waiting.front());
		tr.result("added", std::to_string(items.size()));
		tr.result("removed", std::to_string(taken.size()));
		tr.result("waiting", std::to_string(waiting.size()));
		tr.result("misses", std::to_string(misses));
	}

	// ---- Heap

	std::string heapProblem(const Request& request)
	{
		const std::string problem = actionsProblem(request.message, true);
		if (!problem.empty()) return problem;
		std::size_t count = 0;
		for (const std::string& action : splitItems(request.message))
		{
			if (!isRemove(action)) count++;
			else if (count) count--;
			if (count > heapRoom) return "The picture has room for 10 numbers at a time. Remove one before you add more.";
		}
		return "";
	}

	void runHeap(const Request& request, Tracer& tr)
	{
		Graph view;
		view.directed = false;
		std::vector<int> places, cells, links{ -1 };
		for (std::size_t i = 0, level = 0; i < heapRoom; i++)
		{
			if (i + 1 >= (std::size_t{ 2 } << level)) level++;
			const std::size_t inLevel = std::size_t{ 1 } << level;
			places.push_back(view.addNode(std::to_string(i), static_cast<int>(slotX(i + 1 - inLevel, inLevel)), 45 + 95 * static_cast<int>(level)));
		}
		view.addNode("@The same heap, stored in an array", 10, 415);
		for (std::size_t i = 0; i < heapRoom; i++) cells.push_back(view.addNode(std::to_string(i), static_cast<int>(slotX(i, heapRoom)), 470));
		for (std::size_t i = 1; i < heapRoom; i++) links.push_back(view.addEdge(places[(i - 1) / 2], places[i]));
		tr.addView("Heap", view, -1, -1, false, "tree");
		tr.setPseudocode({ "push(x): put x in the next free place", "         while x is smaller than its parent: swap them", "pop():   take the root, the smallest number",
			"         move the last number to the root", "         while it is larger than a child: swap it with the smaller child" });
		tr.nodeLegend("current", "Number that moves");
		tr.nodeLegend("frontier", "Compared with it");
		tr.nodeLegend("path", "Smallest number, at the root");
		tr.edgeLegend("tree", "Parent and child");
		tr.edgeLegend("considering", "Compared");

		std::vector<int> heap;
		std::vector<std::string> taken;
		std::size_t swaps = 0, misses = 0;
		const auto text = [&](std::size_t i) { return std::to_string(heap[i]); };
		const auto paint = [&]()
		{
			for (std::size_t i = 0; i < heapRoom; i++)
			{
				const std::string label = i < heap.size() ? text(i) : "";
				tr.nodeLabel(places[i], label);
				tr.nodeLabel(cells[i], label);
				const NodeState state = i == 0 && !heap.empty() ? NodeState::Path : NodeState::Idle;
				tr.node(places[i], state);
				tr.node(cells[i], state);
				if (i) tr.edge(links[i], i < heap.size() ? EdgeState::Tree : EdgeState::Idle);
			}
		};
		const auto mark = [&](std::size_t i, NodeState state)
		{
			tr.node(places[i], state);
			tr.node(cells[i], state);
		};
		tr.step(-1, "A priority queue always hands out the most important item first; here that is the smallest number. A heap is a tree that makes this fast. It has one rule: no parent is larger than its children.");
		for (const std::string& action : splitItems(request.message))
		{
			if (!isRemove(action))
			{
				int value = 0;
				readNumber(action, value);
				heap.push_back(value);
				std::size_t at = heap.size() - 1;
				paint();
				mark(at, NodeState::Current);
				tr.step(0, "Add " + action + (at ? " in the next free place, below " + text((at - 1) / 2) + "." : ". It is the first number, so it is the root."));
				while (at)
				{
					const std::size_t parent = (at - 1) / 2;
					const std::string above = text(parent);
					const bool swap = heap[at] < heap[parent];
					if (swap)
					{
						std::swap(heap[at], heap[parent]);
						swaps++;
					}
					paint();
					mark(swap ? parent : at, NodeState::Current);
					mark(swap ? at : parent, NodeState::Frontier);
					tr.edge(links[at], EdgeState::Considering);
					tr.step(1, action + (swap ? " is smaller than its parent " + above + ", so they swap places." : " is not smaller than its parent " + above + ", so it stays here."));
					if (!swap) break;
					at = parent;
				}
				continue;
			}
			paint();
			if (heap.empty())
			{
				misses++;
				tr.step(2, "Remove: the heap is empty, so there is nothing to take.");
				continue;
			}
			const std::string smallest = text(0);
			taken.push_back(smallest);
			const int last = heap.back();
			heap.pop_back();
			tr.clearPanels();
			tr.panel("Taken out", taken);
			if (heap.empty())
			{
				paint();
				tr.step(2, "Remove: take the root, " + smallest + ". The heap is empty now.");
				continue;
			}
			heap[0] = last;
			paint();
			mark(0, NodeState::Current);
			tr.step(3, "Remove: take the root, " + smallest + ", because the smallest number is always there. The last number, " + std::to_string(last) + ", moves to the root.");
			for (std::size_t at = 0; 2 * at + 1 < heap.size();)
			{
				std::size_t child = 2 * at + 1;
				const bool two = child + 1 < heap.size();
				if (two && heap[child + 1] < heap[child]) child++;
				const std::string below = text(child), moving = text(at);
				const bool swap = heap[child] < heap[at];
				if (swap)
				{
					std::swap(heap[at], heap[child]);
					swaps++;
				}
				paint();
				mark(swap ? child : at, NodeState::Current);
				mark(swap ? at : child, NodeState::Frontier);
				tr.edge(links[child], EdgeState::Considering);
				tr.step(4, moving + (swap ? " is larger than " + below + (two ? ", its smaller child" : ", its child") + ", so they swap places."
					: " is not larger than " + below + (two ? ", its smaller child" : ", its child") + ", so the rule holds again."));
				if (!swap) break;
				at = child;
			}
		}
		paint();
		tr.step(-1, "Each number moves only up or down one path of the tree. With a million numbers that path has about 20 steps, so adding and removing are O(log n). Looking at the smallest number is O(1). "
			"The array below needs no arrows: the children of place i are at 2i + 1 and 2i + 2.", true);
		std::vector<std::string> left;
		for (std::size_t i = 0; i < heap.size(); i++) left.push_back(text(i));
		tr.setSummary("Taken out: " + orNone(taken) + ". Still in the heap: " + orNone(left) + ". Swaps: " + std::to_string(swaps) + ".");
		tr.result("taken", joined(taken));
		tr.result("heap", joined(left));
		tr.result("next", left.empty() ? "" : left[0]);
		tr.result("removed", std::to_string(taken.size()));
		tr.result("left", std::to_string(left.size()));
		tr.result("swaps", std::to_string(swaps));
		tr.result("misses", std::to_string(misses));
	}

	// ---- Hash table

	namespace
	{
		//! Letters count A = 1 to Z = 26, digits count their value.
		int letterValue(char c)
		{
			const int upper = std::toupper(static_cast<unsigned char>(c));
			return upper >= 'A' && upper <= 'Z' ? upper - 'A' + 1 : c >= '0' && c <= '9' ? c - '0' : -1;
		}

		int letterSum(const std::string& word)
		{
			int sum = 0;
			for (char c : word) sum += letterValue(c);
			return sum;
		}

		std::string wordProblem(const std::string& word)
		{
			if (word.empty()) return "There is an empty word. Put a word between the commas.";
			for (char c : word) if (letterValue(c) < 0) return "Use only the letters A to Z and digits in each word.";
			return word.size() > mostCharacters ? "\"" + word + "\" is too long. Use at most 10 letters for each word." : "";
		}
	}

	std::string hashTableProblem(const Request& request)
	{
		const std::vector<std::string> words = splitItems(request.message), wanted = splitItems(request.key);
		if (words.size() < 2 || words.size() > mostWords) return "Type 2 to 8 words separated by commas; this list has " + std::to_string(words.size()) + ".";
		for (const std::string& word : words)
		{
			const std::string problem = wordProblem(word);
			if (!problem.empty()) return problem;
		}
		if (wanted.size() != 1 || wanted[0].empty()) return "Type one word to look for.";
		if (request.size < 2 || request.size > 8) return "Choose 2 to 8 buckets.";
		return wordProblem(wanted[0]);
	}

	void runHashTable(const Request& request, Tracer& tr)
	{
		const std::vector<std::string> words = splitItems(request.message);
		const std::string wanted = splitItems(request.key)[0];
		const std::size_t size = static_cast<std::size_t>(request.size);
		const auto bucketOf = [&](const std::string& word) { return static_cast<std::size_t>(letterSum(word)) % size; };

		std::vector<std::vector<std::string>> chains(size);
		for (const std::string& word : words)
		{
			std::vector<std::string>& chain = chains[bucketOf(word)];
			if (std::find(chain.begin(), chain.end(), word) == chain.end()) chain.push_back(word);
		}
		std::size_t longest = 0, collisions = 0, count = 0;
		for (const std::vector<std::string>& chain : chains)
		{
			longest = std::max(longest, chain.size());
			count += chain.size();
			if (!chain.empty()) collisions += chain.size() - 1;
		}

		Graph view;
		view.directed = false;
		view.addNode("@Buckets", 15, 18);
		const double rowGap = std::min(70.0, 470.0 / static_cast<double>(size)), columnGap = std::min(190.0, 740.0 / static_cast<double>(longest));
		std::vector<int> buckets;
		std::vector<std::vector<int>> boxes(size), arrows(size);
		for (std::size_t b = 0; b < size; b++)
		{
			const int y = static_cast<int>(60 + rowGap * static_cast<double>(b));
			buckets.push_back(view.addNode("bucket", 75, y));
			for (std::size_t i = 0; i < chains[b].size(); i++)
			{
				boxes[b].push_back(view.addNode("sum " + std::to_string(letterSum(chains[b][i])), static_cast<int>(150 + columnGap * (static_cast<double>(i) + 0.5)), y));
				arrows[b].push_back(view.addEdge(i ? boxes[b][i - 1] : buckets[b], boxes[b][i]));
			}
		}
		tr.addView("Hash table", view, -1, -1, false, "tree");
		tr.setPseudocode({ "sum(word): add up its letters, A = 1 to Z = 26", "bucket \xE2\x86\x90 sum(word) mod number of buckets", "add:  if the word is not in the bucket: put it at the end",
			"find: compare with each word in the bucket", "      no word left: it is not in the table" });
		tr.nodeLegend("frontier", "Bucket chosen by the sum");
		tr.nodeLegend("current", "Word being added or compared");
		tr.nodeLegend("path", "Found");
		tr.edgeLegend("tree", "Next word in the same bucket");
		tr.edgeLegend("considering", "Followed now");

		std::vector<std::size_t> filled(size, 0);
		const auto paint = [&]()
		{
			for (std::size_t b = 0; b < size; b++)
			{
				tr.nodeLabel(buckets[b], std::to_string(b));
				tr.node(buckets[b], NodeState::Idle);
				for (std::size_t i = 0; i < boxes[b].size(); i++)
				{
					tr.nodeLabel(boxes[b][i], i < filled[b] ? chains[b][i] : "");
					tr.node(boxes[b][i], NodeState::Idle);
					tr.edge(arrows[b][i], i < filled[b] ? EdgeState::Tree : EdgeState::Idle);
				}
			}
		};
		const auto working = [&](const std::string& word)
		{
			std::string sum;
			for (char c : word) sum += (sum.empty() ? "" : " + ") + std::to_string(letterValue(c));
			const std::string total = std::to_string(letterSum(word));
			return sum + (word.size() > 1 ? " = " + total : "") + ", and " + total + " divided by " + std::to_string(size) + " leaves " + std::to_string(bucketOf(word));
		};
		paint();
		tr.step(-1, "A hash table finds a word without searching through all of them. The word itself says where it is: its letters are turned into a number, and the number picks one of " + std::to_string(size) + " buckets.");
		for (const std::string& word : words)
		{
			const std::size_t b = bucketOf(word), n = filled[b];
			paint();
			tr.node(buckets[b], NodeState::Frontier);
			tr.step(1, "Add " + word + ". Its letters give " + working(word) + ". So " + word + " belongs in bucket " + std::to_string(b) + ".");
			const auto known = std::find(chains[b].begin(), chains[b].begin() + static_cast<std::ptrdiff_t>(n), word);
			if (known != chains[b].begin() + static_cast<std::ptrdiff_t>(n))
			{
				tr.node(boxes[b][static_cast<std::size_t>(known - chains[b].begin())], NodeState::Current);
				tr.step(2, word + " is already there, so nothing changes.");
				continue;
			}
			filled[b]++;
			paint();
			tr.node(buckets[b], NodeState::Frontier);
			tr.node(boxes[b][n], NodeState::Current);
			tr.edge(arrows[b][n], EdgeState::Considering);
			tr.step(2, n ? "Bucket " + std::to_string(b) + " already holds " + chains[b][n - 1] + ". That is a collision: both words stay in the bucket, one after the other."
				: "Bucket " + std::to_string(b) + " is empty, so " + word + " goes straight in.");
		}
		const std::size_t b = bucketOf(wanted);
		std::size_t looks = 0;
		bool found = false;
		paint();
		tr.node(buckets[b], NodeState::Frontier);
		tr.step(1, "Now look for " + wanted + ". Its letters give " + working(wanted) + ". Only bucket " + std::to_string(b) + " has to be checked.");
		for (std::size_t i = 0; i < chains[b].size() && !found; i++)
		{
			looks++;
			found = chains[b][i] == wanted;
			paint();
			tr.node(buckets[b], NodeState::Frontier);
			tr.node(boxes[b][i], found ? NodeState::Path : NodeState::Current);
			tr.edge(arrows[b][i], EdgeState::Considering);
			tr.step(3, "Compare with " + chains[b][i] + (found ? ". Found it, after " + amount(looks, "comparison", "comparisons") + "." : ". Not " + wanted + ", go on."));
		}
		if (!found) tr.step(4, (chains[b].empty() ? "Bucket " + std::to_string(b) + " is empty" : "No word is left in bucket " + std::to_string(b)) + ", so " + wanted + " is not in the table. The other buckets need no look at all.");
		tr.step(-1, "With enough buckets each one holds only a few words, so adding and finding take about the same few steps for ten words or for a million: O(1) on average. If all words landed in one bucket, it would be a slow list again: O(n).", true);
		tr.setSummary(wanted + (found ? " is in the table" : " is not in the table") + ". Looking in bucket " + std::to_string(b) + " took " + amount(looks, "comparison", "comparisons") + " for " + amount(count, "word", "words")
			+ ". Collisions: " + std::to_string(collisions) + ".");
		tr.result("found", found ? "true" : "false");
		tr.result("looks", std::to_string(looks));
		tr.result("bucket", std::to_string(b));
		tr.result("collisions", std::to_string(collisions));
		tr.result("longest", std::to_string(longest));
		tr.result("count", std::to_string(count));
		tr.result("size", std::to_string(size));
		tr.result("target", wanted);
	}
}
