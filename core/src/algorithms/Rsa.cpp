//! @copyright 2022-2026 Ali Ibrahim. Licensed under the MIT License (see LICENSE).
//! @author Ali Ibrahim
//!
//! RSA with small primes, step by step: key generation, d from the extended Euclidean
//! algorithm, and square-and-multiply for encryption and decryption. A teaching
//! implementation: real RSA uses primes hundreds of digits long and padding such as OAEP.

#include <cstdint>
#include <string>
#include <vector>

#include "stepgraph/Algorithms.h"
#include "stepgraph/NumberTheory.h"

namespace stepgraph
{
	namespace
	{
		// UTF-8 for the symbols in the equations.
		const std::string phi = "\xCF\x86";             // φ
		const std::string times = " \xC3\x97 ";         // ×
		const std::string minus = " \xE2\x88\x92 ";     // −
		const std::string inverse = "\xE2\x81\xBB\xC2\xB9"; // ⁻¹
		const std::string squared = "\xC2\xB2";         // ²
		const std::string root = "\xE2\x88\x9A";        // √
		const std::string arrow = " \xE2\x86\x92 ";     // →

		const std::uint64_t maxPrime = 46340;           // p, q at most this, so n < 2^31
		const std::size_t maxLetters = 8;               // word mode

		//! The rows of the number view, top to bottom.
		enum Row { P, Q, N, Phi, E, D, M, C, Back, RowCount };

		std::string text(std::int64_t value) { return std::to_string(value); }
		std::string signedText(std::int64_t value) { return value < 0 ? "\xE2\x88\x92" + std::to_string(-value) : std::to_string(value); }

		std::string trim(const std::string& value)
		{
			const auto first = value.find_first_not_of(" \t");
			if (first == std::string::npos) return "";
			return value.substr(first, value.find_last_not_of(" \t") - first + 1);
		}

		//! A whole number of at most `digits` digits, or false.
		bool parseNumber(const std::string& raw, std::size_t digits, std::uint64_t& out)
		{
			const std::string value = trim(raw);
			if (value.empty() || value.size() > digits) return false;
			out = 0;
			for (char c : value)
			{
				if (c < '0' || c > '9') return false;
				out = out * 10 + static_cast<std::uint64_t>(c - '0');
			}
			return true;
		}

		//! Split UTF-8 into code points with their text. Returns false on broken UTF-8.
		bool codePoints(const std::string& value, std::vector<std::uint32_t>& points, std::vector<std::string>& letters)
		{
			for (std::size_t i = 0; i < value.size();)
			{
				const unsigned char lead = static_cast<unsigned char>(value[i]);
				std::size_t length = lead < 0x80 ? 1 : (lead >> 5) == 0x6 ? 2 : (lead >> 4) == 0xE ? 3 : (lead >> 3) == 0x1E ? 4 : 0;
				if (length == 0 || i + length > value.size()) return false;
				std::uint32_t point = length == 1 ? lead : lead & (0xFF >> (length + 1));
				for (std::size_t k = 1; k < length; k++)
				{
					const unsigned char next = static_cast<unsigned char>(value[i + k]);
					if ((next & 0xC0) != 0x80) return false;
					point = (point << 6) | (next & 0x3F);
				}
				points.push_back(point);
				letters.push_back(value.substr(i, length));
				i += length;
			}
			return true;
		}

		//! The numbers a run works with, once the request is known to be valid.
		struct Keys
		{
			std::uint64_t p{ 0 }, q{ 0 }, n{ 0 }, phi{ 0 }, e{ 0 }, d{ 0 };
		};

		//! The e to use: the chosen one, or the first of 65537, 3, 5, 17, 257 that fits.
		std::uint64_t pickExponent(const std::string& choice, std::uint64_t phiValue)
		{
			if (choice != "auto")
			{
				std::uint64_t e = 0;
				return parseNumber(choice, 6, e) ? e : 0;
			}
			for (std::uint64_t e : { 65537ull, 3ull, 5ull, 17ull, 257ull })
			{
				if (e < phiValue && extendedGcd(static_cast<std::int64_t>(e), static_cast<std::int64_t>(phiValue)).gcd == 1) return e;
			}
			return 0;
		}

