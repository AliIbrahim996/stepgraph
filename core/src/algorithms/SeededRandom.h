//! @copyright 2022-2026 Ali Ibrahim. Licensed under the MIT License (see LICENSE).
//! @author Ali Ibrahim

#ifndef STEPGRAPH_SEEDED_RANDOM_H
#define STEPGRAPH_SEEDED_RANDOM_H

#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <random>

namespace stepgraph
{
	//! Random numbers that are the same on every platform for the same seed (the standard
	//! distributions are not).
	class SeededRandom
	{
	public:
		explicit SeededRandom(int seed) : engine(static_cast<std::uint32_t>(seed)) {}
		//! @returns a number from 0 to just below 1.
		double unit() { return static_cast<double>(engine()) / 4294967296.0; }
		//! @returns a whole number from 0 to count - 1.
		std::size_t below(std::size_t count) { return std::min(count - 1, static_cast<std::size_t>(unit() * static_cast<double>(count))); }
		//! @returns roughly a bell curve around 0, between -1 and 1.
		double bell() { return (unit() + unit() + unit() + unit() - 2) / 2; }
	private:
		std::mt19937 engine;
	};
}
#endif // !STEPGRAPH_SEEDED_RANDOM_H
