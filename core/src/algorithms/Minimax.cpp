//! @copyright 2022-2026 Ali Ibrahim. Licensed under the MIT License (see LICENSE).
//! @author Ali Ibrahim
//!
//! Minimax on the last moves of a tic-tac-toe game, step by step, with or without alpha-beta
//! pruning. X wants a high score and O a low one: +1 when X wins, 0 for a draw, -1 when O wins.
//! Squares are numbered 1 to 9, row by row.

#include <algorithm>
#include <string>
#include <vector>

#include "stepgraph/Algorithms.h"

namespace stepgraph
{
	namespace
	{
		const std::size_t mostEmpty = 4; // five empty squares already give hundreds of positions

		//! A position in the game tree. `cell` is its box in the drawing.
		struct Position
		{
			std::string board;  //!< nine characters: X, O or .
			char toMove{ 'X' };
			int move{ -1 };     //!< the square just taken, 0 to 8, or -1 at the top
			int depth{ 0 };
			std::vector<std::size_t> replies;
			double x{ 0 };
			int cell{ -1 }, edge{ -1 };
		};

		char other(char player) { return player == 'X' ? 'O' : 'X'; }

		char winner(const std::string& b)
		{
			static const int lines[8][3] = { { 0, 1, 2 }, { 3, 4, 5 }, { 6, 7, 8 }, { 0, 3, 6 }, { 1, 4, 7 }, { 2, 5, 8 }, { 0, 4, 8 }, { 2, 4, 6 } };
			for (const auto& line : lines) if (b[line[0]] != '.' && b[line[0]] == b[line[1]] && b[line[1]] == b[line[2]]) return b[line[0]];
			return '.';
		}

		bool finished(const std::string& b) { return winner(b) != '.' || b.find('.') == std::string::npos; }
		int score(const std::string& b) { const char w = winner(b); return w == 'X' ? 1 : w == 'O' ? -1 : 0; }
		std::string scoreText(int value) { return value > 0 ? "+1" : value < 0 ? "-1" : "0"; }

		//! Every position that can follow, depth first.
		std::size_t grow(std::vector<Position>& tree, const std::string& board, char toMove, int move, int depth)
		{
			const std::size_t me = tree.size();
			Position position;
			position.board = board;
			position.toMove = toMove;
			position.move = move;
			position.depth = depth;
			tree.push_back(position);
			if (finished(board)) return me;
			for (int square = 0; square < 9; square++)
			{
				if (board[static_cast<std::size_t>(square)] != '.') continue;
				std::string next = board;
				next[static_cast<std::size_t>(square)] = toMove;
				const std::size_t reply = grow(tree, next, other(toMove), square, depth + 1);
				tree[me].replies.push_back(reply);
			}
			return me;
		}

		//! The position of a request: a preset, or the typed board without spaces.
		std::string boardOf(const Request& request, char& toMove)
		{
			toMove = request.turn == "O" ? 'O' : 'X';
			if (request.data == "win") { toMove = 'X'; return "XOXO.O..."; }
			if (request.data == "draw") { toMove = 'X'; return "O.OOX.X.."; }
			if (request.data == "lost") { toMove = 'X'; return "O.OX..O.X"; }
			std::string board;
			for (char c : request.board)
			{
				if (c == ' ' || c == '/') continue;
				board += c == 'x' ? 'X' : c == 'o' || c == '0' ? 'O' : c == '-' || c == '_' ? '.' : c;
			}
			return board;
		}

		//! The search. It records steps when a tracer is given, and always counts the positions it looks at.
		class Search
		{
		public:
			Search(const std::vector<Position>& positions, bool prune, Tracer* tracer, const std::vector<int>& squares)
				: tree(positions), pruning(prune), tr(tracer), boardCells(squares), values(positions.size(), 0) {}

