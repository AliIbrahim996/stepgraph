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

namespace stepgraph
{
	namespace
	{
		const char* hexDigits = "0123456789abcdef";

		std::string hexByte(std::uint8_t value)
		{
			return { hexDigits[value >> 4], hexDigits[value & 15] };
		}

		std::string hexText(const std::uint8_t* bytes, std::size_t length)
		{
			std::string out;
			for (std::size_t i = 0; i < length; i++) out += hexByte(bytes[i]);
			return out;
		}

		//! Hex lines of 16 bytes for a side panel.
		std::vector<std::string> hexLines(const std::string& bytes)
		{
			std::vector<std::string> out;
			for (std::size_t at = 0; at < bytes.size(); at += 16)
			{
				std::string line;
				for (std::size_t i = at; i < std::min(bytes.size(), at + 16); i++)
					line += (i > at ? " " : "") + hexByte(static_cast<std::uint8_t>(bytes[i]));
				out.push_back(line);
			}
			if (out.empty()) out.push_back("(no bytes)");
			return out;
		}

		std::string plural(std::size_t count, const std::string& word)
		{
			return std::to_string(count) + " " + word + (count == 1 ? "" : "s");
		}

		//! Rows of 16 byte cells: the 64-byte key block, K xor ipad, K xor opad, the inner hash,
		//! the tag, and (verify mode) the tag that came with the message.
		struct ByteGrid
		{
			static const int columns = 16;
			Graph graph;
			std::vector<int> first;   //!< first cell id of each block
			std::vector<int> size;    //!< bytes in each block
			std::vector<int> heading; //!< heading vertex of each block

			explicit ByteGrid(bool verify)
			{
				graph.directed = false;
				const int sizes[] = { 64, 64, 64, 32, 32, 32 };
				const char* names[] = { "Key K", "K \xE2\x8A\x95 ipad", "K \xE2\x8A\x95 opad", "Inner hash", "Tag", "Tag received" };
				int row = 0;
				for (int block = 0; block < (verify ? 6 : 5); block++)
				{
					first.push_back(static_cast<int>(graph.nodes.size()));
					size.push_back(sizes[block]);
					for (int i = 0; i < sizes[block]; i++) graph.addNode("", i % columns, row + i / columns);
					heading.push_back(graph.addNode(names[block], -1, row));
					row += sizes[block] / columns + 1;
				}
			}

			int cell(int block, int index) const { return first[block] + index; }

			void fill(Tracer& tr, int block, const std::string& bytes, int from, int to, NodeState state) const
			{
				for (int i = from; i < to; i++)
				{
					tr.nodeLabel(cell(block, i), hexByte(static_cast<std::uint8_t>(bytes[i])));
					tr.node(cell(block, i), state);
				}
			}

			void setState(Tracer& tr, int block, NodeState state) const
			{
				for (int i = 0; i < size[block]; i++) tr.node(cell(block, i), state);
			}
		};

		enum Block { KeyBlock, InnerPad, OuterPad, InnerHash, TagBlock, ReceivedTag };

		std::string asBytes(const std::array<std::uint8_t, 32>& digest)
		{
			return std::string(reinterpret_cast<const char*>(digest.data()), digest.size());
		}

