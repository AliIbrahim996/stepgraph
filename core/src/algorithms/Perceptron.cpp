//! @copyright 2022-2026 Ali Ibrahim. Licensed under the MIT License (see LICENSE).
//! @author Ali Ibrahim
//!
//! Two small learning machines, step by step: the perceptron, which moves a dividing line each
//! time it gets a point wrong, and gradient descent, which walks downhill on a loss curve.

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
		const double reach = 5;                // the perceptron's plot goes from -5 to 5 on both axes
		const std::size_t maxPoints = 12;
		const int maxPasses = 6;
		const int maxDownhill = 25;            // steps of gradient descent
		const double lowSlope = -1, highSlope = 5, highLoss = 70; // its plot

		struct Labelled
		{
			PlotPoint at;
			int side{ 1 }; //!< +1 or -1
		};

		std::vector<Labelled> presetPoints(const std::string& name)
		{
			if (name == "xor") return { { { 2, 2 }, -1 }, { { -2, 2 }, 1 }, { { -2, -2 }, -1 }, { { 2, -2 }, 1 },
				{ { 3, 3 }, -1 }, { { -3, 3 }, 1 }, { { -3, -3 }, -1 }, { { 3, -3 }, 1 } };
			return { { { 2.5, -3.5 }, -1 }, { { -3, 2 }, -1 }, { { -2, -0.5 }, -1 }, { { 4.5, -2 }, 1 }, { { 0.5, -1 }, -1 },
				{ { 4.5, 1.5 }, 1 }, { { -3, 0.5 }, -1 }, { { 2, 1 }, 1 }, { { 0.5, 1.5 }, 1 }, { { 2.5, 2.5 }, 1 } };
		}

		//! Read "x y +, x y -, ...".
		std::string parseLabelled(const std::string& text, std::vector<Labelled>& out)
		{
			out.clear();
			for (const std::string& item : splitItems(text))
			{
				if (item.empty()) continue;
				const char sign = item.back();
				std::vector<PlotPoint> one;
				const std::string numbers = item.substr(0, item.size() - 1);
				char* end = nullptr;
				PlotPoint p;
				p.x = std::strtod(numbers.c_str(), &end);
				const char* second = end;
				p.y = std::strtod(second, &end);
				const bool read = second != numbers.c_str() && end != second && std::string(end).find_first_not_of(' ') == std::string::npos;
				if ((sign != '+' && sign != '-') || !read || !std::isfinite(p.x) || !std::isfinite(p.y))
					return "Could not read the point \"" + item + "\". Type two numbers and a sign, such as 2 1 + or -3 2 -.";
				if (std::fabs(p.x) > reach || std::fabs(p.y) > reach) return "The point " + item + " is outside the plot. Keep both numbers from -5 to 5.";
				out.push_back({ p, sign == '+' ? 1 : -1 });
			}
			return "";
		}

		std::string signedNumber(double value, int digits = 2) { return value < 0 ? "- " + plotNumber(-value, digits) : "+ " + plotNumber(value, digits); }

		//! A number after a multiplication sign: negative ones go in brackets.
		std::string factor(double value) { return value < 0 ? "(" + plotNumber(value, 2) + ")" : plotNumber(value, 2); }

		// ---- Perceptron

		const std::vector<std::string> perceptronPseudocode{
			"w \xE2\x86\x90 (0, 0), b \xE2\x86\x90 0",
			"repeat for every point (x, y) with its sign:",
			"    score \xE2\x86\x90 w1 \xC2\xB7 x + w2 \xC2\xB7 y + b",
			"    if the score has the right sign: do nothing",
			"    else: w \xE2\x86\x90 w + sign \xC2\xB7 (x, y), b \xE2\x86\x90 b + sign",
			"stop after a pass without mistakes",
		};

		void runPerceptronMode(const Request& request, Tracer& tr)
		{
			std::vector<Labelled> points;
			if (request.data == "custom") parseLabelled(request.points, points);
			else points = presetPoints(request.data);

			PlotView plot(-reach, reach, -reach, reach, "x", "y");
			const int line = plot.curve("Dividing line");
			std::vector<int> dots;
			for (const Labelled& p : points) dots.push_back(plot.point(p.side > 0 ? "+" : "-", p.at));
			const int plusSide = plot.marker("+");
			plot.addTo(tr, "Points and the dividing line");
			tr.setPseudocode(perceptronPseudocode);
			tr.nodeLegend("current", "Point being checked");
			tr.nodeLegend("cycle", "On the wrong side");
			tr.nodeLegend("path", "Dividing line; the diamond marks its + side");
			for (std::size_t i = 0; i < points.size(); i++) tr.node(dots[i], points[i].side > 0 ? NodeState::Path0 : NodeState::Path1);
			tr.step(-1, "Each point is marked + or -. A perceptron looks for a straight line with all the + points on one side and all the - points on the other.");

			double w1 = 0, w2 = 0, b = 0;
			const auto draw = [&]()
			{
				const double length = std::hypot(w1, w2);
				if (length == 0) { tr.nodeLabel(line, ""); tr.nodeLabel(plusSide, ""); return; }
				// The foot of the line nearest the middle, then far along it both ways.
				const PlotPoint foot{ -b * w1 / (length * length), -b * w2 / (length * length) };
				const PlotPoint along{ -w2 / length * 30, w1 / length * 30 };
				tr.nodeLabel(line, plotCurve({ { foot.x - along.x, foot.y - along.y }, { foot.x + along.x, foot.y + along.y } }));
				tr.node(line, NodeState::Path);
				const PlotPoint mark{ foot.x + w1 / length * 0.7, foot.y + w2 / length * 0.7 };
				const bool inside = std::fabs(mark.x) < reach && std::fabs(mark.y) < reach;
				tr.nodeLabel(plusSide, inside ? plotAt(mark) : "");
				tr.node(plusSide, NodeState::Path);
			};
			const auto weights = [&]() { return "w = (" + plotNumber(w1, 2) + ", " + plotNumber(w2, 2) + "), b = " + plotNumber(b, 2); };
			tr.panel("Weights", { weights() });
			tr.step(0, "It starts knowing nothing: both weights and the shift b are 0, so there is no line yet.");

			int updates = 0, pass = 0;
			bool done = false;
			std::vector<std::string> mistakes;
			for (pass = 1; pass <= maxPasses && !done; pass++)
			{
				int wrong = 0;
				for (std::size_t i = 0; i < points.size(); i++)
				{
					const Labelled& p = points[i];
					const double score = w1 * p.at.x + w2 * p.at.y + b;
					const bool right = score * p.side > 0;
					const std::string sign = p.side > 0 ? "+" : "-";
					const std::string sum = plotNumber(w1, 2) + "\xC2\xB7" + factor(p.at.x) + " " + signedNumber(w2) + "\xC2\xB7" + factor(p.at.y) + " " + signedNumber(b) + " = " + plotNumber(score, 2);
					const std::string where = "Pass " + std::to_string(pass) + ", point (" + plotNumber(p.at.x, 2) + ", " + plotNumber(p.at.y, 2) + ") marked " + sign + ": the score is " + sum;
					if (right)
					{
						tr.node(dots[i], NodeState::Current);
						tr.step(3, where + ". The sign is right, so nothing changes.");
					}
					else
					{
						wrong++;
						updates++;
						w1 += p.side * p.at.x;
						w2 += p.side * p.at.y;
						b += p.side;
						tr.node(dots[i], NodeState::Cycle);
						draw();
						tr.panel("Weights", { weights() });
						tr.step(4, where + (score == 0 ? ", which has no sign." : ", the wrong sign.") + " " + (p.side > 0 ? "Add" : "Subtract") + " the point " + (p.side > 0 ? "to" : "from") + " the weights: " + weights() + ". The line moves.");
					}
					tr.node(dots[i], p.side > 0 ? NodeState::Path0 : NodeState::Path1);
				}
				mistakes.push_back("pass " + std::to_string(pass) + ": " + std::to_string(wrong));
				tr.panel("Mistakes in each pass", mistakes);
				if (wrong == 0) done = true;
			}
			pass--;
			std::string outcome;
			if (done)
			{
				outcome = "After " + std::to_string(updates) + (updates == 1 ? " correction" : " corrections") + " the line separates all " + std::to_string(points.size()) + " points. If such a line exists, the perceptron always finds one.";
				tr.step(5, "Pass " + std::to_string(pass) + " had no mistakes, so learning is finished. " + outcome, true);
			}
			else
			{
				outcome = request.data == "xor"
					? "No straight line can separate these points: the + and - corners lie crosswise. The perceptron would go on forever, so it was stopped after " + std::to_string(pass) + " passes. A network with a hidden layer can solve this."
					: "There were still mistakes after " + std::to_string(pass) + " passes. Either no straight line separates these points, or it needs more passes.";
				tr.step(5, outcome, true);
			}
			tr.setSummary(outcome);
			tr.result("separated", done ? "true" : "false");
			tr.result("updates", std::to_string(updates));
			tr.result("passes", std::to_string(pass));
			tr.result("w1", plotNumber(w1, 4));
			tr.result("w2", plotNumber(w2, 4));
			tr.result("b", plotNumber(b, 4));
		}

		// ---- Gradient descent: fit y = w x to four points by least squares

		const std::vector<PlotPoint> samples{ { 1, 2.1 }, { 2, 3.9 }, { 3, 6.2 }, { 4, 7.8 } };

		double lossAt(double w)
		{
			double sum = 0;
			for (const PlotPoint& p : samples) sum += (w * p.x - p.y) * (w * p.x - p.y);
			return sum / static_cast<double>(samples.size());
		}

		double gradientAt(double w)
		{
			double sum = 0;
			for (const PlotPoint& p : samples) sum += 2 * (w * p.x - p.y) * p.x;
			return sum / static_cast<double>(samples.size());
		}

		const std::vector<std::string> descentPseudocode{
			"w \xE2\x86\x90 a first guess",
			"repeat:",
			"    g \xE2\x86\x90 slope of the loss at w",
			"    w \xE2\x86\x90 w - rate \xC2\xB7 g",
			"until w hardly moves",
		};

		void runDescentMode(const Request& request, Tracer& tr)
		{
			const double rate = request.rate == "small" ? 0.005 : request.rate == "large" ? 0.14 : 0.05;
			double top = 0, below = 0;
			for (const PlotPoint& p : samples) { top += p.x * p.y; below += p.x * p.x; }
			const double best = top / below;

			PlotView plot(lowSlope, highSlope, 0, highLoss, "w (the slope to learn)", "loss");
			const int curve = plot.curve("Loss for every w"), tangent = plot.curve("Slope at w"), trail = plot.curve("Steps taken"), ball = plot.marker("w");
			plot.addTo(tr, "The loss curve");
			tr.setPseudocode(descentPseudocode);
			tr.nodeLegend("visited", "Loss for every w");
			tr.nodeLegend("frontier", "Slope of the loss here");
			tr.nodeLegend("current", "Current w");
			tr.nodeLegend("path", "Steps taken");
			std::vector<PlotPoint> shape;
			for (int i = 0; i <= 60; i++)
			{
				const double w = lowSlope + (highSlope - lowSlope) * i / 60;
				shape.push_back({ w, lossAt(w) });
			}
			tr.nodeLabel(curve, plotCurve(shape));
			tr.node(curve, NodeState::Visited);
			std::vector<std::string> data;
			for (const PlotPoint& p : samples) data.push_back("x = " + plotNumber(p.x) + ", y = " + plotNumber(p.y));
			tr.panel("Points to fit with y = w \xC2\xB7 x", data);
			tr.step(-1, "The task: find the slope w of a line y = w \xC2\xB7 x that fits four points. The curve shows the loss, the average squared error, for every w. The best w is at the bottom.");

			double w = 0.2;
			std::vector<PlotPoint> path{ { w, lossAt(w) } };
			std::vector<std::string> losses{ "start: " + plotNumber(lossAt(w), 3) };
			tr.nodeLabel(ball, plotAt(path.back()));
			tr.node(ball, NodeState::Current);
			tr.panel("Loss after each step", losses);
			tr.step(0, "Start with a guess, w = 0.2. Its loss is " + plotNumber(lossAt(w), 2) + ". The learner cannot see the whole curve, only the slope under its feet.");

			int steps = 0;
			bool converged = false, gone = false;
			while (steps < maxDownhill && !converged && !gone)
			{
				const double g = gradientAt(w), next = w - rate * g;
				steps++;
				const double run = std::fabs(g) > 1 ? 14 / std::fabs(g) : 1;
				tr.nodeLabel(tangent, plotCurve({ { w - run, lossAt(w) - g * run }, { w + run, lossAt(w) + g * run } }));
				tr.node(tangent, NodeState::Frontier);
				const std::string sum = plotNumber(w, 3) + " - " + plotNumber(rate, 3) + " \xC2\xB7 " + (g < 0 ? "(" + plotNumber(g, 3) + ")" : plotNumber(g, 3)) + " = " + plotNumber(next, 3);
				if (steps <= 3)
				{
					tr.step(2, "The slope of the loss at w = " + plotNumber(w, 3) + " is " + plotNumber(g, 3) + ". " + (g < 0 ? "It is negative, so downhill is to the right." : "It is positive, so downhill is to the left."));
				}
				w = next;
				converged = std::fabs(w - best) < 1e-3;
				gone = w < lowSlope || w > highSlope || lossAt(w) > highLoss;
				path.push_back({ w, lossAt(w) });
				losses.push_back("step " + std::to_string(steps) + ": " + plotNumber(lossAt(w), 3));
				tr.panel("Loss after each step", losses);
				tr.nodeLabel(tangent, "");
				tr.nodeLabel(ball, gone ? "" : plotAt(path.back()));
				tr.nodeLabel(trail, plotCurve(path));
				tr.node(trail, NodeState::Path);
				tr.step(3, "Step " + std::to_string(steps) + ": w = " + sum + ". The loss is now " + plotNumber(lossAt(w), 3) + ".");
			}
			std::string outcome;
			if (gone) outcome = "The learning rate " + plotNumber(rate, 3) + " is too large. Every step jumps over the bottom and lands higher on the other side, so the loss grows and w runs away.";
			else if (converged) outcome = "After " + std::to_string(steps) + " steps w = " + plotNumber(w, 4) + ", and the best possible value is " + plotNumber(best, 4) + ". With this learning rate, " + plotNumber(rate, 3) + ", each step gets much closer.";
			else outcome = "After " + std::to_string(steps) + " steps w is only " + plotNumber(w, 3) + ", still short of the best value " + plotNumber(best, 3) + ". The learning rate " + plotNumber(rate, 3) + " is too small: the direction is right, but the steps are tiny.";
			tr.step(4, outcome + " Neural networks learn the same way, with millions of weights instead of one.", true);
			tr.setSummary(outcome);
			tr.result("w", plotNumber(w, 6));
			tr.result("best", plotNumber(best, 6));
			tr.result("loss", plotNumber(lossAt(w), 6));
			tr.result("steps", std::to_string(steps));
			tr.result("outcome", gone ? "diverged" : converged ? "converged" : "slow");
		}
	}

	std::string perceptronProblem(const Request& request)
	{
		if (request.mode == "descent")
			return request.rate == "small" || request.rate == "good" || request.rate == "large" ? "" : "Choose a learning rate.";
		if (request.mode != "perceptron") return "Choose the perceptron or gradient descent.";
		if (request.data != "separable" && request.data != "xor" && request.data != "custom") return "Choose a data set.";
		if (request.data == "custom")
		{
			std::vector<Labelled> points;
			const std::string problem = parseLabelled(request.points, points);
			if (!problem.empty()) return problem;
			if (points.size() > maxPoints) return "Use at most " + std::to_string(maxPoints) + " points; there are " + std::to_string(points.size()) + ".";
			const auto plus = std::count_if(points.begin(), points.end(), [](const Labelled& p) { return p.side > 0; });
			if (plus == 0 || plus == static_cast<std::ptrdiff_t>(points.size())) return "Type at least one + point and one - point.";
		}
		return "";
	}

	void runPerceptron(const Request& request, Tracer& tr)
	{
		if (request.mode == "descent") runDescentMode(request, tr);
		else runPerceptronMode(request, tr);
	}
}