			int run(std::size_t at, int alpha, int beta)
			{
				const Position& p = tree[at];
				visited++;
				const bool high = p.toMove == 'X';
				if (p.replies.empty())
				{
					values[at] = score(p.board);
					if (tr)
					{
						show(p, NodeState::Current);
						label(at, scoreText(values[at]), alpha, beta);
						const char w = winner(p.board);
						tr->step(1, name(p) + (w == '.' ? ": the board is full and nobody has three in a row. A draw scores 0."
							: std::string(": ") + w + " has three in a row. That scores " + scoreText(values[at]) + "."));
						tr->node(p.cell, NodeState::Visited);
					}
					return values[at];
				}
				if (tr)
				{
					show(p, NodeState::Current);
					label(at, "", alpha, beta);
					tr->step(high ? 2 : 3, (at == 0 ? "It is " + std::string(1, p.toMove) + "'s turn, with " + std::to_string(p.replies.size()) + " free squares."
						: name(p) + ": the game goes on, so look at " + p.toMove + "'s replies.")
						+ (high ? " X will pick the highest score." : " O will pick the lowest score."));
				}
				int best = high ? -2 : 2;
				std::size_t choice = 0;
				for (std::size_t i = 0; i < p.replies.size(); i++)
				{
					if (tr)
					{
						tr->node(p.cell, NodeState::Frontier);
						if (tree[p.replies[i]].edge >= 0) tr->edge(tree[p.replies[i]].edge, EdgeState::Considering);
					}
					const int value = run(p.replies[i], alpha, beta);
					if (tr) tr->edge(tree[p.replies[i]].edge, EdgeState::Tree);
					if (high ? value > best : value < best) { best = value; choice = i; }
					if (high) alpha = std::max(alpha, best); else beta = std::min(beta, best);
					if (tr) label(at, scoreText(best), alpha, beta);
					if (pruning && alpha >= beta && i + 1 < p.replies.size())
					{
						const std::size_t left = p.replies.size() - i - 1;
						if (tr)
						{
							for (std::size_t k = i + 1; k < p.replies.size(); k++) skip(p.replies[k]);
							show(p, NodeState::Current);
							// A win for the side to move cannot be beaten; otherwise a better option higher up decides.
							const bool unbeatable = best == (high ? 1 : -1);
							tr->step(4, name(p) + ": " + p.toMove + " already has a reply worth " + scoreText(best)
								+ (unbeatable && (high ? beta >= 1 : alpha <= -1) ? ", and nothing can be better."
									: std::string(", while ") + other(p.toMove) + " can get " + scoreText(high ? beta : alpha) + " elsewhere. So " + other(p.toMove) + " has no reason to come here.")
								+ " Skip the other " + (left == 1 ? "reply." : std::to_string(left) + " replies."));
						}
						break;
					}
				}
				values[at] = best;
				best_ = choice;
				if (tr)
				{
					show(p, NodeState::Current);
					label(at, scoreText(best), alpha, beta);
					if (at != 0)
					{
						tr->step(high ? 2 : 3, name(p) + " is worth " + scoreText(best) + ": " + p.toMove + " would answer on square "
							+ std::to_string(tree[p.replies[choice]].move + 1) + ", the " + (high ? "highest" : "lowest") + " score it can get.");
						tr->node(p.cell, NodeState::Visited);
					}
				}
				return best;
			}

			//! The reply chosen in the position searched last, which is the top one after run(0, ...).
			std::size_t choiceAtTop() const { return best_; }
			int visited{ 0 };

			std::string name(const Position& p) const
			{
				return p.move < 0 ? "The current position" : std::string(1, other(p.toMove)) + " on " + std::to_string(p.move + 1);
			}

			//! Draw a position on the board; the square just taken is highlighted.
			void show(const Position& p, NodeState state)
			{
				tr->node(p.cell, state);
				for (std::size_t i = 0; i < 9; i++)
				{
					tr->nodeLabel(boardCells[i], p.board[i] == '.' ? "" : std::string(1, p.board[i]));
					tr->node(boardCells[i], static_cast<int>(i) == p.move ? NodeState::Current : NodeState::Visited);
				}
			}

		private:
			void label(std::size_t at, const std::string& value, int alpha, int beta)
			{
				const std::string bounds = "alpha = " + scoreBound(alpha) + ", beta = " + scoreBound(beta);
				tr->nodeLabel(tree[at].cell, value + (pruning ? "\n" + (value.empty() ? "" : value + "; ") + bounds : ""));
				if (pruning) tr->panel("Bounds at this position", { "alpha (X can already get) = " + scoreBound(alpha), "beta (O can already get) = " + scoreBound(beta) });
			}