		//! "10001" for 17.
		std::string bits(std::uint64_t value)
		{
			std::string out;
			for (; value; value >>= 1) out.insert(out.begin(), static_cast<char>('0' + (value & 1)));
			return out.empty() ? "0" : out;
		}

		//! The smallest factor of n from 2 up, or 0 when n is prime (n >= 2).
		std::uint64_t smallestFactor(std::uint64_t n)
		{
			for (std::uint64_t d = 2; d * d <= n; d++)
			{
				if (n % d == 0) return d;
			}
			return 0;
		}

		//! Square-and-multiply, one step per bit of the exponent, filling the row `into`.
		std::uint64_t squareAndMultiply(Tracer& tr, std::uint64_t base, std::uint64_t exponent, std::uint64_t n,
			Row from, Row exponentRow, Row into, const std::string& name, int line)
		{
			const std::string pattern = bits(exponent);
			std::uint64_t result = 1;
			std::vector<std::string> work;
			tr.node(from, NodeState::Frontier);
			tr.node(exponentRow, NodeState::Frontier);
			tr.node(N, NodeState::Frontier);
			for (std::size_t i = 0; i < pattern.size(); i++)
			{
				const std::uint64_t before = result;
				result = result * result % n;
				std::string line1 = text(before) + squared + " mod " + text(n) + " = " + text(result);
				std::string message = "Bit " + std::to_string(i + 1) + " of " + std::to_string(pattern.size()) + " is " + pattern[i]
					+ ". Square: " + line1 + ".";
				if (pattern[i] == '1')
				{
					const std::uint64_t squaredValue = result;
					result = result * base % n;
					line1 += ", " + text(squaredValue) + times + text(base) + " mod " + text(n) + " = " + text(result);
					message += " The bit is 1, so also multiply by " + text(base) + ": " + text(squaredValue) + times + text(base)
						+ " mod " + text(n) + " = " + text(result) + ".";
				}
				else
				{
					message += " The bit is 0, so there is nothing to multiply.";
				}
				work.push_back("bit " + std::string(1, pattern[i]) + ": " + line1);
				tr.panel("Square and multiply", work);
				tr.nodeLabel(into, name + " = " + text(result) + " \xC2\xB7 (after " + std::to_string(i + 1) + " of " + std::to_string(pattern.size()) + " bits)");
				tr.node(into, NodeState::Current);
				tr.step(line, message);
			}
			tr.node(from, NodeState::Visited);
			tr.node(exponentRow, NodeState::Visited);
			tr.node(N, NodeState::Visited);
			return result;
		}

		const std::vector<std::string> pseudocode{
			"pick two different primes p and q",
			"n \xE2\x86\x90 p \xC3\x97 q",
			"\xCF\x86(n) \xE2\x86\x90 (p \xE2\x88\x92 1)(q \xE2\x88\x92 1)",
			"pick e with gcd(e, \xCF\x86(n)) = 1",
			"d \xE2\x86\x90 e\xE2\x81\xBB\xC2\xB9 mod \xCF\x86(n) by the extended Euclidean algorithm",
			"c \xE2\x86\x90 m^e mod n by square and multiply",
			"m \xE2\x86\x90 c^d mod n by square and multiply",
		};
	}

