//! @copyright 2022-2026 Ali Ibrahim. Licensed under the MIT License (see LICENSE).
//! @author Ali Ibrahim
//!
//! Classical ciphers: Caesar (encrypt, decrypt, and cracking by letter frequency) and Vigenère.
//! Teaching implementations: these ciphers are broken and must never protect real data.
//!
//! The message is drawn as a "strip" view: rows of cells, one character per cell. Vertex
//! positions are (column, row); a vertex at column -1 is a row heading, drawn as text.

#include <cmath>
#include <cstdio>

#include "../Common.h"
#include "stepgraph/Algorithms.h"

namespace stepgraph
{
	namespace
	{
		const int columns = 20; //!< characters per line of the strip

		//! English letter frequencies in percent, A to Z.
		const double english[26] = { 8.167, 1.492, 2.782, 4.253, 12.702, 2.228, 2.015, 6.094, 6.966, 0.153, 0.772, 4.025,
			2.406, 6.749, 7.507, 1.929, 0.095, 5.987, 6.327, 9.056, 2.758, 0.978, 2.360, 0.150, 1.974, 0.074 };

		bool isUpper(const std::string& c) { return c.size() == 1 && c[0] >= 'A' && c[0] <= 'Z'; }
		bool isLower(const std::string& c) { return c.size() == 1 && c[0] >= 'a' && c[0] <= 'z'; }
		bool isLetter(const std::string& c) { return isUpper(c) || isLower(c); }

		//! 0 for A or a, ... 25 for Z or z.
		int letterIndex(const std::string& c) { return isUpper(c) ? c[0] - 'A' : c[0] - 'a'; }

		//! Shift a letter by `by` places (any integer), keeping its case.
		std::string shiftLetter(const std::string& c, int by)
		{
			const char base = isUpper(c) ? 'A' : 'a';
			const int index = ((letterIndex(c) + by) % 26 + 26) % 26;
			return std::string(1, static_cast<char>(base + index));
		}

		std::string upper(int index) { return std::string(1, static_cast<char>('A' + index)); }

		//! UTF-8 text split into characters (code points), so non-English text stays intact.
		std::vector<std::string> characters(const std::string& text)
		{
			std::vector<std::string> out;
			for (std::size_t i = 0; i < text.size();)
			{
				const unsigned char lead = static_cast<unsigned char>(text[i]);
				std::size_t length = lead < 0x80 ? 1 : (lead >> 5) == 0x6 ? 2 : (lead >> 4) == 0xE ? 3 : (lead >> 3) == 0x1E ? 4 : 1;
				if (i + length > text.size()) length = text.size() - i;
				out.push_back(text.substr(i, length));
				i += length;
			}
			return out;
		}

		std::string quoted(const std::string& c) { return c == " " ? "the space" : "'" + c + "'"; }

		std::string fixed1(double value)
		{
			char buffer[32];
			std::snprintf(buffer, sizeof buffer, "%.1f", value);
			return buffer;
		}

		//! The strip: three rows of cells per line of text, with a heading at column -1.
		struct Strip
		{
			Graph graph;
			int length{ 0 };

			Strip(int characterCount, const std::string& top, const std::string& middle, const std::string& bottom) : length(characterCount)
			{
				graph.directed = false;
				// Cells first, so cell (row r, character i) is vertex r * length + i.
				for (int r = 0; r < 3; r++)
				{
					for (int i = 0; i < length; i++)
					{
						graph.addNode("", i % columns, (i / columns) * 4 + r);
					}
				}
				const int lines = (length + columns - 1) / columns;
				for (int line = 0; line < lines; line++)
				{
					graph.addNode(top, -1, line * 4);
					graph.addNode(middle, -1, line * 4 + 1);
					graph.addNode(bottom, -1, line * 4 + 2);
				}
			}

			int cell(int row, int i) const { return row * length + i; }
		};

		//! Letter counts of the text, A to Z.
		std::vector<int> letterCounts(const std::vector<std::string>& text)
		{
			std::vector<int> counts(26, 0);
			for (const std::string& c : text)
			{
				if (isLetter(c)) counts[letterIndex(c)]++;
			}
			return counts;
		}

		//! Chi-squared distance between the counts and English: lower means more English-like.
		double chiSquared(const std::vector<int>& counts)
		{
			int total = 0;
			for (int count : counts) total += count;
			double score = 0;
			for (int i = 0; i < 26; i++)
			{
				const double expected = total * english[i] / 100.0;
				score += (counts[i] - expected) * (counts[i] - expected) / expected;
			}
			return score;
		}