		//! Traces HMAC-SHA-256(key, message) on the grid and returns the tag.
		std::string traceHmac(Tracer& tr, const ByteGrid& grid, const std::string& key, const std::string& message,
			const std::string& who)
		{
			const bool longKey = key.size() > blockSize;
			std::string k = longKey ? asBytes(sha256(key)) : key;
			tr.panel("Inputs", { "Key: " + plural(key.size(), "byte"), "Message: " + plural(message.size(), "byte") });
			grid.fill(tr, KeyBlock, k, 0, static_cast<int>(k.size()), NodeState::Current);
			tr.step(0, longKey
				? "The " + who + "'s key is " + plural(key.size(), "byte") + ", longer than SHA-256's 64-byte block, so it is replaced by its 32-byte SHA-256 hash."
				: "The " + who + "'s key is " + plural(key.size(), "byte") + ", which fits in SHA-256's 64-byte block, so it is used as it is.");

			const std::size_t used = k.size();
			k.resize(blockSize, '\0');
			grid.setState(tr, KeyBlock, NodeState::Visited);
			grid.fill(tr, KeyBlock, k, static_cast<int>(used), static_cast<int>(blockSize), NodeState::Current);
			tr.step(1, used == blockSize ? std::string("K already fills exactly one 64-byte block, so no padding is needed.")
				: "Pad K with " + plural(blockSize - used, "zero byte") + " so it fills exactly one 64-byte block.");
			grid.setState(tr, KeyBlock, NodeState::Visited);

			std::string inner(blockSize, '\0'), outer(blockSize, '\0');
			for (std::size_t i = 0; i < blockSize; i++)
			{
				inner[i] = static_cast<char>(static_cast<std::uint8_t>(k[i]) ^ 0x36u);
				outer[i] = static_cast<char>(static_cast<std::uint8_t>(k[i]) ^ 0x5cu);
			}
			for (int row = 0; row < 4; row++)
			{
				if (row > 0) grid.fill(tr, InnerPad, inner, (row - 1) * 16, row * 16, NodeState::Visited);
				grid.fill(tr, InnerPad, inner, row * 16, row * 16 + 16, NodeState::Current);
				tr.step(2, "Bytes " + std::to_string(row * 16) + " to " + std::to_string(row * 16 + 15)
					+ ": XOR each byte of K with ipad, 0x36 (binary 00110110)."
					+ (row == 0 && used < blockSize ? " A zero byte of K simply becomes 36." : ""));
			}
			grid.setState(tr, InnerPad, NodeState::Visited);

			tr.panel("Bytes hashed now", hexLines(message));
			grid.setState(tr, InnerPad, NodeState::Frontier);
			tr.step(2, "Put the " + plural(message.size(), "message byte") + " after this block: SHA-256 now reads "
				+ std::to_string(blockSize + message.size()) + " bytes.");
			const std::string innerHash = asBytes(sha256(inner + message));
			grid.setState(tr, InnerPad, NodeState::Visited);
			grid.fill(tr, InnerHash, innerHash, 0, 32, NodeState::Current);
			tr.step(2, "SHA-256 of K \xE2\x8A\x95 ipad followed by the message is the 32-byte inner hash. "
				"The SHA-256 page shows what happens inside.");
			grid.setState(tr, InnerHash, NodeState::Visited);

			for (int row = 0; row < 4; row++)
			{
				if (row > 0) grid.fill(tr, OuterPad, outer, (row - 1) * 16, row * 16, NodeState::Visited);
				grid.fill(tr, OuterPad, outer, row * 16, row * 16 + 16, NodeState::Current);
				tr.step(3, "Bytes " + std::to_string(row * 16) + " to " + std::to_string(row * 16 + 15)
					+ ": XOR each byte of K with opad, 0x5c (binary 01011100).");
			}
			grid.setState(tr, OuterPad, NodeState::Visited);

			tr.panel("Bytes hashed now", hexLines(innerHash));
			grid.setState(tr, OuterPad, NodeState::Frontier);
			grid.setState(tr, InnerHash, NodeState::Frontier);
			tr.step(3, "Put the inner hash after this block: SHA-256 now reads " + std::to_string(blockSize + 32) + " bytes.");
			const std::string tag = asBytes(sha256(outer + innerHash));
			grid.setState(tr, OuterPad, NodeState::Visited);
			grid.setState(tr, InnerHash, NodeState::Visited);
			grid.fill(tr, TagBlock, tag, 0, 32, NodeState::Path);
			tr.step(3, "SHA-256 of K \xE2\x8A\x95 opad followed by the inner hash is the " + who + "'s tag: "
				+ hexText(reinterpret_cast<const std::uint8_t*>(tag.data()), 4) + "\xE2\x80\xA6");
			return tag;
		}
	}

