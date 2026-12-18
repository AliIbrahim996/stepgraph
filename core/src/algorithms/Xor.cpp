//! @copyright 2022-2026 Ali Ibrahim. Licensed under the MIT License (see LICENSE).
//! @author Ali Ibrahim
//!
//! XOR encryption works on UTF-8 bytes. The generated pad is deterministic for teaching, not
//! random enough for real security. Never use this implementation to protect data.

#include <algorithm>
#include <random>

#include "stepgraph/Algorithms.h"

namespace stepgraph
{
	namespace
	{
		std::vector<unsigned char> bytes(const std::string& text)
		{
			std::vector<unsigned char> out;
			for (unsigned char c : text) out.push_back(c);
			return out;
		}

		std::string fromBytes(const std::vector<unsigned char>& values)
		{
			std::string out;
			for (unsigned char value : values) out.push_back(static_cast<char>(value));
			return out;
		}

		std::string bitText(unsigned char value)
		{
			std::string out;
			for (int bit = 7; bit >= 0; bit--) out.push_back((value & (1u << bit)) ? '1' : '0');
			return out;
		}

		std::string hexText(const std::vector<unsigned char>& values)
		{
			static const char digits[] = "0123456789ABCDEF";
			std::string out;
			for (std::size_t i = 0; i < values.size(); i++)
			{
				if (i) out += ' ';
				out += digits[values[i] >> 4];
				out += digits[values[i] & 15];
			}
			return out;
		}

		std::vector<unsigned char> makePad(std::size_t length, int seed)
		{
			std::mt19937 engine(static_cast<std::mt19937::result_type>(seed));
			std::uniform_int_distribution<int> byte(0, 255);
			std::vector<unsigned char> out;
			for (std::size_t i = 0; i < length; i++) out.push_back(static_cast<unsigned char>(byte(engine)));
			return out;
		}

		std::vector<unsigned char> repeatKey(const std::string& key, std::size_t length)
		{
			const std::vector<unsigned char> source = bytes(key);
			std::vector<unsigned char> out;
			for (std::size_t i = 0; i < length; i++) out.push_back(source[i % source.size()]);
			return out;
		}

		struct BitStrip
		{
			Graph graph;
			int bitCount;
			BitStrip(int bits, const std::string& a, const std::string& b, const std::string& c) : bitCount(bits)
			{
				graph.directed = false;
				const int byteCount = (bits + 7) / 8;
				for (int row = 0; row < 3; row++)
				{
					for (int i = 0; i < bits; i++)
					{
						const int byte = i / 8, bit = i % 8;
						graph.addNode("", (byte % 2) * 9 + bit, (byte / 2) * 4 + row);
					}
				}
				const int lines = (byteCount + 1) / 2;
				for (int line = 0; line < lines; line++)
				{
					graph.addNode(a, -1, line * 4);
					graph.addNode(b, -1, line * 4 + 1);
					graph.addNode(c, -1, line * 4 + 2);
				}
			}
			int cell(int row, int bit) const { return row * bitCount + bit; }
		};

		std::vector<unsigned char> xorBytes(const std::vector<unsigned char>& a, const std::vector<unsigned char>& b)
		{
			std::vector<unsigned char> out;
			for (std::size_t i = 0; i < a.size(); i++) out.push_back(a[i] ^ b[i]);
			return out;
		}

		void drawByteLabels(Tracer& tr, const BitStrip& strip, const std::vector<unsigned char>& message,
			const std::vector<unsigned char>& key, const std::vector<unsigned char>& result)
		{
			for (std::size_t i = 0; i < message.size(); i++)
			{
				const std::string m = bitText(message[i]), k = bitText(key[i]), r = bitText(result[i]);
				for (int bit = 0; bit < 8; bit++)
				{
					const int at = static_cast<int>(i * 8) + bit;
					tr.nodeLabel(strip.cell(0, at), std::string(1, m[bit]));
					tr.nodeLabel(strip.cell(1, at), std::string(1, k[bit]));
					tr.nodeLabel(strip.cell(2, at), std::string(1, r[bit]));
				}
			}
		}

		void legend(Tracer& tr)
		{
			tr.nodeLegend("current", "Bit being XORed");
			tr.nodeLegend("visited", "Input bit");
			tr.nodeLegend("path", "Result bit");
		}
	}

