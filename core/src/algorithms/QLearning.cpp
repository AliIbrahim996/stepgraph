//! @copyright 2022-2026 Ali Ibrahim. Licensed under the MIT License (see LICENSE).
//! @author Ali Ibrahim
//!
//! Q-learning in a small grid world, step by step: the first episode move by move, then the
//! training summed up, then the walk the agent has learned. All chance comes from a seed.
//!
//! The grid is drawn with the "world" layout: a vertex's name is "square|kind" (free, start,
//! goal, trap or wall) and its label is "up,right,down,left|best move|agent", where an unknown
//! value is empty, the best move is one of U R D L or empty, and "@" says the agent is here.

#include <algorithm>
#include <array>
#include <cmath>
#include <queue>
#include <string>
#include <vector>

#include "Plot.h"
#include "SeededRandom.h"
#include "stepgraph/Algorithms.h"

namespace stepgraph
{
	namespace
	{
		const int episodes = 300, movesInDetail = 24, moveLimit = 100;
		const double goalReward = 10, trapReward = -10, stepReward = -1;
		const int rowStep[4] = { -1, 0, 1, 0 }, columnStep[4] = { 0, 1, 0, -1 };
		const char* const moveNames[4] = { "up", "right", "down", "left" };

		//! The map, row by row: S start, G goal, T trap, # wall, . free.
		std::vector<std::string> mapOf(const Request& request)
		{
			if (request.data == "room") return { "S...", ".#.T", "....", "T..G" };
			if (request.data == "cliff") return { "......", "......", "......", "STTTTG" };
			if (request.data == "maze") return { "S.#..", "..#.T", "#....", "..#.#", ".T..G" };
			std::vector<std::string> rows;
			std::string row;
			for (char c : request.map + " ")
			{
				if (c == ' ' || c == '/' || c == ',')
				{
					if (!row.empty()) rows.push_back(row);
					row.clear();
				}
				else row += c == 's' ? 'S' : c == 'g' ? 'G' : c == 't' ? 'T' : c;
			}
			return rows;
		}

		//! The world: squares are numbered row by row.
		class World
		{
		public:
			explicit World(const std::vector<std::string>& map) : rows(static_cast<int>(map.size())), columns(static_cast<int>(map[0].size()))
			{
				for (const std::string& row : map) cells += row;
				start = static_cast<int>(cells.find('S'));
				goal = static_cast<int>(cells.find('G'));
			}

			//! Where a move leads. Walls and the edge of the grid stop the agent where it is.
			int after(int at, int move) const
			{
				const int r = at / columns + rowStep[move], c = at % columns + columnStep[move];
				if (r < 0 || c < 0 || r >= rows || c >= columns || cells[static_cast<std::size_t>(r * columns + c)] == '#') return at;
				return r * columns + c;
			}

			bool ends(int at) const { return at == goal || cells[static_cast<std::size_t>(at)] == 'T'; }
			double reward(int at) const { return at == goal ? goalReward : cells[static_cast<std::size_t>(at)] == 'T' ? trapReward : stepReward; }
			std::string name(int at) const { return std::string(1, static_cast<char>('a' + at % columns)) + std::to_string(at / columns + 1); }

			//! The fewest moves from the start to the goal without a trap, or -1.
			int shortest() const
			{
				std::vector<int> distance(cells.size(), -1);
				std::queue<int> open;
				distance[static_cast<std::size_t>(start)] = 0;
				open.push(start);
				while (!open.empty())
				{
					const int at = open.front();
					open.pop();
					if (at == goal) return distance[static_cast<std::size_t>(at)];
					if (ends(at)) continue;
					for (int move = 0; move < 4; move++)
					{
						const int next = after(at, move);
						if (distance[static_cast<std::size_t>(next)] < 0) { distance[static_cast<std::size_t>(next)] = distance[static_cast<std::size_t>(at)] + 1; open.push(next); }
					}
				}
				return -1;
			}

			std::string cells;
			int rows, columns, start{ 0 }, goal{ 0 };
		};

		std::string num(double value) { return plotNumber(value, 2); }
		std::string factor(double value) { return value < 0 ? "(" + num(value) + ")" : num(value); }

