//! @copyright 2022-2026 Ali Ibrahim. Licensed under the MIT License (see LICENSE).
//! @author Ali Ibrahim
//!
//! HMAC-SHA-256 and PBKDF2 are implemented here for teaching and reuse. They are not a
//! replacement for a vetted password hashing library when real security depends on the result.

#include <algorithm>
#include <array>
#include <cstdint>
#include <limits>
#include <string>
#include <vector>

#include "stepgraph/Algorithms.h"

namespace stepgraph
{
	namespace
	{
		const std::size_t blockSize = 64;

		std::string binary(const std::array<std::uint8_t, 32>& bytes)
		{
			return std::string(reinterpret_cast<const char*>(bytes.data()), bytes.size());
		}
	}

	std::array<std::uint8_t, 32> hmacSha256(const std::string& key, const std::string& message)
	{
		std::string keyBlock(blockSize, '\0');
		if (key.size() > blockSize)
		{
			const auto shortened = sha256(key);
			keyBlock.replace(0, shortened.size(), binary(shortened));
		}
		else
		{
			keyBlock.replace(0, key.size(), key);
		}

		std::string inner(blockSize, '\0'), outer(blockSize, '\0');
		for (std::size_t i = 0; i < blockSize; i++)
		{
			const auto value = static_cast<unsigned char>(keyBlock[i]);
			inner[i] = static_cast<char>(value ^ 0x36u);
			outer[i] = static_cast<char>(value ^ 0x5cu);
		}
		const auto innerDigest = sha256(inner + message);
		return sha256(outer + binary(innerDigest));
	}

	std::vector<std::uint8_t> pbkdf2HmacSha256(const std::string& password, const std::string& salt,
		int iterations, std::size_t length)
	{
		std::vector<std::uint8_t> output;
		if (iterations < 1 || length == 0 || static_cast<std::uint64_t>(length) > std::uint64_t{ std::numeric_limits<std::uint32_t>::max() } * 32u)
			return output;

		const std::size_t blocks = (length + 31) / 32;
		output.reserve(blocks * 32);
		for (std::size_t block = 1; block <= blocks; block++)
		{
			std::string input = salt;
			input.push_back(static_cast<char>((block >> 24) & 0xff));
			input.push_back(static_cast<char>((block >> 16) & 0xff));
			input.push_back(static_cast<char>((block >> 8) & 0xff));
			input.push_back(static_cast<char>(block & 0xff));
			auto u = hmacSha256(password, input);
			auto accumulator = u;
			for (int round = 1; round < iterations; round++)
			{
				u = hmacSha256(password, binary(u));
				for (std::size_t i = 0; i < accumulator.size(); i++) accumulator[i] ^= u[i];
			}
			output.insert(output.end(), accumulator.begin(), accumulator.end());
		}
		output.resize(length);
		return output;
	}
}
