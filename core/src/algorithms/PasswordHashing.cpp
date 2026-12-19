//! @copyright 2022-2026 Ali Ibrahim. Licensed under the MIT License (see LICENSE).
//! @author Ali Ibrahim
//!
//! Password hashing examples for learning. They are not suitable for protecting real data.

#include <array>
#include <cstdint>
#include <functional>
#include <string>
#include <utility>
#include <vector>

#include "stepgraph/Algorithms.h"

namespace stepgraph
{
	namespace
	{
		struct Account
		{
			Account(std::string idValue, std::string nameValue, std::string passwordValue)
				: id(std::move(idValue)), name(std::move(nameValue)), password(std::move(passwordValue)) {}

			std::string id;
			std::string name;
			std::string password;
			std::string salt;
			std::array<std::uint8_t, 32> plain{};
			std::array<std::uint8_t, 32> salted{};
			std::vector<std::uint8_t> stretched;
		};

		std::string digestHex(const std::uint8_t* bytes, std::size_t length)
		{
			static const char digits[] = "0123456789abcdef";
			std::string out;
			out.reserve(length * 2);
			for (std::size_t i = 0; i < length; i++)
			{
				out += digits[bytes[i] >> 4];
				out += digits[bytes[i] & 15];
			}
			return out;
		}

		std::string digestHex(const std::array<std::uint8_t, 32>& digest)
		{
			return digestHex(digest.data(), digest.size());
		}

		std::string saltFor(std::uint32_t& state)
		{
			std::string salt;
			for (int i = 0; i < 16; i++)
			{
				state ^= state << 13;
				state ^= state >> 17;
				state ^= state << 5;
				salt.push_back(static_cast<char>(state >> 24));
			}
			return salt;
		}

		bool constantTimeEqual(const std::vector<std::uint8_t>& left, const std::vector<std::uint8_t>& right)
		{
			if (left.size() != right.size()) return false;
			std::uint8_t difference = 0;
			for (std::size_t i = 0; i < left.size(); i++) difference |= left[i] ^ right[i];
			return difference == 0;
		}

		void pipelineStep(Tracer& tr, int stage, const std::string& message)
		{
			for (int i = 0; i < 5; i++) tr.node(i, i == stage ? NodeState::Current : (i < stage ? NodeState::Visited : NodeState::Idle));
			tr.step(stage, message);
		}

		std::string saltHex(const Account& account)
		{
			return digestHex(reinterpret_cast<const std::uint8_t*>(account.salt.data()), account.salt.size());
		}

		//! One "Account table" panel, replaced in place at every stage so it never moves.
		//! Rows from index @p done on are not stored yet and say so.
		void showAccounts(Tracer& tr, const std::vector<Account>& accounts, int view, std::size_t done)
		{
			static const char* headers[] = {
				"User | password | SHA-256(password)",
				"User | password | unique 16-byte salt | SHA-256(salt || password)",
				"User | password | salt | PBKDF2-HMAC-SHA-256 key" };
			std::vector<std::string> rows = { headers[view] };
			for (std::size_t i = 0; i < accounts.size(); i++)
			{
				const Account& account = accounts[i];
				std::string row = account.name + " | " + account.password + " | ";
				if (view > 0) row += (view == 2 || i < done ? saltHex(account) : std::string("not salted yet")) + " | ";
				if (i >= done) row += "not stored yet";
				else if (view == 0) row += digestHex(account.plain);
				else if (view == 1) row += digestHex(account.salted);
				else row += digestHex(account.stretched.data(), account.stretched.size());
				rows.push_back(row);
			}
			tr.panel("Account table", rows);
		}

		//! The earlier account (before @p index) with the same password, or nullptr.
		const Account* sharesPasswordWith(const std::vector<Account>& accounts, std::size_t index)
		{
			for (std::size_t i = 0; i < index; i++)
				if (accounts[i].password == accounts[index].password) return &accounts[i];
			return nullptr;
		}