	void runHmac(const Request& request, Tracer& tr)
	{
		const bool verify = request.mode == "verify";
		ByteGrid grid(verify);
		tr.addView("HMAC-SHA-256 bytes", grid.graph, -1, -1, false, "strip");
		tr.nodeLegend("current", "Bytes being worked out");
		tr.nodeLegend("frontier", "Bytes going into SHA-256");
		tr.nodeLegend("visited", "Bytes already worked out");
		tr.nodeLegend("path", verify ? "Tag byte that matches" : "Tag byte");
		if (verify) tr.nodeLegend("cycle", "Tag byte that differs");
		std::vector<std::string> pseudocode = {
			"K \xE2\x86\x90 key, or SHA-256(key) if it is longer than 64 bytes",
			"pad K with zero bytes to 64 bytes",
			"inner \xE2\x86\x90 SHA-256((K \xE2\x8A\x95 ipad) || message)",
			"tag \xE2\x86\x90 SHA-256((K \xE2\x8A\x95 opad) || inner)" };
		if (verify) pseudocode.push_back("accept only if every byte of the two tags matches");
		tr.setPseudocode(pseudocode);
		tr.panel("Teaching note", { "This is a teaching implementation, not for protecting real data.",
			"Real systems should use a vetted cryptography library." });

		if (!verify)
		{
			const std::string tag = traceHmac(tr, grid, request.key, request.message, "sender");
			const std::string naive = asBytes(sha256(request.key + request.message));
			tr.panel("Why not SHA-256(key || message)?", {
				"SHA-256(key || message) = " + hexText(reinterpret_cast<const std::uint8_t*>(naive.data()), 8) + "\xE2\x80\xA6",
				"That digest is SHA-256's whole internal state after the message.",
				"An attacker can keep hashing from it and get a valid digest for message + padding + extra bytes, without the key.",
				"HMAC hashes again with K \xE2\x8A\x95 opad, so the inner state never leaves." });
			tr.step(3, "Why two hashes? A plain SHA-256(key || message) can be extended by anyone who sees it; "
				"the outer hash in HMAC hides the inner state, so that trick fails.");
			const std::string hex = hexText(reinterpret_cast<const std::uint8_t*>(tag.data()), tag.size());
			const bool rfc = request.key == "Jefe" && request.message == "what do ya want for nothing?";
			tr.setSummary("HMAC-SHA-256 hashes the padded key and message twice, with ipad and then opad. The tag is "
				+ hex + (rfc ? ", the official test value (RFC 4231, test case 2)" : "") + ". Anyone holding the same key can recompute it; without the key a valid tag cannot be made. "
				"This is a teaching implementation, not for protecting real data.");
			tr.result("tag", hex);
			tr.result("keyHashed", request.key.size() > blockSize ? "true" : "false");
			return;
		}

		const std::string sent = asBytes(hmacSha256(request.key, request.message));
		grid.fill(tr, ReceivedTag, sent, 0, 32, NodeState::Visited);
		tr.panel("Sent", { "Message: " + plural(request.message.size(), "byte"), "Tag computed by the sender with the shared key" });
		tr.step(0, "The sender sends the message together with its tag, made with the shared key. "
			"The receiver now repeats the work with its own key and the message it received.");
		const std::string mine = traceHmac(tr, grid, request.key2, request.message2, "receiver");

		int differ = 0;
		for (int row = 0; row < 2; row++)
		{
			int rowDiffer = 0;
			for (int i = row * 16; i < row * 16 + 16; i++)
			{
				const bool same = mine[i] == sent[i];
				if (!same) rowDiffer++;
				tr.node(grid.cell(TagBlock, i), same ? NodeState::Path : NodeState::Cycle);
				tr.node(grid.cell(ReceivedTag, i), same ? NodeState::Path : NodeState::Cycle);
			}
			differ += rowDiffer;
			tr.step(4, "Compare tag bytes " + std::to_string(row * 16) + " to " + std::to_string(row * 16 + 15) + ": "
				+ (rowDiffer == 0 ? "all 16 match." : plural(static_cast<std::size_t>(rowDiffer), "byte") + " differ.")
				+ " Every byte is checked, even after a difference, so the time taken gives nothing away.");
		}
		const bool verified = differ == 0;
		const bool sameMessage = request.message == request.message2;
		const bool sameKey = request.key == request.key2;
		std::string why;
		if (!verified)
		{
			if (!sameMessage && !sameKey) why = " Both the message and the key differ from the sender's.";
			else if (!sameMessage) why = " The message was changed on the way.";
			else why = " The receiver's key is not the sender's key.";
		}
		tr.panel("Verdict", { verified ? "The tags match: accept the message." : "The tags differ: reject the message.",
			plural(static_cast<std::size_t>(differ), "byte") + " of 32 differ." });
		tr.step(4, verified
			? "All 32 bytes match, so the message really came from someone with the key and was not changed."
			: "The tags differ in " + plural(static_cast<std::size_t>(differ), "byte") + ", so the receiver rejects the message." + why);
		tr.setSummary(std::string(verified ? "The receiver's tag matches the one that was sent, so the message is accepted."
			: "The receiver's tag does not match the one that was sent, so the message is rejected.")
			+ " A changed message or a different key always gives a different tag. "
			"This is a teaching implementation, not for protecting real data.");
		tr.result("verified", verified ? "true" : "false");
		tr.result("differentBytes", std::to_string(differ));
		tr.result("tag", hexText(reinterpret_cast<const std::uint8_t*>(mine.data()), mine.size()));
	}
}
