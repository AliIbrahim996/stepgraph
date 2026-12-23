//! @copyright 2022-2026 Ali Ibrahim. Licensed under the MIT License (see LICENSE).
//! @author Ali Ibrahim
//!
//! Merkle tree over 4 to 8 text items, step by step: building the root, proving that an item
//! belongs to the set, and what a changed item does to the root. A leaf is SHA-256(item) and a
//! parent is SHA-256(left hash + right hash); a hash without a partner is paired with itself.
//! A teaching implementation: real designs also mark leaves and parents differently.

#include <array>
#include <cstdint>
#include <string>
#include <vector>

#include "stepgraph/Algorithms.h"

namespace stepgraph
{
	namespace
	{
		using Hash = std::array<std::uint8_t, 32>;

		const std::size_t minItems = 4, maxItems = 8, maxItemCharacters = 16;

		std::string hexText(const Hash& hash)
		{
			const char* digits = "0123456789abcdef";
			std::string out;
			for (std::uint8_t byte : hash) { out += digits[byte >> 4]; out += digits[byte & 15]; }
			return out;
		}

		std::string shortHex(const Hash& hash) { return hexText(hash).substr(0, 8); }
		//! Cell text: the first 8 digits, then the whole hash for the tooltip.
		std::string cellText(const Hash& hash) { return shortHex(hash) + "\n" + hexText(hash); }

		Hash combine(const Hash& left, const Hash& right)
		{
			std::string bytes(left.begin(), left.end());
			bytes.append(right.begin(), right.end());
			return sha256(bytes);
		}

		//! levels[0] holds the leaves, the last level the root.
		std::vector<std::vector<Hash>> buildLevels(const std::vector<std::string>& items)
		{
			std::vector<std::vector<Hash>> levels(1);
			for (const std::string& item : items) levels[0].push_back(sha256(item));
			while (levels.back().size() > 1)
			{
				const std::vector<Hash> below = levels.back();
				std::vector<Hash> row;
				for (std::size_t i = 0; i < below.size(); i += 2) row.push_back(combine(below[i], below[i + 1 < below.size() ? i + 1 : i]));
				levels.push_back(row);
			}
			return levels;
		}

		const std::vector<std::string> pseudocode{
			"leaf[i] \xE2\x86\x90 SHA-256(item[i])",
			"while a level has more than one hash:",
			"    parent \xE2\x86\x90 SHA-256(left + right)   (a single hash pairs with itself)",
			"publish the root",
			"proof \xE2\x86\x90 the sibling hash on every level",
			"h \xE2\x86\x90 SHA-256(item); for each sibling: h \xE2\x86\x90 SHA-256 of the pair",
			"accept only if h = root",
		};

		const std::string teachingNote = " This is a teaching implementation, not for protecting real data.";
	}

	std::vector<std::string> splitItems(const std::string& text)
	{
		std::vector<std::string> items(1);
		for (char c : text)
		{
			if (c == ',') items.emplace_back();
			else items.back() += c;
		}
		for (std::string& item : items)
		{
			const std::size_t first = item.find_first_not_of(" \t");
			item = first == std::string::npos ? "" : item.substr(first, item.find_last_not_of(" \t") - first + 1);
		}
		return items;
	}

	std::string merkleProblem(const Request& request)
	{
		if (request.mode != "prove" && request.mode != "tamper") return "Choose to prove an item or to change one.";
		const std::vector<std::string> items = splitItems(request.message);
		if (items.size() < minItems || items.size() > maxItems)
			return "Type 4 to 8 items separated by commas; this list has " + std::to_string(items.size()) + ".";
		for (std::size_t i = 0; i < items.size(); i++)
		{
			if (items[i].empty()) return "Item " + std::to_string(i + 1) + " is empty. Put some text between the commas.";
			if (characterCount(items[i]) > maxItemCharacters) return "Item " + std::to_string(i + 1) + " is too long. Use at most 16 characters for each item.";
		}
		if (request.item < 1 || request.item > static_cast<int>(items.size()))
			return "Choose an item from 1 to " + std::to_string(items.size()) + ".";
		if (request.mode == "tamper")
		{
			const std::string changed = splitItems(request.message2).front();
			if (changed.empty() || splitItems(request.message2).size() > 1) return "Type the new text for the item, without a comma.";
			if (characterCount(changed) > maxItemCharacters) return "Use at most 16 characters for the new text.";
		}
		return "";
	}