		std::vector<std::uint8_t> pbkdfFirst(const std::string& password, const std::string& salt)
		{
			std::string input = salt;
			input.append("\0\0\0\1", 4);
			const auto first = hmacSha256(password, input);
			return { first.begin(), first.end() };
		}

		void showPbkdfSteps(Tracer& tr, int stage, const std::string& name, const std::string& password,
			const std::string& salt, int iterations, std::vector<std::uint8_t>& output,
			const std::function<void()>& beforeLastStep = {})
		{
			const auto first = pbkdfFirst(password, salt);
			std::vector<std::uint8_t> u = first;
			std::vector<std::uint8_t> accumulator = first;
			for (int round = 1; round <= iterations; round++)
			{
				if (round > 1)
				{
					const std::string previous(reinterpret_cast<const char*>(u.data()), u.size());
					const auto next = hmacSha256(password, previous);
					u.assign(next.begin(), next.end());
					for (std::size_t i = 0; i < accumulator.size(); i++) accumulator[i] ^= u[i];
				}
				tr.panel("PBKDF2 work", { name + ": U" + std::to_string(round) + " = " + digestHex(u.data(), u.size()),
					"XOR so far = " + digestHex(accumulator.data(), accumulator.size()) });
				tr.panel("Guess cost counter", { "One account: " + std::to_string(round) + " of "
					+ std::to_string(iterations) + " HMAC-SHA-256 evaluations per guess.",
					"Each added iteration raises the work for every guess by one evaluation." });
				if (round == iterations)
				{
					output = accumulator;
					if (beforeLastStep) beforeLastStep();
				}
				pipelineStep(tr, stage, name + " completes PBKDF2 iteration " + std::to_string(round) + " of "
					+ std::to_string(iterations) + ". Each iteration adds another HMAC-SHA-256 evaluation to a password guess.");
			}
		}
	}

