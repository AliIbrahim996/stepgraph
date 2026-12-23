//! @copyright 2022-2026 Ali Ibrahim. Licensed under the MIT License (see LICENSE).
//! @author Ali Ibrahim
//!
//! K-means clustering (Lloyd's algorithm) in the plane, step by step, with random or k-means++
//! starting centres. All random choices come from a seed, so a run can be repeated.

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <limits>
#include <random>
#include <string>
#include <vector>

#include "Plot.h"
#include "stepgraph/Algorithms.h"

namespace stepgraph
{
	namespace
	{
		const std::size_t maxPoints = 40;
		const int maxRounds = 30;
		const double widest = 90, highest = 50; // the plot, with the same scale on both axes

		using Points = std::vector<PlotPoint>;

		//! Random numbers that are the same on every platform (the standard distributions are not).
		class Random
		{
		public:
			explicit Random(int seed) : engine(static_cast<std::uint32_t>(seed)) {}
			double unit() { return static_cast<double>(engine()) / 4294967296.0; }
			std::size_t below(std::size_t count) { return std::min(count - 1, static_cast<std::size_t>(unit() * static_cast<double>(count))); }
			//! Roughly a bell curve around 0, between -1 and 1.
			double bell() { return (unit() + unit() + unit() + unit() - 2) / 2; }
		private:
			std::mt19937 engine;
		};

		double rounded(double value) { return std::round(value * 10) / 10; }
		double squaredDistance(const PlotPoint& a, const PlotPoint& b) { return (a.x - b.x) * (a.x - b.x) + (a.y - b.y) * (a.y - b.y); }

		//! The points of a preset. They do not depend on the seed, which only picks the centres.
		Points presetPoints(const std::string& name)
		{
			Random random(7);
			Points out;
			if (name == "blobs")
			{
				for (const PlotPoint& centre : { PlotPoint{ 18, 13 }, PlotPoint{ 44, 38 }, PlotPoint{ 72, 14 } })
				{
					for (int i = 0; i < 8; i++) out.push_back({ rounded(centre.x + random.bell() * 14), rounded(centre.y + random.bell() * 14) });
				}
			}
			else if (name == "moons")
			{
				for (int i = 0; i < 13; i++)
				{
					const double angle = 3.14159265358979 * i / 12;
					out.push_back({ rounded(35 - 24 * std::cos(angle)), rounded(20 + 22 * std::sin(angle)) });
					out.push_back({ rounded(57 - 24 * std::cos(angle)), rounded(29 - 22 * std::sin(angle)) });
				}
			}
			else
			{
				for (int i = 0; i < 28; i++) out.push_back({ rounded(4 + random.unit() * 82), rounded(4 + random.unit() * 42) });
			}
			return out;
		}

		std::size_t nearest(const PlotPoint& point, const Points& centres)
		{
			std::size_t best = 0;
			for (std::size_t c = 1; c < centres.size(); c++) if (squaredDistance(point, centres[c]) < squaredDistance(point, centres[best])) best = c;
			return best;
		}

		double totalDistance(const Points& points, const Points& centres, const std::vector<std::size_t>& cluster)
		{
			double total = 0;
			for (std::size_t i = 0; i < points.size(); i++) total += squaredDistance(points[i], centres[cluster[i]]);
			return total;
		}

		//! Which points become the first centres.
		std::vector<std::size_t> startingCentres(const Points& points, std::size_t count, bool plusPlus, int seed)
		{
			Random random(seed);
			std::vector<std::size_t> chosen{ random.below(points.size()) };
			while (chosen.size() < count)
			{
				// k-means++: the chance of a point is its squared distance to the nearest centre so far.
				// Plain random: every point that is not on a chosen one has the same chance.
				std::vector<double> weight;
				double sum = 0;
				for (const PlotPoint& point : points)
				{
					double distance = std::numeric_limits<double>::max();
					for (std::size_t c : chosen) distance = std::min(distance, squaredDistance(point, points[c]));
					weight.push_back(plusPlus ? distance : distance > 0 ? 1 : 0);
					sum += weight.back();
				}
				double target = random.unit() * sum;
				std::size_t pick = points.size();
				for (std::size_t i = 0; i < points.size(); i++)
				{
					if (weight[i] <= 0) continue;
					pick = i;
					if (target < weight[i]) break;
					target -= weight[i];
				}
				chosen.push_back(pick);
			}
			return chosen;
		}

		//! Move every centre to the mean of its points. A centre without points stays where it is.
		Points movedCentres(const Points& points, const Points& centres, const std::vector<std::size_t>& cluster)
		{
			Points out = centres;
			for (std::size_t c = 0; c < centres.size(); c++)
			{
				double x = 0, y = 0;
				int count = 0;
				for (std::size_t i = 0; i < points.size(); i++) if (cluster[i] == c) { x += points[i].x; y += points[i].y; count++; }
				if (count) out[c] = { x / count, y / count };
			}
			return out;
		}

