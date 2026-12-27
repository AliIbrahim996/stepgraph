//! @copyright 2022-2026 Ali Ibrahim. Licensed under the MIT License (see LICENSE).
//! @author Ali Ibrahim
//!
//! What the ciphers and the AI lessons build on: bits and hex, remainders and primes (boxes, see
//! Basics.h), data points with features, and a model that learns from its mistakes (see Plot.h).

#include <algorithm>
#include <cmath>
#include <string>
#include <vector>

#include "Basics.h"
#include "Plot.h"
#include "stepgraph/Algorithms.h"

namespace stepgraph
{
	// ---- Bits, bytes and hex

	namespace
	{
		//! A typed number from 0 to 255, or the code of one character from the ASCII table.
		bool readByte(const std::string& text, int& value, bool& character)
		{
			character = false;
			if (readNumber(text, value)) return value >= 0 && value <= 255;
			character = text.size() == 1 && text[0] > ' ' && text[0] <= '~';
			if (character) value = text[0];
			return character;
		}
	}

	std::string binaryProblem(const Request& request)
	{
		int value = 0;
		bool character = false;
		return readByte(request.message, value, character) ? "" : "Type a whole number from 0 to 255, or one English letter or sign, such as M or ?.";
	}

	void runBinary(const Request& request, Tracer& tr)
	{
		int value = 0;
		bool character = false;
		readByte(request.message, value, character);
		const std::string number = std::to_string(value);

		Graph view;
		view.directed = false;
		std::vector<int> places, bits, digits;
		view.addNode("@What each place is worth", 10, 40);
		for (std::size_t i = 0; i < 8; i++) places.push_back(view.addNode("place " + std::to_string(i + 1), static_cast<int>(slotX(i, 8)), 105));
		view.addNode("@Bits", 10, 205);
		for (std::size_t i = 0; i < 8; i++) bits.push_back(view.addNode("bit " + std::to_string(i + 1), static_cast<int>(slotX(i, 8)), 270));
		view.addNode("@Hex digits, one for every four bits", 10, 370);
		for (std::size_t i = 0; i < 2; i++) digits.push_back(view.addNode(i ? "bits 5 to 8" : "bits 1 to 4", static_cast<int>(slotX(i, 2)), 435));
		tr.addView("One byte", view, -1, -1, false, "tree");
		tr.setPseudocode({ "for each place 128, 64, 32, 16, 8, 4, 2, 1:", "    if it fits into what is left: write 1 and subtract it", "    otherwise: write 0", "split the 8 bits into two groups of 4",
			"write each group as one hex digit: 0 to 9, then A to F" });
		tr.nodeLegend("current", "Looked at now");
		tr.nodeLegend("path", "This bit is 1");
		tr.nodeLegend("visited", "This bit is 0");
		tr.nodeLegend("frontier", "Group of four bits");

		for (std::size_t i = 0; i < 8; i++) tr.nodeLabel(places[i], std::to_string(128 >> i));
		tr.step(-1, "A computer stores everything as bits, and a bit is only 0 or 1. Eight bits are a byte. As in ordinary numbers, every place has a value, but here each place is worth twice as much as the one to its right.");
		tr.step(-1, character ? "Letters are stored as numbers too. A table that all computers share says that " + request.message + " is number " + number + ". Let us write " + number + " in bits."
			: "Let us write the number " + number + " in bits.");
		int left = value, ones = 0;
		std::string pattern, sum;
		for (std::size_t i = 0; i < 8; i++)
		{
			const int worth = 128 >> i;
			const std::string place = std::to_string(worth), before = std::to_string(left);
			const bool fits = worth <= left;
			tr.node(places[i], NodeState::Current);
			tr.nodeLabel(bits[i], fits ? "1" : "0");
			tr.node(bits[i], fits ? NodeState::Path : NodeState::Visited);
			pattern += fits ? '1' : '0';
			if (fits)
			{
				left -= worth;
				ones++;
				sum += (sum.empty() ? "" : " + ") + place;
			}
			tr.clearPanels();
			tr.panel("Still left", { std::to_string(left) });
			tr.step(fits ? 1 : 2, fits ? place + " fits into " + before + ", so this bit is 1. " + before + " - " + place + " = " + std::to_string(left) + " is left."
				: place + " does not fit into " + before + ", so this bit is 0.");
			tr.node(places[i], NodeState::Idle);
		}
		tr.clearPanels();
		tr.step(0, number + " in bits is " + pattern + "." + (ones > 1 ? " Check it by adding the places with a 1: " + sum + " = " + number + "." : ""));
		std::string hex;
		for (std::size_t g = 0; g < 2; g++)
		{
			const std::string four = pattern.substr(g * 4, 4);
			const int part = g ? value % 16 : value / 16;
			const char digit = "0123456789ABCDEF"[part];
			hex += digit;
			for (std::size_t i = 0; i < 8; i++) tr.node(bits[i], i / 4 == g ? NodeState::Frontier : pattern[i] == '1' ? NodeState::Path : NodeState::Visited);
			tr.nodeLabel(digits[g], std::string(1, digit));
			tr.node(digits[g], NodeState::Current);
			tr.step(4, std::string(g ? "The last four bits" : "Long rows of bits are hard to read, so people group them by four. The first four bits") + " are " + four + ", which is " + std::to_string(part)
				+ (part > 9 ? ". Hex has one sign for every value up to 15, and " + std::to_string(part) + " is written " + digit + "." : ". In hex that is simply " + std::string(1, digit) + "."));
			tr.node(digits[g], NodeState::Idle);
		}
		for (std::size_t i = 0; i < 8; i++) tr.node(bits[i], pattern[i] == '1' ? NodeState::Path : NodeState::Visited);
		const bool printable = value > ' ' && value <= '~';
		const std::string letter = printable ? std::string(1, static_cast<char>(value)) : "";
		tr.step(-1, number + ", " + pattern + " and " + hex + " are three ways to write the same byte." + (printable && !character ? " As text it is the character " + letter + "." : "")
			+ " One byte has 256 possible values, 0 to 255. Ciphers and hashes work on bytes like this one.", true);
		tr.setSummary((character ? request.message + " = " : "") + number + " = " + pattern + " in bits = " + hex + " in hex.");
		tr.result("number", number);
		tr.result("bits", pattern);
		tr.result("hex", hex);
		tr.result("ones", std::to_string(ones));
		tr.result("character", letter);
	}

