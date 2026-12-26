//! @copyright 2022-2026 Ali Ibrahim. Licensed under the MIT License (see LICENSE).
//! @author Ali Ibrahim
//!
//! The words every graph algorithm takes for granted: what a graph and a tree are, and their types.
//! "graph" and "tree" walk over the drawn graph. "graph-types" and "tree-types" either check which
//! types the drawn graph is, or tour a small example of each type, one view per example.

#include <algorithm>
#include <cmath>
#include <cstdlib>
#include <limits>
#include <queue>

#include "../Common.h"
#include "stepgraph/Algorithms.h"

namespace stepgraph
{
	namespace
	{
		std::string counted(std::size_t n, const std::string& one, const std::string& many)
		{
			return std::to_string(n) + " " + (n == 1 ? one : many);
		}
		std::string edgeText(const Graph& g, int e)
		{
			return g.nodes[g.edges[e].u].label + (g.directed ? " \xE2\x86\x92 " : " \xE2\x80\x93 ") + g.nodes[g.edges[e].v].label;
		}
		//! "connected, cyclic and bipartite".
		std::string sentence(const std::vector<std::string>& words)
		{
			std::string text;
			for (std::size_t i = 0; i < words.size(); i++) text += (i ? (i + 1 == words.size() ? " and " : ", ") : "") + words[i];
			return text;
		}
		void paintNodes(Tracer& tr, const std::vector<int>& vertices, NodeState state) { for (const int v : vertices) tr.node(v, state); }
		void paintEdges(Tracer& tr, const std::vector<int>& edges, EdgeState state) { for (const int e : edges) tr.edge(e, state); }
		std::vector<int> firstNumbers(int n)
		{
			std::vector<int> all(n);
			for (int i = 0; i < n; i++) all[i] = i;
			return all;
		}
		//! The same graph with the arrows removed.
		Graph withoutArrows(const Graph& g)
		{
			Graph u = g;
			u.directed = false;
			return u;
		}

		//! The pieces of the graph when arrows are ignored: piece[v] counts from 0.
		int findPieces(const Graph& g, std::vector<int>& piece)
		{
			const Adjacency adjacency = buildAdjacency(withoutArrows(g));
			piece.assign(g.size(), -1);
			int pieces = 0;
			for (int s = 0; s < g.size(); s++)
			{
				if (piece[s] >= 0) continue;
				std::queue<int> queue;
				piece[s] = pieces;
				for (queue.push(s); !queue.empty(); queue.pop())
				{
					for (const Arc& arc : adjacency[queue.front()])
					{
						if (piece[arc.to] < 0) { piece[arc.to] = pieces; queue.push(arc.to); }
					}
				}
				pieces++;
			}
			return pieces;
		}

		//! A cycle of the graph, if there is one: its vertices in order, and the edges between them.
		class CycleFinder
		{
		public:
			explicit CycleFinder(const Graph& graph) : g(graph), adjacency(buildAdjacency(graph)), colour(graph.size(), 0)
			{
				for (int v = 0; v < g.size() && edges.empty(); v++) if (!colour[v]) visit(v, -1);
			}
			bool found() const { return !edges.empty(); }
			std::string text() const
			{
				std::vector<int> closed = vertices;
				closed.push_back(vertices.front());
				return joinLabels(g, closed);
			}
			std::vector<int> vertices, edges;

		private:
			bool visit(int u, int cameBy)
			{
				colour[u] = 1;
				path.push_back(u);
				for (const Arc& arc : adjacency[u])
				{
					if (!g.directed && arc.edge == cameBy) continue;
					if (colour[arc.to] == 2) continue;
					pathEdges.push_back(arc.edge);
					if (colour[arc.to] == 1)
					{
						const auto start = std::find(path.begin(), path.end(), arc.to);
						vertices.assign(start, path.end());
						edges.assign(pathEdges.begin() + (start - path.begin()), pathEdges.end());
						return true;
					}
					if (visit(arc.to, arc.edge)) return true;
					pathEdges.pop_back();
				}
				colour[u] = 2;
				path.pop_back();
				return false;
			}
			const Graph& g;
			Adjacency adjacency;
			std::vector<int> colour, path, pathEdges;
		};

		//! Breadth-first distances from `s`, with the parent and the edge each vertex was reached by.
		struct Reach
		{
			std::vector<int> depth, parent, parentEdge, order;
			Reach(const Graph& g, int s) : depth(g.size(), -1), parent(g.size(), -1), parentEdge(g.size(), -1)
			{
				const Adjacency adjacency = buildAdjacency(g);
				depth[s] = 0;
				order.push_back(s);
				for (std::size_t i = 0; i < order.size(); i++)
				{
					const int u = order[i];
					for (const Arc& arc : adjacency[u])
					{
						if (depth[arc.to] >= 0) continue;
						depth[arc.to] = depth[u] + 1;
						parent[arc.to] = u;
						parentEdge[arc.to] = arc.edge;
						order.push_back(arc.to);
					}
				}
			}
			int farthest() const
			{
				int best = order.front();
				for (const int v : order) if (depth[v] > depth[best]) best = v;
				return best;
			}
		};

		//! A drawn tree hung from its root. Children are in the order they are drawn, left to right.
		struct RootedTree
		{
			std::vector<std::vector<int>> children;
			Reach reach;
			int height{ 0 };
			RootedTree(const Graph& tree, int root) : children(tree.size()), reach(tree, root)
			{
				for (const int v : reach.order)
				{
					height = std::max(height, reach.depth[v]);
					if (reach.parent[v] >= 0) children[reach.parent[v]].push_back(v);
				}
				for (auto& list : children)
				{
					std::stable_sort(list.begin(), list.end(), [&](int a, int b) { return tree.nodes[a].x < tree.nodes[b].x; });
				}
			}
			std::vector<int> leaves() const
			{
				std::vector<int> found;
				for (const int v : reach.order) if (children[v].empty()) found.push_back(v);
				return found;
			}
		};

