//! @copyright 2022-2026 Ali Ibrahim. Licensed under the MIT License (see LICENSE).
//! @author Ali Ibrahim
//!
//! SHA-256 is implemented here for teaching and testing. It is not a replacement for a
//! vetted cryptographic library when a real security decision depends on the digest.

#include <algorithm>
#include <array>
#include <cstdint>
#include <iomanip>
#include <sstream>
#include <string>
#include <vector>

#include "stepgraph/Algorithms.h"

namespace stepgraph
{
	namespace
	{
		using Word = std::uint32_t;
		using State = std::array<Word, 8>;
		using Schedule = std::array<Word, 64>;

		const std::array<Word, 64> roundConstants = {
			0x428a2f98, 0x71374491, 0xb5c0fbcf, 0xe9b5dba5, 0x3956c25b, 0x59f111f1, 0x923f82a4, 0xab1c5ed5,
			0xd807aa98, 0x12835b01, 0x243185be, 0x550c7dc3, 0x72be5d74, 0x80deb1fe, 0x9bdc06a7, 0xc19bf174,
			0xe49b69c1, 0xefbe4786, 0x0fc19dc6, 0x240ca1cc, 0x2de92c6f, 0x4a7484aa, 0x5cb0a9dc, 0x76f988da,
			0x983e5152, 0xa831c66d, 0xb00327c8, 0xbf597fc7, 0xc6e00bf3, 0xd5a79147, 0x06ca6351, 0x14292967,
			0x27b70a85, 0x2e1b2138, 0x4d2c6dfc, 0x53380d13, 0x650a7354, 0x766a0abb, 0x81c2c92e, 0x92722c85,
			0xa2bfe8a1, 0xa81a664b, 0xc24b8b70, 0xc76c51a3, 0xd192e819, 0xd6990624, 0xf40e3585, 0x106aa070,
			0x19a4c116, 0x1e376c08, 0x2748774c, 0x34b0bcb5, 0x391c0cb3, 0x4ed8aa4a, 0x5b9cca4f, 0x682e6ff3,
			0x748f82ee, 0x78a5636f, 0x84c87814, 0x8cc70208, 0x90befffa, 0xa4506ceb, 0xbef9a3f7, 0xc67178f2 };

		const State initialState = { 0x6a09e667, 0xbb67ae85, 0x3c6ef372, 0xa54ff53a,
			0x510e527f, 0x9b05688c, 0x1f83d9ab, 0x5be0cd19 };

		Word rotateRight(Word value, int amount) { return (value >> amount) | (value << (32 - amount)); }
		Word sigma0(Word value) { return rotateRight(value, 7) ^ rotateRight(value, 18) ^ (value >> 3); }
		Word sigma1(Word value) { return rotateRight(value, 17) ^ rotateRight(value, 19) ^ (value >> 10); }
		Word bigSigma0(Word value) { return rotateRight(value, 2) ^ rotateRight(value, 13) ^ rotateRight(value, 22); }
		Word bigSigma1(Word value) { return rotateRight(value, 6) ^ rotateRight(value, 11) ^ rotateRight(value, 25); }
		Word choose(Word e, Word f, Word g) { return (e & f) ^ (~e & g); }
		Word majority(Word a, Word b, Word c) { return (a & b) ^ (a & c) ^ (b & c); }

		std::vector<std::uint8_t> paddedBytes(const std::string& message)
		{
			std::vector<std::uint8_t> bytes;
			bytes.reserve(((message.size() + 72) / 64) * 64);
			for (unsigned char value : message) bytes.push_back(value);
			const std::uint64_t bitLength = static_cast<std::uint64_t>(bytes.size()) * 8;
			bytes.push_back(0x80);
			while (bytes.size() % 64 != 56) bytes.push_back(0);
			for (int shift = 56; shift >= 0; shift -= 8) bytes.push_back(static_cast<std::uint8_t>(bitLength >> shift));
			return bytes;
		}

		Schedule makeSchedule(const std::uint8_t* block)
		{
			Schedule words{};
			for (int i = 0; i < 16; i++)
			{
				const int at = i * 4;
				words[i] = (static_cast<Word>(block[at]) << 24) | (static_cast<Word>(block[at + 1]) << 16)
					| (static_cast<Word>(block[at + 2]) << 8) | static_cast<Word>(block[at + 3]);
			}
			for (int i = 16; i < 64; i++) words[i] = sigma1(words[i - 2]) + words[i - 7] + sigma0(words[i - 15]) + words[i - 16];
			return words;
		}

		void round(State& state, Word word, Word constant)
		{
			const Word t1 = state[7] + bigSigma1(state[4]) + choose(state[4], state[5], state[6]) + constant + word;
			const Word t2 = bigSigma0(state[0]) + majority(state[0], state[1], state[2]);
			for (int i = 7; i > 0; i--) state[i] = state[i - 1];
			state[4] += t1;
			state[0] = t1 + t2;
		}