			static std::string scoreBound(int value) { return value <= -2 ? "-\xE2\x88\x9E" : value >= 2 ? "+\xE2\x88\x9E" : scoreText(value); }

			void skip(std::size_t at)
			{
				tr->nodeLabel(tree[at].cell, "-\nskipped");
				tr->node(tree[at].cell, NodeState::CutSide);
				for (std::size_t reply : tree[at].replies) skip(reply);
			}

			const std::vector<Position>& tree;
			bool pruning;
			Tracer* tr;
			const std::vector<int>& boardCells;
			std::vector<int> values;
			std::size_t best_{ 0 };
		};

		const std::vector<std::string> minimaxPseudocode{
			"value(position):",
			"    if the game is over: return +1, 0 or -1",
			"    X to move: return the highest value of the replies",
			"    O to move: return the lowest value of the replies",
		};
		const std::vector<std::string> alphaBetaPseudocode{
			"value(position, alpha, beta):",
			"    if the game is over: return +1, 0 or -1",
			"    X to move: keep the highest value; raise alpha to it",
			"    O to move: keep the lowest value; lower beta to it",
			"    if alpha >= beta: skip the remaining replies",
		};
	}

	std::string minimaxProblem(const Request& request)
	{
		if (request.mode != "minimax" && request.mode != "alphabeta") return "Choose minimax or alpha-beta.";
		if (request.data != "win" && request.data != "draw" && request.data != "lost" && request.data != "custom") return "Choose a position.";
		if (request.data != "custom") return "";
		if (request.turn != "X" && request.turn != "O") return "Choose whose turn it is.";
		char toMove = 'X';
		const std::string board = boardOf(request, toMove);
		if (board.size() != 9 || board.find_first_not_of("XO.") != std::string::npos)
			return "Type nine squares, row by row, with X, O and . for a free one, such as XO. .X. O.O.";
		const auto count = [&](char c) { return std::count(board.begin(), board.end(), c); };
		const auto mine = count(toMove), theirs = count(other(toMove));
		if (theirs - mine != 0 && theirs - mine != 1)
			return std::string("With ") + toMove + " to move, " + other(toMove) + " must have as many marks as " + toMove + ", or one more.";
		if (winner(board) != '.') return std::string(1, winner(board)) + " has already won this position. Choose one where the game goes on.";
		const auto empty = count('.');
		if (empty == 0) return "The board is full. Leave at least one free square.";
		if (empty > static_cast<std::ptrdiff_t>(mostEmpty))
			return "Fill more squares: with " + std::to_string(empty) + " free the tree is too big to watch. Leave at most 4 free.";
		return "";
	}

