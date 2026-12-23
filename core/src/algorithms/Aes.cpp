//! @copyright 2022-2026 Ali Ibrahim. Licensed under the MIT License (see LICENSE).
//! @author Ali Ibrahim
//!
//! AES-128 on one block, step by step: key expansion, ten rounds, and decryption. A teaching
//! implementation of FIPS-197: it uses table lookups, which leak timing, and has no mode of
//! operation. Real programs should call a vetted library with an authenticated mode (AES-GCM).

#include <array>
#include <cstdint>
#include <string>
#include <vector>

#include "stepgraph/Algorithms.h"

namespace stepgraph
{
	namespace
	{
		using Block = std::array<std::uint8_t, 16>; // byte i is in column i / 4, row i % 4
		using RoundKeys = std::array<Block, 11>;

		const std::string xorSign = "\xE2\x8A\x95"; // ⊕
		const std::string arrow = "\xE2\x86\x92";   // →

		const std::array<std::uint8_t, 256> sbox{ {
			0x63, 0x7c, 0x77, 0x7b, 0xf2, 0x6b, 0x6f, 0xc5, 0x30, 0x01, 0x67, 0x2b, 0xfe, 0xd7, 0xab, 0x76,
			0xca, 0x82, 0xc9, 0x7d, 0xfa, 0x59, 0x47, 0xf0, 0xad, 0xd4, 0xa2, 0xaf, 0x9c, 0xa4, 0x72, 0xc0,
			0xb7, 0xfd, 0x93, 0x26, 0x36, 0x3f, 0xf7, 0xcc, 0x34, 0xa5, 0xe5, 0xf1, 0x71, 0xd8, 0x31, 0x15,
			0x04, 0xc7, 0x23, 0xc3, 0x18, 0x96, 0x05, 0x9a, 0x07, 0x12, 0x80, 0xe2, 0xeb, 0x27, 0xb2, 0x75,
			0x09, 0x83, 0x2c, 0x1a, 0x1b, 0x6e, 0x5a, 0xa0, 0x52, 0x3b, 0xd6, 0xb3, 0x29, 0xe3, 0x2f, 0x84,
			0x53, 0xd1, 0x00, 0xed, 0x20, 0xfc, 0xb1, 0x5b, 0x6a, 0xcb, 0xbe, 0x39, 0x4a, 0x4c, 0x58, 0xcf,
			0xd0, 0xef, 0xaa, 0xfb, 0x43, 0x4d, 0x33, 0x85, 0x45, 0xf9, 0x02, 0x7f, 0x50, 0x3c, 0x9f, 0xa8,
			0x51, 0xa3, 0x40, 0x8f, 0x92, 0x9d, 0x38, 0xf5, 0xbc, 0xb6, 0xda, 0x21, 0x10, 0xff, 0xf3, 0xd2,
			0xcd, 0x0c, 0x13, 0xec, 0x5f, 0x97, 0x44, 0x17, 0xc4, 0xa7, 0x7e, 0x3d, 0x64, 0x5d, 0x19, 0x73,
			0x60, 0x81, 0x4f, 0xdc, 0x22, 0x2a, 0x90, 0x88, 0x46, 0xee, 0xb8, 0x14, 0xde, 0x5e, 0x0b, 0xdb,
			0xe0, 0x32, 0x3a, 0x0a, 0x49, 0x06, 0x24, 0x5c, 0xc2, 0xd3, 0xac, 0x62, 0x91, 0x95, 0xe4, 0x79,
			0xe7, 0xc8, 0x37, 0x6d, 0x8d, 0xd5, 0x4e, 0xa9, 0x6c, 0x56, 0xf4, 0xea, 0x65, 0x7a, 0xae, 0x08,
			0xba, 0x78, 0x25, 0x2e, 0x1c, 0xa6, 0xb4, 0xc6, 0xe8, 0xdd, 0x74, 0x1f, 0x4b, 0xbd, 0x8b, 0x8a,
			0x70, 0x3e, 0xb5, 0x66, 0x48, 0x03, 0xf6, 0x0e, 0x61, 0x35, 0x57, 0xb9, 0x86, 0xc1, 0x1d, 0x9e,
			0xe1, 0xf8, 0x98, 0x11, 0x69, 0xd9, 0x8e, 0x94, 0x9b, 0x1e, 0x87, 0xe9, 0xce, 0x55, 0x28, 0xdf,
			0x8c, 0xa1, 0x89, 0x0d, 0xbf, 0xe6, 0x42, 0x68, 0x41, 0x99, 0x2d, 0x0f, 0xb0, 0x54, 0xbb, 0x16 } };

