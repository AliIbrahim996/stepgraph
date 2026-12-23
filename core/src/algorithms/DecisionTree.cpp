//! @copyright 2022-2026 Ali Ibrahim. Licensed under the MIT License (see LICENSE).
//! @author Ali Ibrahim
//!
//! Decision tree learning (ID3) on a small table of words, step by step: the entropy of a set of
//! rows, the information gain of every column, the best question, and the same again for every
//! answer. Then a new row walks down the finished tree.
//!
//! The table is drawn with the "table" layout: vertex names are "head|column" or "cell|column",
//! x is the column, y the row, and the label is the text. The tree uses the "tree" layout.

#include <algorithm>
#include <cmath>
#include <string>
#include <vector>

#include "Plot.h"
#include "stepgraph/Algorithms.h"

namespace stepgraph
{
	namespace
	{
		const std::size_t mostRows = 14, mostQuestions = 5, mostAnswers = 4;

		using Row = std::vector<std::string>;

		struct Table
		{
			Row head;               //!< the questions, then the name of the result
			std::vector<Row> rows;
			std::size_t questions() const { return head.size() - 1; }
			const std::string& result(std::size_t row) const { return rows[row].back(); }
		};

		const char* const tennisTable = "Outlook, Temp, Humidity, Wind, Play; Sunny, Hot, High, Weak, No; Sunny, Hot, High, Strong, No; Overcast, Hot, High, Weak, Yes; Rain, Mild, High, Weak, Yes; "
			"Rain, Cool, Normal, Weak, Yes; Rain, Cool, Normal, Strong, No; Overcast, Cool, Normal, Strong, Yes; Sunny, Mild, High, Weak, No; Sunny, Cool, Normal, Weak, Yes; "
			"Rain, Mild, Normal, Weak, Yes; Sunny, Mild, Normal, Strong, Yes; Overcast, Mild, High, Strong, Yes; Overcast, Hot, Normal, Weak, Yes; Rain, Mild, High, Strong, No";
		const char* const animalTable = "Skin, Flies, Swims, Animal; fur, no, no, mammal; fur, yes, no, mammal; fur, no, yes, mammal; feathers, yes, no, bird; feathers, no, yes, bird; "
			"feathers, no, no, bird; scales, no, yes, fish; scales, no, no, reptile";

		Table readTable(const std::string& text)
		{
			Table table;
			std::string line;
			bool first = true;
			for (char c : text + ";")
			{
				if (c != ';') { line += c; continue; }
				if (line.find_first_not_of(" \t") != std::string::npos)
				{
					if (first) table.head = splitItems(line);
					else table.rows.push_back(splitItems(line));
					first = false;
				}
				line.clear();
			}
			return table;
		}

		std::string tableText(const Request& request) { return request.data == "tennis" ? tennisTable : request.data == "animals" ? animalTable : request.table; }

		//! The different values in one column of some rows, in the order they appear.
		Row valuesIn(const Table& t, const std::vector<std::size_t>& rows, std::size_t column)
		{
			Row out;
			for (std::size_t r : rows) if (std::find(out.begin(), out.end(), t.rows[r][column]) == out.end()) out.push_back(t.rows[r][column]);
			return out;
		}

		std::vector<std::size_t> rowsWith(const Table& t, const std::vector<std::size_t>& rows, std::size_t column, const std::string& value)
		{
			std::vector<std::size_t> out;
			for (std::size_t r : rows) if (t.rows[r][column] == value) out.push_back(r);
			return out;
		}

		double entropy(const Table& t, const std::vector<std::size_t>& rows)
		{
			double sum = 0;
			for (const std::string& value : valuesIn(t, rows, t.questions()))
			{
				const double share = static_cast<double>(rowsWith(t, rows, t.questions(), value).size()) / static_cast<double>(rows.size());
				sum -= share * std::log2(share);
			}
			return sum < 1e-12 ? 0 : sum;
		}

