//! @copyright 2022-2026 Ali Ibrahim. Licensed under the MIT License (see LICENSE).
//! @author Ali Ibrahim
//!
//! Square and multiply, one step per bit, shown in one cell of a pipeline view. Used by
//! Diffie-Hellman and digital signatures.

#ifndef STEPGRAPH_POWER_STEPS_H
#define STEPGRAPH_POWER_STEPS_H

#include <cstdint>
#include <string>
#include <vector>

#include "stepgraph/NumberTheory.h"
#include "stepgraph/Trace.h"

namespace stepgraph
{
	//! "g^x mod p".
	inline std::string powerText(std::uint64_t base, std::uint64_t exponent, std::uint64_t p)
	{
		return std::to_string(base) + "^" + std::to_string(exponent) + " mod " + std::to_string(p);
	}

	//! base^exponent mod p by square and multiply, one step per bit, shown in one cell.
	inline std::uint64_t powerSteps(Tracer& tr, int cell, const std::string& who, const std::string& name,
		std::uint64_t base, std::uint64_t exponent, std::uint64_t p, int line)
	{
		const std::string times = " \xC3\x97 "; // ×
		const std::string squared = "\xC2\xB2"; // ²
		const std::string pattern = binaryDigits(exponent);
		const std::string title = who + ": " + powerText(base, exponent, p);
		std::vector<std::string> work{ std::to_string(exponent) + " in binary is " + pattern };
		std::uint64_t result = 1;
		tr.node(cell, NodeState::Current);
		for (std::size_t i = 0; i < pattern.size(); i++)
		{
			const std::uint64_t before = result;
			result = result * result % p;
			std::string sum = std::to_string(before) + squared + " mod " + std::to_string(p) + " = " + std::to_string(result);
			std::string message = who + " works out " + powerText(base, exponent, p) + ", bit " + std::to_string(i + 1) + " of "
				+ std::to_string(pattern.size()) + ". Square: " + sum + ".";
			if (pattern[i] == '1')
			{
				const std::uint64_t square = result;
				result = result * base % p;
				const std::string product = std::to_string(square) + times + std::to_string(base) + " mod " + std::to_string(p) + " = " + std::to_string(result);
				sum += ", " + product;
				message += " The bit is 1, so multiply by " + std::to_string(base) + ": " + product + ".";
			}
			else
			{
				message += " The bit is 0, so do not multiply.";
			}
			work.push_back("bit " + std::string(1, pattern[i]) + ": " + sum);
			tr.clearPanels();
			tr.panel(title, work);
			tr.nodeLabel(cell, name + " = " + std::to_string(result) + (i + 1 < pattern.size() ? " so far" : ""));
			tr.step(line, message);
		}
		tr.clearPanels();
		return result;
	}
}
#endif // !STEPGRAPH_POWER_STEPS_H