		//! The final total distance without recording steps, to compare the two ways to start.
		double finalTotal(const Points& points, std::size_t count, bool plusPlus, int seed)
		{
			Points centres;
			for (std::size_t i : startingCentres(points, count, plusPlus, seed)) centres.push_back(points[i]);
			std::vector<std::size_t> cluster(points.size(), count);
			for (int round = 0; round < maxRounds; round++)
			{
				std::vector<std::size_t> next;
				for (const PlotPoint& point : points) next.push_back(nearest(point, centres));
				if (next == cluster) break;
				cluster = next;
				centres = movedCentres(points, centres, cluster);
			}
			return totalDistance(points, centres, cluster);
		}

		std::string whole(double value) { return std::to_string(static_cast<long long>(std::llround(value))); }
		std::string place(const PlotPoint& p) { return "(" + plotNumber(p.x) + ", " + plotNumber(p.y) + ")"; }

		const std::vector<std::string> pseudocode{
			"place k centres",
			"repeat:",
			"    for each point: join the nearest centre",
			"    if no point changed its centre: stop",
			"    for each centre: move to the mean of its points",
		};
	}

	std::string kMeansProblem(const Request& request)
	{
		if (request.data != "blobs" && request.data != "moons" && request.data != "noise" && request.data != "custom") return "Choose a data set.";
		if (request.init != "random" && request.init != "plusplus") return "Choose how to place the first centres.";
		if (request.clusters < 2 || request.clusters > 6) return "Choose from 2 to 6 clusters.";
		if (request.seed < 1 || request.seed > 1000000) return "Choose a seed from 1 to 1000000.";
		if (request.data == "custom")
		{
			Points points;
			const std::string problem = parsePlotPoints(request.points, widest, highest, points);
			if (!problem.empty()) return problem;
			if (points.size() > maxPoints) return "Use at most " + std::to_string(maxPoints) + " points; there are " + std::to_string(points.size()) + ".";
			Points different;
			for (const PlotPoint& p : points)
			{
				if (std::none_of(different.begin(), different.end(), [&](const PlotPoint& q) { return p.x == q.x && p.y == q.y; })) different.push_back(p);
			}
			if (different.size() < static_cast<std::size_t>(request.clusters))
				return "Add more points: " + std::to_string(request.clusters) + " clusters need at least " + std::to_string(request.clusters)
					+ " points in different places. Click the plot to add one.";
		}
		return "";
	}