		const std::array<std::uint8_t, 11> roundConstant{ { 0x00, 0x01, 0x02, 0x04, 0x08, 0x10, 0x20, 0x40, 0x80, 0x1b, 0x36 } };

		const std::array<std::uint8_t, 256>& inverseSbox()
		{
			static const std::array<std::uint8_t, 256> table = []
			{
				std::array<std::uint8_t, 256> out{};
				for (std::size_t i = 0; i < 256; i++) out[sbox[i]] = static_cast<std::uint8_t>(i);
				return out;
			}();
			return table;
		}

		//! Multiply in GF(2^8) with the AES polynomial x^8 + x^4 + x^3 + x + 1.
		std::uint8_t multiply(std::uint8_t a, std::uint8_t b)
		{
			unsigned value = a, result = 0;
			for (unsigned bits = b; bits; bits >>= 1)
			{
				if (bits & 1) result ^= value;
				value <<= 1;
				if (value & 0x100) value ^= 0x11b;
			}
			return static_cast<std::uint8_t>(result);
		}

		Block substitute(const Block& in, bool inverse)
		{
			Block out{};
			for (std::size_t i = 0; i < 16; i++) out[i] = inverse ? inverseSbox()[in[i]] : sbox[in[i]];
			return out;
		}

		//! Where byte i goes: row r moves r places to the left (to the right for the inverse).
		std::size_t shifted(std::size_t i, bool inverse)
		{
			const std::size_t row = i % 4, column = i / 4;
			return (inverse ? (column + row) % 4 : (column + 4 - row) % 4) * 4 + row;
		}

		Block shiftRows(const Block& in, bool inverse)
		{
			Block out{};
			for (std::size_t i = 0; i < 16; i++) out[shifted(i, inverse)] = in[i];
			return out;
		}

		const std::array<std::uint8_t, 4> mixFactors{ { 2, 3, 1, 1 } }, inverseFactors{ { 14, 11, 13, 9 } };

		Block mixColumns(const Block& in, bool inverse)
		{
			const auto& factors = inverse ? inverseFactors : mixFactors;
			Block out{};
			for (std::size_t column = 0; column < 4; column++)
			{
				for (std::size_t row = 0; row < 4; row++)
				{
					std::uint8_t sum = 0;
					for (std::size_t k = 0; k < 4; k++) sum ^= multiply(in[column * 4 + k], factors[(k + 4 - row) % 4]);
					out[column * 4 + row] = sum;
				}
			}
			return out;
		}

		Block add(const Block& a, const Block& b)
		{
			Block out{};
			for (std::size_t i = 0; i < 16; i++) out[i] = a[i] ^ b[i];
			return out;
		}

		RoundKeys expandKey(const Block& key)
		{
			RoundKeys keys{};
			keys[0] = key;
			for (std::size_t round = 1; round <= 10; round++)
			{
				const Block& last = keys[round - 1];
				Block& next = keys[round];
				for (std::size_t row = 0; row < 4; row++) next[row] = last[row] ^ sbox[last[12 + (row + 1) % 4]];
				next[0] ^= roundConstant[round];
				for (std::size_t i = 4; i < 16; i++) next[i] = next[i - 4] ^ last[i];
			}
			return keys;
		}

		std::string hex(std::uint8_t byte)
		{
			const char* digits = "0123456789abcdef";
			return { digits[byte >> 4], digits[byte & 15] };
		}

		std::string hexText(const Block& block)
		{
			std::string out;
			for (std::uint8_t byte : block) out += hex(byte);
			return out;
		}