	std::string rsaProblem(const Request& request)
	{
		if (request.mode != "number" && request.mode != "word") return "Choose to encrypt a number or a word.";
		std::uint64_t p = 0, q = 0;
		if (!parseNumber(request.rsaP, 5, p)) return "Type p as a whole number from 2 to " + text(maxPrime) + ".";
		if (!parseNumber(request.rsaQ, 5, q)) return "Type q as a whole number from 2 to " + text(maxPrime) + ".";
		if (p < 2 || p > maxPrime || q < 2 || q > maxPrime) return "Keep p and q from 2 to " + text(maxPrime) + ", so n stays below 2^31.";
		if (!isPrime(p)) return "p = " + text(p) + " is not prime: it is divisible by " + text(smallestFactor(p)) + ".";
		if (!isPrime(q)) return "q = " + text(q) + " is not prime: it is divisible by " + text(smallestFactor(q)) + ".";
		if (p == q) return "p and q must be different primes: with p = q, n is a square and easy to factor.";
		const std::uint64_t n = p * q, phiValue = (p - 1) * (q - 1);
		const std::uint64_t e = pickExponent(request.exponent, phiValue);
		if (request.exponent == "auto" && e == 0) return "These primes are too small to find an e. Pick bigger primes, such as 61 and 53.";
		if (e < 2) return "Choose e from the list.";
		if (e >= phiValue) return "e = " + text(e) + " must be smaller than " + phi + "(n) = " + text(phiValue) + ". Pick bigger primes or a smaller e.";
		const std::int64_t common = extendedGcd(static_cast<std::int64_t>(e), static_cast<std::int64_t>(phiValue)).gcd;
		if (common != 1) return "e = " + text(e) + " shares the factor " + text(common) + " with " + phi + "(n) = " + text(phiValue)
			+ ", so it has no inverse. Choose another e.";
		if (request.mode == "number")
		{
			std::uint64_t m = 0;
			if (!parseNumber(request.message, 10, m)) return "Type the message as a whole number, such as 65.";
			if (m >= n) return "The message must be smaller than n = " + text(n) + ". Pick bigger primes or a smaller number.";
		}
		else
		{
			std::vector<std::uint32_t> points;
			std::vector<std::string> letters;
			if (request.message.empty()) return "Type a short word first.";
			if (!codePoints(request.message, points, letters)) return "The word is not valid text.";
			if (points.size() > maxLetters) return "Use a word of at most " + std::to_string(maxLetters) + " characters.";
			for (std::size_t i = 0; i < points.size(); i++)
			{
				if (points[i] < 0x20 || points[i] == 0x7f) return "The word cannot contain control characters.";
				if (points[i] >= n) return "\"" + letters[i] + "\" has the code " + text(points[i]) + ", which is not smaller than n = "
					+ text(n) + ". Pick bigger primes.";
			}
		}
		return "";
	}

