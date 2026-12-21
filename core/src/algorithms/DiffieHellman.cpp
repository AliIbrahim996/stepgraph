//! @copyright 2022-2026 Ali Ibrahim. Licensed under the MIT License (see LICENSE).
//! @author Ali Ibrahim
//!
//! Diffie-Hellman key exchange with small numbers, step by step, and the man-in-the-middle
//! attack on it. A teaching implementation: real key exchange uses primes hundreds of digits
//! long (or elliptic curves) and signs what it sends.

#include <cstdint>
#include <string>
#include <vector>

#include "stepgraph/Algorithms.h"
#include "stepgraph/NumberTheory.h"

namespace stepgraph
{
	namespace
	{
		const std::string times = " \xC3\x97 ";   // ×
		const std::string squared = "\xC2\xB2";   // ²

		const std::uint64_t minPrime = 5;         // leaves room for private numbers 2 .. p - 2
		const std::uint64_t maxPrime = 46340;     // keeps products small and runs short

		std::string text(std::uint64_t value) { return std::to_string(value); }

		//! "g^x mod p".
		std::string power(std::uint64_t base, std::uint64_t exponent, std::uint64_t p)
		{
			return text(base) + "^" + text(exponent) + " mod " + text(p);
		}

		//! How many different values g, g^2, g^3, ... mod p takes (p prime, 1 < g < p).
		std::uint64_t cycleLength(std::uint64_t g, std::uint64_t p)
		{
			std::uint64_t length = 1;
			for (std::uint64_t value = g; value != 1; value = value * g % p) length++;
			return length;
		}

		//! The columns of the pipeline view.
		enum Column { Alice, Channel, Bob };

		//! The cells and wires of the view, as vertex and edge indices.
		struct Cells
		{
			int paintA{ -1 }, paintC{ -1 }, paintB{ -1 }; // exchange mode only
			int publicC{ -1 };
			int secretA{ -1 }, secretB{ -1 };
			int secretE{ -1 };                            // attack mode only
			int sendA{ -1 }, crossA{ -1 }, receiveA{ -1 }; // A travels from Alice to Bob
			int sendB{ -1 }, crossB{ -1 }, receiveB{ -1 }; // B travels from Bob to Alice
			int keyA{ -1 }, keyE{ -1 }, keyB{ -1 };
			int wireA1{ -1 }, wireA2{ -1 }, wireB1{ -1 }, wireB2{ -1 };
		};

		Cells buildView(Graph& view, bool attack)
		{
			view.directed = true;
			view.addNode("Alice", Alice, 0);
			view.addNode(attack ? "Channel, run by Eve" : "Channel, Eve listens", Channel, 0);
			view.addNode("Bob", Bob, 0);
			Cells c;
			if (attack)
			{
				c.secretE = view.addNode("Eve's secret", Channel, 1);
			}
			else
			{
				c.paintA = view.addNode("Alice's paint", Alice, 1);
				c.paintC = view.addNode("Paint in public", Channel, 1);
				c.paintB = view.addNode("Bob's paint", Bob, 1);
			}
			c.secretA = view.addNode("Alice's secret", Alice, 2);
			c.publicC = view.addNode("Public numbers", Channel, 2);
			c.secretB = view.addNode("Bob's secret", Bob, 2);
			c.sendA = view.addNode("Alice sends", Alice, 3);
			c.crossA = view.addNode(attack ? "Eve swaps A" : "A crosses", Channel, 3);
			c.receiveA = view.addNode("Bob receives", Bob, 3);
			c.receiveB = view.addNode("Alice receives", Alice, 4);
			c.crossB = view.addNode(attack ? "Eve swaps B" : "B crosses", Channel, 4);
			c.sendB = view.addNode("Bob sends", Bob, 4);
			c.keyA = view.addNode("Alice's key", Alice, 5);
			c.keyE = view.addNode(attack ? "Eve's keys" : "Eve knows", Channel, 5);
			c.keyB = view.addNode("Bob's key", Bob, 5);
			c.wireA1 = view.addEdge(c.sendA, c.crossA);
			c.wireA2 = view.addEdge(c.crossA, c.receiveA);
			c.wireB1 = view.addEdge(c.sendB, c.crossB);
			c.wireB2 = view.addEdge(c.crossB, c.receiveB);
			return c;
		}