	void runPasswordHashing(const Request& request, Tracer& tr)
	{
		Graph pipeline;
		pipeline.directed = true;
		const std::array<std::string, 5> stages = { "Plain hashes", "Leaked table", "Unique salts", "PBKDF2", "Login check" };
		for (int i = 0; i < static_cast<int>(stages.size()); i++) pipeline.addNode(stages[i], 130.0 + i * 160.0, 260.0);
		for (int i = 0; i + 1 < static_cast<int>(stages.size()); i++) pipeline.addEdge(i, i + 1, 1);
		tr.addView("Password storage pipeline", pipeline, -1, -1, false);
		tr.nodeLegend("current", "Current stage");
		tr.nodeLegend("visited", "Completed stage");
		tr.nodeLegend("idle", "Upcoming stage");
		tr.setPseudocode({ "hash each account password once",
			"compare against a leaked table of common password hashes",
			"give every account its own random salt",
			"repeat HMAC-SHA-256 with PBKDF2",
			"derive again and compare at login" });
		tr.panel("Teaching note", { "This is a teaching implementation, not for protecting real data.",
			"Real services should use Argon2id, scrypt, bcrypt, or PBKDF2 with a high work factor." });

		std::vector<Account> accounts = {
			{ "alice", "Alice", request.message }, { "bob", "Bob", request.message },
			{ "carol", "Carol", "123456" }, { "dana", "Dana", "hunter2" } };
		for (Account& account : accounts) account.plain = sha256(account.password);
		for (std::size_t i = 0; i < accounts.size(); i++)
		{
			showAccounts(tr, accounts, 0, i + 1);
			const Account* twin = sharesPasswordWith(accounts, i);
			pipelineStep(tr, 0, accounts[i].name + " stores SHA-256(password)." + (twin
				? " It is the same hash as " + twin->name + "'s, because they use the same password."
				: std::string()));
		}

		const std::vector<std::string> leakedPasswords = { "password", "123456", "hunter2", "qwerty" };
		std::vector<std::string> leakedRows;
		for (const std::string& password : leakedPasswords) leakedRows.push_back(password + " | " + digestHex(sha256(password)));
		tr.panel("Leaked table: common password hashes", leakedRows);
		std::vector<std::string> crackRows;
		for (const Account& account : accounts)
		{
			std::string match = "no match";
			for (const std::string& candidate : leakedPasswords)
				if (sha256(candidate) == account.plain) { match = candidate; break; }
			crackRows.push_back(account.name + " | " + match);
			tr.panel("Leaked table matches", crackRows);
			pipelineStep(tr, 1, match == "no match"
				? "The leaked table has no matching hash for " + account.name + "."
				: "The leaked table reveals " + account.name + "'s password as " + match + ".");
		}

		std::uint32_t randomState = 0x6d2b79f5u;
		for (Account& account : accounts)
		{
			account.salt = saltFor(randomState);
			account.salted = sha256(account.salt + account.password);
		}
		for (std::size_t i = 0; i < accounts.size(); i++)
		{
			showAccounts(tr, accounts, 1, i + 1);
			const Account* twin = sharesPasswordWith(accounts, i);
			pipelineStep(tr, 2, "Give " + accounts[i].name + " a random 16-byte salt and store SHA-256(salt || password)." + (twin
				? " " + twin->name + " has the same password, but the stored hashes now differ."
				: std::string()));
		}
		std::vector<std::string> saltedLookup;
		int saltedMatches = 0;
		for (const Account& account : accounts)
		{
			std::string match = "no match";
			for (const std::string& candidate : leakedPasswords)
				if (sha256(candidate) == account.salted) { match = candidate; break; }
			if (match != "no match") saltedMatches++;
			saltedLookup.push_back(account.name + " | leaked unsalted table: " + match);
		}
		tr.panel("Salted lookup", saltedLookup);
		pipelineStep(tr, 2, saltedMatches == 0
			? "The leaked table of unsalted hashes finds none of the salted hashes."
			: "The leaked table still matches " + std::to_string(saltedMatches) + " salted hash(es).");

		tr.panel("PBKDF2 settings", { "PBKDF2-HMAC-SHA-256", "Iterations per password guess: " + std::to_string(request.iterations),
			"Cost grows with the iteration count; salts still make each account's result unique." });
		showAccounts(tr, accounts, 2, 0);
		for (std::size_t i = 0; i < accounts.size(); i++)
		{
			Account& account = accounts[i];
			showPbkdfSteps(tr, 3, account.name, account.password, account.salt, request.iterations, account.stretched,
				[&] { showAccounts(tr, accounts, 2, i + 1); });
		}

		const Account* selected = &accounts.front();
		for (const Account& account : accounts) if (account.id == request.account) selected = &account;
		std::vector<std::uint8_t> loginHash;
		showPbkdfSteps(tr, 4, selected->name + " login", request.key, selected->salt, request.iterations, loginHash);
		const bool verified = constantTimeEqual(loginHash, selected->stretched);
		tr.panel("Login comparison", { selected->name + " stored PBKDF2 hash: " + digestHex(selected->stretched.data(), selected->stretched.size()),
			"Submitted login hash: " + digestHex(loginHash.data(), loginHash.size()),
			verified ? "The hashes match. Login accepted." : "The hashes differ. Login denied." });
		pipelineStep(tr, 4, verified
			? "Recompute with the stored salt and iteration count. The derived hashes match, so the login is accepted."
			: "Recompute with the stored salt and iteration count. The derived hashes differ, so the login is denied.");
		tr.setSummary("Plain hashes expose repeated passwords. Unique salts stop leaked-table lookups, and PBKDF2 makes each guess cost "
			+ std::to_string(request.iterations) + " HMAC iterations. " + (verified ? "The login succeeded." : "The login failed.")
			+ " This teaching implementation is not for protecting real data.");
		tr.result("verified", verified ? "true" : "false");
		tr.result("account", selected->id);
		tr.result("iterations", std::to_string(request.iterations));
		tr.result("guessHmacs", std::to_string(request.iterations));
		tr.result("salt", digestHex(reinterpret_cast<const std::uint8_t*>(selected->salt.data()), selected->salt.size()));
		tr.result("derivedKey", digestHex(selected->stretched.data(), selected->stretched.size()));
	}
}