		//! 32 hex digits (spaces allowed), or exactly 16 bytes of text.
		bool parseBlock(const std::string& raw, bool hexOnly, Block& out)
		{
			std::string digits;
			bool allHex = true;
			for (char c : raw)
			{
				if (c == ' ') continue;
				if (!((c >= '0' && c <= '9') || (c >= 'a' && c <= 'f') || (c >= 'A' && c <= 'F'))) { allHex = false; break; }
				digits += c;
			}
			if (allHex && digits.size() == 32)
			{
				const auto value = [](char c) { return c <= '9' ? c - '0' : (c | 0x20) - 'a' + 10; };
				for (std::size_t i = 0; i < 16; i++) out[i] = static_cast<std::uint8_t>(value(digits[i * 2]) * 16 + value(digits[i * 2 + 1]));
				return true;
			}
			if (hexOnly || raw.size() != 16) return false;
			for (std::size_t i = 0; i < 16; i++) out[i] = static_cast<std::uint8_t>(raw[i]);
			return true;
		}

		//! The block as text in quotes, or "" when it is not readable UTF-8.
		std::string readable(const Block& block)
		{
			for (std::size_t i = 0; i < 16;)
			{
				const std::uint8_t lead = block[i];
				if (lead < 0x20 || lead == 0x7f) return "";
				const std::size_t length = lead < 0x80 ? 1 : lead >= 0xc2 && lead < 0xe0 ? 2 : (lead >> 4) == 0xe ? 3 : lead >= 0xf0 && lead < 0xf5 ? 4 : 0;
				if (length == 0 || i + length > 16) return "";
				for (std::size_t k = 1; k < length; k++) if ((block[i + k] & 0xc0) != 0x80) return "";
				// Overlong forms, surrogates and values past U+10FFFF, by the second byte.
				if (length > 2)
				{
					const std::uint8_t second = block[i + 1];
					if ((lead == 0xe0 && second < 0xa0) || (lead == 0xed && second > 0x9f) || (lead == 0xf0 && second < 0x90) || (lead == 0xf4 && second > 0x8f)) return "";
				}
				i += length;
			}
			return "\"" + std::string(block.begin(), block.end()) + "\"";
		}

		//! The drawing: three 4 x 4 grids (round key, before, after) and one cell per round.
		class Stage
		{
		public:
			enum Grid { Key, Before, After };

			Stage(Tracer& tracer, bool decrypt) : tr(tracer)
			{
				Graph view;
				view.directed = true;
				for (int grid = 0; grid < 3; grid++)
				{
					heading[grid] = view.addNode("", grid * 5, -1);
					for (int i = 0; i < 16; i++) cells[grid][i] = view.addNode("", grid * 5 + i / 4, i % 4);
				}
				sign[0] = view.addNode("", 4, 1);
				sign[1] = view.addNode("", 9, 1);
				for (int round = 0; round <= 10; round++) rounds[round] = view.addNode("Round " + std::to_string(round), round, 5);
				// A byte's path through ShiftRows, so the page can slide it.
				for (std::size_t i = 0; i < 16; i++) moves[i] = view.addEdge(cells[Before][i], cells[After][shifted(i, decrypt)]);
				tr.addView("AES block", view, -1, -1, false, "grids");
				for (int round = 0; round <= 10; round++) tr.nodeLabel(rounds[round], std::to_string(round));
			}

			void title(Grid grid, const std::string& text) { tr.nodeLabel(heading[grid], text); }
			void signs(const std::string& first, const std::string& second) { tr.nodeLabel(sign[0], first); tr.nodeLabel(sign[1], second); }
			void state(Grid grid, std::size_t i, NodeState value) { tr.node(cells[grid][i], value); }
			void byte(Grid grid, std::size_t i, std::uint8_t value) { tr.nodeLabel(cells[grid][i], hex(value)); }

			void show(Grid grid, const Block& block, NodeState value)
			{
				for (std::size_t i = 0; i < 16; i++) { byte(grid, i, block[i]); state(grid, i, value); }
			}

			void clear(Grid grid)
			{
				for (std::size_t i = 0; i < 16; i++) { tr.nodeLabel(cells[grid][i], ""); state(grid, i, NodeState::Idle); }
			}

			void round(int number)
			{
				if (current >= 0) tr.node(rounds[current], NodeState::Visited);
				current = number;
				tr.node(rounds[number], NodeState::Current);
			}

			void sliding(bool on) { for (int id : moves) tr.edge(id, on ? EdgeState::Considering : EdgeState::Idle); }

			Tracer& tr;

		private:
			int cells[3][16]{}, heading[3]{}, sign[2]{}, rounds[11]{}, moves[16]{};
			int current{ -1 };
		};