	void runKMeans(const Request& request, Tracer& tr)
	{
		Points points;
		if (request.data == "custom") parsePlotPoints(request.points, widest, highest, points);
		else points = presetPoints(request.data);
		const std::size_t k = static_cast<std::size_t>(request.clusters);
		const bool plusPlus = request.init == "plusplus";

		PlotView plot(0, widest, 0, highest, "x", "y");
		std::vector<int> dots, markers, lines, trails;
		for (std::size_t c = 0; c < k; c++) trails.push_back(plot.curve("Path of centre " + std::to_string(c + 1)));
		for (std::size_t c = 0; c < k; c++) lines.push_back(plot.line("Distance to centre " + std::to_string(c + 1)));
		for (const PlotPoint& p : points) dots.push_back(plot.point("", p));
		for (std::size_t c = 0; c < k; c++) markers.push_back(plot.marker(std::to_string(c + 1)));
		plot.addTo(tr, "Points and centres");
		tr.setPseudocode(pseudocode);
		tr.nodeLegend("idle", "Not in a cluster yet");
		tr.nodeLegend("current", "Point being assigned");
		tr.nodeLegend("frontier", "Distance compared");

		const std::string many = std::to_string(points.size());
		tr.step(-1, "Here are " + many + " points without any labels. K-means splits them into " + std::to_string(k) + " groups, so that points in a group are close to each other.");

		// ---- Starting centres
		Points centres;
		std::vector<Points> path(k);
		const std::vector<std::size_t> chosen = startingCentres(points, k, plusPlus, request.seed);
		for (std::size_t c = 0; c < k; c++)
		{
			centres.push_back(points[chosen[c]]);
			path[c].push_back(centres[c]);
			tr.node(markers[c], nodePathColour(static_cast<int>(c)));
			tr.nodeLabel(markers[c], plotAt(centres[c]));
			if (plusPlus)
			{
				tr.step(0, c == 0 ? "k-means++ starts with one point picked at random, " + place(centres[c]) + ", as centre 1."
					: "Centre " + std::to_string(c + 1) + " goes on " + place(centres[c]) + ". k-means++ prefers points far from the centres already placed, so the centres spread out.");
			}
		}
		if (!plusPlus) tr.step(0, "Pick " + std::to_string(k) + " of the points at random as the first centres. They are only a guess; two of them may even start in the same group.");

		// ---- Rounds
		std::vector<std::size_t> cluster(points.size(), k);
		std::vector<std::string> totals;
		std::string totalList;
		int round = 0;
		bool settled = false;
		for (round = 1; round <= maxRounds; round++)
		{
			std::size_t changed = 0;
			for (std::size_t i = 0; i < points.size(); i++)
			{
				const std::size_t best = nearest(points[i], centres);
				if (best != cluster[i]) changed++;
				cluster[i] = best;
				if (round == 1)
				{
					for (std::size_t c = 0; c < k; c++)
					{
						tr.nodeLabel(lines[c], plotLine(points[i], centres[c]));
						tr.node(lines[c], c == best ? NodeState::Current : NodeState::Frontier);
					}
					tr.node(dots[i], NodeState::Current);
					tr.step(2, "Point " + std::to_string(i + 1) + " at " + place(points[i]) + ": centre " + std::to_string(best + 1) + " is the nearest, "
						+ plotNumber(std::sqrt(squaredDistance(points[i], centres[best]))) + " away. It joins cluster " + std::to_string(best + 1) + ".");
				}
				tr.node(dots[i], nodePathColour(static_cast<int>(best)));
			}
			for (std::size_t c = 0; c < k; c++) tr.nodeLabel(lines[c], "");
			const double total = totalDistance(points, centres, cluster);
			if (round > 1)
			{
				if (changed == 0)
				{
					tr.step(3, "Round " + std::to_string(round) + ": every point keeps its cluster, so nothing can change any more. K-means has settled.");
					settled = true;
					break;
				}
				tr.step(2, "Round " + std::to_string(round) + ": compare every point with the moved centres. " + std::to_string(changed)
					+ (changed == 1 ? " point changes" : " points change") + " cluster.");
			}
			centres = movedCentres(points, centres, cluster);
			for (std::size_t c = 0; c < k; c++)
			{
				tr.nodeLabel(markers[c], plotAt(centres[c]));
				if (squaredDistance(path[c].back(), centres[c]) > 0) path[c].push_back(centres[c]);
				tr.nodeLabel(trails[c], plotCurve(path[c]));
				tr.node(trails[c], nodePathColour(static_cast<int>(c)));
			}
			std::string lonely;
			for (std::size_t c = 0; c < k; c++)
			{
				if (std::count(cluster.begin(), cluster.end(), c) == 0) lonely += " Centre " + std::to_string(c + 1) + " has no points, so it stays where it is.";
			}
			const double after = totalDistance(points, centres, cluster);
			totals.push_back("round " + std::to_string(round) + ": " + whole(after));
			totalList += (totalList.empty() ? "" : " ") + plotNumber(after);
			tr.panel("Total squared distance to the centres", totals);
			tr.step(4, "Move every centre to the middle (the mean) of its points. The total squared distance drops from " + whole(total) + " to " + whole(after) + ". It can never go up." + lonely);
		}

		// ---- Result, and how the other way to start would have done
		const double total = totalDistance(points, centres, cluster), other = finalTotal(points, k, !plusPlus, request.seed);
		const std::string otherName = plusPlus ? "random starting centres" : "k-means++";
		std::string compare;
		if (other < total * 0.99) compare = "With the same seed, " + otherName + " would reach " + whole(other) + ", which is better: this start led to a poor split, and k-means cannot escape from it.";
		else if (other > total * 1.01) compare = "With the same seed, " + otherName + " would only reach " + whole(other) + ", which is worse. The start matters.";
		else compare = "With the same seed, " + otherName + " would reach " + whole(other) + ", about the same.";
		tr.step(-1, "The final total is " + whole(total) + ". " + compare, true);
		std::string shape;
		if (request.data == "moons") shape = " K-means draws straight borders between centres, so it cuts across the two moons instead of following them.";
		if (request.data == "noise") shape = " This data has no real groups; k-means splits it anyway, so always ask whether the clusters mean something.";
		tr.setSummary("K-means " + std::string(settled ? "settled after " : "stopped after ") + std::to_string(settled ? round - 1 : maxRounds) + (settled && round == 2 ? " round" : " rounds") + " with a total squared distance of " + whole(total) + ". " + compare + shape);
		std::string centreList;
		for (const PlotPoint& c : centres) centreList += (centreList.empty() ? "" : "; ") + plotNumber(c.x) + " " + plotNumber(c.y);
		std::string sizes;
		for (std::size_t c = 0; c < k; c++) sizes += (c ? " " : "") + std::to_string(std::count(cluster.begin(), cluster.end(), c));
		tr.result("total", plotNumber(total));
		tr.result("otherTotal", plotNumber(other));
		tr.result("totals", totalList);
		tr.result("rounds", std::to_string(settled ? round - 1 : maxRounds));
		tr.result("settled", settled ? "true" : "false");
		tr.result("centres", centreList);
		tr.result("sizes", sizes);
	}
}
