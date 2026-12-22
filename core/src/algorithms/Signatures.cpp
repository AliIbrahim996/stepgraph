//! @copyright 2022-2026 Ali Ibrahim. Licensed under the MIT License (see LICENSE).
//! @author Ali Ibrahim
//!
//! Digital signatures with small RSA keys, step by step: hash, sign, send, verify, and what
//! happens when Eve changes the message or signs without the private key. A teaching
//! implementation: real signatures use large keys with padding (RSA-PSS) or elliptic curves
//! (ECDSA, Ed25519), and never shrink the hash.

#include <array>
#include <cstdint>
#include <string>
#include <vector>

#include "PowerSteps.h"
#include "stepgraph/Algorithms.h"
#include "stepgraph/NumberTheory.h"

namespace stepgraph
{
	namespace
	{
		const std::size_t maxCharacters = 32;

		std::string text(std::uint64_t value) { return std::to_string(value); }
		std::string quoted(const std::string& value) { return "\"" + value + "\""; }

		std::string hexText(const std::array<std::uint8_t, 32>& bytes)
		{
			const char* digits = "0123456789abcdef";
			std::string out;
			for (std::uint8_t byte : bytes)
			{
				out += digits[byte >> 4];
				out += digits[byte & 15];
			}
			return out;
		}

		//! The 256-bit hash read as one big number, mod n.
		std::uint64_t reduce(const std::array<std::uint8_t, 32>& bytes, std::uint64_t n)
		{
			std::uint64_t value = 0;
			for (std::uint8_t byte : bytes) value = (value * 256 + byte) % n;
			return value;
		}

		//! The columns of the pipeline view.
		enum Column { Alice, Channel, Bob };

		//! The cells and wires of the view, as vertex and edge indices; -1 when a mode has no use for one.
		struct Cells
		{
			int privateKey{ -1 }, publicKey{ -1 };
			int message{ -1 }, crossMessage{ -1 }, receivedMessage{ -1 };
			int hash{ -1 }, ownHash{ -1 };           // the signer's (Alice or Eve) and Bob's
			int signature{ -1 }, crossSignature{ -1 }, receivedSignature{ -1 };
			int fromSignature{ -1 }, verdict{ -1 };
			int messageOut{ -1 }, messageIn{ -1 }, signatureOut{ -1 }, signatureIn{ -1 };
		};

		Cells buildView(Graph& view, const std::string& mode)
		{
			const bool forge = mode == "forge";
			view.directed = true;
			view.addNode(forge ? "Alice" : "Alice signs", Alice, 0);
			view.addNode(mode == "sign" ? "Public channel" : "Channel, run by Eve", Channel, 0);
			view.addNode("Bob checks", Bob, 0);
			Cells c;
			c.privateKey = view.addNode("Private key", Alice, 1);
			c.publicKey = view.addNode("Alice's public key", Channel, 1);
			if (forge)
			{
				c.message = view.addNode("Eve's message", Channel, 2);
				c.hash = view.addNode("Eve's hash", Channel, 3);
				c.signature = view.addNode("Eve's signature", Channel, 4);
			}
			else
			{
				c.message = view.addNode("Message", Alice, 2);
				c.crossMessage = view.addNode(mode == "tamper" ? "Eve changes it" : "Message crosses", Channel, 2);
				c.hash = view.addNode("Alice's hash", Alice, 3);
				c.signature = view.addNode("Signature", Alice, 4);
				c.crossSignature = view.addNode("Signature crosses", Channel, 4);
			}
			c.receivedMessage = view.addNode("Message arrives", Bob, 2);
			c.ownHash = view.addNode("Bob's own hash", Bob, 3);
			c.receivedSignature = view.addNode("Signature arrives", Bob, 4);
			c.fromSignature = view.addNode("Hash from signature", Bob, 5);
			c.verdict = view.addNode("Verdict", Bob, 6);
			if (!forge)
			{
				c.messageOut = view.addEdge(c.message, c.crossMessage);
				c.signatureOut = view.addEdge(c.signature, c.crossSignature);
			}
			c.messageIn = view.addEdge(forge ? c.message : c.crossMessage, c.receivedMessage);
			c.signatureIn = view.addEdge(forge ? c.signature : c.crossSignature, c.receivedSignature);
			return c;
		}

		//! Hash a message into a cell: SHA-256, then the remainder mod n.
		std::uint64_t hashSteps(Tracer& tr, int from, int cell, const std::string& who, const std::string& message, std::uint64_t n,
			int line, bool explain)
		{
			const std::array<std::uint8_t, 32> digest = sha256(message);
			const std::uint64_t h = reduce(digest, n);
			const std::string hex = hexText(digest);
			tr.clearPanels();
			tr.panel(who + ": SHA-256 of the message", { hex });
			tr.node(from, NodeState::Frontier);
			tr.nodeLabel(cell, hex.substr(0, 8) + "...");
			tr.node(cell, NodeState::Current);
			tr.step(line, who + " hashes the message " + quoted(message) + " with SHA-256. The result is a fingerprint of 256 bits, starting with "
				+ hex.substr(0, 8) + ".");
			tr.panel(who + ": SHA-256 of the message", { hex, "hash mod " + text(n) + " = " + text(h) });
			tr.nodeLabel(cell, "h = " + text(h));
			tr.step(line, explain
				? "The key here is tiny, so shrink the fingerprint to fit: its remainder when divided by n = " + text(n) + " is h = " + text(h)
					+ ". This is a shortcut for teaching; real signatures use the whole hash."
				: "Shrunk the same way, the fingerprint gives h = " + text(h) + ".");
			tr.node(from, NodeState::Visited);
			tr.node(cell, NodeState::Visited);
			return h;
		}