	void runRsa(const Request& request, Tracer& tr)
	{
		Keys k;
		parseNumber(request.rsaP, 5, k.p);
		parseNumber(request.rsaQ, 5, k.q);
		k.n = k.p * k.q;
		k.phi = (k.p - 1) * (k.q - 1);
		k.e = pickExponent(request.exponent, k.phi);
		const bool word = request.mode == "word";

		Graph view;
		view.directed = false;
		const std::vector<std::string> names{ "p", "q", "n", phi + "(n)", "e", "d", word ? "m (codes)" : "m", word ? "c (codes)" : "c", "decrypted" };
		for (int row = 0; row < RowCount; row++) view.addNode(names[row], 0, row);
		tr.addView("RSA keys and messages", view, -1, -1, false, "numbers");
		tr.setPseudocode(pseudocode);
		tr.nodeLegend("frontier", "Value used in this step");
		tr.nodeLegend("current", "Value being worked out");
		tr.nodeLegend("visited", "Known value");
		tr.nodeLegend("path", "Result");
		tr.nodeLegend("cycle", "Leaks a pattern");
		for (int row = 0; row < RowCount; row++) tr.nodeLabel(row, "?");

		// ---- Keys
		const auto primeStep = [&](Row row, const std::string& name, std::uint64_t value)
		{
			std::uint64_t limit = 1;
			while ((limit + 1) * (limit + 1) <= value) limit++;
			tr.nodeLabel(row, name + " = " + text(value) + " \xC2\xB7 prime");
			tr.node(row, NodeState::Current);
			tr.step(0, name + " = " + text(value) + " is prime: no whole number from 2 up to " + root + text(value)
				+ " (about " + text(limit) + ") divides it.");
			tr.node(row, NodeState::Visited);
		};
		primeStep(P, "p", k.p);
		primeStep(Q, "q", k.q);

		tr.node(P, NodeState::Frontier);
		tr.node(Q, NodeState::Frontier);
		tr.nodeLabel(N, "n = p" + times + "q = " + text(k.p) + times + text(k.q) + " = " + text(k.n));
		tr.node(N, NodeState::Current);
		tr.step(1, "Multiply the primes: n = " + text(k.p) + times + text(k.q) + " = " + text(k.n)
			+ ". n is public. Anyone who could split it back into p and q could find the private key.");
		tr.node(N, NodeState::Visited);

		tr.nodeLabel(Phi, phi + "(n) = (p" + minus + "1)(q" + minus + "1) = " + text(k.p - 1) + times + text(k.q - 1) + " = " + text(k.phi));
		tr.node(Phi, NodeState::Current);
		tr.step(2, phi + "(n) = (" + text(k.p) + minus + "1)" + times + "(" + text(k.q) + minus + "1) = " + text(k.phi)
			+ ": how many numbers below n share no factor with it. Only someone who knows p and q can work this out quickly.");
		tr.node(P, NodeState::Visited);
		tr.node(Q, NodeState::Visited);
		tr.node(Phi, NodeState::Visited);

		tr.node(Phi, NodeState::Frontier);
		tr.nodeLabel(E, "e = " + text(k.e) + " \xC2\xB7 gcd(e, " + phi + "(n)) = 1");
		tr.node(E, NodeState::Current);
		tr.step(3, std::string(request.exponent == "auto"
			? (k.e == 65537 ? "Use the usual public exponent e = 65537. " : "65537 is too big for this " + phi + "(n), so take the first small choice that works: e = " + text(k.e) + ". ")
			: "Use the chosen e = " + text(k.e) + ". ")
			+ "It shares no factor with " + phi + "(n) = " + text(k.phi) + " (their gcd is 1), so it can be undone. The public key is (n, e) = ("
			+ text(k.n) + ", " + text(k.e) + ").");
		tr.node(E, NodeState::Visited);

		// ---- d by the extended Euclidean algorithm, one division per step.
		tr.node(E, NodeState::Frontier);
		tr.node(Phi, NodeState::Frontier);
		std::int64_t oldR = static_cast<std::int64_t>(k.phi), r = static_cast<std::int64_t>(k.e), oldT = 0, t = 1;
		std::vector<std::string> work{ "track t, with e \xC3\x97 t \xE2\x89\xA1 r (mod " + phi + "(n))", "r = " + text(oldR) + ", t = 0",
			"r = " + text(r) + ", t = 1" };
		tr.panel("Extended Euclid", work);
		tr.nodeLabel(D, "d = ? \xC2\xB7 start: " + text(oldR) + " and " + text(r));
		tr.node(D, NodeState::Current);
		tr.step(4, "Now find d, the number that undoes e: e" + times + "d must leave remainder 1 when divided by " + phi + "(n). "
			"The extended Euclidean algorithm divides " + text(oldR) + " by " + text(r) + ", then keeps dividing by the remainder. "
			"Alongside each remainder r it tracks a t with e" + times + "t leaving remainder r.");
		while (r != 0)
		{
			const std::int64_t q = oldR / r;
			const std::int64_t nextR = oldR - q * r, nextT = oldT - q * t;
			work.push_back(text(oldR) + " = " + text(q) + times + text(r) + " + " + text(nextR) + ", t = " + signedText(oldT) + minus
				+ text(q) + times + "(" + signedText(t) + ") = " + signedText(nextT));
			tr.panel("Extended Euclid", work);
			tr.nodeLabel(D, "d = ? \xC2\xB7 " + text(oldR) + " = " + text(q) + times + text(r) + " + " + text(nextR));
			std::string message = text(oldR) + " = " + text(q) + times + text(r) + " + " + text(nextR) + ". ";
			if (nextR == 1) message += "The remainder is 1: e" + times + "(" + signedText(nextT) + ")" + " leaves remainder 1, so t = " + signedText(nextT) + " undoes e.";
			else if (nextR == 0) message += "The remainder is 0, so the division stops; the last remainder that was not 0 is 1 (the gcd).";
			else message += "Remainder " + text(nextR) + ", with t = " + signedText(nextT) + ".";
			tr.step(4, message);
			oldR = r; r = nextR; oldT = t; t = nextT;
		}
		const std::int64_t phiSigned = static_cast<std::int64_t>(k.phi);
		k.d = static_cast<std::uint64_t>(((oldT % phiSigned) + phiSigned) % phiSigned);
		tr.nodeLabel(D, "d = e" + inverse + " mod " + phi + "(n) = " + text(k.d));
		tr.node(D, NodeState::Path);
		tr.node(E, NodeState::Visited);
		tr.node(Phi, NodeState::Visited);
		tr.clearPanels();
		tr.panel("Keys", { "public key (n, e) = (" + text(k.n) + ", " + text(k.e) + ")", "private key d = " + text(k.d) });
		tr.step(4, std::string(oldT < 0 ? "t = " + signedText(oldT) + " is negative, so add " + phi + "(n): d = " + signedText(oldT) + " + " + text(k.phi)
			+ " = " + text(k.d) + ". " : "So d = " + text(k.d) + ". ")
			+ "Check: " + text(k.e) + times + text(k.d) + " mod " + text(k.phi) + " = " + text(k.e * k.d % k.phi)
			+ ". The private key is d = " + text(k.d) + "; p, q and " + phi + "(n) can now be thrown away.");
		tr.node(D, NodeState::Visited);

		// ---- Encrypt and decrypt
		if (!word)
		{
			std::uint64_t m = 0;
			parseNumber(request.message, 10, m);
			tr.nodeLabel(M, "m = " + text(m));
			tr.node(M, NodeState::Current);
			tr.step(5, "The message is the number m = " + text(m) + ", smaller than n. To encrypt, compute m^e mod n = " + text(m) + "^"
				+ text(k.e) + " mod " + text(k.n) + ". Square and multiply reads e in binary, " + bits(k.e) + ", one bit at a time.");
			tr.node(M, NodeState::Visited);
			const std::uint64_t c = squareAndMultiply(tr, m, k.e, k.n, M, E, C, "c", 5);
			tr.nodeLabel(C, "c = m^e mod n = " + text(c));
			tr.node(C, NodeState::Path);
			tr.step(5, "The ciphertext is c = " + text(c) + ". Anyone can make it with the public key; only d undoes it.");
			tr.node(C, NodeState::Visited);

			tr.nodeLabel(Back, "?");
			tr.node(Back, NodeState::Current);
			tr.step(6, "To decrypt, compute c^d mod n = " + text(c) + "^" + text(k.d) + " mod " + text(k.n) + ". d in binary is "
				+ bits(k.d) + ": " + std::to_string(bits(k.d).size()) + " bits, so " + std::to_string(bits(k.d).size()) + " rounds.");
			const std::uint64_t back = squareAndMultiply(tr, c, k.d, k.n, C, D, Back, "m", 6);
			tr.nodeLabel(Back, "c^d mod n = " + text(back) + (back == m ? " = m" : ""));
			tr.node(Back, NodeState::Path);
			tr.node(M, NodeState::Path);
			tr.step(6, "Decrypted: " + text(back) + ", the original message. It works because e" + times + "d leaves remainder 1 when divided by "
				+ phi + "(n), so (m^e)^d mod n = m.", true);
			tr.setSummary("With p = " + text(k.p) + " and q = " + text(k.q) + ": n = " + text(k.n) + ", " + phi + "(n) = " + text(k.phi)
				+ ", e = " + text(k.e) + ", d = " + text(k.d) + ". The message " + text(m) + " encrypts to " + text(c) + " and decrypts back to "
				+ text(back) + ". This is a teaching implementation with tiny numbers, not for protecting real data.");
			tr.result("c", text(c));
			tr.result("decrypted", text(back));
		}
		else
		{
			std::vector<std::uint32_t> points;
			std::vector<std::string> letters;
			codePoints(request.message, points, letters);
			std::string codes, cipher, plain;
			for (std::size_t i = 0; i < points.size(); i++) codes += (i ? " " : "") + text(points[i]);
			tr.nodeLabel(M, codes);
			tr.node(M, NodeState::Current);
			tr.step(5, "Each character of \"" + request.message + "\" becomes its code number: " + codes
				+ ". Every code is smaller than n, so each can be encrypted on its own.");
			tr.node(M, NodeState::Visited);
			std::vector<std::uint64_t> sealed;
			std::vector<std::string> work;
			tr.node(E, NodeState::Frontier);
			tr.node(N, NodeState::Frontier);
			for (std::size_t i = 0; i < points.size(); i++)
			{
				const std::uint64_t c = modPow(points[i], k.e, k.n);
				sealed.push_back(c);
				cipher += (i ? " " : "") + text(c);
				work.push_back(letters[i] + ": " + text(points[i]) + "^" + text(k.e) + " mod " + text(k.n) + " = " + text(c));
				tr.panel("Letter by letter", work);
				tr.nodeLabel(C, cipher);
				tr.node(C, NodeState::Current);
				tr.step(5, "\"" + letters[i] + "\" (" + text(points[i]) + "): " + text(points[i]) + "^" + text(k.e) + " mod " + text(k.n) + " = " + text(c) + ".");
			}
			tr.node(E, NodeState::Visited);
			// The first character that appears twice, if any.
			std::size_t repeated = points.size();
			for (std::size_t i = 0; i < points.size() && repeated == points.size(); i++)
			{
				for (std::size_t j = i + 1; j < points.size(); j++)
				{
					if (points[i] == points[j]) { repeated = i; break; }
				}
			}
			tr.node(C, NodeState::Cycle);
			tr.step(5, repeated == points.size()
				? "Every character here is different, but the weakness is still there: the same character always gives the same ciphertext, "
				  "so an eavesdropper can count repeats or guess and check letters. Real RSA adds random padding (OAEP) first."
				: "The weakness: both \"" + letters[repeated] + "\" characters give the same ciphertext " + text(sealed[repeated])
				  + ", so an eavesdropper sees the pattern without any key. Real RSA adds random padding (OAEP) so the same text never encrypts the same way twice.");
			tr.node(C, NodeState::Visited);
			tr.node(D, NodeState::Frontier);
			for (std::size_t i = 0; i < sealed.size(); i++)
			{
				const std::uint64_t back = modPow(sealed[i], k.d, k.n);
				plain += letters[i];
				tr.nodeLabel(Back, plain);
				tr.node(Back, NodeState::Current);
				tr.step(6, text(sealed[i]) + "^" + text(k.d) + " mod " + text(k.n) + " = " + text(back) + ", the code of \"" + letters[i] + "\".");
			}
			tr.node(D, NodeState::Visited);
			tr.node(N, NodeState::Visited);
			tr.node(Back, NodeState::Path);
			tr.step(6, "Decrypted with the private key: \"" + plain + "\", the original word.", true);
			tr.setSummary("With n = " + text(k.n) + ", e = " + text(k.e) + " and d = " + text(k.d) + ", \"" + request.message + "\" encrypts to "
				+ cipher + " and decrypts back. Encrypting letter by letter leaks patterns: equal letters give equal ciphertexts. "
				"This is a teaching implementation with tiny numbers, not for protecting real data.");
			tr.result("c", cipher);
			tr.result("decrypted", plain);
		}
		tr.result("n", text(k.n));
		tr.result("phi", text(k.phi));
		tr.result("e", text(k.e));
		tr.result("d", text(k.d));
	}
}