		const std::vector<std::string> pseudocode{
			"Q(square, move) \xE2\x86\x90 0 for every square and move",
			"for each episode: start at S",
			"    with chance epsilon: any move, else the move with the best Q",
			"    make the move; see the reward r and the new square",
			"    Q \xE2\x86\x90 Q + alpha \xC2\xB7 (r + gamma \xC2\xB7 best Q there - Q)",
			"    stop at the goal or in a trap",
			"walk: always take the move with the best Q",
		};

		//! What the agent knows.
		struct Knowledge
		{
			explicit Knowledge(std::size_t squares) : q(squares, { { 0, 0, 0, 0 } }), tried(squares, { { false, false, false, false } }) {}
			double best(int at) const { const auto& v = q[static_cast<std::size_t>(at)]; return *std::max_element(v.begin(), v.end()); }
			//! The best move, or -1 while nothing was tried here.
			int bestMove(int at) const
			{
				const auto& t = tried[static_cast<std::size_t>(at)];
				if (std::none_of(t.begin(), t.end(), [](bool b) { return b; })) return -1;
				const auto& v = q[static_cast<std::size_t>(at)];
				return static_cast<int>(std::max_element(v.begin(), v.end()) - v.begin());
			}
			std::vector<std::array<double, 4>> q;
			std::vector<std::array<bool, 4>> tried;
		};
	}

	std::string qLearningProblem(const Request& request)
	{
		if (request.data != "room" && request.data != "cliff" && request.data != "maze" && request.data != "custom") return "Choose a grid.";
		if (!(request.alpha > 0 && request.alpha <= 1)) return "Choose a learning rate (alpha) above 0 and at most 1.";
		if (!(request.gamma >= 0 && request.gamma < 1)) return "Choose a discount (gamma) from 0 to below 1.";
		if (!(request.epsilon >= 0 && request.epsilon <= 1)) return "Choose an exploration rate (epsilon) from 0 to 1.";
		if (request.seed < 1 || request.seed > 1000000) return "Choose a seed from 1 to 1000000.";
		if (request.data != "custom") return "";
		const std::vector<std::string> map = mapOf(request);
		if (map.size() < 4 || map.size() > 6) return "Type 4 to 6 rows separated by spaces; there are " + std::to_string(map.size()) + ".";
		int starts = 0, goals = 0;
		for (const std::string& row : map)
		{
			if (row.size() < 4 || row.size() > 6 || row.size() != map[0].size()) return "Every row needs the same length, from 4 to 6 squares.";
			if (row.find_first_not_of("SGT#.") != std::string::npos) return "Use only S (start), G (goal), T (trap), # (wall) and . (free).";
			starts += static_cast<int>(std::count(row.begin(), row.end(), 'S'));
			goals += static_cast<int>(std::count(row.begin(), row.end(), 'G'));
		}
		if (starts != 1 || goals != 1) return "The grid needs exactly one start S and one goal G.";
		if (World(map).shortest() < 0) return "The goal cannot be reached from the start. Remove a wall or a trap.";
		return "";
	}