		const std::string teachingNote = " This is a teaching implementation with tiny keys, not for protecting real data.";

		const std::vector<std::string> pseudocode{
			"Alice has a private key d; everyone knows her public key (n, e)",
			"h \xE2\x86\x90 SHA-256(message) mod n",
			"signature s \xE2\x86\x90 h^d mod n",
			"send the message and s",
			"Bob: h \xE2\x86\x90 SHA-256(received message) mod n",
			"Bob: h' \xE2\x86\x90 s^e mod n",
			"accept only if h' = h",
		};
	}

	std::string signatureProblem(const Request& request)
	{
		if (request.mode != "sign" && request.mode != "tamper" && request.mode != "forge")
			return "Choose to sign and verify, to change the message, or to forge a signature.";
		// The key follows the RSA rules; the message is hashed, so any number below n is fine there.
		Request key = request;
		key.mode = "number";
		key.message = "0";
		const std::string problem = rsaProblem(key);
		if (!problem.empty()) return problem;
		if (request.message.empty()) return "Type a message to sign.";
		if (characterCount(request.message) > maxCharacters) return "Use a message of at most " + std::to_string(maxCharacters) + " characters.";
		if (request.mode == "tamper")
		{
			if (request.message2.empty()) return "Type the message Bob receives.";
			if (characterCount(request.message2) > maxCharacters)
				return "Use a received message of at most " + std::to_string(maxCharacters) + " characters.";
		}
		if (request.mode == "forge")
		{
			const std::uint64_t n = rsaKeys(key).n;
			std::uint64_t guess = 0;
			if (!parseWhole(request.dhEve, 10, guess) || guess < 1 || guess >= n)
				return "Type Eve's guess for d as a whole number from 1 to n - 1 = " + text(n - 1) + ".";
		}
		return "";
	}