		//! base^exponent mod p by square and multiply, one step per bit, shown in one cell.
		std::uint64_t powerSteps(Tracer& tr, int cell, const std::string& who, const std::string& name,
			std::uint64_t base, std::uint64_t exponent, std::uint64_t p, int line)
		{
			const std::string pattern = binaryDigits(exponent);
			const std::string title = who + ": " + power(base, exponent, p);
			std::vector<std::string> work{ text(exponent) + " in binary is " + pattern };
			std::uint64_t result = 1;
			tr.node(cell, NodeState::Current);
			for (std::size_t i = 0; i < pattern.size(); i++)
			{
				const std::uint64_t before = result;
				result = result * result % p;
				std::string sum = text(before) + squared + " mod " + text(p) + " = " + text(result);
				std::string message = who + " works out " + power(base, exponent, p) + ", bit " + std::to_string(i + 1) + " of "
					+ std::to_string(pattern.size()) + ". Square: " + sum + ".";
				if (pattern[i] == '1')
				{
					const std::uint64_t square = result;
					result = result * base % p;
					const std::string product = text(square) + times + text(base) + " mod " + text(p) + " = " + text(result);
					sum += ", " + product;
					message += " The bit is 1, so multiply by " + text(base) + ": " + product + ".";
				}
				else
				{
					message += " The bit is 0, so do not multiply.";
				}
				work.push_back("bit " + std::string(1, pattern[i]) + ": " + sum);
				tr.clearPanels();
				tr.panel(title, work);
				tr.nodeLabel(cell, name + " = " + text(result) + (i + 1 < pattern.size() ? " so far" : ""));
				tr.step(line, message);
			}
			tr.clearPanels();
			return result;
		}

		const std::vector<std::string> exchangePseudocode{
			"agree in public on a prime p and a base g",
			"Alice picks a secret a, Bob picks a secret b",
			"Alice sends A \xE2\x86\x90 g^a mod p",
			"Bob sends B \xE2\x86\x90 g^b mod p",
			"Alice computes key \xE2\x86\x90 B^a mod p",
			"Bob computes key \xE2\x86\x90 A^b mod p",
			"both keys are g^(ab) mod p",
		};

		const std::vector<std::string> attackPseudocode{
			"agree in public on a prime p and a base g",
			"Alice picks a, Bob picks b, Eve picks e",
			"Alice sends A \xE2\x86\x90 g^a mod p; Eve keeps it, sends E \xE2\x86\x90 g^e mod p",
			"Bob sends B \xE2\x86\x90 g^b mod p; Eve keeps it, sends E",
			"Alice and Eve share g^(ae) mod p",
			"Bob and Eve share g^(be) mod p",
			"Eve opens each message, reads it, locks it again and passes it on",
		};

		//! The idea with colours instead of numbers.
		void paintSteps(Tracer& tr, const Cells& c)
		{
			tr.nodeLabel(c.paintC, "yellow");
			tr.node(c.paintC, NodeState::Current);
			tr.step(-1, "First, the idea with paint. Alice and Bob agree on a common colour, yellow, in public. Eve sees it too.");
			tr.node(c.paintC, NodeState::Cycle);
			tr.nodeLabel(c.paintA, "+ red = orange");
			tr.nodeLabel(c.paintB, "+ blue = green");
			tr.node(c.paintA, NodeState::Current);
			tr.node(c.paintB, NodeState::Current);
			tr.step(-1, "Each mixes in a secret colour: Alice adds red and gets orange, Bob adds blue and gets green. "
				"Mixing is easy; un-mixing is hard.");
			tr.nodeLabel(c.paintC, "orange, green");
			tr.nodeLabel(c.paintA, "+ red = brown");
			tr.nodeLabel(c.paintB, "+ blue = brown");
			tr.node(c.paintA, NodeState::Path);
			tr.node(c.paintB, NodeState::Path);
			tr.step(-1, "They swap the mixtures, and each adds the same secret again. Both now have yellow, red and blue: the same brown. "
				"Eve saw only yellow, orange and green. Next, the same with numbers.");
			tr.node(c.paintA, NodeState::Visited);
			tr.node(c.paintB, NodeState::Visited);
			tr.node(c.paintC, NodeState::Visited);
		}