	// ---- Remainders and primes

	namespace
	{
		const int mostRows = 6, sieveEnd = 50;

		void runSieve(Tracer& tr)
		{
			Graph view;
			view.directed = false;
			view.addNode("@The numbers 1 to 50", 10, 30);
			std::vector<int> cells{ -1 };
			for (int i = 1; i <= sieveEnd; i++) cells.push_back(view.addNode("", static_cast<int>(slotX(static_cast<std::size_t>((i - 1) % 10), 10)), 95 + 85 * ((i - 1) / 10)));
			tr.addView("Finding primes", view, -1, -1, false, "tree");
			tr.setPseudocode({ "write down the numbers 2 to 50", "for each number p that is not crossed out, while p \xC3\x97 p <= 50:", "    p is prime", "    cross out 2p, 3p, 4p, ...", "every number that is left is prime" });
			tr.nodeLegend("current", "Prime being used");
			tr.nodeLegend("frontier", "Crossed out now");
			tr.nodeLegend("cutside", "Crossed out: not prime");
			tr.nodeLegend("path", "Prime");
			const auto at = [&](int i) { return cells[static_cast<std::size_t>(i)]; };
			for (int i = 1; i <= sieveEnd; i++) tr.nodeLabel(at(i), std::to_string(i));
			tr.step(-1, "A prime is a number above 1 that only 1 and the number itself divide without a remainder. 7 is prime. 6 is not, because 2 and 3 divide it.");
			tr.node(at(1), NodeState::CutSide);
			tr.step(0, "To find all primes up to 50, write the numbers down and cross out what cannot be prime. 1 does not count as a prime.");
			std::vector<bool> crossed(sieveEnd + 1, false);
			for (int p = 2; p * p <= sieveEnd; p++)
			{
				if (crossed[static_cast<std::size_t>(p)]) continue;
				const std::string name = std::to_string(p);
				tr.node(at(p), NodeState::Current);
				tr.step(2, name + (p == 2 ? " is the first prime." : " was not crossed out, so no smaller number divides it: it is prime."));
				std::vector<int> fresh;
				for (int i = 2 * p; i <= sieveEnd; i += p) if (!crossed[static_cast<std::size_t>(i)])
				{
					crossed[static_cast<std::size_t>(i)] = true;
					fresh.push_back(i);
					tr.node(at(i), NodeState::Frontier);
				}
				tr.step(3, "Cross out every multiple of " + name + " that is still there: " + joined(fresh) + ".");
				for (int i : fresh) tr.node(at(i), NodeState::CutSide);
				tr.node(at(p), NodeState::Path);
			}
			std::vector<int> primes;
			for (int i = 2; i <= sieveEnd; i++) if (!crossed[static_cast<std::size_t>(i)])
			{
				primes.push_back(i);
				tr.node(at(i), NodeState::Path);
			}
			tr.step(4, "We can stop here. The next prime is 11, and 11 \xC3\x97 11 = 121 is more than 50. Every number that is left is prime.");
			tr.step(-1, "There are " + std::to_string(primes.size()) + " primes up to 50. Primes never run out. Multiplying two large ones is easy, but finding them again from the result is very hard. RSA encryption is built on this.", true);
			tr.setSummary("Primes up to 50: " + joined(primes) + ".");
			tr.result("count", std::to_string(primes.size()));
			tr.result("primes", joined(primes));
		}
	}