	void runMinimax(const Request& request, Tracer& tr)
	{
		const bool prune = request.mode == "alphabeta";
		char toMove = 'X';
		const std::string board = boardOf(request, toMove);
		std::vector<Position> tree;
		grow(tree, board, toMove, -1, 0);

		// ---- The drawing: the board in the corner, and the game tree with its last positions evenly spread.
		std::size_t leaves = 0;
		int deepest = 0;
		for (const Position& p : tree) { if (p.replies.empty()) leaves++; deepest = std::max(deepest, p.depth); }
		const double slot = 880.0 / static_cast<double>(leaves);
		std::size_t placed = 0;
		for (Position& p : tree) if (p.replies.empty()) p.x = 10 + slot * (static_cast<double>(placed++) + 0.5);
		for (std::size_t i = tree.size(); i-- > 0;)
		{
			if (!tree[i].replies.empty()) tree[i].x = (tree[tree[i].replies.front()].x + tree[tree[i].replies.back()].x) / 2;
		}
		Graph view;
		view.directed = false;
		std::vector<int> squares;
		for (int i = 0; i < 9; i++) squares.push_back(view.addNode("#" + std::to_string(i + 1), 34 + i % 3 * 42, 32 + i / 3 * 42));
		for (Position& p : tree)
		{
			const double y = p.depth == 0 ? 32 : deepest == 1 ? 260 : 172 + (p.depth - 1) * 314.0 / (deepest - 1);
			const std::string label = p.move < 0 ? "Now" : std::string(1, other(p.toMove)) + std::to_string(p.move + 1);
			// Keep the top box clear of the board.
			p.cell = view.addNode(label, p.depth == 0 ? std::max(p.x, 260.0) : p.x, y);
		}
		for (const Position& p : tree) for (std::size_t reply : p.replies) tree[reply].edge = view.addEdge(p.cell, tree[reply].cell);
		tr.addView("Game tree", view, -1, -1, false, "tree");
		tr.setPseudocode(prune ? alphaBetaPseudocode : minimaxPseudocode);
		tr.nodeLegend("current", "Position on the board");
		tr.nodeLegend("frontier", "On the way there");
		tr.nodeLegend("visited", "Scored");
		tr.nodeLegend("cutside", "Skipped");
		tr.nodeLegend("path", "Best play");
		tr.edgeLegend("considering", "Being looked at");
		tr.edgeLegend("tree", "Looked at");
		tr.edgeLegend("path", "Best play");

		Search search(tree, prune, &tr, squares);
		search.show(tree[0], NodeState::Current);
		tr.step(0, "Which move is best? The boxes below are all " + std::to_string(tree.size()) + " positions that can still happen. Each one is named after the last move: X7 means X on square 7, counting row by row.");
		const int value = search.run(0, -2, 2);
		const std::size_t choice = search.choiceAtTop();
		const int bestMove = tree[tree[0].replies[choice]].move;

		Search plain(tree, false, nullptr, squares), pruned(tree, true, nullptr, squares);
		plain.run(0, -2, 2);
		pruned.run(0, -2, 2);

		// ---- The line of best play. In a skipped branch no value is known, but best play never enters one.
		std::string line;
		std::size_t at = 0;
		tr.node(tree[0].cell, NodeState::Path);
		while (!tree[at].replies.empty())
		{
			Search inner(tree, false, nullptr, squares);
			inner.run(at, -2, 2);
			const std::size_t next = tree[at].replies[inner.choiceAtTop()];
			line += (line.empty() ? "" : ", ") + std::string(1, tree[at].toMove) + " on " + std::to_string(tree[next].move + 1);
			tr.edge(tree[next].edge, EdgeState::Path);
			tr.node(tree[next].cell, NodeState::Path);
			at = next;
		}
		for (std::size_t i = 0; i < 9; i++)
		{
			tr.nodeLabel(squares[i], board[i] == '.' ? static_cast<int>(i) == bestMove ? std::string(1, toMove) : "" : std::string(1, board[i]));
			tr.node(squares[i], static_cast<int>(i) == bestMove ? NodeState::Path : NodeState::Visited);
		}
		tr.clearPanels();
		tr.panel("Positions looked at", { "minimax: " + std::to_string(plain.visited), "alpha-beta: " + std::to_string(pruned.visited) });
		const std::string meaning = value == 0 ? "a draw if both sides play well" : std::string(value > 0 ? "X" : "O") + " wins, whatever the other side does";
		tr.step(toMove == 'X' ? 2 : 3, std::string("The best move is ") + toMove + " on square " + std::to_string(bestMove + 1) + ", worth " + scoreText(value) + ": " + meaning + ". Best play: " + line + ".");
		const std::string saving = pruned.visited < plain.visited
			? "Minimax looks at " + std::to_string(plain.visited) + " positions here, alpha-beta at only " + std::to_string(pruned.visited) + ", and both find the same move and value."
			: "Alpha-beta cannot skip anything in this small tree: both look at " + std::to_string(plain.visited) + " positions.";
		tr.step(-1, saving + " Chess programs also stop at a fixed depth and estimate the score, because their trees never end.", true);
		tr.setSummary(std::string("Best move: ") + toMove + " on square " + std::to_string(bestMove + 1) + ", worth " + scoreText(value) + " (" + meaning + "). " + saving);
		tr.result("move", std::to_string(bestMove + 1));
		tr.result("value", std::to_string(value));
		tr.result("player", std::string(1, toMove));
		tr.result("positions", std::to_string(tree.size()));
		tr.result("visited", std::to_string(search.visited));
		tr.result("minimaxVisited", std::to_string(plain.visited));
		tr.result("alphaBetaVisited", std::to_string(pruned.visited));
	}
}