		//! One message moving along a wire: the token's text, and what the receiving cell then shows.
		void send(Tracer& tr, int wire, int to, const std::string& token, const std::string& label, NodeState state,
			int line, const std::string& message)
		{
			tr.edgeLabel(wire, token);
			tr.edge(wire, EdgeState::Considering);
			tr.nodeLabel(to, label);
			tr.node(to, state);
			tr.step(line, message);
			tr.edge(wire, EdgeState::Tree);
		}

		const std::string teachingNote = " This is a teaching implementation with tiny numbers, not for protecting real data.";

		//! The numbers of a run, once the request is known to be valid.
		struct Numbers
		{
			std::uint64_t p{ 0 }, g{ 0 }, a{ 0 }, b{ 0 }, e{ 0 };
		};

		void runExchange(Tracer& tr, const Cells& c, const Numbers& n)
		{
			tr.node(c.secretA, NodeState::Frontier);
			const std::uint64_t bigA = powerSteps(tr, c.sendA, "Alice", "A", n.g, n.a, n.p, 2);
			tr.node(c.secretA, NodeState::Visited);
			tr.node(c.sendA, NodeState::Visited);
			const std::string tokenA = "A = " + text(bigA);
			send(tr, c.wireA1, c.crossA, tokenA, tokenA, NodeState::Cycle, 2,
				"Alice sends " + tokenA + " into the public channel. Eve writes it down.");
			send(tr, c.wireA2, c.receiveA, tokenA, tokenA, NodeState::Visited, 2, "Bob receives " + tokenA + ".");

			tr.node(c.secretB, NodeState::Frontier);
			const std::uint64_t bigB = powerSteps(tr, c.sendB, "Bob", "B", n.g, n.b, n.p, 3);
			tr.node(c.secretB, NodeState::Visited);
			tr.node(c.sendB, NodeState::Visited);
			const std::string tokenB = "B = " + text(bigB);
			send(tr, c.wireB1, c.crossB, tokenB, tokenB, NodeState::Cycle, 3,
				"Bob sends " + tokenB + " the other way. Eve writes it down too.");
			send(tr, c.wireB2, c.receiveB, tokenB, tokenB, NodeState::Visited, 3, "Alice receives " + tokenB + ".");

			tr.node(c.secretA, NodeState::Frontier);
			tr.node(c.receiveB, NodeState::Frontier);
			const std::uint64_t keyA = powerSteps(tr, c.keyA, "Alice", "key", bigB, n.a, n.p, 4);
			tr.node(c.secretA, NodeState::Visited);
			tr.node(c.receiveB, NodeState::Visited);
			tr.node(c.keyA, NodeState::Path);

			tr.node(c.secretB, NodeState::Frontier);
			tr.node(c.receiveA, NodeState::Frontier);
			const std::uint64_t keyB = powerSteps(tr, c.keyB, "Bob", "key", bigA, n.b, n.p, 5);
			tr.node(c.secretB, NodeState::Visited);
			tr.node(c.receiveA, NodeState::Visited);
			tr.node(c.keyB, NodeState::Path);
			tr.step(6, "Both keys are " + text(keyA) + ". Alice worked out (g^b)^a and Bob (g^a)^b, and both equal g^(ab) mod p. "
				"The key itself never crossed the channel.");

			tr.nodeLabel(c.keyE, "p, g, A, B");
			tr.node(c.keyE, NodeState::Cycle);
			tr.step(6, "Eve has p, g, A and B, but no secret number. To get the key she must find a or b from A or B: the discrete logarithm. "
				"With p = " + text(n.p) + " she can simply try every number; with a prime hundreds of digits long, no known method is fast enough.", true);
			tr.setSummary("Alice sent " + text(bigA) + " and Bob sent " + text(bigB) + ", and both worked out the same key, " + text(keyA)
				+ ", which never crossed the channel." + teachingNote);
			tr.result("A", text(bigA));
			tr.result("B", text(bigB));
			tr.result("keyAlice", text(keyA));
			tr.result("keyBob", text(keyB));
		}