		void compress(const std::uint8_t* block, State& hash)
		{
			const Schedule words = makeSchedule(block);
			State working = hash;
			for (int i = 0; i < 64; i++) round(working, words[i], roundConstants[i]);
			for (int i = 0; i < 8; i++) hash[i] += working[i];
		}

		std::string wordHex(Word word)
		{
			std::ostringstream out;
			out << std::hex << std::setfill('0') << std::setw(8) << word;
			return out.str();
		}

		std::string digestHex(const State& state)
		{
			std::string out;
			for (Word word : state) out += wordHex(word);
			return out;
		}

		std::array<std::uint8_t, 32> digestBytes(const State& state)
		{
			std::array<std::uint8_t, 32> out{};
			for (int i = 0; i < 8; i++)
			{
				for (int byte = 0; byte < 4; byte++) out[i * 4 + byte] = static_cast<std::uint8_t>(state[i] >> (24 - byte * 8));
			}
			return out;
		}

		std::string wordBits(Word word)
		{
			std::string out;
			for (int bit = 31; bit >= 0; bit--) out += (word & (Word{ 1 } << bit)) ? '1' : '0';
			return out;
		}

		std::string byteHex(std::uint8_t value)
		{
			static const char digits[] = "0123456789abcdef";
			std::string out;
			out += digits[value >> 4];
			out += digits[value & 15];
			return out;
		}

		std::vector<std::string> byteLines(const std::vector<std::uint8_t>& bytes, std::size_t start, std::size_t count)
		{
			std::vector<std::string> lines;
			for (std::size_t offset = 0; offset < count; offset += 16)
			{
				std::string line = "Bytes " + std::to_string(start + offset) + "-"
					+ std::to_string(start + std::min(count, offset + 16) - 1) + ": ";
				for (std::size_t at = offset; at < std::min(count, offset + 16); at++)
				{
					if (at != offset) line += ' ';
					line += byteHex(bytes[start + at]);
				}
				lines.push_back(line);
			}
			if (lines.empty()) lines.push_back("(none)");
			return lines;
		}

		std::vector<std::string> paddedWords(const Schedule& words, int count)
		{
			std::vector<std::string> out;
			for (int i = 0; i < count; i++) out.push_back(std::string("W") + (i < 10 ? "0" : "") + std::to_string(i) + " = " + wordHex(words[i]));
			return out;
		}

		std::vector<std::string> stateLines(const State& state)
		{
			std::vector<std::string> out;
			for (int i = 0; i < 8; i++) out.push_back(std::string(1, static_cast<char>('a' + i)) + " = " + wordHex(state[i]));
			return out;
		}

		struct WordGrid
		{
			Graph graph;
			std::array<int, 5> headings{};
			std::array<int, 160> cells{};
			WordGrid()
			{
				graph.directed = false;
				for (int lane = 0; lane < 5; lane++)
				{
					for (int bit = 0; bit < 32; bit++)
					{
						const int byte = bit / 8;
						cells[lane * 32 + bit] = graph.addNode("", (byte % 2) * 9 + bit % 8, lane * 3 + byte / 2);
					}
					headings[lane] = graph.addNode("", -1, lane * 3);
				}
			}
			void show(Tracer& tr, int lane, const std::string& title, Word value, NodeState state) const
			{
				tr.nodeLabel(headings[lane], title);
				const std::string bits = wordBits(value);
				for (int bit = 0; bit < 32; bit++)
				{
					const int id = cells[lane * 32 + bit];
					tr.nodeLabel(id, std::string(1, bits[bit]));
					tr.node(id, state);
				}
			}
		};

		struct DigestGrid
		{
			Graph graph;
			std::array<int, 2> headings{};
			std::array<int, 512> cells{};
			DigestGrid()
			{
				graph.directed = false;
				for (int row = 0; row < 2; row++)
				{
					for (int bit = 0; bit < 256; bit++)
						cells[row * 256 + bit] = graph.addNode("", bit % 32, row * 9 + bit / 32);
				}
				headings[0] = graph.addNode("Original digest", -1, 3);
				headings[1] = graph.addNode("Changed digest", -1, 12);
			}
		};

		void showInputs(Tracer& tr, const WordGrid& grid, const std::array<Word, 5>& values,
			const std::array<std::string, 5>& names, int outputLane = 4)
		{
			tr.resetStates();
			for (int lane = 0; lane < 5; lane++)
			{
				if (!names[lane].empty()) grid.show(tr, lane, names[lane], values[lane], lane == outputLane ? NodeState::Path : NodeState::Current);
				else
				{
					tr.nodeLabel(grid.headings[lane], "");
					for (int bit = 0; bit < 32; bit++) tr.nodeLabel(grid.cells[lane * 32 + bit], "");
				}
			}
		}