		std::string join(const std::vector<std::string>& parts)
		{
			std::string out;
			for (const std::string& part : parts) out += part;
			return out;
		}

		//! Encrypt or decrypt letter by letter. `shiftOf(j)` is the shift for the j-th letter, and
		//! `keyText(j)` what the middle row shows for it.
		template <typename ShiftOf, typename KeyText>
		std::string transform(Tracer& tr, const Strip& strip, const std::vector<std::string>& text, bool decrypt,
			ShiftOf shiftOf, KeyText keyText, int letterLine, int copyLine, const std::string& outName)
		{
			std::vector<std::string> out;
			int j = 0;
			for (int i = 0; i < strip.length; i++)
			{
				if (i)
				{
					tr.node(strip.cell(0, i - 1), NodeState::Visited);
					tr.node(strip.cell(1, i - 1), NodeState::Visited);
					tr.node(strip.cell(2, i - 1), NodeState::Path);
				}
				const std::string& c = text[i];
				tr.node(strip.cell(0, i), NodeState::Current);
				if (!isLetter(c))
				{
					out.push_back(c);
					tr.nodeLabel(strip.cell(2, i), c);
					tr.node(strip.cell(2, i), NodeState::Current);
					tr.panel(outName, { join(out) });
					tr.step(copyLine, quoted(c) + " is not an English letter, so it is copied unchanged.");
					continue;
				}
				const int by = shiftOf(j);
				const std::string result = shiftLetter(c, decrypt ? -by : by);
				out.push_back(result);
				tr.node(strip.cell(1, i), NodeState::Current);
				tr.nodeLabel(strip.cell(2, i), result);
				tr.node(strip.cell(2, i), NodeState::Current);
				tr.panel(outName, { join(out) });
				const int from = letterIndex(c), to = letterIndex(result);
				tr.step(letterLine, c + " is letter " + std::to_string(from) + " (A = 0). " + keyText(j) + (decrypt ? " back" : " forward")
					+ " by " + std::to_string(by) + ": (" + std::to_string(from) + (decrypt ? " \xE2\x88\x92 " : " + ") + std::to_string(by)
					+ ") mod 26 = " + std::to_string(to) + ", which is " + result + ".");
				j++;
			}
			if (strip.length)
			{
				tr.node(strip.cell(0, strip.length - 1), NodeState::Visited);
				tr.node(strip.cell(1, strip.length - 1), NodeState::Visited);
				tr.node(strip.cell(2, strip.length - 1), NodeState::Path);
			}
			return join(out);
		}

		void legend(Tracer& tr)
		{
			tr.nodeLegend("current", "Character being worked on");
			tr.nodeLegend("visited", "Done");
			tr.nodeLegend("path", "Result");
		}