		void runAttack(Tracer& tr, const Cells& c, const Numbers& n)
		{
			tr.nodeLabel(c.secretE, "e = " + text(n.e));
			tr.node(c.secretE, NodeState::Current);
			tr.step(1, "This time Eve can change messages, not just read them. She picks a secret number of her own, e = " + text(n.e) + ".");
			tr.node(c.secretE, NodeState::Cycle);
			const std::uint64_t bigA = modPow(n.g, n.a, n.p), bigB = modPow(n.g, n.b, n.p), bigE = modPow(n.g, n.e, n.p);
			const std::string tokenA = "A = " + text(bigA), tokenB = "B = " + text(bigB), tokenE = "E = " + text(bigE);

			tr.nodeLabel(c.sendA, tokenA);
			tr.node(c.sendA, NodeState::Current);
			tr.step(2, "Alice works out A = " + power(n.g, n.a, n.p) + " = " + text(bigA) + ".");
			tr.node(c.sendA, NodeState::Visited);
			send(tr, c.wireA1, c.crossA, tokenA, "keeps " + tokenA, NodeState::Cycle, 2,
				"Alice sends " + tokenA + " to Bob, but Eve catches it and keeps it.");
			tr.nodeLabel(c.crossA, text(bigA) + " in, " + text(bigE) + " out");
			tr.step(2, "Eve works out her own value, E = " + power(n.g, n.e, n.p) + " = " + text(bigE) + ", to send in its place.");
			send(tr, c.wireA2, c.receiveA, tokenE, "\"A\" = " + text(bigE), NodeState::Visited, 2,
				"Bob receives " + text(bigE) + " and believes it is Alice's A. Nothing in the message says who made it.");

			tr.nodeLabel(c.sendB, tokenB);
			tr.node(c.sendB, NodeState::Current);
			tr.step(3, "Bob works out B = " + power(n.g, n.b, n.p) + " = " + text(bigB) + ".");
			tr.node(c.sendB, NodeState::Visited);
			send(tr, c.wireB1, c.crossB, tokenB, "keeps " + tokenB, NodeState::Cycle, 3,
				"Bob sends " + tokenB + " to Alice. Eve catches that too.");
			tr.nodeLabel(c.crossB, text(bigB) + " in, " + text(bigE) + " out");
			send(tr, c.wireB2, c.receiveB, tokenE, "\"B\" = " + text(bigE), NodeState::Visited, 3,
				"Alice receives Eve's " + text(bigE) + " and believes it is Bob's B.");

			const std::uint64_t keyA = modPow(bigE, n.a, n.p), keyB = modPow(bigE, n.b, n.p);
			const std::uint64_t eveA = modPow(bigA, n.e, n.p), eveB = modPow(bigB, n.e, n.p);
			tr.node(c.receiveB, NodeState::Frontier);
			tr.nodeLabel(c.keyA, "key = " + text(keyA));
			tr.node(c.keyA, NodeState::Current);
			tr.step(4, "Alice works out her key as usual: " + power(bigE, n.a, n.p) + " = " + text(keyA) + ".");
			tr.node(c.receiveB, NodeState::Visited);
			tr.node(c.keyA, NodeState::Path);
			tr.nodeLabel(c.keyE, "Alice: " + text(eveA));
			tr.node(c.keyE, NodeState::Cycle);
			tr.step(4, "Eve works out the same key from the A she kept: " + power(bigA, n.e, n.p) + " = " + text(eveA)
				+ ". Alice shares a key with Eve, not with Bob.");
			tr.node(c.receiveA, NodeState::Frontier);
			tr.nodeLabel(c.keyB, "key = " + text(keyB));
			tr.node(c.keyB, NodeState::Current);
			tr.step(5, "Bob works out his key: " + power(bigE, n.b, n.p) + " = " + text(keyB) + ".");
			tr.node(c.receiveA, NodeState::Visited);
			tr.node(c.keyB, NodeState::Path);
			tr.nodeLabel(c.keyE, "Alice: " + text(eveA) + ", Bob: " + text(eveB));
			tr.step(5, "Eve works out Bob's key from the B she kept: " + power(bigB, n.e, n.p) + " = " + text(eveB) + ".");
			tr.step(6, "Eve now opens each message with one key, reads it, locks it with the other key and passes it on. Neither side notices.");
			tr.step(6, "Eve never broke the numbers. She won because nobody checked who sent them. "
				"Digital signatures fix this: each side signs what it sends, and Eve cannot sign as Alice or Bob.", true);
			tr.setSummary("Eve shares the key " + text(eveA) + " with Alice and " + text(eveB) + " with Bob, so she can read and change everything they send. "
				"Signing A and B stops this attack." + teachingNote);
			tr.result("A", text(bigA));
			tr.result("B", text(bigB));
			tr.result("E", text(bigE));
			tr.result("keyAlice", text(keyA));
			tr.result("keyBob", text(keyB));
			tr.result("eveWithAlice", text(eveA));
			tr.result("eveWithBob", text(eveB));
		}
	}