		const std::vector<std::string> encryptPseudocode{
			"keys \xE2\x86\x90 expand the 16-byte key into 11 round keys",
			"state \xE2\x86\x90 block XOR keys[0]",
			"for round = 1 to 10:",
			"    SubBytes: replace every byte through the S-box",
			"    ShiftRows: row r moves r places left",
			"    MixColumns: mix each column (not in round 10)",
			"    AddRoundKey: state \xE2\x86\x90 state XOR keys[round]",
			"return state",
		};
		const std::vector<std::string> decryptPseudocode{
			"keys \xE2\x86\x90 expand the 16-byte key into 11 round keys",
			"state \xE2\x86\x90 block XOR keys[10]",
			"for round = 9 down to 0:",
			"    InvShiftRows: row r moves r places right",
			"    InvSubBytes: replace every byte through the inverse S-box",
			"    AddRoundKey: state \xE2\x86\x90 state XOR keys[round]",
			"    InvMixColumns: undo the column mix (not in round 0)",
			"return state",
		};

		//! Key expansion: the first new column in detail, then all eleven keys.
		void expansionSteps(Stage& stage, const RoundKeys& keys)
		{
			Tracer& tr = stage.tr;
			const Block& key = keys[0];
			stage.title(Stage::Before, "Working column");
			stage.title(Stage::After, "Round key 1");
			stage.clear(Stage::Before);
			stage.clear(Stage::After);
			std::array<std::uint8_t, 4> word{};
			for (std::size_t row = 0; row < 4; row++)
			{
				word[row] = key[12 + (row + 1) % 4];
				stage.state(Stage::Key, 12 + row, NodeState::Frontier);
				stage.byte(Stage::Before, row, word[row]);
				stage.state(Stage::Before, row, NodeState::Current);
			}
			tr.step(0, "Each round needs its own key, so grow the key. Take its last column and move the top byte to the bottom (RotWord).");
			for (std::size_t row = 0; row < 4; row++)
			{
				word[row] = sbox[word[row]];
				stage.byte(Stage::Before, row, word[row]);
			}
			tr.step(0, "Replace each of the four bytes through a fixed table, the S-box (SubWord).");
			word[0] ^= roundConstant[1];
			stage.byte(Stage::Before, 0, word[0]);
			tr.step(0, "XOR the top byte with a constant that changes every round, here 01 (Rcon), so no two round keys are made the same way.");
			for (std::size_t row = 0; row < 4; row++)
			{
				stage.state(Stage::Key, 12 + row, NodeState::Visited);
				stage.state(Stage::Key, row, NodeState::Frontier);
				stage.state(Stage::Before, row, NodeState::Frontier);
				stage.byte(Stage::After, row, keys[1][row]);
				stage.state(Stage::After, row, NodeState::Current);
			}
			tr.step(0, "XOR this working column with the first column of the key. That is the first column of round key 1.");
			for (std::size_t i = 0; i < 16; i++)
			{
				stage.state(Stage::Key, i, i < 4 ? NodeState::Visited : NodeState::Frontier);
				stage.byte(Stage::After, i, keys[1][i]);
				stage.state(Stage::After, i, i < 4 ? NodeState::Visited : NodeState::Current);
			}
			for (std::size_t row = 0; row < 4; row++) stage.state(Stage::Before, row, NodeState::Visited);
			tr.step(0, "Every other column is the new column before it XOR the old column in the same place. Round key 1 is ready.");
			std::vector<std::string> list;
			for (std::size_t round = 0; round <= 10; round++) list.push_back("key " + std::to_string(round) + ": " + hexText(keys[round]));
			tr.panel("Round keys", list);
			stage.title(Stage::After, "Round key 10");
			stage.show(Stage::After, keys[10], NodeState::Visited);
			stage.show(Stage::Key, key, NodeState::Visited);
			tr.step(0, "Repeat this ten times. The key becomes 11 round keys: number 0 is the key itself, and each one depends on all the bytes before it.");
			tr.clearPanels();
		}

		//! What one operation does, for messages and headings.
		struct Operation
		{
			std::string name;
			std::string what; //!< every time
			std::string why;  //!< only the first time
			int line;
		};

