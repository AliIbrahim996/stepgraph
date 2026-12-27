//! @copyright 2022-2026 Ali Ibrahim. Licensed under the MIT License (see LICENSE).
//! @author Ali Ibrahim
//!
//! Shared by the lessons on the basics: reading typed lists, and placing boxes.
//!
//! Lists are drawn with the "tree" layout: a row of boxes named by their index. A vertex whose name
//! starts with @ is a heading, drawn as text from its x. Boxes without a value and idle edges are hidden.

#ifndef STEPGRAPH_BASICS_H
#define STEPGRAPH_BASICS_H

#include <cstddef>
#include <cstdlib>
#include <string>
#include <vector>

#include "stepgraph/Algorithms.h"

namespace stepgraph
{
	//! The middle of slot `i` when the width of the canvas is split into `count` slots.
	inline double slotX(std::size_t i, std::size_t count) { return 10.0 + 880.0 / static_cast<double>(count) * (static_cast<double>(i) + 0.5); }

	//! "1 item" or "5 items".
	inline std::string amount(std::size_t n, const std::string& one, const std::string& many) { return std::to_string(n) + " " + (n == 1 ? one : many); }

	//! 1234567 as "1,234,567".
	inline std::string grouped(long long value)
	{
		std::string text = std::to_string(value);
		for (int at = static_cast<int>(text.size()) - 3; at > 0; at -= 3) text.insert(static_cast<std::size_t>(at), ",");
		return text;
	}

	inline std::string joined(const std::vector<std::string>& items)
	{
		std::string out;
		for (const std::string& item : items) out += (out.empty() ? "" : ", ") + item;
		return out;
	}

	inline std::string joined(const std::vector<int>& items)
	{
		std::string out;
		for (int item : items) out += (out.empty() ? "" : ", ") + std::to_string(item);
		return out;
	}

	//! Read one whole number from -9999 to 9999.
	inline bool readNumber(const std::string& text, int& out)
	{
		char* end = nullptr;
		const long value = std::strtol(text.c_str(), &end, 10);
		if (text.empty() || *end != '\0' || value < -9999 || value > 9999) return false;
		out = static_cast<int>(value);
		return true;
	}

	//! Read a comma-separated list of 2 to `most` whole numbers.
	//! @returns "" when it was read, otherwise a message for the user.
	inline std::string readNumbers(const std::string& text, std::vector<int>& out, std::size_t most = 12)
	{
		out.clear();
		const std::vector<std::string> items = splitItems(text);
		if (items.size() < 2 || items.size() > most) return "Type 2 to " + std::to_string(most) + " numbers separated by commas; this list has " + std::to_string(items.size()) + ".";
		for (const std::string& item : items)
		{
			int value = 0;
			if (!readNumber(item, value)) return "Could not read \"" + item + "\". Type whole numbers from -9999 to 9999, separated by commas.";
			out.push_back(value);
		}
		return "";
	}
}
#endif // !STEPGRAPH_BASICS_H