	void runMerkleTree(const Request& request, Tracer& tr)
	{
		std::vector<std::string> items = splitItems(request.message);
		const std::vector<std::vector<Hash>> levels = buildLevels(items);
		const std::size_t chosen = static_cast<std::size_t>(request.item - 1), height = levels.size();
		const std::string itemName = "item " + std::to_string(request.item);

		// ---- The drawing: items at the bottom, the root on top. A parent sits over the middle of its children.
		Graph view;
		view.directed = false;
		const double rowGap = 430.0 / static_cast<double>(height), bottom = 476.0;
		const double slot = 880.0 / static_cast<double>(items.size());
		std::vector<int> itemCells;
		std::vector<std::vector<int>> cells(height);
		std::vector<double> centres;
		for (std::size_t i = 0; i < items.size(); i++)
		{
			centres.push_back(10.0 + slot * (static_cast<double>(i) + 0.5));
			itemCells.push_back(view.addNode("Item " + std::to_string(i + 1), static_cast<int>(centres[i]), static_cast<int>(bottom)));
		}
		std::vector<int> leafEdges;
		std::vector<std::vector<int>> parentEdges(height); // [level][child]: from the child up to its parent
		for (std::size_t level = 0; level < height; level++)
		{
			std::vector<double> next;
			for (std::size_t i = 0; i < levels[level].size(); i++)
			{
				const double x = level == 0 ? centres[i] : (centres[i * 2] + centres[i * 2 + 1 < centres.size() ? i * 2 + 1 : i * 2]) / 2;
				next.push_back(x);
				const std::string name = level == 0 ? "Leaf " + std::to_string(i + 1) : level + 1 == height ? "Root"
					: "Level " + std::to_string(level) + ", " + std::to_string(i + 1);
				cells[level].push_back(view.addNode(name, static_cast<int>(x), static_cast<int>(bottom - rowGap * static_cast<double>(level + 1))));
			}
			centres = next;
		}
		for (std::size_t i = 0; i < items.size(); i++) leafEdges.push_back(view.addEdge(cells[0][i], itemCells[i]));
		for (std::size_t level = 0; level + 1 < height; level++)
		{
			for (std::size_t i = 0; i < levels[level].size(); i++) parentEdges[level].push_back(view.addEdge(cells[level + 1][i / 2], cells[level][i]));
		}
		tr.addView("Merkle tree", view, -1, -1, false, "tree");
		tr.setPseudocode(pseudocode);
		tr.nodeLegend("frontier", "Hash used in this step");
		tr.nodeLegend("current", "Hash being worked out");
		tr.nodeLegend("visited", "Known value");
		tr.nodeLegend("path", "In the proof");
		tr.nodeLegend("cycle", "Changed");
		tr.edgeLegend("considering", "Goes into this hash");
		tr.edgeLegend("path", "Path to the root");
		tr.edgeLegend("cycle", "Change moving up");

		// ---- Build
		for (std::size_t i = 0; i < items.size(); i++)
		{
			tr.nodeLabel(itemCells[i], items[i]);
			tr.node(itemCells[i], NodeState::Visited);
		}
		tr.step(-1, "Here are " + std::to_string(items.size()) + " items. A Merkle tree sums them up in one short hash, the root, and can later prove that any one of them belongs to the set.");
		for (std::size_t i = 0; i < items.size(); i++)
		{
			tr.node(itemCells[i], NodeState::Frontier);
			tr.edge(leafEdges[i], EdgeState::Considering);
			tr.nodeLabel(cells[0][i], cellText(levels[0][i]));
			tr.node(cells[0][i], NodeState::Current);
			tr.step(0, "Hash item " + std::to_string(i + 1) + ", \"" + items[i] + "\", with SHA-256. Its leaf starts with " + shortHex(levels[0][i]) + ".");
			tr.node(itemCells[i], NodeState::Visited);
			tr.node(cells[0][i], NodeState::Visited);
			tr.edge(leafEdges[i], EdgeState::Idle);
		}
		for (std::size_t level = 0; level + 1 < height; level++)
		{
			for (std::size_t i = 0; i < levels[level + 1].size(); i++)
			{
				const std::size_t left = i * 2;
				const bool pair = left + 1 < levels[level].size();
				const std::size_t right = pair ? left + 1 : left;
				for (std::size_t child : { left, right })
				{
					tr.node(cells[level][child], NodeState::Frontier);
					tr.edge(parentEdges[level][child], EdgeState::Considering);
				}
				tr.nodeLabel(cells[level + 1][i], cellText(levels[level + 1][i]));
				tr.node(cells[level + 1][i], NodeState::Current);
				const std::string sum = "SHA-256(" + shortHex(levels[level][left]) + " + " + shortHex(levels[level][right]) + ") = " + shortHex(levels[level + 1][i]);
				tr.step(2, pair ? "Join two neighbours and hash them: " + sum + "."
					: "This hash has no neighbour, so pair it with itself: " + sum + ". That is the rule used here; other designs move it up unchanged.");
				for (std::size_t child : { left, right })
				{
					tr.node(cells[level][child], NodeState::Visited);
					tr.edge(parentEdges[level][child], EdgeState::Idle);
				}
				tr.node(cells[level + 1][i], NodeState::Visited);
			}
		}
		const Hash root = levels.back()[0];
		const int rootCell = cells.back()[0];
		tr.node(rootCell, NodeState::Current);
		tr.panel("Published root", { hexText(root) });
		tr.step(3, "One hash is left: the root, " + shortHex(root) + ". Publish only this. It depends on every item and on their order.");
		tr.node(rootCell, NodeState::Visited);

		// ---- Proof: the sibling on every level
		std::vector<std::string> proof;
		std::vector<Hash> siblings;
		std::vector<bool> siblingLeft;
		for (std::size_t level = 0, i = chosen; level + 1 < height; level++, i /= 2)
		{
			const std::size_t other = i % 2 ? i - 1 : (i + 1 < levels[level].size() ? i + 1 : i);
			siblings.push_back(levels[level][other]);
			siblingLeft.push_back(i % 2 == 1);
			proof.push_back(std::string(i % 2 ? "left " : "right ") + shortHex(levels[level][other]) + (other == i ? " (itself)" : ""));
		}
		const std::string proofSize = std::to_string(proof.size()) + " hashes";
		tr.result("root", hexText(root));
		tr.result("proofLength", std::to_string(proof.size()));

		// Recompute the root from an item and the stored proof. `line` text differs for the tampered item.
		const auto climb = [&](const std::string& item, bool draw)
		{
			Hash h = sha256(item);
			std::size_t i = chosen;
			if (draw)
			{
				tr.node(itemCells[chosen], NodeState::Frontier);
				tr.node(cells[0][i], NodeState::Current);
				tr.step(5, "Someone who has only the root and the proof checks " + itemName + ". Hash \"" + item + "\" first: " + shortHex(h) + ".");
			}
			for (std::size_t level = 0; level + 1 < height; level++, i /= 2)
			{
				const Hash parent = siblingLeft[level] ? combine(siblings[level], h) : combine(h, siblings[level]);
				if (draw)
				{
					tr.node(cells[level][i], NodeState::Visited);
					tr.edge(parentEdges[level][i], EdgeState::Path);
					tr.node(cells[level + 1][i / 2], NodeState::Current);
					const std::string pair = siblingLeft[level] ? shortHex(siblings[level]) + " + " + shortHex(h) : shortHex(h) + " + " + shortHex(siblings[level]);
					tr.step(5, "Add proof hash " + std::to_string(level + 1) + " of " + std::to_string(siblings.size()) + ": SHA-256(" + pair + ") = " + shortHex(parent) + ".");
				}
				h = parent;
			}
			return h;
		};

		tr.panel("Proof for " + itemName, proof);
		for (std::size_t level = 0, i = chosen; level + 1 < height; level++, i /= 2)
		{
			const std::size_t other = i % 2 ? i - 1 : (i + 1 < levels[level].size() ? i + 1 : i);
			tr.node(cells[level][other], NodeState::Path);
		}
		tr.step(4, "To prove that " + itemName + " belongs to the set, give the hash next to the path on every level: " + proofSize + " in all. The other items are not needed.");

		if (request.mode == "prove")
		{
			const Hash top = climb(items[chosen], true);
			const bool matches = top == root;
			tr.node(itemCells[chosen], NodeState::Visited);
			tr.node(rootCell, NodeState::Path);
			tr.step(6, "The result, " + shortHex(top) + ", equals the published root. So " + itemName + " really is in the set: nobody knows how to find other text that leads to the same root.");
			tr.step(6, "The proof grows very slowly: " + proofSize + " for " + std::to_string(items.size()) + " items, but only 20 for a million. Real designs also mark leaves and parents differently, so one cannot pass for the other.", true);
			tr.setSummary("The proof for " + itemName + " has " + proofSize + " and leads to the published root " + shortHex(root) + ", so the item belongs to the set." + teachingNote);
			tr.result("valid", matches ? "true" : "false");
			return;
		}

		// ---- Tamper
		const std::string changed = splitItems(request.message2).front();
		const bool differs = changed != items[chosen];
		std::vector<std::string> newItems = items;
		newItems[chosen] = changed;
		const std::vector<std::vector<Hash>> after = buildLevels(newItems);
		tr.nodeLabel(itemCells[chosen], changed);
		tr.node(itemCells[chosen], NodeState::Cycle);
		tr.step(-1, differs ? "Now someone changes " + itemName + " from \"" + items[chosen] + "\" to \"" + changed + "\"."
			: "The new text for " + itemName + " is the same as before, so nothing should change.");
		for (std::size_t level = 0, i = chosen; level < height; level++, i /= 2)
		{
			if (level == 0) tr.edge(leafEdges[chosen], EdgeState::Cycle);
			else tr.edge(parentEdges[level - 1][level == 1 ? chosen : (chosen >> (level - 1))], EdgeState::Cycle);
			tr.nodeLabel(cells[level][i], cellText(after[level][i]));
			tr.node(cells[level][i], differs ? NodeState::Cycle : NodeState::Current);
			const std::string where = level == 0 ? "Its leaf" : level + 1 == height ? "The root" : "The hash above it";
			tr.step(level == 0 ? 0 : 2, differs
				? where + " changes from " + shortHex(levels[level][i]) + " to " + shortHex(after[level][i]) + "."
				: where + " stays " + shortHex(after[level][i]) + ".");
		}
		const Hash newRoot = after.back()[0];
		const Hash top = climb(changed, false);
		tr.panel("Published root", { hexText(root) });
		tr.panel("Root now", { hexText(newRoot) });
		tr.step(6, differs
			? "The new root " + shortHex(newRoot) + " is not the published one, " + shortHex(root) + ". One changed item is enough, however many there are."
			: "The root is still " + shortHex(root) + ".");
		tr.step(6, differs
			? "The old proof no longer works either: starting from \"" + changed + "\" it leads to " + shortHex(top) + ", not to the published root. The change is caught."
			: "The old proof still leads to the published root.", true);
		tr.setSummary((differs
			? "Changing " + itemName + " changed every hash above it, and the root went from " + shortHex(root) + " to " + shortHex(newRoot) + ". The old proof fails, so the change is caught."
			: "Nothing was changed, so the root and the proof still match.") + teachingNote);
		tr.result("newRoot", hexText(newRoot));
		tr.result("valid", top == root ? "true" : "false");
	}
}