	void runSignatures(const Request& request, Tracer& tr)
	{
		const bool tamper = request.mode == "tamper", forge = request.mode == "forge";
		const RsaKeys k = rsaKeys(request);
		const std::string received = tamper ? request.message2 : request.message;

		Graph view;
		const Cells c = buildView(view, request.mode);
		tr.addView("Sign and verify", view, -1, -1, false, "pipeline");
		tr.setPseudocode(pseudocode);
		tr.nodeLegend("frontier", "Value used in this step");
		tr.nodeLegend("current", "Value being worked out");
		tr.nodeLegend("visited", "Known value");
		tr.nodeLegend("path", "The hashes match");
		tr.nodeLegend("cutside", "The hashes differ");
		tr.nodeLegend("cycle", "Eve made or changed it");
		tr.edgeLegend("considering", "Message on its way");
		tr.edgeLegend("tree", "Message sent");

		const auto send = [&](int wire, int to, const std::string& token, const std::string& label, NodeState state, const std::string& message)
		{
			tr.edgeLabel(wire, token);
			tr.edge(wire, EdgeState::Considering);
			tr.nodeLabel(to, label);
			tr.node(to, state);
			tr.step(3, message);
			tr.edge(wire, EdgeState::Tree);
		};

		// ---- Keys
		tr.nodeLabel(c.publicKey, "n = " + text(k.n) + ", e = " + text(k.e));
		tr.node(c.publicKey, NodeState::Current);
		tr.step(0, "Alice made an RSA key pair from p = " + text(k.p) + " and q = " + text(k.q) + ". Her public key is n = " + text(k.n) + " and e = "
			+ text(k.e) + ". Everyone may know it, including Bob and Eve.");
		tr.node(c.publicKey, NodeState::Visited);
		tr.nodeLabel(c.privateKey, "d = " + text(k.d));
		tr.node(c.privateKey, NodeState::Current);
		tr.step(0, "Her private key is d = " + text(k.d) + ". Only Alice has it, so only she can make signatures that fit her public key.");
		tr.node(c.privateKey, NodeState::Visited);

		// ---- Sign
		const std::string who = forge ? "Eve" : "Alice";
		const NodeState made = forge ? NodeState::Cycle : NodeState::Visited;
		tr.nodeLabel(c.message, request.message);
		tr.node(c.message, NodeState::Current);
		tr.step(1, forge
			? "Eve writes " + quoted(request.message) + " and wants Bob to believe that Alice wrote it."
			: "Alice wants to send " + quoted(request.message) + ". The message is not secret, but Bob must be sure it comes from her, unchanged.");
		const std::uint64_t h = hashSteps(tr, c.message, c.hash, who, request.message, k.n, 1, true);
		tr.node(c.message, made);
		tr.node(c.hash, made);

		std::uint64_t signer = k.d;
		if (forge)
		{
			parseWhole(request.dhEve, 10, signer);
			tr.nodeLabel(c.signature, "tries d = " + text(signer));
			tr.node(c.signature, NodeState::Current);
			tr.step(2, "To sign, Eve needs Alice's d, which she does not have. She can only guess, and tries d = " + text(signer) + ".");
		}
		else
		{
			tr.node(c.privateKey, NodeState::Frontier);
		}
		tr.node(c.hash, NodeState::Frontier);
		const std::uint64_t s = powerSteps(tr, c.signature, who, "s", h, signer, k.n, 2);
		tr.node(c.hash, made);
		if (!forge) tr.node(c.privateKey, NodeState::Visited);
		tr.node(c.signature, made);
		if (!forge) tr.step(2, "The signature is s = h^d mod n = " + text(s) + ". It belongs to this message only: another message has another hash, so it needs another signature.");

		// ---- Send
		if (forge)
		{
			send(c.messageIn, c.receivedMessage, "message", received, NodeState::Visited, "Eve sends her message to Bob and signs it with the name Alice.");
			send(c.signatureIn, c.receivedSignature, "s = " + text(s), "s = " + text(s), NodeState::Visited, "She sends her made-up signature s = " + text(s) + " with it.");
		}
		else
		{
			const bool changed = received != request.message;
			send(c.messageOut, c.crossMessage, "message", request.message, tamper ? NodeState::Cycle : NodeState::Visited,
				tamper ? "Alice sends the message, but it passes through Eve's hands." : "Alice sends the message. Anyone on the channel can read it.");
			if (tamper)
			{
				tr.nodeLabel(c.crossMessage, received);
				tr.step(3, changed ? "Eve changes the message to " + quoted(received) + "." : "Eve passes the message on without changing it.");
			}
			send(c.messageIn, c.receivedMessage, "message", received, NodeState::Visited, "Bob receives " + quoted(received) + ".");
			send(c.signatureOut, c.crossSignature, "s = " + text(s), "s = " + text(s), NodeState::Visited, "Alice sends the signature s = " + text(s) + " as well.");
			send(c.signatureIn, c.receivedSignature, "s = " + text(s), "s = " + text(s), NodeState::Visited,
				tamper ? "Eve has to pass the old signature on: without d she cannot make a new one." : "Bob receives the signature.");
		}

		// ---- Verify
		const std::uint64_t own = hashSteps(tr, c.receivedMessage, c.ownHash, "Bob", received, k.n, 4, false);
		tr.node(c.receivedSignature, NodeState::Frontier);
		tr.node(c.publicKey, NodeState::Frontier);
		const std::uint64_t opened = powerSteps(tr, c.fromSignature, "Bob", "h'", s, k.e, k.n, 5);
		tr.node(c.receivedSignature, NodeState::Visited);
		tr.node(c.publicKey, NodeState::Visited);

		const bool valid = opened == own;
		const bool genuine = !forge && received == request.message;
		const NodeState outcome = valid ? NodeState::Path : NodeState::CutSide;
		tr.node(c.ownHash, outcome);
		tr.node(c.fromSignature, outcome);
		tr.step(6, "Bob compares the hash from the signature, " + text(opened) + ", with his own hash of the message, " + text(own) + ". "
			+ (valid ? "They are equal." : "They are different."));
		tr.nodeLabel(c.verdict, valid ? "valid: accept" : "invalid: reject");
		tr.node(c.verdict, outcome);
		std::string why;
		if (valid && genuine)
			why = "The signature is valid. Only the owner of d could have made it, so the message comes from Alice and nobody changed it.";
		else if (valid && forge)
			why = "The signature is valid, although Eve made it: her guess works like d. With a key this small that can happen; with a real key there are far too many numbers to try.";
		else if (valid)
			why = "The signature looks valid although the message was changed: both messages happen to give the same h, because n is so small. With the full hash of a real signature nobody knows how to make that happen.";
		else if (forge)
			why = "The signature is invalid, so Bob rejects the message. Eve can write any message, but she cannot sign it as Alice without d.";
		else
			why = "The signature is invalid, so Bob rejects the message. It fits the message Alice signed, not the one that arrived.";
		tr.step(6, why);
		tr.step(6, "Anyone with the public key can make this check, which is what sets a signature apart from HMAC, where both sides share one secret key. "
			"Real signatures use large keys with padding (RSA-PSS) or elliptic curves (ECDSA, Ed25519).", true);

		tr.setSummary(why + teachingNote);
		tr.result("h", text(h));
		tr.result("signature", text(s));
		tr.result("ownHash", text(own));
		tr.result("openedHash", text(opened));
		tr.result("valid", valid ? "true" : "false");
		tr.result("n", text(k.n));
		tr.result("e", text(k.e));
		tr.result("d", text(k.d));
	}
}