	void runXor(const Request& request, Tracer& tr)
	{
		const bool reuse = request.mode == "reuse";
		const bool decrypt = request.mode == "decrypt";
		const std::vector<unsigned char> message = bytes(request.message);
		const std::vector<unsigned char> second = reuse ? bytes(request.message2) : std::vector<unsigned char>{};
		std::vector<unsigned char> key;
		if (reuse || request.pad == "pad") key = makePad(reuse ? std::max(message.size(), second.size()) : message.size(), request.seed);
		else key = repeatKey(request.key, message.size());

		tr.setPseudocode({
			"read the message as UTF-8 bytes",
			"for each byte, write its eight bits",
			"XOR each message bit with the matching key bit",
			"group the result bits into bytes and hex",
			"XOR the result with the same key to decrypt" });
		const std::string keyText = request.pad == "pad" ? "generated pad (seed " + std::to_string(request.seed) + ")" : request.key;
		const std::string title = reuse ? "One-time pad key reuse attack" : (decrypt ? "XOR decryption" : "XOR encryption");
		if (reuse)
		{
			const std::size_t count = std::min(message.size(), second.size());
			std::vector<unsigned char> firstCut(message.begin(), message.begin() + count), secondCut(second.begin(), second.begin() + count);
			std::vector<unsigned char> pad(key.begin(), key.begin() + count);
			const auto c1 = xorBytes(firstCut, pad), c2 = xorBytes(secondCut, pad), leaked = xorBytes(c1, c2);
			const BitStrip strip(static_cast<int>(count * 8), "Cipher 1", "Cipher 2", "XOR leak");
			tr.addView(title, strip.graph, -1, -1, false, "strip");
			legend(tr);
			tr.panel("Encoding", { "UTF-8 bytes" });
			tr.panel("Shared pad", { "seed " + std::to_string(request.seed) + "; reused for both messages" });
			tr.panel("Ciphertext 1 (hex)", { hexText(c1) });
			tr.panel("Ciphertext 2 (hex)", { hexText(c2) });
			tr.panel("Crib guess", { request.crib + " at byte " + std::to_string(request.cribAt) });
			std::string revealed;
			for (std::size_t i = 0; i < request.crib.size() && request.cribAt + i < leaked.size(); i++)
				revealed.push_back(static_cast<char>(leaked[request.cribAt + i] ^ static_cast<unsigned char>(request.crib[i])));
			tr.panel("Other message at that position", { revealed });
			tr.setPseudocode({ "encrypt both messages with the same pad", "XOR the ciphertext bytes: the matching pad bytes cancel",
				"guess a word in the first message", "XOR the guess with the leaked bytes to reveal the other message" });
			tr.step(0, "Both messages use the same pad. XORing their ciphertexts cancels every shared key byte.");
			for (std::size_t i = 0; i < count; i++)
			{
				const std::string b1 = bitText(c1[i]), b2 = bitText(c2[i]), bout = bitText(leaked[i]);
				for (int bit = 0; bit < 8; bit++)
				{
					const int at = static_cast<int>(i * 8) + bit;
					tr.node(strip.cell(0, at), NodeState::Current);
					tr.node(strip.cell(1, at), NodeState::Visited);
					tr.nodeLabel(strip.cell(2, at), std::string(1, bout[bit]));
					tr.node(strip.cell(2, at), NodeState::Current);
					tr.step(1, "Cipher bits " + std::string(1, b1[bit]) + " XOR " + b2[bit] + " = " + bout[bit] + ". The pad bit has vanished.");
				}
			}
			tr.setSummary("Reusing a pad leaks message 1 XOR message 2 (hex " + hexText(leaked) + "). Guessing \"" + request.crib
				+ "\" at byte " + std::to_string(request.cribAt) + " reveals \"" + revealed + "\" from the other message. This is a teaching demonstration, never protection for real data.");
			tr.result("leakHex", hexText(leaked));
			tr.result("revealed", revealed);
			return;
		}

		const auto result = xorBytes(message, key);
		const BitStrip strip(static_cast<int>(message.size() * 8), decrypt ? "Cipher bits" : "Message bits", "Key bits", "Result bits");
		tr.addView(title, strip.graph, -1, -1, false, "strip");
		legend(tr);
		drawByteLabels(tr, strip, message, key, result);
		tr.panel("Encoding", { "UTF-8 bytes" });
		tr.panel("Key", { keyText });
		tr.panel("Result (hex)", { hexText(result) });
		tr.panel(decrypt ? "Plaintext (UTF-8)" : "Ciphertext (hex)", { decrypt ? fromBytes(result) : hexText(result) });
		tr.step(0, (request.pad == "pad" ? "Generate the same pad from seed " + std::to_string(request.seed) : "Repeat the short key")
			+ ". Each text symbol is processed as its UTF-8 bytes, eight bits at a time.");
		for (std::size_t i = 0; i < message.size(); i++)
		{
			for (int bit = 0; bit < 8; bit++)
			{
				const int at = static_cast<int>(i * 8) + bit;
				tr.node(strip.cell(0, at), NodeState::Current);
				tr.node(strip.cell(1, at), NodeState::Current);
				tr.node(strip.cell(2, at), NodeState::Current);
				tr.step(2, "Message bit " + std::string(1, bitText(message[i])[bit]) + " XOR key bit " + bitText(key[i])[bit]
					+ " = " + bitText(result[i])[bit] + ". XOR with the same bit again restores the message bit.");
			}
		}
		const std::string output = decrypt ? fromBytes(result) : hexText(result);
		tr.setSummary(std::string(decrypt ? "Plaintext: \"" : "Ciphertext hex: ") + output + (decrypt ? "\"" : "")
			+ ". This is a teaching implementation, never a way to protect real data.");
		tr.result("output", output);
		tr.result("hex", hexText(result));
		tr.result("key", keyText);
	}
}
