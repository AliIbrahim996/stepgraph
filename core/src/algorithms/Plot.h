//! @copyright 2022-2026 Ali Ibrahim. Licensed under the MIT License (see LICENSE).
//! @author Ali Ibrahim
//!
//! The "plot" view: axes with points, markers that move, lines and curves. A vertex's name is
//! "kind|name" and its label says where it is now, in the units of the axes:
//!   axes    "xmin,xmax,ymin,ymax|x name|y name"
//!   point   fixed at the vertex's x, y; the name is written inside the dot
//!   marker  "x,y", or "" while it is hidden
//!   line    "x1,y1,x2,y2", or ""
//!   curve   "x1,y1 x2,y2 ...", or ""

#ifndef STEPGRAPH_PLOT_H
#define STEPGRAPH_PLOT_H

#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <string>
#include <vector>

#include "stepgraph/Algorithms.h"
#include "stepgraph/Trace.h"

namespace stepgraph
{
	struct PlotPoint
	{
		double x{ 0 }, y{ 0 };
	};

	//! A number with at most `digits` decimals and no trailing zeros.
	inline std::string plotNumber(double value, int digits = 1)
	{
		char buffer[64];
		std::snprintf(buffer, sizeof buffer, "%.*f", digits, value);
		std::string out = buffer;
		if (out.find('.') != std::string::npos)
		{
			while (out.back() == '0') out.pop_back();
			if (out.back() == '.') out.pop_back();
		}
		return out == "-0" ? "0" : out;
	}

	inline std::string plotAt(const PlotPoint& p) { return plotNumber(p.x, 3) + "," + plotNumber(p.y, 3); }
	inline std::string plotLine(const PlotPoint& a, const PlotPoint& b) { return plotAt(a) + "," + plotAt(b); }
	inline std::string plotCurve(const std::vector<PlotPoint>& points)
	{
		std::string out;
		for (const PlotPoint& p : points) out += (out.empty() ? "" : " ") + plotAt(p);
		return out;
	}

	//! Read "x y, x y, ...": two numbers for each point, inside 0 .. widest and 0 .. highest.
	//! @returns "" when all points were read, otherwise a message for the user.
	inline std::string parsePlotPoints(const std::string& text, double widest, double highest, std::vector<PlotPoint>& out)
	{
		out.clear();
		if (text.find_first_not_of(" \t,") == std::string::npos) return "Click the plot to add points, or type them as x y, x y.";
		for (const std::string& item : splitItems(text))
		{
			if (item.empty()) continue;
			char* end = nullptr;
			PlotPoint p;
			p.x = std::strtod(item.c_str(), &end);
			const char* second = end;
			p.y = std::strtod(second, &end);
			if (second == item.c_str() || end == second || *end != '\0' || !std::isfinite(p.x) || !std::isfinite(p.y))
				return "Could not read the point \"" + item + "\". Type two numbers, such as 20 15.";
			if (p.x < 0 || p.x > widest || p.y < 0 || p.y > highest)
				return "The point " + item + " is outside the plot. Keep x from 0 to " + plotNumber(widest) + " and y from 0 to " + plotNumber(highest) + ".";
			out.push_back(p);
		}
		return "";
	}

	//! Collects the parts of a plot, then adds it to the tracer as one view. Later parts are drawn on top.
	class PlotView
	{
	public:
		PlotView(double xMin, double xMax, double yMin, double yMax, const std::string& xName, const std::string& yName)
			: axes(plotNumber(xMin, 3) + "," + plotNumber(xMax, 3) + "," + plotNumber(yMin, 3) + "," + plotNumber(yMax, 3) + "|" + xName + "|" + yName)
		{
			graph.directed = false;
			graph.addNode("axes|");
		}
		int point(const std::string& mark, const PlotPoint& p) { return graph.addNode("point|" + mark, p.x, p.y); }
		int marker(const std::string& name) { return graph.addNode("marker|" + name); }
		int line(const std::string& name) { return graph.addNode("line|" + name); }
		int curve(const std::string& name) { return graph.addNode("curve|" + name); }
		//! Adds the plot as a view and makes that view the active one.
		//! @returns the view's index, for useView().
		int addTo(Tracer& tracer, const std::string& title)
		{
			const int index = tracer.addView(title, graph, -1, -1, false, "plot");
			tracer.useView(index);
			tracer.nodeLabel(0, axes);
			return index;
		}
	private:
		Graph graph;
		std::string axes;
	};
}
#endif // !STEPGRAPH_PLOT_H