	std::string moduloProblem(const Request& request)
	{
		if (request.mode == "primes") return "";
		if (request.mode != "remainder") return "Choose remainders or primes.";
		if (request.size < 5 || request.size > 12) return "Choose a divisor from 5 to 12.";
		int number = 0;
		const int most = mostRows * request.size - 1;
		return readNumber(request.message, number) && number >= 0 && number <= most ? "" : "Type a whole number from 0 to " + std::to_string(most) + " when you divide by " + std::to_string(request.size) + ".";
	}

	void runModulo(const Request& request, Tracer& tr)
	{
		if (request.mode == "primes")
		{
			runSieve(tr);
			return;
		}
		int number = 0;
		readNumber(request.message, number);
		const int n = request.size, quotient = number / n, remainder = number % n;
		const std::string text = std::to_string(number), by = std::to_string(n), rest = std::to_string(remainder);

		Graph view;
		view.directed = false;
		view.addNode("@Rows of " + by + ". The small number is the remainder", 10, 30);
		std::vector<int> cells;
		for (int i = 0; i <= number; i++) cells.push_back(view.addNode(std::to_string(i % n), static_cast<int>(slotX(static_cast<std::size_t>(i % n), static_cast<std::size_t>(n))), 95 + 72 * (i / n)));
		tr.addView("Counting in rows", view, -1, -1, false, "tree");
		tr.setPseudocode({ "a mod n:", "    while a is at least n:", "        a \xE2\x86\x90 a - n", "    return a" });
		tr.nodeLegend("current", "The number");
		tr.nodeLegend("frontier", "Row being filled");
		tr.nodeLegend("path", "Same remainder");

		tr.step(-1, "Share " + text + " sweets among " + by + " children. What is left over is the remainder. It is written " + text + " mod " + by + ", and mod is short for modulo.");
		for (int row = 0; row <= quotient; row++)
		{
			const int from = row * n, to = std::min(number, from + n - 1);
			for (int i = from; i <= to; i++)
			{
				tr.nodeLabel(cells[static_cast<std::size_t>(i)], std::to_string(i));
				tr.node(cells[static_cast<std::size_t>(i)], NodeState::Frontier);
			}
			const bool full = to == from + n - 1;
			tr.step(row == 0 ? 0 : 2, (row == 0 ? "Count from 0 in rows of " + by + "." : std::to_string(from) + " starts a new row, below the 0. After every " + by + " numbers the counting begins again on the left.")
				+ (full && row < quotient ? " This row is full." : " We stop at " + text + "."));
			for (int i = from; i <= to; i++) tr.node(cells[static_cast<std::size_t>(i)], NodeState::Idle);
		}
		tr.node(cells.back(), NodeState::Current);
		const std::string split = text + " = " + std::to_string(quotient) + " \xC3\x97 " + by + " + " + rest;
		tr.step(3, text + " is in column " + rest + ", after " + amount(static_cast<std::size_t>(quotient), "full row", "full rows") + ": " + split + ". So " + text + " mod " + by + " = " + rest + ".");
		std::vector<int> same;
		for (int i = remainder; i <= number; i += n)
		{
			same.push_back(i);
			if (i != number) tr.node(cells[static_cast<std::size_t>(i)], NodeState::Path);
		}
		if (same.size() > 1) tr.step(3, "All numbers in this column have the same remainder: " + joined(same) + ". Adding " + by + " changes the row, but never the column.");
		tr.step(-1, std::string(n == 12 ? "A clock works like this: " + text + " hours after midnight or noon it shows " + (remainder ? rest : "12") + ". " : n == 7 ? "The days of the week work like this: " + text + " days from now it is the same day of the week as " + (remainder ? amount(static_cast<std::size_t>(remainder), "day", "days") + " from now. " : "today. ") : "")
			+ "A remainder is always smaller than the number you divide by. Ciphers use this to stay in range: after Z, the Caesar cipher begins again at A, because it counts mod 26.", true);
		tr.setSummary(text + " mod " + by + " = " + rest + ", because " + split + ".");
		tr.result("number", text);
		tr.result("by", by);
		tr.result("quotient", std::to_string(quotient));
		tr.result("remainder", rest);
		tr.result("same", joined(same));
	}