		//! Check that the drawing is a tree. Records the steps, and the reason when it is not.
		bool traceTreeCheck(const Graph& g, Tracer& tr, int countLine, int connectedLine, int failLine)
		{
			const std::size_t n = g.nodes.size(), m = g.edges.size();
			paintEdges(tr, firstNumbers(static_cast<int>(m)), EdgeState::Considering);
			tr.step(countLine, "Count first: " + counted(n, "vertex", "vertices") + " and " + counted(m, "edge", "edges") + ". A tree with "
				+ counted(n, "vertex", "vertices") + " always has exactly " + counted(n - 1, "edge", "edges") + "."
				+ (g.directed ? " The arrows do not matter for this check." : ""));
			tr.resetStates();

			std::vector<int> piece;
			const int pieces = findPieces(g, piece);
			const Graph plain = withoutArrows(g);
			const CycleFinder cycle(plain);
			std::string reason;
			if (pieces > 1)
			{
				for (int v = 0; v < g.size(); v++) tr.node(v, nodePathColour(piece[v]));
				tr.step(connectedLine, "The drawing falls into " + std::to_string(pieces) + " separate pieces, so some vertices cannot reach each other.");
				reason = "it is in " + std::to_string(pieces) + " pieces";
			}
			else
			{
				paintNodes(tr, firstNumbers(g.size()), NodeState::Visited);
				tr.step(connectedLine, "Everything hangs together: every vertex can be reached from every other.");
			}
			tr.resetStates();
			if (cycle.found())
			{
				paintNodes(tr, cycle.vertices, NodeState::Cycle);
				paintEdges(tr, cycle.edges, EdgeState::Cycle);
				reason += (reason.empty() ? "" : " and ") + std::string("it has the cycle ") + cycle.text();
			}
			tr.result("tree", reason.empty() ? "true" : "false");
			if (reason.empty()) return true;
			tr.result("reason", reason);
			tr.step(failLine, "This is a graph, but not a tree: " + reason + ".");
			tr.setSummary("Not a tree: " + reason + ". " + (cycle.found() ? "Delete one edge of the cycle and run it again." : "Join the pieces with an edge and run it again."));
			return false;
		}

		void treeLegend(Tracer& tr)
		{
			tr.nodeLegend("current", "Vertex in focus");
			tr.nodeLegend("frontier", "Child");
			tr.nodeLegend("visited", "Passes the check");
			tr.nodeLegend("path", "Highlighted example");
			tr.nodeLegend("cycle", "Breaks the rule");
			tr.edgeLegend("considering", "Edge in focus");
			tr.edgeLegend("tree", "Parent to child");
			tr.edgeLegend("path", "Highlighted example");
			tr.edgeLegend("cycle", "Breaks the rule");
		}
		void graphLegend(Tracer& tr)
		{
			tr.nodeLegend("current", "Vertex in focus");
			tr.nodeLegend("frontier", "Neighbour");
			tr.nodeLegend("visited", "Passes the check");
			tr.nodeLegend("path", "Highlighted example");
			tr.nodeLegend("cycle", "On the cycle");
			tr.edgeLegend("considering", "Edge in focus");
			tr.edgeLegend("path", "Highlighted example");
			tr.edgeLegend("cycle", "On the cycle");
		}

		// ---- The tours: one small example per type

		struct Spot { const char* label; double x, y; };
		Graph drawing(bool directed, const std::vector<Spot>& spots, const std::vector<Edge>& edges)
		{
			Graph g;
			g.directed = directed;
			for (const Spot& s : spots) g.addNode(s.label, s.x, s.y);
			g.edges = edges;
			return g;
		}
		//! Add an example and make it the active view.
		int show(Tracer& tr, const std::string& title, const Graph& g, bool weights = false)
		{
			const int view = tr.addView(title, g, -1, -1, weights);
			tr.useView(view);
			return view;
		}

		//! A binary tree given level by level, "" for a free place. Vertices keep that order.
		Graph levels(const std::vector<std::string>& places)
		{
			Graph g;
			g.directed = false;
			std::vector<int> at(places.size(), -1);
			std::size_t start = 0, width = 1;
			int depth = 0;
			for (std::size_t i = 0; i < places.size(); i++)
			{
				if (i == start + width) { start += width; width *= 2; depth++; }
				if (places[i].empty()) continue;
				at[i] = g.addNode(places[i], 900.0 * (2.0 * static_cast<double>(i - start) + 1.0) / (2.0 * static_cast<double>(width)), 90.0 + depth * 125.0);
				if (i) g.addEdge(at[(i - 1) / 2], at[i]);
			}
			return g;
		}