		void crackCaesar(const Request& request, Tracer& tr, const std::vector<std::string>& text)
		{
			tr.setPseudocode({
				"count each letter of the ciphertext",
				"for each shift k from 0 to 25:",
				"  guess \xE2\x86\x90 every letter moved back by k",
				"  score \xE2\x86\x90 \xCF\x87\xC2\xB2 of the guess's letter counts against English",
				"  keep the k with the lowest score",
				"the guess with the lowest score is the plaintext" });
			const int n = static_cast<int>(text.size());
			Strip strip(n, "Cipher", "Shift", "Guess");
			tr.addView("Cracking a Caesar cipher", strip.graph, -1, -1, false, "strip");
			tr.nodeLegend("current", "Letters being counted or tried");
			tr.nodeLegend("visited", "Ciphertext");
			tr.nodeLegend("path", "Best guess so far");
			for (int i = 0; i < n; i++) tr.nodeLabel(strip.cell(0, i), text[i]);

			const std::vector<int> counts = letterCounts(text);
			int total = 0, top = 0;
			for (int i = 0; i < 26; i++)
			{
				total += counts[i];
				if (counts[i] > counts[top]) top = i;
			}
			std::vector<std::string> countList;
			for (int pass = 0; pass < 6; pass++)
			{
				int best = -1;
				for (int i = 0; i < 26; i++)
				{
					bool listed = false;
					for (const std::string& entry : countList) listed = listed || entry[0] == 'A' + i;
					if (!listed && counts[i] && (best < 0 || counts[i] > counts[best])) best = i;
				}
				if (best < 0) break;
				countList.push_back(upper(best) + ": " + std::to_string(counts[best]) + " (" + fixed1(100.0 * counts[best] / total) + "%)");
			}
			for (int i = 0; i < n; i++)
			{
				if (isLetter(text[i])) tr.node(strip.cell(0, i), NodeState::Current);
			}
			tr.panel("Most common letters", countList);
			tr.panel("English", { "E 12.7%, T 9.1%, A 8.2%, O 7.5%, I 7.0%, N 6.7%" });
			tr.step(0, "Count the letters: " + std::to_string(total) + " in all, and " + upper(top) + " is the most common. In English "
				"E is the most common letter, so a guess is that " + upper(top) + " stands for E, a shift of "
				+ std::to_string(((top - 4) % 26 + 26) % 26) + ". Instead of trusting one letter, score every shift.");
			for (int i = 0; i < n; i++) tr.node(strip.cell(0, i), NodeState::Visited);

			int bestShift = 0;
			double bestScore = 0;
			std::vector<std::string> scores;
			for (int k = 0; k < 26; k++)
			{
				std::vector<std::string> guess;
				for (const std::string& c : text) guess.push_back(isLetter(c) ? shiftLetter(c, -k) : c);
				const double score = chiSquared(letterCounts(guess));
				const bool better = k == 0 || score < bestScore;
				if (better)
				{
					bestShift = k;
					bestScore = score;
				}
				for (int i = 0; i < n; i++)
				{
					tr.nodeLabel(strip.cell(1, i), isLetter(text[i]) ? "\xE2\x88\x92" + std::to_string(k) : "");
					tr.node(strip.cell(1, i), NodeState::Current);
					tr.nodeLabel(strip.cell(2, i), guess[i]);
					tr.node(strip.cell(2, i), better ? NodeState::Path : NodeState::Current);
				}
				scores.push_back("k = " + std::to_string(k) + ": " + fixed1(score) + (better ? " (best so far)" : ""));
				tr.panel("Scores (lower is more English)", scores);
				tr.panel("Best shift", { std::to_string(bestShift) + " (score " + fixed1(bestScore) + ")" });
				tr.step(better ? 4 : 3, "Shift back by " + std::to_string(k) + ": \"" + join(guess) + "\" scores " + fixed1(score)
					+ (better ? ", the most English-like so far." : ", worse than shift " + std::to_string(bestShift) + "."));
			}

			std::vector<std::string> plain;
			for (const std::string& c : text) plain.push_back(isLetter(c) ? shiftLetter(c, -bestShift) : c);
			for (int i = 0; i < n; i++)
			{
				tr.nodeLabel(strip.cell(1, i), isLetter(text[i]) ? "\xE2\x88\x92" + std::to_string(bestShift) : "");
				tr.node(strip.cell(1, i), NodeState::Visited);
				tr.nodeLabel(strip.cell(2, i), plain[i]);
				tr.node(strip.cell(2, i), NodeState::Path);
			}
			const std::string result = join(plain);
			tr.panel("Plaintext", { result });
			tr.step(5, "Shift " + std::to_string(bestShift) + " fits English best: \"" + result + "\". With only 25 keys to try, "
				"a Caesar cipher falls to anyone who can count letters.", true);
			tr.setSummary("Cracked: the shift is " + std::to_string(bestShift) + ", and the message reads \"" + result
				+ "\". Letter frequencies give it away, which is why the Caesar cipher offers no real secrecy.");
			tr.result("shift", std::to_string(bestShift));
			tr.result("output", result);
			(void)request;
		}
	}