	// ---- Data points and features

	namespace
	{
		struct Fruit
		{
			bool apple;
			PlotPoint at;
		};
		const std::vector<Fruit> fruits{
			{ false, { 3, 2 } }, { false, { 4, 3 } }, { false, { 2.5, 3.5 } }, { false, { 5, 2 } }, { false, { 4.5, 4.2 } }, { false, { 6, 5 } },
			{ true, { 7, 7 } }, { true, { 8, 6 } }, { true, { 6.5, 8 } }, { true, { 8.5, 8 } }, { true, { 5.5, 7 } }, { true, { 7.5, 5 } },
		};
	}

	std::string dataPointsProblem(const Request& request)
	{
		if (request.clusters != 1 && request.clusters != 3 && request.clusters != 5) return "Choose 1, 3 or 5 neighbours.";
		std::vector<PlotPoint> read;
		if (request.points.empty()) return "Type the size and the sweetness of the new fruit, such as 6 6.";
		const std::string problem = parsePlotPoints(request.points, 10, 10, read);
		return !problem.empty() ? problem : read.size() == 1 ? "" : "Type one fruit only: its size and its sweetness, such as 6 6.";
	}

	void runDataPoints(const Request& request, Tracer& tr)
	{
		std::vector<PlotPoint> read;
		parsePlotPoints(request.points, 10, 10, read);
		const PlotPoint fruit = read.at(0);
		const std::size_t k = static_cast<std::size_t>(request.clusters);

		PlotView plot(0, 10, 0, 10, "size", "sweetness");
		std::vector<int> links, dots;
		for (std::size_t i = 0; i < k; i++) links.push_back(plot.line("Neighbour " + std::to_string(i + 1)));
		for (const Fruit& f : fruits) dots.push_back(plot.point(f.apple ? "A" : "L", f.at));
		const int unknown = plot.marker("?");
		plot.addTo(tr, "Fruit as points");
		tr.setPseudocode({ "describe every example with numbers (features)", "draw each example as a point", "for a new example:", "    find the k nearest points", "    choose the answer that most of them have" });
		tr.nodeLegend("current", "Looked at now");
		tr.nodeLegend("path", "One of the nearest");
		const auto colour = [&](std::size_t i) { tr.node(dots[i], fruits[i].apple ? NodeState::Path0 : NodeState::Path1); };
		for (std::size_t i = 0; i < fruits.size(); i++) colour(i);
		const auto place = [](const PlotPoint& p) { return "size " + plotNumber(p.x) + ", sweetness " + plotNumber(p.y); };

		tr.step(-1, "Is it a lemon or an apple? You see and taste it, but a computer needs numbers. Here every fruit gets two, from 0 to 10: its size and its sweetness. Such a number is called a feature.");
		tr.node(dots[0], NodeState::Current);
		tr.step(1, "This lemon has " + place(fruits[0].at) + ". The two numbers say where its point goes: " + plotNumber(fruits[0].at.x) + " to the right and " + plotNumber(fruits[0].at.y) + " up.");
		colour(0);
		tr.node(dots[6], NodeState::Current);
		tr.step(1, "This apple has " + place(fruits[6].at) + ". It is larger and sweeter, so its point is further right and higher.");
		colour(6);
		tr.step(1, "With all " + std::to_string(fruits.size()) + " fruits drawn you can see a pattern. The lemons (L) gather at the lower left, the apples (A) at the upper right. Similar things lie close together.");
		tr.nodeLabel(unknown, plotAt(fruit));
		tr.node(unknown, NodeState::Current);
		tr.step(2, "Now a new fruit arrives: " + place(fruit) + ". Nobody tells us what it is. Its neighbours can help.");

		struct Near
		{
			std::size_t index;
			double distance;
		};
		std::vector<Near> near;
		for (std::size_t i = 0; i < fruits.size(); i++) near.push_back({ i, std::hypot(fruits[i].at.x - fruit.x, fruits[i].at.y - fruit.y) });
		std::stable_sort(near.begin(), near.end(), [](const Near& a, const Near& b) { return a.distance < b.distance; });
		std::size_t apples = 0;
		std::vector<std::string> list;
		for (std::size_t i = 0; i < k; i++)
		{
			const Fruit& f = fruits[near[i].index];
			apples += f.apple;
			const std::string kind = f.apple ? "apple" : "lemon", far = plotNumber(near[i].distance, 2);
			tr.nodeLabel(links[i], plotLine(fruit, f.at));
			tr.node(links[i], NodeState::Path);
			list.push_back(kind + ", " + far);
			tr.panel("Nearest points and their distance", list);
			tr.step(3, (i == 0 ? "The nearest point is " : "Next comes ") + std::string(f.apple ? "an " : "a ") + kind + ", " + far + " away.");
		}
		const std::size_t lemons = k - apples;
		const bool apple = apples > lemons;
		const std::string answer = apple ? "apple" : "lemon";
		tr.step(4, (k == 1 ? "We ask only the nearest point, and it is " + std::string(apple ? "an " : "a ") + answer + "." : "The " + std::to_string(k) + " nearest points vote: " + amount(lemons, "lemon", "lemons") + " and " + amount(apples, "apple", "apples") + ".")
			+ " So the new fruit is probably " + (apple ? "an " : "a ") + answer + ".");
		tr.step(-1, "This method is called k nearest neighbours. It can be wrong, for example when the nearest point is an unusual one. More neighbours and more examples make it safer. Every AI lesson starts like this: with examples turned into numbers.", true);
		tr.setSummary("The new fruit is probably " + std::string(apple ? "an " : "a ") + answer + ": " + amount(lemons, "lemon", "lemons") + " and " + amount(apples, "apple", "apples") + " among the nearest " + std::to_string(k) + ".");
		tr.result("answer", answer);
		tr.result("lemons", std::to_string(lemons));
		tr.result("apples", std::to_string(apples));
		tr.result("nearest", plotNumber(near[0].distance, 2));
		tr.result("k", std::to_string(k));
	}