		void tourGraphTypes(Tracer& tr)
		{
			tr.setPseudocode({
				"undirected: an edge works both ways",
				"directed:   an edge has an arrow and works one way",
				"weighted:   every edge carries a number",
				"connected:  there is a way between any two vertices",
				"cyclic:     some walk returns to its start",
				"DAG:        directed, and no walk ever returns",
				"bipartite:  two groups, and edges only between them",
				"complete:   every pair of vertices has an edge",
				"one graph can be several of these at once" });
			const std::vector<Spot> people{ { "Ann", 200, 130 }, { "Bob", 640, 110 }, { "Cat", 250, 400 }, { "Dan", 690, 390 } };

			show(tr, "Undirected graph", drawing(false, people, { { 0, 1 }, { 0, 2 }, { 1, 3 }, { 2, 3 } }));
			tr.step(0, "An undirected graph: a line means \"are friends\". If Ann is a friend of Bob, then Bob is a friend of Ann.");
			paintNodes(tr, { 0, 1 }, NodeState::Path);
			tr.edge(0, EdgeState::Path);
			tr.step(0, "The edge Ann \xE2\x80\x93 Bob can be walked in both directions. Roads and friendships usually look like this.");

			show(tr, "Directed graph", drawing(true, people, { { 0, 1 }, { 2, 0 }, { 1, 3 }, { 3, 2 }, { 3, 0 } }));
			tr.step(1, "A directed graph: now an arrow means \"follows\". An arrow points one way only.");
			tr.node(0, NodeState::Current);
			tr.node(1, NodeState::Frontier);
			tr.edge(0, EdgeState::Considering);
			tr.step(1, "Ann follows Bob, but there is no arrow back: Bob does not follow Ann. Web links and one-way streets work like this.");

			const int weighted = show(tr, "Weighted graph", drawing(false,
				{ { "Home", 150, 260 }, { "Shop", 400, 110 }, { "Park", 420, 420 }, { "School", 740, 250 } },
				{ { 0, 1, 3 }, { 1, 3, 2 }, { 0, 3, 9 }, { 0, 2, 4 }, { 2, 3, 6 } }), true);
			tr.step(2, "A weighted graph: each edge has a number, here the minutes a road takes. It could also be a price or a distance.");
			paintNodes(tr, { 0, 1, 3 }, NodeState::Path);
			paintEdges(tr, { 0, 1 }, EdgeState::Path);
			tr.step(2, "Home \xE2\x86\x92 Shop \xE2\x86\x92 School takes 3 + 2 = 5 minutes. The direct road takes 9, so fewer edges is not always cheaper.");

			show(tr, "Disconnected graph", drawing(false,
				{ { "A", 130, 150 }, { "B", 330, 110 }, { "C", 240, 370 }, { "D", 600, 150 }, { "E", 790, 260 }, { "F", 610, 400 } },
				{ { 0, 1 }, { 1, 2 }, { 0, 2 }, { 3, 4 }, { 4, 5 } }));
			tr.step(3, "Is there a way from A to F? No edge crosses the gap, so this graph is disconnected.");
			paintNodes(tr, { 0, 1, 2 }, NodeState::Path0);
			paintNodes(tr, { 3, 4, 5 }, NodeState::Path1);
			tr.step(3, "It has 2 pieces, called connected components: A, B, C and D, E, F. One edge between them would make the graph connected.");

			show(tr, "Cyclic graph", drawing(true,
				{ { "A", 140, 260 }, { "B", 380, 110 }, { "C", 640, 260 }, { "D", 390, 410 }, { "E", 830, 260 } },
				{ { 0, 1 }, { 1, 2 }, { 2, 3 }, { 3, 1 }, { 2, 4 } }));
			tr.step(4, "A cyclic graph has at least one cycle: a walk that comes back to where it started.");
			paintNodes(tr, { 1, 2, 3 }, NodeState::Cycle);
			paintEdges(tr, { 1, 2, 3 }, EdgeState::Cycle);
			tr.step(4, "B \xE2\x86\x92 C \xE2\x86\x92 D \xE2\x86\x92 B is a cycle. An algorithm that does not remember where it has been would go round forever.");

			show(tr, "Directed acyclic graph (DAG)", drawing(true,
				{ { "Wake", 110, 260 }, { "Wash", 330, 130 }, { "Cook", 330, 400 }, { "Dress", 560, 130 }, { "Eat", 560, 400 }, { "Leave", 790, 260 } },
				{ { 0, 1 }, { 0, 2 }, { 1, 3 }, { 2, 4 }, { 3, 5 }, { 4, 5 } }));
			tr.step(5, "A directed graph with no cycle is called a DAG, a directed acyclic graph. Here an arrow means \"must come before\".");
			paintNodes(tr, { 0, 1, 3, 5 }, NodeState::Path);
			paintEdges(tr, { 0, 2, 4 }, EdgeState::Path);
			tr.step(5, "Every walk moves forward and ends. That is why plans, recipes and course lists are DAGs: the work can always be put in order.");

			show(tr, "Bipartite graph", drawing(false,
				{ { "Ann", 230, 90 }, { "Bob", 230, 260 }, { "Cat", 230, 430 }, { "Cook", 670, 90 }, { "Drive", 670, 260 }, { "Paint", 670, 430 } },
				{ { 0, 3 }, { 0, 4 }, { 1, 4 }, { 2, 3 }, { 2, 5 } }));
			tr.step(6, "A bipartite graph has two groups of vertices. Here people are on the left and jobs on the right.");
			paintNodes(tr, { 0, 1, 2 }, NodeState::Path0);
			paintNodes(tr, { 3, 4, 5 }, NodeState::Path1);
			tr.step(6, "Every edge joins one group to the other, never two people or two jobs. Matching problems have this shape.");

			show(tr, "Complete graph", drawing(false,
				{ { "A", 450, 70 }, { "B", 700, 220 }, { "C", 610, 450 }, { "D", 290, 450 }, { "E", 200, 220 } },
				{ { 0, 1 }, { 0, 2 }, { 0, 3 }, { 0, 4 }, { 1, 2 }, { 1, 3 }, { 1, 4 }, { 2, 3 }, { 2, 4 }, { 3, 4 } }));
			tr.step(7, "A complete graph has an edge between every pair of vertices, like a league where each team plays every other team.");
			tr.node(0, NodeState::Current);
			paintNodes(tr, { 1, 2, 3, 4 }, NodeState::Frontier);
			paintEdges(tr, { 0, 1, 2, 3 }, EdgeState::Considering);
			tr.step(7, "Each of the 5 teams has 4 neighbours. That makes 5 \xC3\x97 4 / 2 = 10 edges, the most a simple undirected graph of 5 vertices can have.");

			tr.useView(weighted);
			tr.resetStates();
			tr.step(8, "One graph can be several types at once. This road map is undirected, weighted, connected and cyclic.");
			tr.result("examples", "8");
			tr.setSummary("Eight types: undirected, directed, weighted, disconnected, cyclic, DAG, bipartite and complete. Choose \"Check my graph\" to see which ones your own drawing is.");
		}