		double gain(const Table& t, const std::vector<std::size_t>& rows, std::size_t column)
		{
			double left = 0;
			for (const std::string& value : valuesIn(t, rows, column))
			{
				const auto part = rowsWith(t, rows, column, value);
				left += static_cast<double>(part.size()) / static_cast<double>(rows.size()) * entropy(t, part);
			}
			const double g = entropy(t, rows) - left;
			return g < 1e-12 ? 0 : g;
		}

		//! "9 Yes, 5 No".
		std::string countsText(const Table& t, const std::vector<std::size_t>& rows)
		{
			std::string out;
			for (const std::string& value : valuesIn(t, rows, t.questions())) out += (out.empty() ? "" : ", ") + std::to_string(rowsWith(t, rows, t.questions(), value).size()) + " " + value;
			return out;
		}

		std::string mostCommon(const Table& t, const std::vector<std::size_t>& rows)
		{
			std::string best;
			std::size_t most = 0;
			for (const std::string& value : valuesIn(t, rows, t.questions()))
			{
				const std::size_t count = rowsWith(t, rows, t.questions(), value).size();
				if (count > most) { most = count; best = value; }
			}
			return best;
		}

		struct TreeNode
		{
			std::vector<std::size_t> rows;
			std::vector<std::size_t> open;  //!< columns not asked yet on the way here
			int question{ -1 };             //!< column asked, or -1 for a leaf
			std::string answer;             //!< the answer that leads here
			std::string result;             //!< the most common result
			std::vector<std::size_t> children;
			int depth{ 0 }, cell{ -1 }, edge{ -1 };
			double x{ 0 };
		};

		std::size_t grow(const Table& t, std::vector<TreeNode>& tree, const std::vector<std::size_t>& rows, const std::vector<std::size_t>& open, const std::string& answer, int depth)
		{
			const std::size_t me = tree.size();
			TreeNode node;
			node.rows = rows;
			node.open = open;
			node.answer = answer;
			node.depth = depth;
			node.result = mostCommon(t, rows);
			double best = 0;
			for (std::size_t column : open)
			{
				const double g = gain(t, rows, column);
				if (g > best + 1e-12) { best = g; node.question = static_cast<int>(column); }
			}
			tree.push_back(node);
			if (node.question < 0) return me;
			const std::size_t column = static_cast<std::size_t>(node.question);
			std::vector<std::size_t> rest;
			for (std::size_t c : open) if (c != column) rest.push_back(c);
			for (const std::string& value : valuesIn(t, rows, column))
			{
				const std::size_t child = grow(t, tree, rowsWith(t, rows, column, value), rest, value, depth + 1);
				tree[me].children.push_back(child);
			}
			return me;
		}

		std::string num(double value, int digits = 3) { return plotNumber(value, digits); }

		const std::vector<std::string> pseudocode{
			"build(rows):",
			"    if all rows have the same result: make a leaf",
			"    for each question not asked yet:",
			"        gain \xE2\x86\x90 entropy(rows) - average entropy of its parts",
			"    ask the question with the largest gain",
			"    for each answer: build(the rows with that answer)",
			"classify: follow the answers down to a leaf",
		};
	}