	// ---- Learning from mistakes

	void runLearning(const Request& request, Tracer& tr)
	{
		const double rate = request.rate == "small" ? 0.02 : request.rate == "large" ? 0.5 : 0.1, truth = 3;
		const std::vector<PlotPoint> trips{ { 1, 3 }, { 2, 6 }, { 3, 9 } };
		const int mostRounds = 4;

		PlotView plot(0, 4, 0, 12, "distance in km", "price");
		const int model = plot.curve("What the model guesses"), error = plot.line("Mistake");
		std::vector<int> dots;
		for (const PlotPoint& trip : trips) dots.push_back(plot.point("", trip));
		plot.addTo(tr, "Taxi trips and the model");
		tr.setPseudocode({ "w \xE2\x86\x90 a first guess", "for each example, again and again:", "    guess \xE2\x86\x90 w \xC2\xB7 x", "    mistake \xE2\x86\x90 right answer - guess", "    w \xE2\x86\x90 w + rate \xC2\xB7 mistake \xC2\xB7 x" });
		tr.nodeLegend("path", "What the model guesses");
		tr.nodeLegend("cycle", "The mistake");
		tr.nodeLegend("current", "Example being looked at");

		double w = 0.5;
		const auto draw = [&]()
		{
			tr.nodeLabel(model, plotCurve({ { 0, 0 }, { 4, 4 * w } }));
			tr.node(model, NodeState::Path);
		};
		std::vector<std::string> mistakes;
		const auto panels = [&]()
		{
			tr.clearPanels();
			tr.panel("w", { plotNumber(w, 3) });
			if (!mistakes.empty()) tr.panel("Mistakes so far", mistakes);
		};
		tr.step(-1, "Three taxi trips: 1 km cost 3, 2 km cost 6 and 3 km cost 9. We want a program that guesses the price of any trip. Nobody tells it the rule. It has to learn it from these examples.");
		draw();
		panels();
		tr.step(0, "The model is very simple: price = w \xC3\x97 distance. The number w is what it has to learn. It starts with a poor guess, w = 0.5. The line shows what it would answer.");
		int rounds = 0, updates = 0;
		bool learned = false;
		while (rounds < mostRounds && !learned && std::fabs(w - truth) < 20)
		{
			rounds++;
			for (std::size_t i = 0; i < trips.size(); i++)
			{
				const PlotPoint& trip = trips[i];
				const double guess = w * trip.x, miss = trip.y - guess;
				const std::string distance = plotNumber(trip.x), wrong = plotNumber(std::fabs(miss), 3);
				tr.node(dots[i], NodeState::Current);
				tr.nodeLabel(error, plotLine({ trip.x, guess }, trip));
				tr.node(error, NodeState::Cycle);
				mistakes.push_back(plotNumber(miss, 3));
				panels();
				tr.step(3, (i == 0 ? "Round " + std::to_string(rounds) + ". " : "") + distance + " km: the model guesses " + plotNumber(w, 3) + " \xC3\x97 " + distance + " = " + plotNumber(guess, 3) + ". The right price is " + plotNumber(trip.y)
					+ ", so the guess is " + wrong + (miss > 0 ? " too low." : " too high."));
				const double next = w + rate * miss * trip.x;
				const std::string sum = plotNumber(w, 3) + (miss < 0 ? " - " : " + ") + plotNumber(rate, 2) + " \xC3\x97 " + wrong + " \xC3\x97 " + distance + " = " + plotNumber(next, 3) + "." + (updates == 0 ? " A large mistake moves it a lot, a small one only a little." : "");
				w = next;
				updates++;
				tr.nodeLabel(error, "");
				draw();
				panels();
				tr.step(4, "So w goes " + std::string(miss > 0 ? "up" : "down") + ": " + sum);
				tr.node(dots[i], NodeState::Idle);
			}
			learned = std::fabs(w - truth) < 0.02;
		}
		std::string outcome;
		const std::string now = plotNumber(w, 3), many = amount(static_cast<std::size_t>(rounds), "round", "rounds");
		if (learned) outcome = "After " + many + " w is " + now + ", very close to 3. The model has found the price of a kilometre.";
		else if (request.rate == "large") outcome = "After " + many + " w is " + now + ", further from 3 than at the start. The steps are so large that every correction overshoots, and the mistakes grow.";
		else outcome = "After " + many + " w is " + now + ". It moves towards 3, but with such small steps it needs many more rounds.";
		tr.step(-1, outcome, true);
		tr.step(-1, "A trip of 3.5 km was not among the examples. The model guesses " + plotNumber(w, 3) + " \xC3\x97 3.5 = " + plotNumber(3.5 * w, 2) + "; the right price is 10.5. "
			"Guess, measure the mistake, correct a little, repeat: large AI models learn in the same way, with billions of numbers instead of one.", true);
		tr.setSummary(outcome);
		tr.result("w", plotNumber(w, 3));
		tr.result("rounds", std::to_string(rounds));
		tr.result("updates", std::to_string(updates));
		tr.result("guess", plotNumber(3.5 * w, 2));
		tr.result("rate", plotNumber(rate, 2));
		tr.result("outcome", learned ? "learned" : request.rate == "large" ? "worse" : "slow");
	}
}