		void checkGraphTypes(const Graph& g, Tracer& tr)
		{
			tr.setPseudocode({
				"directed?  do the edges have arrows",
				"weighted?  do the edges carry other numbers than 1",
				"connected? is everything in one piece",
				"cyclic?    does some walk return to its start",
				"bipartite? can two colours keep neighbours apart",
				"complete?  does every pair have an edge",
				"put the answers together" });
			tr.addView("Graph", g, -1, -1, true);
			const int n = g.size(), m = static_cast<int>(g.edges.size());
			std::vector<std::string> types;
			const auto note = [&](const std::string& key, bool yes, const std::string& type)
			{
				tr.result(key, yes ? "true" : "false");
				types.push_back(type);
				tr.panel("Types so far", types);
			};

			paintEdges(tr, firstNumbers(m), EdgeState::Considering);
			note("directed", g.directed, g.directed ? "directed" : "undirected");
			tr.step(0, g.directed ? "The edges have arrows, so the graph is directed: each edge works one way."
				: "The edges have no arrows, so the graph is undirected: each edge works both ways.");

			bool weighted = false;
			for (const Edge& e : g.edges) weighted = weighted || e.weight != 1.0;
			note("weighted", weighted, weighted ? "weighted" : "unweighted");
			tr.step(1, weighted ? "The edges carry numbers, so the graph is weighted: those numbers count when you look for the best route."
				: "Every edge counts as 1, so the graph is unweighted. Give an edge another number to make it weighted.");
			tr.resetStates();

			std::vector<int> piece;
			const int pieces = findPieces(g, piece);
			for (int v = 0; v < n; v++) tr.node(v, nodePathColour(piece[v]));
			note("connected", pieces == 1, pieces == 1 ? "connected" : "disconnected");
			tr.result("pieces", std::to_string(pieces));
			tr.step(2, (pieces == 1 ? std::string("Everything is in one piece, so the graph is connected")
				: "The vertices fall into " + std::to_string(pieces) + " pieces, so the graph is disconnected")
				+ (g.directed ? " (arrows are ignored for this question)." : "."));
			tr.resetStates();

			const CycleFinder cycle(g);
			paintNodes(tr, cycle.vertices, NodeState::Cycle);
			paintEdges(tr, cycle.edges, EdgeState::Cycle);
			note("cyclic", cycle.found(), cycle.found() ? "cyclic" : g.directed ? "acyclic (a DAG)" : "acyclic");
			if (cycle.found()) tr.result("cycle", cycle.text());
			tr.step(3, cycle.found() ? "The walk " + cycle.text() + " comes back to its start, so the graph is cyclic."
				: g.directed ? std::string("No walk along the arrows ever comes back, so this is a DAG: a directed acyclic graph.")
				: std::string("No walk comes back to its start without using an edge twice, so the graph is acyclic.")
					+ (pieces == 1 ? " Connected and acyclic: this graph is a tree." : " Every piece of it is a tree: a forest."));
			tr.resetStates();

			// Colour by distance from the first vertex of each piece; an edge inside one colour is a conflict.
			const Graph plain = withoutArrows(g);
			std::vector<int> side(n, -1);
			for (int s = 0; s < n; s++)
			{
				if (side[s] >= 0) continue;
				const Reach reach(plain, s);
				for (const int v : reach.order) side[v] = reach.depth[v] % 2;
			}
			for (int v = 0; v < n; v++) tr.node(v, side[v] ? NodeState::Path1 : NodeState::Path0);
			int conflict = -1;
			for (int e = 0; e < m && conflict < 0; e++) if (side[g.edges[e].u] == side[g.edges[e].v]) conflict = e;
			if (conflict >= 0) tr.edge(conflict, EdgeState::Cycle);
			note("bipartite", conflict < 0, conflict < 0 ? "bipartite" : "not bipartite");
			tr.step(4, conflict < 0 ? std::string("Two colours are enough: no edge joins two vertices of the same colour, so the graph is bipartite.")
				: "Give neighbours different colours, starting from one vertex. " + edgeText(g, conflict) + " ends up with the same colour twice, so the graph is not bipartite.");
			tr.resetStates();

			std::vector<std::vector<bool>> joined(n, std::vector<bool>(n, false));
			for (const Edge& e : g.edges) joined[e.u][e.v] = joined[e.v][e.u] = true;
			int a = -1, b = -1;
			for (int u = 0; u < n && a < 0; u++) for (int v = u + 1; v < n && a < 0; v++) if (!joined[u][v]) { a = u; b = v; }
			if (a >= 0) paintNodes(tr, { a, b }, NodeState::Current);
			note("complete", a < 0, a < 0 ? "complete" : "not complete");
			tr.step(5, a < 0 ? std::string("Every pair of vertices has an edge, so the graph is complete.")
				: "There is no edge between " + g.nodes[a].label + " and " + g.nodes[b].label + ", so the graph is not complete.");
			tr.resetStates();

			const std::string text = sentence(types);
			tr.step(6, "All together, this graph is " + text + ".");
			tr.setSummary("This graph is " + text + ".");
			tr.result("types", text);
		}