	std::string decisionTreeProblem(const Request& request)
	{
		if (request.data != "tennis" && request.data != "animals" && request.data != "custom") return "Choose a table.";
		const Table t = readTable(tableText(request));
		if (request.data == "custom")
		{
			if (t.head.size() < 2) return "Type a table: the names of the columns, then one row after another, separated by semicolons. The last column is the result.";
			if (t.questions() > mostQuestions) return "Use at most " + std::to_string(mostQuestions) + " columns before the result.";
			for (std::size_t i = 0; i < t.head.size(); i++)
			{
				if (t.head[i].empty()) return "Column " + std::to_string(i + 1) + " has no name.";
				if (characterCount(t.head[i]) > 12) return "The column name \"" + t.head[i] + "\" is too long. Use at most 12 characters.";
			}
			if (t.rows.size() < 2 || t.rows.size() > mostRows) return "Use 2 to " + std::to_string(mostRows) + " rows; there are " + std::to_string(t.rows.size()) + ".";
			std::vector<std::size_t> all;
			for (std::size_t r = 0; r < t.rows.size(); r++)
			{
				all.push_back(r);
				if (t.rows[r].size() != t.head.size())
					return "Row " + std::to_string(r + 1) + " has " + std::to_string(t.rows[r].size()) + " values, but there are " + std::to_string(t.head.size()) + " columns.";
				for (const std::string& value : t.rows[r])
				{
					if (value.empty()) return "Row " + std::to_string(r + 1) + " has an empty value.";
					if (characterCount(value) > 12) return "The value \"" + value + "\" is too long. Use at most 12 characters.";
				}
			}
			for (std::size_t c = 0; c < t.head.size(); c++)
			{
				if (valuesIn(t, all, c).size() > mostAnswers) return "The column " + t.head[c] + " has too many different values. Use at most " + std::to_string(mostAnswers) + ".";
			}
		}
		const Row example = splitItems(request.example);
		if (example.size() == 1 && example[0].empty()) return "";
		if (example.size() != t.questions())
			return "The new example needs " + std::to_string(t.questions()) + (t.questions() == 1 ? " value" : " values") + ", one for each question, separated by commas.";
		for (const std::string& value : example) if (value.empty()) return "The new example has an empty value.";
		return "";
	}