		std::string changedText(const Block& before, const Block& after)
		{
			int changed = 0;
			for (std::size_t i = 0; i < 16; i++) changed += before[i] != after[i];
			return std::to_string(changed) + " of 16 bytes changed.";
		}
	}

	std::array<std::uint8_t, 16> aesEncryptBlock(const std::array<std::uint8_t, 16>& block, const std::array<std::uint8_t, 16>& key)
	{
		const RoundKeys keys = expandKey(key);
		Block state = add(block, keys[0]);
		for (std::size_t round = 1; round <= 10; round++)
		{
			state = shiftRows(substitute(state, false), false);
			if (round < 10) state = mixColumns(state, false);
			state = add(state, keys[round]);
		}
		return state;
	}

	std::array<std::uint8_t, 16> aesDecryptBlock(const std::array<std::uint8_t, 16>& block, const std::array<std::uint8_t, 16>& key)
	{
		const RoundKeys keys = expandKey(key);
		Block state = add(block, keys[10]);
		for (int round = 9; round >= 0; round--)
		{
			state = add(substitute(shiftRows(state, true), true), keys[static_cast<std::size_t>(round)]);
			if (round > 0) state = mixColumns(state, true);
		}
		return state;
	}

	std::string aesProblem(const Request& request)
	{
		if (request.mode != "encrypt" && request.mode != "decrypt") return "Choose encrypt or decrypt.";
		if (request.rounds != "grouped" && request.rounds != "detail") return "Choose how much detail to show.";
		Block block{};
		if (request.mode == "decrypt" && !parseBlock(request.message, true, block)) return "Type the ciphertext as 32 hex digits (0-9 and a-f).";
		if (!parseBlock(request.message, false, block))
			return "AES works on one block of 16 bytes. Type exactly 16 letters or 32 hex digits; this text has " + std::to_string(request.message.size()) + " bytes.";
		if (!parseBlock(request.key, false, block))
			return "The key must be 16 bytes. Type exactly 16 letters or 32 hex digits; this text has " + std::to_string(request.key.size()) + " bytes.";
		return "";
	}