		void tourTreeTypes(Tracer& tr)
		{
			tr.setPseudocode({
				"general tree:  any number of children",
				"binary tree:   at most two children, left and right",
				"full:          every vertex has 0 or 2 children",
				"complete:      levels full, the last filled from the left",
				"perfect:       all levels full",
				"balanced:      left and right heights differ by at most 1",
				"chain:         one child each, as slow as a list",
				"search tree:   smaller on the left, larger on the right",
				"heap:          complete, and no parent smaller than a child",
				"one tree can be several of these at once" });

			show(tr, "General tree", drawing(false,
				{ { "Boss", 450, 90 }, { "Sales", 180, 230 }, { "Tech", 450, 230 }, { "Money", 720, 230 },
					{ "Ann", 90, 390 }, { "Bob", 240, 390 }, { "Cat", 350, 390 }, { "Dan", 450, 390 }, { "Eve", 550, 390 } },
				{ { 0, 1 }, { 0, 2 }, { 0, 3 }, { 1, 4 }, { 1, 5 }, { 2, 6 }, { 2, 7 }, { 2, 8 } }));
			tr.step(0, "A general tree: every vertex may have any number of children. A company chart looks like this.");
			tr.node(2, NodeState::Current);
			paintNodes(tr, { 6, 7, 8 }, NodeState::Frontier);
			paintEdges(tr, { 5, 6, 7 }, EdgeState::Tree);
			tr.step(0, "Tech has 3 children, Sales has 2 and Money has none. Folders on a disk are a general tree too.");

			show(tr, "Binary tree", levels({ "A", "B", "C", "D", "", "E", "F", "", "", "", "", "", "G" }));
			tr.step(1, "A binary tree: every vertex has at most two children, called the left child and the right child.");
			tr.node(1, NodeState::Current);
			tr.node(3, NodeState::Frontier);
			tr.edge(2, EdgeState::Tree);
			tr.step(1, "B has only a left child, D. That is allowed: at most two means zero, one or two.");

			show(tr, "Full binary tree", levels({ "A", "B", "C", "", "", "D", "E", "", "", "", "", "F", "G" }));
			tr.step(2, "A full binary tree: every vertex has two children or none, never just one.");
			paintNodes(tr, { 0, 2, 3 }, NodeState::Current);
			paintNodes(tr, { 1, 4, 5, 6 }, NodeState::Path);
			tr.step(2, "A, C and D have two children each. B, E, F and G have none: they are leaves. The levels do not have to be even.");

			show(tr, "Complete binary tree", levels({ "A", "B", "C", "D", "E", "F" }));
			tr.step(3, "A complete binary tree: every level is full, except perhaps the last one, which fills up from the left.");
			paintNodes(tr, { 3, 4, 5 }, NodeState::Path);
			tr.step(3, "The last level holds D, E and F with no gap before them. The next vertex would become the right child of C.");

			show(tr, "Perfect binary tree", levels({ "A", "B", "C", "D", "E", "F", "G" }));
			tr.step(4, "A perfect binary tree: every level is completely full, so all leaves are equally deep.");
			paintNodes(tr, { 3, 4, 5, 6 }, NodeState::Path);
			tr.step(4, "The levels hold 1, 2 and 4 vertices: each level doubles. With 20 levels there is room for more than a million.");

			show(tr, "Balanced binary tree", levels({ "A", "B", "C", "D", "E", "", "F" }));
			tr.step(5, "A balanced tree: at every vertex the left and the right side are almost equally high, at most one level apart.");
			paintNodes(tr, { 1, 3, 4 }, NodeState::Path0);
			paintNodes(tr, { 2, 5 }, NodeState::Path1);
			tr.step(5, "Under A both sides are 2 levels high. A balanced tree stays low, so every vertex is only a few steps from the root.");

			show(tr, "Degenerate tree (a chain)", drawing(false,
				{ { "A", 180, 70 }, { "B", 310, 165 }, { "C", 440, 260 }, { "D", 570, 355 }, { "E", 700, 450 } }, { { 0, 1 }, { 1, 2 }, { 2, 3 }, { 3, 4 } }));
			tr.step(6, "The opposite of balanced: every vertex has one child, so the tree is just a chain.");
			paintNodes(tr, firstNumbers(5), NodeState::Cycle);
			paintEdges(tr, firstNumbers(4), EdgeState::Cycle);
			tr.step(6, "Reaching E takes 4 steps for only 5 vertices. With a million vertices it could take almost a million steps.");

			const int search = show(tr, "Binary search tree", levels({ "50", "30", "70", "20", "40", "60", "80" }));
			tr.step(7, "A binary search tree keeps numbers in order: everything on the left is smaller, everything on the right is larger.");
			tr.node(0, NodeState::Current);
			tr.step(7, "Look for 60. Start at the root: 60 is larger than 50, so go right. The whole left side is out of the race.");
			tr.node(0, NodeState::Path);
			tr.node(2, NodeState::Current);
			tr.edge(1, EdgeState::Path);
			tr.step(7, "60 is smaller than 70, so go left.");
			tr.node(2, NodeState::Path);
			tr.node(5, NodeState::Path);
			tr.edge(4, EdgeState::Path);
			tr.step(7, "Found after 3 looks at 7 numbers. In a balanced search tree every look throws away about half of what is left.");

			show(tr, "Heap", levels({ "90", "70", "80", "30", "60", "50" }));
			tr.step(8, "A heap is a complete binary tree where no parent is smaller than its children. Left and right have no order.");
			tr.node(0, NodeState::Path);
			tr.step(8, "So the largest number is always at the top, ready to take. Turned round, the smallest is on top: Dijkstra uses such a heap as its queue.");

			tr.useView(search);
			tr.resetStates();
			tr.step(9, "One tree can be several types at once. This one is a search tree, and it is also binary, full, complete, perfect and balanced.");
			tr.result("examples", "9");
			tr.setSummary("Nine shapes: general, binary, full, complete, perfect, balanced, chain, search tree and heap. Choose \"Check my tree\" to see which ones your own drawing is.");
		}

		//! The whole label as a number.
		bool readNumber(const std::string& text, double& value)
		{
			char* end = nullptr;
			value = std::strtod(text.c_str(), &end);
			return !text.empty() && *end == '\0' && std::isfinite(value);
		}