	void runCaesar(const Request& request, Tracer& tr)
	{
		const std::vector<std::string> text = characters(request.message);
		if (request.mode == "crack")
		{
			crackCaesar(request, tr, text);
			return;
		}
		const bool decrypt = request.mode == "decrypt";
		const int shift = request.shift;
		const std::string sign = decrypt ? "\xE2\x88\x92" : "+";
		tr.setPseudocode({
			"for each character c of the message:",
			"  if c is not a letter: copy c",
			decrypt ? "  else: output the letter (c \xE2\x88\x92 shift) mod 26" : "  else: output the letter (c + shift) mod 26",
			decrypt ? "the output is the plaintext" : "the output is the ciphertext" });
		const int n = static_cast<int>(text.size());
		Strip strip(n, decrypt ? "Cipher" : "Plain", "Shift", decrypt ? "Plain" : "Cipher");
		tr.addView(decrypt ? "Caesar decryption" : "Caesar encryption", strip.graph, -1, -1, false, "strip");
		legend(tr);
		for (int i = 0; i < n; i++)
		{
			tr.nodeLabel(strip.cell(0, i), text[i]);
			if (isLetter(text[i])) tr.nodeLabel(strip.cell(1, i), sign + std::to_string(shift));
		}
		const std::string outName = decrypt ? "Plaintext" : "Ciphertext";
		tr.panel(outName, { "" });
		tr.step(0, std::string(decrypt ? "Decrypt" : "Encrypt") + " with shift " + std::to_string(shift) + ": every letter moves "
			+ std::to_string(shift) + " places " + (decrypt ? "back" : "along") + " the alphabet, wrapping from "
			+ (decrypt ? "A back to Z" : "Z round to A") + ". Everything else is kept as it is.");
		const std::string result = transform(tr, strip, text, decrypt, [shift](int) { return shift; },
			[](int) { return std::string("Move it"); }, 2, 1, outName);
		tr.step(3, std::string(decrypt ? "Decrypted" : "Encrypted") + ": \"" + result + "\". Anyone who guesses the shift, one of only 25, "
			"can undo it.", true);
		tr.setSummary(std::string(decrypt ? "Plaintext" : "Ciphertext") + ": \"" + result + "\" (shift " + std::to_string(shift) + ").");
		tr.result("output", result);
	}

	void runVigenere(const Request& request, Tracer& tr)
	{
		const std::vector<std::string> text = characters(request.message);
		const bool decrypt = request.mode == "decrypt";
		std::vector<int> key;
		for (const std::string& c : characters(request.key))
		{
			if (isLetter(c)) key.push_back(letterIndex(c));
		}
		std::string keyWord;
		for (int k : key) keyWord += upper(k);
		tr.setPseudocode({
			"j \xE2\x86\x90 0 (position in the key)",
			"for each character c of the message:",
			"  if c is not a letter: copy c",
			"  k \xE2\x86\x90 the key letter key[j mod key length] as a shift (A = 0, B = 1, \xE2\x80\xA6)",
			decrypt ? "  output the letter (c \xE2\x88\x92 k) mod 26; j \xE2\x86\x90 j + 1" : "  output the letter (c + k) mod 26; j \xE2\x86\x90 j + 1",
			decrypt ? "the output is the plaintext" : "the output is the ciphertext" });
		const int n = static_cast<int>(text.size());
		Strip strip(n, decrypt ? "Cipher" : "Plain", "Key", decrypt ? "Plain" : "Cipher");
		tr.addView(decrypt ? "Vigen\xC3\xA8re decryption" : "Vigen\xC3\xA8re encryption", strip.graph, -1, -1, false, "strip");
		legend(tr);
		int j = 0;
		for (int i = 0; i < n; i++)
		{
			tr.nodeLabel(strip.cell(0, i), text[i]);
			if (isLetter(text[i])) tr.nodeLabel(strip.cell(1, i), upper(key[j++ % key.size()]));
		}
		const std::string outName = decrypt ? "Plaintext" : "Ciphertext";
		tr.panel("Key", { keyWord });
		tr.panel(outName, { "" });
		tr.step(0, "Write the key " + keyWord + " under the letters, repeating it as often as needed. Each key letter is its own Caesar "
			"shift (A = 0, B = 1, \xE2\x80\xA6), so the same letter can come out differently each time.");
		const auto shiftOf = [&key](int jj) { return key[jj % key.size()]; };
		const auto keyText = [&key](int jj) { return "The key letter is " + upper(key[jj % key.size()]) + ", so move it"; };
		const std::string result = transform(tr, strip, text, decrypt, shiftOf, keyText, 4, 2, outName);
		tr.step(5, std::string(decrypt ? "Decrypted" : "Encrypted") + ": \"" + result + "\". Letter counting no longer works directly, "
			"but once the key length is known (Kasiski test), each position is a Caesar cipher and falls the same way.", true);
		tr.setSummary(std::string(decrypt ? "Plaintext" : "Ciphertext") + ": \"" + result + "\" (key " + keyWord + ").");
		tr.result("output", result);
		tr.result("key", keyWord);
	}

	std::size_t characterCount(const std::string& text) { return characters(text).size(); }

	bool hasEnglishLetter(const std::string& text)
	{
		for (const std::string& c : characters(text))
		{
			if (isLetter(c)) return true;
		}
		return false;
	}
}