	void runAes(const Request& request, Tracer& tr)
	{
		const bool decrypt = request.mode == "decrypt", detail = request.rounds == "detail";
		Block input{}, key{};
		parseBlock(request.message, false, input);
		parseBlock(request.key, false, key);
		const RoundKeys keys = expandKey(key);

		Stage stage(tr, decrypt);
		tr.setPseudocode(decrypt ? decryptPseudocode : encryptPseudocode);
		tr.nodeLegend("frontier", "Byte used in this step");
		tr.nodeLegend("current", "Byte that changed");
		tr.nodeLegend("visited", "Known byte");
		tr.nodeLegend("path", "Result");

		// ---- The block and the key
		stage.title(Stage::Key, "Key");
		stage.title(Stage::Before, decrypt ? "Ciphertext" : "Block");
		stage.show(Stage::Before, input, NodeState::Current);
		tr.step(-1, std::string("Write the 16 bytes of the ") + (decrypt ? "ciphertext" : "block") + " into a grid of 4 by 4, column by column, in hexadecimal. AES always works on 16 bytes at a time.");
		stage.show(Stage::Before, input, NodeState::Visited);
		stage.show(Stage::Key, key, NodeState::Current);
		tr.step(-1, "Write the 16 bytes of the secret key into a grid the same way. Both sides must have this key.");
		stage.show(Stage::Key, key, NodeState::Visited);
		expansionSteps(stage, keys);

		// ---- Rounds
		Block state = input;
		std::vector<std::string> explained;
		const auto finish = [&](const Operation& operation, const Block& after, const std::string& where)
		{
			bool first = true;
			for (const std::string& name : explained) if (name == operation.name) first = false;
			if (first) explained.push_back(operation.name);
			tr.step(operation.line, where + ", " + operation.name + ": " + operation.what + (first ? " " + operation.why : "") + " " + changedText(state, after));
			state = after;
			stage.sliding(false);
			tr.clearPanels();
		};
		const auto begin = [&](const Operation& operation, int round)
		{
			stage.title(Stage::Key, "Round key " + std::to_string(round));
			stage.show(Stage::Key, keys[static_cast<std::size_t>(round)], NodeState::Visited);
			stage.title(Stage::Before, "Before");
			stage.show(Stage::Before, state, NodeState::Frontier);
			stage.title(Stage::After, "After " + operation.name);
			stage.signs("", arrow);
		};
		const auto showAfter = [&](const Block& after)
		{
			for (std::size_t i = 0; i < 16; i++)
			{
				stage.byte(Stage::After, i, after[i]);
				stage.state(Stage::After, i, after[i] != state[i] ? NodeState::Current : NodeState::Visited);
			}
		};
		const auto addRoundKey = [&](int round, int line)
		{
			const Operation operation{ "AddRoundKey", "XOR every byte with the round key.",
				"This is the only step that uses the secret key. Without it, anyone could undo the rest.", line };
			const Block& roundKey = keys[static_cast<std::size_t>(round)];
			const Block after = add(state, roundKey);
			begin(operation, round);
			stage.show(Stage::Key, roundKey, NodeState::Frontier);
			stage.signs(xorSign, "=");
			showAfter(after);
			tr.panel("First byte", { hex(state[0]) + " XOR " + hex(roundKey[0]) + " = " + hex(after[0]) });
			finish(operation, after, "Round " + std::to_string(round));
		};
		const auto subBytes = [&](int round, int line, bool slowly)
		{
			const Operation operation{ decrypt ? "InvSubBytes" : "SubBytes",
				decrypt ? "replace every byte through the inverse S-box." : "replace every byte through the S-box, a fixed table of 256 entries.",
				decrypt ? "It undoes SubBytes exactly." : "This hides the link between the key and the result (confusion), and it is the only step that is not simple XOR arithmetic.", line };
			const Block after = substitute(state, decrypt);
			begin(operation, round);
			const std::string where = "Round " + std::to_string(round);
			if (slowly)
			{
				stage.clear(Stage::After);
				stage.show(Stage::Before, state, NodeState::Visited);
				for (std::size_t i = 0; i < 16; i++)
				{
					if (i) { stage.state(Stage::Before, i - 1, NodeState::Visited); stage.state(Stage::After, i - 1, NodeState::Visited); }
					stage.state(Stage::Before, i, NodeState::Frontier);
					stage.byte(Stage::After, i, after[i]);
					stage.state(Stage::After, i, NodeState::Current);
					tr.step(line, where + ", " + operation.name + ", byte " + std::to_string(i + 1) + " of 16: look up " + hex(state[i]) + " in the table (row "
						+ hex(state[i]).substr(0, 1) + ", column " + hex(state[i]).substr(1) + ") and write " + hex(after[i]) + ".");
				}
				stage.show(Stage::Before, state, NodeState::Frontier);
			}
			showAfter(after);
			tr.panel("First byte", { hex(state[0]) + " " + arrow + " " + hex(after[0]) });
			finish(operation, after, where);
		};
		const auto shift = [&](int round, int line)
		{
			const Operation operation{ decrypt ? "InvShiftRows" : "ShiftRows",
				decrypt ? "move row 2 one place right, row 3 two places and row 4 three places; the top row stays."
					: "move row 2 one place left, row 3 two places and row 4 three places; the top row stays.",
				decrypt ? "It puts every byte back where ShiftRows took it from." : "This spreads each column over all four columns, so the next step can mix them (diffusion).", line };
			const Block after = shiftRows(state, decrypt);
			begin(operation, round);
			for (std::size_t i = 0; i < 16; i++)
			{
				stage.byte(Stage::After, i, after[i]);
				stage.state(Stage::After, i, i % 4 ? NodeState::Current : NodeState::Visited);
			}
			stage.sliding(true);
			std::vector<std::string> rows;
			for (std::size_t row = 1; row < 4; row++)
			{
				std::string from, to;
				for (std::size_t column = 0; column < 4; column++)
				{
					from += (column ? " " : "") + hex(state[column * 4 + row]);
					to += (column ? " " : "") + hex(after[column * 4 + row]);
				}
				rows.push_back("row " + std::to_string(row + 1) + ": " + from + " " + arrow + " " + to);
			}
			tr.panel("Rows", rows);
			finish(operation, after, "Round " + std::to_string(round));
		};
		const auto mix = [&](int round, int line, bool slowly)
		{
			const Operation operation{ decrypt ? "InvMixColumns" : "MixColumns",
				decrypt ? "undo the mix of each column." : "mix the four bytes of each column, so each new byte depends on all four.",
				decrypt ? "It multiplies by the inverse numbers, 0e, 0b, 0d and 09." : "Together with ShiftRows it spreads every byte over the whole block within two rounds.", line };
			const auto& factors = decrypt ? inverseFactors : mixFactors;
			const Block after = mixColumns(state, decrypt);
			begin(operation, round);
			const auto worked = [&](std::size_t column)
			{
				std::string sum;
				for (std::size_t k = 0; k < 4; k++) sum += (k ? " " + xorSign + " " : "") + hex(factors[k]) + "\xC2\xB7" + hex(state[column * 4 + k]);
				return sum + " = " + hex(after[column * 4]);
			};
			const std::string where = "Round " + std::to_string(round);
			const std::string note = "multiplication here is the special kind AES uses, which keeps every result in one byte";
			if (slowly)
			{
				stage.clear(Stage::After);
				stage.show(Stage::Before, state, NodeState::Visited);
				for (std::size_t column = 0; column < 4; column++)
				{
					for (std::size_t row = 0; row < 4; row++)
					{
						if (column) { stage.state(Stage::Before, column * 4 - 4 + row, NodeState::Visited); stage.state(Stage::After, column * 4 - 4 + row, NodeState::Visited); }
						stage.state(Stage::Before, column * 4 + row, NodeState::Frontier);
						stage.byte(Stage::After, column * 4 + row, after[column * 4 + row]);
						stage.state(Stage::After, column * 4 + row, NodeState::Current);
					}
					tr.panel("Top byte of the column", { worked(column), note });
					tr.step(line, where + ", " + operation.name + ", column " + std::to_string(column + 1) + " of 4: combine its four bytes into four new ones.");
				}
				tr.clearPanels();
				stage.show(Stage::Before, state, NodeState::Frontier);
			}
			showAfter(after);
			tr.panel("Top byte of column 1", { worked(0), note });
			finish(operation, after, where);
		};

		if (!decrypt)
		{
			stage.round(0);
			addRoundKey(0, 1);
			for (int round = 1; round <= 10; round++)
			{
				stage.round(round);
				const bool slowly = detail && round == 1;
				subBytes(round, 3, slowly);
				shift(round, 4);
				if (round < 10) mix(round, 5, slowly);
				addRoundKey(round, 6);
			}
		}
		else
		{
			stage.round(10);
			addRoundKey(10, 1);
			for (int round = 9; round >= 0; round--)
			{
				stage.round(round);
				const bool slowly = detail && round == 9;
				shift(round, 3);
				subBytes(round, 4, slowly);
				addRoundKey(round, 5);
				if (round > 0) mix(round, 6, slowly);
			}
		}

		// ---- Result
		const std::string output = hexText(state), plain = readable(state);
		stage.title(Stage::Key, "Key");
		stage.show(Stage::Key, key, NodeState::Visited);
		stage.title(Stage::Before, decrypt ? "Ciphertext" : "Block");
		stage.show(Stage::Before, input, NodeState::Visited);
		stage.title(Stage::After, decrypt ? "Block" : "Ciphertext");
		stage.show(Stage::After, state, NodeState::Path);
		stage.signs("", arrow);
		tr.panel(decrypt ? "Block" : "Ciphertext", { output });
		tr.step(7, decrypt
			? "All rounds are undone. The block is " + output + (plain.empty() ? ". It is not readable text: the key may be wrong, or the block was not text." : ", which reads " + plain + ".")
			: "After ten rounds the ciphertext is " + output + ". Without the key, the only known way in is to try keys, more or less one by one, and there are 2^128 of them.");
		tr.step(-1, "Real messages are longer than one block. Encrypting each block on its own (ECB) would show repeated blocks, so programs use a mode such as GCM, "
			"which also detects changes.", true);
		tr.setSummary((decrypt
			? "AES-128 decrypts the block to " + output + (plain.empty() ? "" : ", which reads " + plain)
			: "AES-128 encrypts the block to " + output) + ". This is a teaching implementation of a single block, not for protecting real data.");
		tr.result("output", output);
		tr.result("text", plain.empty() ? "" : plain.substr(1, plain.size() - 2));
		tr.result("lastRoundKey", hexText(keys[10]));
	}
}