		void checkTreeTypes(const Graph& g, int root, Tracer& tr)
		{
			tr.setPseudocode({
				"first: is it a tree at all",
				"binary?      at most two children each",
				"full?        0 or 2 children each",
				"complete?    levels full, the last from the left",
				"perfect?     full, and all leaves equally deep",
				"balanced?    side heights differ by at most 1",
				"search tree? smaller left, larger right",
				"heap?        complete, parents all larger (or all smaller)",
				"put the answers together" });
			tr.addView("Tree", g, root, -1, false);
			if (!traceTreeCheck(g, tr, 0, 0, 0)) return;

			const Graph plain = withoutArrows(g);
			const RootedTree tree(plain, root);
			const int n = g.size();
			const auto name = [&](int v) { return g.nodes[v].label; };
			std::vector<std::string> types;
			const auto check = [&](int line, const std::string& key, bool yes, const std::string& type, const std::vector<int>& wrong, const std::string& message)
			{
				tr.resetStates();
				if (yes) paintNodes(tr, firstNumbers(n), NodeState::Visited);
				paintNodes(tr, wrong, NodeState::Cycle);
				tr.result(key, yes ? "true" : "false");
				if (yes) types.push_back(type);
				tr.panel("Types so far", types);
				tr.step(line, message);
			};
			const auto finish = [&]()
			{
				tr.resetStates();
				const std::string text = sentence(types);
				tr.result("types", text);
				tr.step(8, "All together, this tree is: " + text + ".");
				tr.setSummary("With " + name(root) + " as the root, this tree is: " + text + ".");
			};

			tr.result("height", std::to_string(tree.height));
			int widest = root;
			for (const int v : tree.reach.order) if (tree.children[v].size() > tree.children[widest].size()) widest = v;
			const std::size_t most = tree.children[widest].size();
			if (most > 2)
			{
				types.push_back("general");
				check(1, "binary", false, "", { widest }, name(widest) + " has " + std::to_string(most) + " children, so this is a general tree, not a binary one. The other types are about binary trees.");
				finish();
				return;
			}
			check(1, "binary", true, "binary", {}, "No vertex has more than two children, so this is a binary tree.");

			// Which side a child is on is read from the drawing; an only child is left unless drawn further right.
			std::vector<int> left(n, -1), right(n, -1), only;
			for (const int v : tree.reach.order)
			{
				const std::vector<int>& kids = tree.children[v];
				if (kids.size() == 2) { left[v] = kids[0]; right[v] = kids[1]; }
				else if (kids.size() == 1)
				{
					only.push_back(v);
					(g.nodes[kids[0]].x > g.nodes[v].x ? right[v] : left[v]) = kids[0];
				}
			}
			check(2, "full", only.empty(), "full", only, only.empty() ? std::string("Every vertex has two children or none, so the tree is full.")
				: joinLabels(g, only, ", ") + (only.size() == 1 ? " has" : " have") + " just one child, so the tree is not full.");

			// Read level by level, -1 for a free place: a vertex after a free place breaks "complete".
			std::vector<int> places{ root };
			bool gap = false;
			int afterGap = -1;
			for (std::size_t i = 0; i < places.size() && afterGap < 0; i++)
			{
				const int v = places[i];
				if (v < 0) { gap = true; continue; }
				if (gap) afterGap = v;
				places.push_back(left[v]);
				places.push_back(right[v]);
			}
			const bool complete = afterGap < 0;
			std::vector<int> wrong;
			if (!complete) wrong.push_back(afterGap);
			check(3, "complete", complete, "complete", wrong,
				complete ? std::string("Read level by level, from left to right, there is no gap, so the tree is complete.")
				: "Read level by level, there is an empty place before " + name(afterGap) + ", so the tree is not complete.");

			std::vector<int> shallow;
			for (const int v : tree.leaves()) if (tree.reach.depth[v] < tree.height) shallow.push_back(v);
			check(4, "perfect", only.empty() && shallow.empty(), "perfect", shallow.empty() ? only : shallow,
				!shallow.empty() ? "Leaf " + name(shallow.front()) + " is at depth " + std::to_string(tree.reach.depth[shallow.front()]) + " and the deepest leaf at " + std::to_string(tree.height) + ", so the tree is not perfect."
				: only.empty() ? "The tree is full and every leaf is at depth " + std::to_string(tree.height) + ", so it is perfect."
				: std::string("All leaves are equally deep, but the tree is not full, so it is not perfect."));

			std::vector<int> high(n, -1);
			const auto heightOf = [&](int v) { return v < 0 ? -1 : high[v]; };
			const auto tilt = [&](int v) { return std::abs(heightOf(left[v]) - heightOf(right[v])); };
			int crooked = -1;
			for (auto it = tree.reach.order.rbegin(); it != tree.reach.order.rend(); ++it)
			{
				high[*it] = 1 + std::max(heightOf(left[*it]), heightOf(right[*it]));
				if (crooked < 0 && tilt(*it) > 1) crooked = *it;
			}
			wrong.clear();
			if (crooked >= 0) wrong.push_back(crooked);
			check(5, "balanced", crooked < 0, "balanced", wrong,
				crooked < 0 ? std::string("At every vertex the two sides differ by at most one level, so the tree is balanced.")
				: "At " + name(crooked) + " one side is " + std::to_string(tilt(crooked)) + " levels higher than the other, so the tree is not balanced.");

			std::vector<double> value(n);
			bool numbers = true;
			for (int v = 0; v < n; v++) numbers = readNumber(g.nodes[v].label, value[v]) && numbers;
			if (!numbers)
			{
				tr.resetStates();
				tr.step(6, "The names are not all numbers, so there is nothing to compare: search tree and heap do not apply here.");
				finish();
				return;
			}
			// Every vertex must lie between the limits set by the vertices above it.
			const double infinity = std::numeric_limits<double>::infinity();
			std::vector<double> low(n, -infinity), top(n, infinity);
			int misplaced = -1;
			for (const int v : tree.reach.order)
			{
				if (misplaced < 0 && (value[v] <= low[v] || value[v] >= top[v])) misplaced = v;
				if (left[v] >= 0) { low[left[v]] = low[v]; top[left[v]] = std::min(top[v], value[v]); }
				if (right[v] >= 0) { top[right[v]] = top[v]; low[right[v]] = std::max(low[v], value[v]); }
			}
			wrong.clear();
			if (misplaced >= 0) wrong.push_back(misplaced);
			check(6, "search", misplaced < 0, "a search tree", wrong,
				misplaced < 0 ? std::string("Everything left of a vertex is smaller and everything right of it is larger, so this is a binary search tree.")
				: name(misplaced) + " is on the wrong side of a vertex above it, so this is not a search tree.");

			bool falling = true, rising = true;
			for (const int v : tree.reach.order)
			{
				const int up = tree.reach.parent[v];
				if (up < 0) continue;
				falling = falling && value[up] >= value[v];
				rising = rising && value[up] <= value[v];
			}
			const bool heap = complete && (falling || rising) && n > 1;
			check(7, "heap", heap, falling ? "a max-heap" : "a min-heap", {},
				heap ? std::string("The tree is complete and no parent is ") + (falling ? "smaller" : "larger") + " than its children, so it is a "
					+ (falling ? "max-heap: the largest" : "min-heap: the smallest") + " number is on top."
				: !complete ? std::string("A heap must be complete, and this tree is not.")
				: n == 1 ? std::string("One vertex alone is not worth calling a heap.")
				: std::string("Some parents are larger than a child and some are smaller, so this is not a heap."));
			finish();
		}
	}