	std::string diffieHellmanProblem(const Request& request)
	{
		if (request.mode != "exchange" && request.mode != "mitm") return "Choose a key exchange or a man-in-the-middle attack.";
		std::uint64_t p = 0, g = 0;
		if (!parseWhole(request.primeP, 5, p) || p < minPrime || p > maxPrime)
			return "Type p as a whole number from " + text(minPrime) + " to " + text(maxPrime) + ".";
		if (!isPrime(p)) return "p = " + text(p) + " is not prime: it is divisible by " + text(smallestFactor(p)) + ".";
		if (!parseWhole(request.dhBase, 5, g) || g < 2 || g > p - 1)
			return "Type g as a whole number from 2 to p - 1 = " + text(p - 1) + ".";
		const auto secretProblem = [&](const std::string& raw, const std::string& name) -> std::string
		{
			std::uint64_t value = 0;
			if (parseWhole(raw, 5, value) && value >= 2 && value <= p - 2) return "";
			return "Type " + name + " as a whole number from 2 to p - 2 = " + text(p - 2) + ".";
		};
		std::string problem = secretProblem(request.dhAlice, "Alice's secret a");
		if (problem.empty()) problem = secretProblem(request.dhBob, "Bob's secret b");
		if (problem.empty() && request.mode == "mitm") problem = secretProblem(request.dhEve, "Eve's secret e");
		return problem;
	}

	void runDiffieHellman(const Request& request, Tracer& tr)
	{
		const bool attack = request.mode == "mitm";
		Numbers n;
		parseWhole(request.primeP, 5, n.p);
		parseWhole(request.dhBase, 5, n.g);
		parseWhole(request.dhAlice, 5, n.a);
		parseWhole(request.dhBob, 5, n.b);
		if (attack) parseWhole(request.dhEve, 5, n.e);

		Graph view;
		const Cells c = buildView(view, attack);
		tr.addView("Key exchange", view, -1, -1, false, "pipeline");
		tr.setPseudocode(attack ? attackPseudocode : exchangePseudocode);
		tr.nodeLegend("frontier", "Value used in this step");
		tr.nodeLegend("current", "Value being worked out");
		tr.nodeLegend("visited", "Known value");
		tr.nodeLegend("path", "Key");
		tr.nodeLegend("cycle", "Eve has it");
		tr.edgeLegend("considering", "Message on its way");
		tr.edgeLegend("tree", "Message sent");

		if (!attack) paintSteps(tr, c);

		const std::uint64_t reach = cycleLength(n.g, n.p);
		tr.result("generator", reach == n.p - 1 ? "true" : "false");
		tr.nodeLabel(c.publicC, "p = " + text(n.p) + ", g = " + text(n.g));
		tr.node(c.publicC, NodeState::Current);
		tr.step(0, "Alice and Bob agree in public on a prime p = " + text(n.p) + " and a base g = " + text(n.g) + ". "
			+ (reach == n.p - 1
				? "The powers of " + text(n.g) + " mod " + text(n.p) + " reach every number from 1 to " + text(n.p - 1) + ", so g is a good choice."
				: "The powers of " + text(n.g) + " mod " + text(n.p) + " reach only " + text(reach) + " of the " + text(n.p - 1)
					+ " possible numbers, which leaves Eve fewer keys to try. Another g may be better."));
		tr.node(c.publicC, NodeState::Cycle);

		tr.nodeLabel(c.secretA, "a = " + text(n.a));
		tr.node(c.secretA, NodeState::Current);
		tr.step(1, "Alice picks a secret number a = " + text(n.a) + ". She never sends it.");
		tr.node(c.secretA, NodeState::Visited);
		tr.nodeLabel(c.secretB, "b = " + text(n.b));
		tr.node(c.secretB, NodeState::Current);
		tr.step(1, "Bob picks a secret number b = " + text(n.b) + ". He never sends it.");
		tr.node(c.secretB, NodeState::Visited);

		if (attack) runAttack(tr, c, n);
		else runExchange(tr, c, n);
	}
}