	void runDecisionTree(const Request& request, Tracer& tr)
	{
		const Table t = readTable(tableText(request));
		const std::size_t last = t.questions();
		std::vector<std::size_t> all, columns;
		for (std::size_t r = 0; r < t.rows.size(); r++) all.push_back(r);
		for (std::size_t c = 0; c < last; c++) columns.push_back(c);
		std::vector<TreeNode> tree;
		grow(t, tree, all, columns, "", 0);
		const Row classes = valuesIn(t, all, last);
		Row example = splitItems(request.example);
		if (example.size() != last)
		{
			// A ready example: for the tennis table the one from the textbooks, otherwise the last row.
			example = request.data == "tennis" ? Row{ "Sunny", "Cool", "High", "Strong" } : Row(t.rows.back().begin(), t.rows.back().end() - 1);
		}

		// ---- The two drawings
		Graph sheet;
		std::vector<std::vector<int>> cells(t.rows.size() + 1);
		for (std::size_t r = 0; r <= t.rows.size(); r++)
		{
			for (std::size_t c = 0; c <= last; c++) cells[r].push_back(sheet.addNode(std::string(r ? "cell|" : "head|") + t.head[c], double(c), double(r)));
		}
		const int tableView = tr.addView("The table", sheet, -1, -1, false, "table");
		for (std::size_t r = 0; r <= t.rows.size(); r++) for (std::size_t c = 0; c <= last; c++) tr.nodeLabel(cells[r][c], r ? t.rows[r - 1][c] : t.head[c]);

		std::size_t leaves = 0;
		int deepest = 0;
		for (const TreeNode& n : tree) { if (n.question < 0) leaves++; deepest = std::max(deepest, n.depth); }
		std::size_t placed = 0;
		for (TreeNode& n : tree) if (n.question < 0) n.x = 10 + 880.0 / double(leaves) * (double(placed++) + 0.5);
		for (std::size_t i = tree.size(); i-- > 0;) if (tree[i].question >= 0) tree[i].x = (tree[tree[i].children.front()].x + tree[tree[i].children.back()].x) / 2;
		Graph drawing;
		drawing.directed = false;
		for (TreeNode& n : tree) n.cell = drawing.addNode(n.answer.empty() ? "Start" : n.answer, n.x, deepest == 0 ? 260 : 46 + 428.0 * n.depth / deepest);
		for (const TreeNode& n : tree) for (std::size_t child : n.children) tree[child].edge = drawing.addEdge(n.cell, tree[child].cell);
		const int treeView = tr.addView("The decision tree", drawing, -1, -1, false, "tree");
		tr.setPseudocode(pseudocode);
		tr.nodeLegend("current", "Being decided");
		tr.nodeLegend("frontier", "Question looked at");
		tr.nodeLegend("visited", "In the current set, or done");
		tr.nodeLegend("path", "The way of the new example");
		tr.edgeLegend("tree", "Answer");
		tr.edgeLegend("path", "Answer of the new example");

		//! Show the table with only `rows` standing out; `column` is the question looked at, or -1.
		const auto showTable = [&](const std::vector<std::size_t>& rows, int column)
		{
			tr.useView(tableView);
			for (std::size_t c = 0; c <= last; c++) tr.node(cells[0][c], static_cast<int>(c) == column ? NodeState::Current : NodeState::Visited);
			for (std::size_t r = 0; r < t.rows.size(); r++)
			{
				const bool in = std::find(rows.begin(), rows.end(), r) != rows.end();
				for (std::size_t c = 0; c < last; c++) tr.node(cells[r + 1][c], !in ? NodeState::Idle : static_cast<int>(c) == column ? NodeState::Frontier : NodeState::Visited);
				const auto kind = std::find(classes.begin(), classes.end(), t.result(r)) - classes.begin();
				tr.node(cells[r + 1][last], in ? nodePathColour(static_cast<int>(kind)) : NodeState::Idle);
			}
		};

		showTable(all, -1);
		tr.step(-1, "This table has " + std::to_string(t.rows.size()) + " examples. The last column, " + t.head[last] + ", is what we want to predict. The tree will learn which questions about the other columns tell us the most.");

		// ---- Build, one node after another
		std::string gains;
		for (std::size_t i = 0; i < tree.size(); i++)
		{
			const TreeNode& n = tree[i];
			std::string where;
			for (std::size_t at = i; !tree[at].answer.empty();)
			{
				// The question that led here belongs to the parent.
				std::size_t parent = 0;
				for (std::size_t k = 0; k < tree.size(); k++) if (std::find(tree[k].children.begin(), tree[k].children.end(), at) != tree[k].children.end()) parent = k;
				where = t.head[static_cast<std::size_t>(tree[parent].question)] + " = " + tree[at].answer + (where.empty() ? "" : ", " + where);
				at = parent;
			}
			const std::string set = where.empty() ? "All rows" : "Rows with " + where;
			const double now = entropy(t, n.rows);
			tr.clearPanels();
			if (n.question < 0)
			{
				tr.useView(treeView);
				if (n.edge >= 0) tr.edge(n.edge, EdgeState::Tree);
				tr.nodeLabel(n.cell, n.result);
				tr.node(n.cell, NodeState::Current);
				tr.step(1, set + ": " + countsText(t, n.rows) + ". " + (now == 0 ? "They all agree, so this branch ends in a leaf: " + n.result + "."
					: "No question can separate them any further, so the leaf takes the most common result: " + n.result + "."));
				tr.node(n.cell, NodeState::Visited);
				continue;
			}
			showTable(n.rows, -1);
			tr.panel("Entropy of this set", { countsText(t, n.rows), num(now) + " bits" });
			tr.step(0, set + ": " + countsText(t, n.rows) + ". The entropy is " + num(now) + " bits" + (i ? "." : ": 0 would mean that they all agree, and it is largest when the results are evenly mixed."));
			std::vector<std::string> list;
			double best = 0;
			for (std::size_t column : n.open)
			{
				showTable(n.rows, static_cast<int>(column));
				const double g = gain(t, n.rows, column);
				std::string parts;
				for (const std::string& value : valuesIn(t, n.rows, column))
				{
					const auto part = rowsWith(t, n.rows, column, value);
					parts += (parts.empty() ? "" : "; ") + value + ": " + countsText(t, part) + " (" + num(entropy(t, part)) + ")";
				}
				list.push_back(t.head[column] + ": " + num(g));
				tr.panel("Information gain", list);
				if (i == 0) gains += (gains.empty() ? "" : " ") + num(g, 4);
				best = std::max(best, g);
				tr.step(3, "Ask about " + t.head[column] + "? The parts would be " + parts + ". On average their entropy is " + num(now - g) + ", so the gain is " + num(now) + " - " + num(now - g) + " = " + num(g) + " bits.");
			}
			tr.useView(treeView);
			if (n.edge >= 0) tr.edge(n.edge, EdgeState::Tree);
			const std::string& question = t.head[static_cast<std::size_t>(n.question)];
			tr.nodeLabel(n.cell, question + "?");
			tr.node(n.cell, NodeState::Current);
			tr.step(4, question + " tells us the most (" + num(best) + " bits), so " + (where.empty() ? "it becomes the first question" : "it is the next question for " + where) + ". Its " + std::to_string(n.children.size()) + " answers split the rows.");
			tr.node(n.cell, NodeState::Visited);
		}

		// ---- A new example walks down the tree
		tr.useView(treeView);
		std::vector<std::string> known;
		for (std::size_t c = 0; c < last; c++) known.push_back(t.head[c] + ": " + example[c]);
		tr.clearPanels();
		tr.panel("New example", known);
		std::size_t at = 0;
		std::string route;
		bool unknown = false;
		tr.node(tree[0].cell, NodeState::Path);
		tr.step(6, "The tree is finished. Now a new example, whose result is not known. Start at the top and answer the questions.");
		while (tree[at].question >= 0)
		{
			const std::size_t column = static_cast<std::size_t>(tree[at].question);
			const auto& children = tree[at].children;
			const auto next = std::find_if(children.begin(), children.end(), [&](std::size_t child) { return tree[child].answer == example[column]; });
			if (next == children.end()) { unknown = true; break; }
			at = *next;
			route += (route.empty() ? "" : " \xE2\x86\x92 ") + t.head[column] + " = " + example[column];
			tr.edge(tree[at].edge, EdgeState::Path);
			tr.node(tree[at].cell, NodeState::Path);
			tr.step(6, t.head[column] + " is " + example[column] + ", so follow that branch. " + (tree[at].question < 0 ? "It ends in a leaf: " + tree[at].result + "." : "The next question is " + t.head[static_cast<std::size_t>(tree[at].question)] + "."));
		}
		const std::string answer = tree[at].result;
		const std::string ending = unknown
			? "The table never had this answer for " + t.head[static_cast<std::size_t>(tree[at].question)] + ", so the tree falls back on the most common result here: " + answer + "."
			: "The tree predicts " + t.head[last] + " = " + answer + ".";
		std::size_t right = 0;
		for (const TreeNode& n : tree) if (n.question < 0) for (std::size_t r : n.rows) right += t.result(r) == n.result;
		const std::string first = tree[0].question < 0 ? "No question was needed." : "The most useful question is " + t.head[static_cast<std::size_t>(tree[0].question)] + ".";
		const std::string fit = "The tree gets " + std::to_string(right) + " of the " + std::to_string(t.rows.size()) + " rows it learned from right.";
		tr.step(6, ending + " " + fit + " New examples are a harder test: a tree that fits every detail of a small table can still be wrong about the world.", true);
		tr.setSummary(first + " " + ending + " " + fit);
		tr.result("root", tree[0].question < 0 ? "" : t.head[static_cast<std::size_t>(tree[0].question)]);
		tr.result("gains", gains);
		std::string questions;
		for (const TreeNode& n : tree) if (n.question >= 0) questions += (questions.empty() ? "" : "; ") + (n.answer.empty() ? "" : n.answer + ": ") + t.head[static_cast<std::size_t>(n.question)];
		tr.result("questions", questions);
		tr.result("leaves", std::to_string(leaves));
		tr.result("prediction", answer);
		tr.result("route", route);
		tr.result("unknown", unknown ? "true" : "false");
		tr.result("right", std::to_string(right));
		tr.result("rows", std::to_string(t.rows.size()));
	}
}