	void runGraphBasics(const Request& request, Tracer& tr)
	{
		const Graph& g = request.graph;
		const int n = g.size(), m = static_cast<int>(g.edges.size());
		const auto name = [&](int v) { return g.nodes[v].label; };
		tr.setPseudocode({
			"graph = vertices + edges",
			"vertex: one thing (a place, a person, a page)",
			"edge: a link between two vertices",
			"neighbours of v: the vertices one edge away",
			"degree of v: how many edges touch v",
			"path: walk from edge to edge",
			"cycle: a path that returns to its start",
			"connected: a way exists between any two vertices" });
		graphLegend(tr);
		tr.addView("Graph", g, -1, -1, false);
		tr.step(0, "This is a graph: " + counted(n, "vertex", "vertices") + " and " + counted(m, "edge", "edges") + ". Only what is linked to what matters, not where things are drawn.");

		paintNodes(tr, firstNumbers(n), NodeState::Current);
		tr.step(1, "The shapes with a name are the vertices (one of them is a vertex; many books say node). They stand for things: places, people, web pages.");
		tr.resetStates();
		paintEdges(tr, firstNumbers(m), EdgeState::Considering);
		tr.step(2, std::string("The lines are the edges. An edge links two vertices") + (g.directed ? ", and here it has an arrow, so it only goes one way." : ", and here it can be used in both directions."));
		tr.resetStates();

		// Degrees count every edge that touches a vertex; the busiest vertex shows what a neighbour is.
		std::vector<int> degree(n, 0);
		for (const Edge& e : g.edges) { degree[e.u]++; degree[e.v]++; }
		const int hub = static_cast<int>(std::max_element(degree.begin(), degree.end()) - degree.begin());
		const Adjacency adjacency = buildAdjacency(g);
		std::vector<int> around;
		for (const Arc& arc : adjacency[hub])
		{
			if (std::find(around.begin(), around.end(), arc.to) == around.end()) around.push_back(arc.to);
			tr.edge(arc.edge, EdgeState::Considering);
		}
		paintNodes(tr, around, NodeState::Frontier);
		tr.node(hub, NodeState::Current);
		tr.step(3, around.empty() ? "From " + name(hub) + " no edge leads anywhere: it has no neighbours."
			: "Look at " + name(hub) + ". One edge away: " + joinLabels(g, around, ", ") + ". " + (around.size() == 1 ? "This is its only neighbour." : "These are its neighbours."));
		tr.resetStates();

		if (n <= 12)
		{
			for (int v = 0; v < n; v++)
			{
				for (int e = 0; e < m; e++) tr.edge(e, g.edges[e].u == v || g.edges[e].v == v ? EdgeState::Considering : EdgeState::Idle);
				tr.node(v, NodeState::Current);
				tr.nodeLabel(v, std::to_string(degree[v]));
				tr.step(4, counted(degree[v], "edge touches ", "edges touch ") + name(v) + ", so its degree is " + std::to_string(degree[v]) + ".");
				tr.node(v, NodeState::Visited);
			}
		}
		else
		{
			for (int v = 0; v < n; v++) tr.nodeLabel(v, std::to_string(degree[v]));
			tr.step(4, "The number at each vertex is its degree: how many edges touch it.");
		}
		tr.resetStates();
		tr.step(4, "Add up all degrees and you get " + std::to_string(2 * m) + ", twice the number of edges, because every edge has two ends.");
		for (int v = 0; v < n; v++) tr.nodeLabel(v, "");

		const Reach reach(g, 0);
		const std::vector<int> path = pathTo(reach.farthest(), reach.parent);
		if (path.size() > 1)
		{
			tr.node(0, NodeState::Path);
			std::vector<int> walked{ 0 };
			for (std::size_t i = 1; i < path.size(); i++)
			{
				walked.push_back(path[i]);
				tr.edge(reach.parentEdge[path[i]], EdgeState::Path);
				tr.node(path[i], NodeState::Path);
				tr.step(5, i + 1 < path.size() ? "Walk along an edge, then along the next one: " + joinLabels(g, walked) + "."
					: "A walk like this is a path: " + joinLabels(g, walked) + ". Its length is " + counted(i, "edge", "edges") + ".");
			}
			tr.result("path", joinLabels(g, path));
		}
		else tr.step(5, "No edge leads away from " + name(0) + ", so no path starts there.");
		tr.resetStates();

		const CycleFinder cycle(g);
		paintNodes(tr, cycle.vertices, NodeState::Cycle);
		paintEdges(tr, cycle.edges, EdgeState::Cycle);
		tr.step(6, cycle.found() ? "This path comes back to where it started: " + cycle.text() + ". That is a cycle."
			: std::string("No path comes back to its start here, so this graph has no cycle."));
		tr.resetStates();

		std::vector<int> piece;
		const int pieces = findPieces(g, piece);
		for (int v = 0; v < n; v++) tr.node(v, pieces == 1 ? NodeState::Visited : nodePathColour(piece[v]));
		tr.step(7, pieces == 1 ? std::string("Everything hangs together in one piece, so the graph is connected.") + (g.directed ? " (For this question, ignore the arrows.)" : "")
			: "The graph has " + std::to_string(pieces) + " separate pieces, so it is not connected.");

		tr.result("vertices", std::to_string(n));
		tr.result("edges", std::to_string(m));
		tr.result("busiest", name(hub));
		tr.result("degree", std::to_string(degree[hub]));
		tr.result("cycle", cycle.found() ? "true" : "false");
		tr.result("pieces", std::to_string(pieces));
		tr.setSummary("A graph with " + counted(n, "vertex", "vertices") + " and " + counted(m, "edge", "edges") + ". The highest degree is " + std::to_string(degree[hub]) + ", at " + name(hub)
			+ ". The graph is " + (pieces == 1 ? "connected" : "in " + std::to_string(pieces) + " pieces") + " and has " + (cycle.found() ? "a cycle." : "no cycle."));
	}