		std::string scheduleStep(int t, const Schedule& words)
		{
			return "W" + std::to_string(t) + " = sigma1(W" + std::to_string(t - 2) + ") + W" + std::to_string(t - 7)
				+ " + sigma0(W" + std::to_string(t - 15) + ") + W" + std::to_string(t - 16) + " = " + wordHex(words[t]) + ".";
		}

		State traceHash(Tracer& tr, const WordGrid& grid, const std::string& message, const std::string& roundsMode,
			const std::string& label, bool groupSchedule)
		{
			const std::vector<std::uint8_t> padded = paddedBytes(message);
			const std::size_t blockCount = padded.size() / 64;
			const std::size_t lengthAt = padded.size() - 8;
			const std::size_t zeroStart = message.size() + 1;
			tr.panel("Padding: message bytes", byteLines(padded, 0, message.size()));
			const Schedule firstWords = makeSchedule(padded.data());
			showInputs(tr, grid, { firstWords[0], 0, 0, 0, firstWords[15] }, { "W0", "", "", "", "W15" });
			tr.step(0, label + " starts with " + std::to_string(message.size()) + " message bytes.");
			tr.panel("Padding: marker byte", { "Byte " + std::to_string(message.size()) + ": 80" });
			tr.step(0, "Append 80: the one bit followed by seven zero bits.");
			tr.panel("Padding: zero bytes", byteLines(padded, zeroStart, lengthAt - zeroStart));
			tr.step(0, "Append zero bytes until the final 64 bits can hold the original length.");
			tr.panel("Padding: length bytes", byteLines(padded, lengthAt, 8));
			tr.step(0, "Append the original length in bits as eight big-endian bytes. The padded message has "
				+ std::to_string(blockCount) + (blockCount == 1 ? " 512-bit block." : " 512-bit blocks."));
			State hash = initialState;
			for (std::size_t block = 0; block < blockCount; block++)
			{
				const std::uint8_t* bytes = padded.data() + block * 64;
				const Schedule words = makeSchedule(bytes);
				tr.panel("Block", { "Block " + std::to_string(block + 1) + " of " + std::to_string(blockCount),
					"Padded bytes are read as big-endian 32-bit words." });
				tr.panel("Message words", paddedWords(words, 16));
				showInputs(tr, grid, { 0, 0, 0, 0, words[15] }, { "", "", "", "", "W15" });
				tr.step(1, "Read W0 through W15 from block " + std::to_string(block + 1) + " as big-endian words.");
				for (int t = 16; t < 64; t += groupSchedule ? 8 : 1)
				{
					const int last = groupSchedule ? std::min(63, t + 7) : t;
					showInputs(tr, grid, { words[last - 15], words[last - 2], words[last - 7], words[last - 16], words[last] },
						{ "W" + std::to_string(last - 15), "W" + std::to_string(last - 2), "W" + std::to_string(last - 7),
							"W" + std::to_string(last - 16), "W" + std::to_string(last) });
					tr.panel("Schedule", paddedWords(words, last + 1));
					tr.step(2, groupSchedule
						? "Expand W" + std::to_string(t) + " through W" + std::to_string(last) + " from earlier words. " + scheduleStep(last, words)
						: scheduleStep(last, words));
				}
				State working = hash;
				tr.panel("Working variables", stateLines(working));
				int roundAt = 0;
				while (roundAt < 64)
				{
					const int count = roundsMode == "every" || roundAt < 4 ? 1 : 8;
					const int last = std::min(64, roundAt + count) - 1;
					std::array<Word, 5> shown{};
					Word detailT1 = 0, detailT2 = 0, newA = 0, newE = 0;
					for (int r = roundAt; r <= last; r++)
					{
						const Word t1 = working[7] + bigSigma1(working[4]) + choose(working[4], working[5], working[6])
							+ roundConstants[r] + words[r];
						const Word t2 = bigSigma0(working[0]) + majority(working[0], working[1], working[2]);
						detailT1 = t1;
						detailT2 = t2;
						newA = t1 + t2;
						newE = working[3] + t1;
						shown = { working[0], working[4], words[r], roundConstants[r], t1 };
						round(working, words[r], roundConstants[r]);
					}
					showInputs(tr, grid, shown, { "a", "e", "W" + std::to_string(last), "K" + std::to_string(last), "T1" });
					tr.panel("Working variables", stateLines(working));
					if (count == 1)
						tr.step(3, "Round " + std::to_string(last) + " uses T1=" + wordHex(detailT1) + " and T2=" + wordHex(detailT2)
							+ ". New a=" + wordHex(newA) + " and e=" + wordHex(newE) + ".");
					else
						tr.step(3, "Rounds " + std::to_string(roundAt) + " through " + std::to_string(last)
							+ " repeat the same mixing. The working values a through h now include all eight rounds.");
					roundAt = last + 1;
				}
				for (int i = 0; i < 8; i++) hash[i] += working[i];
				tr.panel("Hash state", stateLines(hash));
				tr.step(4, "Add the working values back into the eight hash words after block " + std::to_string(block + 1) + ".");
			}
			return hash;
		}