	void runQLearning(const Request& request, Tracer& tr)
	{
		const World world(mapOf(request));
		const std::size_t squares = world.cells.size();
		Knowledge know(squares);
		SeededRandom random(request.seed);

		Graph view;
		view.directed = false;
		for (std::size_t i = 0; i < squares; i++)
		{
			const char c = world.cells[i];
			const std::string kind = c == 'S' ? "start" : c == 'G' ? "goal" : c == 'T' ? "trap" : c == '#' ? "wall" : "free";
			view.addNode(world.name(static_cast<int>(i)) + "|" + kind, static_cast<double>(static_cast<int>(i) % world.columns), static_cast<double>(static_cast<int>(i) / world.columns));
		}
		const int grid = tr.addView("The grid world", view, -1, -1, false, "world");
		tr.setPseudocode(pseudocode);
		tr.nodeLegend("current", "The agent is here");
		tr.nodeLegend("frontier", "The square it just left");
		tr.nodeLegend("path", "The learned way");

		const auto draw = [&](int agent)
		{
			for (std::size_t i = 0; i < squares; i++)
			{
				const int at = static_cast<int>(i);
				std::string label;
				if (world.cells[i] != '#' && !world.ends(at))
				{
					for (std::size_t m = 0; m < 4; m++) label += (m ? "," : "") + (know.tried[i][m] ? plotNumber(know.q[i][m], 1) : "");
					const int best = know.bestMove(at);
					label += "|" + (best < 0 ? std::string() : std::string(1, "URDL"[best])) + "|";
				}
				else label = "||";
				tr.nodeLabel(at, label + (at == agent ? "@" : ""));
			}
		};
		const auto clearStates = [&]() { for (std::size_t i = 0; i < squares; i++) tr.node(static_cast<int>(i), NodeState::Idle); };

		//! One move of training. Returns the new square.
		struct Move { int from, move, to; bool explored; double old, reward, ahead, now; };
		const auto makeMove = [&](int at)
		{
			Move m{};
			m.from = at;
			m.explored = random.unit() < request.epsilon;
			auto& q = know.q[static_cast<std::size_t>(at)];
			if (m.explored) m.move = static_cast<int>(random.below(4));
			else
			{
				// Among equally good moves, pick one at random.
				std::vector<int> good;
				for (int k = 0; k < 4; k++) if (q[static_cast<std::size_t>(k)] == know.best(at)) good.push_back(k);
				m.move = good[random.below(good.size())];
			}
			m.to = world.after(at, m.move);
			m.reward = world.reward(m.to);
			m.ahead = world.ends(m.to) ? 0 : know.best(m.to);
			double& value = q[static_cast<std::size_t>(m.move)];
			m.old = value;
			value += request.alpha * (m.reward + request.gamma * m.ahead - value);
			m.now = value;
			know.tried[static_cast<std::size_t>(at)][static_cast<std::size_t>(m.move)] = true;
			return m;
		};

		// ---- The first episode, move by move
		draw(world.start);
		tr.node(world.start, NodeState::Current);
		tr.panel("Rewards", { "goal: +10", "trap: -10", "any other move: -1" });
		tr.panel("Settings", { "alpha (how fast it learns) = " + num(request.alpha), "gamma (how much the future counts) = " + num(request.gamma), "epsilon (how often it tries anything) = " + num(request.epsilon) });
		tr.step(0, "An agent wakes up on the start square. It does not know the map or the rewards; it can only try moves and see what happens. Each square will show how good its four moves seem.");
		std::vector<double> totals;
		int at = world.start;
		double total = 0;
		for (int count = 1; count <= moveLimit; count++)
		{
			const Move m = makeMove(at);
			total += m.reward;
			at = m.to;
			if (count <= movesInDetail)
			{
				clearStates();
				draw(at);
				tr.node(m.from, NodeState::Frontier);
				tr.node(at, NodeState::Current);
				const std::string what = m.to == m.from ? "bumps into a wall and stays on " + world.name(at) : m.to == world.goal ? "reaches the goal" : world.ends(m.to) ? "falls into the trap on " + world.name(at) : "lands on " + world.name(at);
				tr.step(world.ends(at) ? 5 : 4, "Episode 1, move " + std::to_string(count) + ": from " + world.name(m.from) + " it goes " + moveNames[m.move] + (m.explored ? " (a random try)" : "") + ", " + what + ", reward " + num(m.reward) + ". Q("
					+ world.name(m.from) + ", " + moveNames[m.move] + ") = " + num(m.old) + " + " + num(request.alpha) + " \xC2\xB7 (" + num(m.reward) + " + " + num(request.gamma) + " \xC2\xB7 " + factor(m.ahead) + " - " + factor(m.old) + ") = " + num(m.now) + ".");
			}
			else if (count == movesInDetail + 1)
			{
				clearStates();
				draw(at);
				tr.node(at, NodeState::Current);
				tr.step(4, "The agent is still wandering. The rest of this episode follows the same rule, so it is not shown move by move.");
			}
			if (world.ends(at)) break;
		}
		totals.push_back(total);

		// ---- Many more episodes
		tr.clearPanels();
		std::vector<std::string> rewards{ "episode 1: " + num(total) };
		for (int episode = 2; episode <= episodes; episode++)
		{
			at = world.start;
			total = 0;
			for (int count = 0; count < moveLimit && !world.ends(at); count++)
			{
				const Move m = makeMove(at);
				total += m.reward;
				at = m.to;
			}
			totals.push_back(total);
			if (episode == 2 || episode == 5 || episode == 10 || episode == 20 || episode == 50 || episode == 100 || episode == episodes)
			{
				clearStates();
				draw(-1);
				rewards.push_back("episode " + std::to_string(episode) + ": " + num(total));
				tr.panel("Total reward", rewards);
				tr.step(1, "After " + std::to_string(episode) + " episodes. An arrow shows the best move known in each square" + (episode <= 10 ? "; good values spread back from the goal a little further each time." : episode < episodes ? "." : ". Training stops here."));
			}
		}
		double low = -20;
		std::vector<PlotPoint> averages;
		for (std::size_t i = 0; i < totals.size(); i++)
		{
			const std::size_t from = i < 9 ? 0 : i - 9;
			double sum = 0;
			for (std::size_t k = from; k <= i; k++) sum += totals[k];
			averages.push_back({ double(i + 1), sum / double(i - from + 1) });
			low = std::min(low, averages.back().y);
		}
		PlotView plot(1, episodes, low, goalReward, "episode", "reward (average of the last 10)");
		const int curve = plot.curve("Average reward");
		plot.addTo(tr, "The reward during training");
		tr.nodeLabel(curve, plotCurve(averages));
		tr.node(curve, NodeState::Path);
		tr.clearPanels();
		tr.step(1, "The total reward of each episode, averaged over ten. It starts low, while the agent wanders and falls into traps, and rises as it learns. It keeps wobbling because the agent still tries random moves.");

		// ---- The learned walk, without random moves
		tr.useView(grid);
		clearStates();
		std::vector<bool> been(squares, false);
		std::string route = world.name(world.start);
		at = world.start;
		int moves = 0;
		double earned = 0;
		draw(at);
		tr.node(at, NodeState::Path);
		tr.step(6, "Now the agent stops exploring and always follows its best move, from the start.");
		bool lost = false;
		while (!world.ends(at) && !lost)
		{
			been[static_cast<std::size_t>(at)] = true;
			const int move = know.bestMove(at);
			const int next = move < 0 ? at : world.after(at, move);
			lost = been[static_cast<std::size_t>(next)];
			if (lost) break;
			at = next;
			moves++;
			earned += world.reward(at);
			route += " \xE2\x86\x92 " + world.name(at);
			draw(at);
			tr.node(at, NodeState::Path);
			tr.step(6, "Move " + std::to_string(moves) + ": " + moveNames[move] + " to " + world.name(at) + (at == world.goal ? ", the goal." : world.ends(at) ? ", a trap." : "."));
		}
		const int shortest = world.shortest();
		const bool solved = at == world.goal;
		std::string outcome;
		if (solved) outcome = "The agent learned to walk from the start to the goal in " + std::to_string(moves) + " moves" + (moves == shortest ? ", the fewest possible" : "; the fewest possible is " + std::to_string(shortest)) + ". Nobody told it where the goal was.";
		else if (lost) outcome = "The agent has not learned a way to the goal: following its best moves it walks in circles. More exploring or another seed would help.";
		else outcome = "The agent walks into a trap: it has not learned enough yet. More exploring or another seed would help.";
		tr.step(6, outcome, true);
		tr.setSummary(outcome);
		tr.result("solved", solved ? "true" : "false");
		tr.result("moves", std::to_string(moves));
		tr.result("shortest", std::to_string(shortest));
		tr.result("reward", num(earned));
		tr.result("route", route);
		tr.result("episodes", std::to_string(episodes));
		tr.result("startValue", plotNumber(know.best(world.start), 4));
		// The value of the last move of the learned walk, which should be close to the goal's reward.
		double last = 0;
		for (std::size_t i = 0; i < squares; i++)
		{
			for (int m = 0; m < 4; m++) if (world.cells[i] != '#' && !world.ends(static_cast<int>(i)) && world.after(static_cast<int>(i), m) == world.goal) last = std::max(last, know.q[i][static_cast<std::size_t>(m)]);
		}
		tr.result("goalMove", plotNumber(last, 4));
	}
}