	void runGraphTypes(const Request& request, Tracer& tr)
	{
		graphLegend(tr);
		if (request.mode == "tour") tourGraphTypes(tr);
		else checkGraphTypes(request.graph, tr);
	}

	void runTreeBasics(const Request& request, Tracer& tr)
	{
		const Graph& g = request.graph;
		const int root = request.source, n = g.size();
		const auto name = [&](int v) { return g.nodes[v].label; };
		tr.setPseudocode({
			"tree = connected graph without a cycle",
			"n vertices have exactly n - 1 edges",
			"connected: everything hangs together",
			"root: the vertex we start from, depth 0",
			"parent and child: one level up, one level down",
			"leaf: a vertex without children",
			"height: the depth of the deepest leaf",
			"subtree: a vertex with everything below it",
			"exactly one path between any two vertices" });
		treeLegend(tr);
		tr.addView("Tree", g, root, -1, false);
		tr.step(0, "A tree is a special graph: connected, and without any cycle. Is this drawing one?");
		if (!traceTreeCheck(g, tr, 1, 2, 0)) return;
		tr.step(0, "No path comes back to its start, so there is no cycle. Connected and no cycle: this is a tree.");

		const Graph plain = withoutArrows(g);
		const RootedTree tree(plain, root);
		tr.node(root, NodeState::Current);
		tr.nodeLabel(root, "0");
		tr.step(3, "Pick one vertex as the root: " + name(root) + ". Its depth is 0. In computing, trees grow downwards from the root.");
		tr.resetStates();

		const bool oneByOne = n <= 20;
		for (const int v : tree.reach.order)
		{
			const std::vector<int>& kids = tree.children[v];
			if (kids.empty()) continue;
			for (const int c : kids)
			{
				tr.nodeLabel(c, std::to_string(tree.reach.depth[c]));
				tr.node(c, NodeState::Frontier);
				tr.edge(tree.reach.parentEdge[c], EdgeState::Tree);
			}
			tr.node(v, NodeState::Current);
			if (oneByOne) tr.step(4, name(v) + " is the parent of " + joinLabels(g, kids, ", ") + ". " + (kids.size() == 1 ? "That child is" : "These children are") + " at depth " + std::to_string(tree.reach.depth[v] + 1) + ".");
			tr.node(v, NodeState::Idle);
			paintNodes(tr, kids, NodeState::Idle);
		}
		if (!oneByOne) tr.step(4, "Every vertex except the root has exactly one parent. The numbers are the depths.");

		const std::vector<int> leaves = tree.leaves();
		paintNodes(tr, leaves, NodeState::Path);
		tr.step(5, counted(leaves.size(), "vertex has", "vertices have") + " no children: " + joinLabels(g, leaves, ", ") + ". " + (leaves.size() == 1 ? "It is a leaf." : "They are the leaves."));
		paintNodes(tr, leaves, NodeState::Idle);

		const int deepest = tree.reach.farthest();
		const std::vector<int> down = pathTo(deepest, tree.reach.parent);
		paintNodes(tr, down, NodeState::Path);
		for (const int v : down) if (tree.reach.parentEdge[v] >= 0) tr.edge(tree.reach.parentEdge[v], EdgeState::Path);
		tr.step(6, "The deepest leaf is " + name(deepest) + ", at depth " + std::to_string(tree.height) + ". So the height of the tree is " + std::to_string(tree.height) + ".");
		paintNodes(tr, down, NodeState::Idle);
		for (const int v : down) if (tree.reach.parentEdge[v] >= 0) tr.edge(tree.reach.parentEdge[v], EdgeState::Tree);

		int top = -1;
		for (const int v : tree.reach.order) if (top < 0 && v != root && !tree.children[v].empty()) top = v;
		if (top >= 0)
		{
			std::vector<int> under{ top };
			for (std::size_t i = 0; i < under.size(); i++)
			{
				const std::vector<int>& kids = tree.children[under[i]];
				under.insert(under.end(), kids.begin(), kids.end());
			}
			paintNodes(tr, under, NodeState::Path0);
			tr.step(7, name(top) + " with everything below it (" + joinLabels(g, under, ", ") + ") is a tree again: a subtree. Many algorithms solve the subtrees first.");
			paintNodes(tr, under, NodeState::Idle);
		}
		if (leaves.size() > 1)
		{
			const Reach from(plain, leaves.front());
			const std::vector<int> across = pathTo(leaves.back(), from.parent);
			paintNodes(tr, across, NodeState::Path);
			for (const int v : across) if (from.parentEdge[v] >= 0) tr.edge(from.parentEdge[v], EdgeState::Path);
			tr.step(8, "From " + name(leaves.front()) + " to " + name(leaves.back()) + " there is exactly one path: " + joinLabels(g, across) + ". That is true for any two vertices of a tree.");
			tr.result("path", joinLabels(g, across));
		}
		tr.result("height", std::to_string(tree.height));
		tr.result("leaves", std::to_string(leaves.size()));
		tr.result("leafList", joinLabels(g, leaves, ", "));
		tr.result("deepest", joinLabels(g, down));
		tr.setSummary("A tree with " + counted(n, "vertex", "vertices") + " and " + counted(g.edges.size(), "edge", "edges") + ". Root " + name(root) + ", height " + std::to_string(tree.height) + ", " + counted(leaves.size(), "leaf", "leaves") + ".");
	}

	void runTreeTypes(const Request& request, Tracer& tr)
	{
		treeLegend(tr);
		if (request.mode == "tour") tourTreeTypes(tr);
		else checkTreeTypes(request.graph, request.source, tr);
	}
}