		int differingBits(const std::array<std::uint8_t, 32>& a, const std::array<std::uint8_t, 32>& b)
		{
			int count = 0;
			for (std::size_t i = 0; i < a.size(); i++)
			{
				std::uint8_t value = a[i] ^ b[i];
				while (value) { count += value & 1; value >>= 1; }
			}
			return count;
		}

		std::vector<std::string> digestBitLines(const std::array<std::uint8_t, 32>& digest)
		{
			std::vector<std::string> out;
			for (std::uint8_t value : digest)
			{
				std::string bits;
				for (int bit = 7; bit >= 0; bit--) bits += (value & (1u << bit)) ? '1' : '0';
				out.push_back(bits);
			}
			return out;
		}
	}

	std::array<std::uint8_t, 32> sha256(const std::string& message)
	{
		const std::vector<std::uint8_t> padded = paddedBytes(message);
		State hash = initialState;
		for (std::size_t block = 0; block < padded.size(); block += 64) compress(padded.data() + block, hash);
		return digestBytes(hash);
	}

	void runSha256(const Request& request, Tracer& tr)
	{
		WordGrid grid;
		tr.addView("SHA-256 word bit grid", grid.graph, -1, -1, false, "strip");
		tr.nodeLegend("current", "Word used in this step");
		tr.nodeLegend("path", "Word being computed");
		tr.nodeLegend("visited", "Original digest bit");
		tr.nodeLegend("cycle", "Digest bit changed");
		tr.setPseudocode({ "pad the message to 512-bit blocks",
			"read W0 through W15 as big-endian words",
			"expand W16 through W63 from earlier words",
			"mix the words and constants through 64 rounds",
			"add the working values into the hash state",
			"compare the digest bits after flipping one message bit" });
		tr.panel("Teaching note", { "SHA-256 is shown for learning, not for protecting real data." });
		const State first = traceHash(tr, grid, request.message, request.rounds, "Original", false);
		const auto firstDigest = digestBytes(first);
		const std::string firstHex = digestHex(first);
		if (request.mode == "avalanche")
		{
			std::string flipped = request.message;
			flipped[0] = static_cast<char>(static_cast<unsigned char>(flipped[0]) ^ 1u);
			const State second = traceHash(tr, grid, flipped, request.rounds, "One-bit change", true);
			const auto secondDigest = digestBytes(second);
			const std::string secondHex = digestHex(second);
			const int changes = differingBits(firstDigest, secondDigest);
			tr.panel("Original digest (hex)", { firstHex });
			tr.panel("Changed digest (hex)", { secondHex });
			tr.panel("Changed bits", { std::to_string(changes) + " of 256" });
			DigestGrid digestGrid;
			const int digestView = tr.addView("Digest bit differences", digestGrid.graph, -1, -1, false, "strip");
			tr.useView(digestView);
			for (int bit = 0; bit < 256; bit++)
			{
				const std::uint8_t mask = static_cast<std::uint8_t>(1u << (7 - bit % 8));
				const bool original = (firstDigest[bit / 8] & mask) != 0;
				const bool changed = (secondDigest[bit / 8] & mask) != 0;
				tr.nodeLabel(digestGrid.cells[bit], original ? "1" : "0");
				tr.node(digestGrid.cells[bit], NodeState::Visited);
				tr.nodeLabel(digestGrid.cells[256 + bit], changed ? "1" : "0");
				tr.node(digestGrid.cells[256 + bit], original != changed ? NodeState::Cycle : NodeState::Current);
			}
			tr.step(5, "Flipping the low bit of the first message byte changes " + std::to_string(changes)
				+ " of 256 digest bits. Highlighted cells changed value.");
			tr.setSummary("SHA-256 of the message is " + firstHex + ". Flipping one bit changed " + std::to_string(changes)
				+ " of 256 digest bits. This teaching implementation is not for protecting real data.");
			tr.result("digest", firstHex);
			tr.result("changedDigest", secondHex);
			tr.result("changedBits", std::to_string(changes));
		}
		else
		{
			tr.panel("Digest (hex)", { firstHex });
			tr.panel("Digest bits", digestBitLines(firstDigest));
			tr.step(4, "Join H0-H7 into the 256-bit digest: " + firstHex + ".");
			tr.setSummary("SHA-256 digest: " + firstHex + ". This teaching implementation is not for protecting real data.");
			tr.result("digest", firstHex);
		}
	}
}
