//! @copyright 2022-2026 Ali Ibrahim. Licensed under the MIT License (see LICENSE).
//! @author Ali Ibrahim
//!
//! A tiny neural network learns XOR (or AND, OR), step by step: one example forward and backward
//! in detail, then the training summed up as a loss curve, then the four answers.
//!
//! The network is drawn with the "network" layout: a unit's label is "value|shift|delta" and a
//! wire's label is "weight|gradient"; parts that are not known yet are left empty.

#include <algorithm>
#include <cmath>
#include <string>
#include <vector>

#include "Plot.h"
#include "stepgraph/Algorithms.h"
#include "stepgraph/SmallNetwork.h"

namespace stepgraph
{
	namespace
	{
		const int maxEpochs = 5000;
		const double closeEnough = 0.2; // training stops when every answer is this close

		struct Example
		{
			SmallNetwork::Input x;
			double wanted;
		};

		std::vector<Example> examplesOf(const std::string& task)
		{
			std::vector<Example> out;
			for (int a = 0; a < 2; a++)
			{
				for (int b = 0; b < 2; b++) out.push_back({ { double(a), double(b) }, double(task == "and" ? a & b : task == "or" ? a | b : a ^ b) });
			}
			return out;
		}

		std::string num(double value, int digits = 2) { return plotNumber(value, digits); }
		//! A number after a multiplication sign: negative ones go in brackets.
		std::string factor(double value, int digits = 2) { return value < 0 ? "(" + num(value, digits) + ")" : num(value, digits); }
		std::string inputText(const Example& e) { return "(" + num(e.x[0]) + ", " + num(e.x[1]) + ")"; }

		const std::vector<std::string> pseudocode{
			"start with small random weights",
			"for each example, again and again:",
			"    forward: unit \xE2\x86\x90 sigmoid(sum of weight \xC2\xB7 input + shift)",
			"    loss \xE2\x86\x90 (wanted - output)\xC2\xB2 / 2",
			"    backward: delta of the output, then of each hidden unit",
			"    gradient of a weight \xE2\x86\x90 delta \xC2\xB7 what flows through it",
			"    weight \xE2\x86\x90 weight - rate \xC2\xB7 gradient",
			"stop when every answer is close",
		};

		//! The drawing of the network. Wire order: both inputs to hidden unit 1, 2, ..., then hidden to output.
		class Drawing
		{
		public:
			Drawing(Tracer& tracer, const SmallNetwork& network) : tr(tracer), count(network.in.size())
			{
				Graph view;
				view.directed = true;
				for (int i = 0; i < 2; i++) inputs.push_back(view.addNode("Input " + std::to_string(i + 1), 90, 200 + 190 * i));
				for (std::size_t h = 0; h < count; h++) hidden.push_back(view.addNode("Hidden " + std::to_string(h + 1), 440, 275 + (static_cast<double>(h) - (static_cast<double>(count) - 1) / 2) * (count == 4 ? 118 : 160)));
				output = view.addNode("Output", 780, 275);
				for (std::size_t h = 0; h < count; h++) for (int i = 0; i < 2; i++) inWires.push_back(view.addEdge(inputs[static_cast<std::size_t>(i)], hidden[h]));
				for (std::size_t h = 0; h < count; h++) outWires.push_back(view.addEdge(hidden[h], output));
				index = tr.addView("The network", view, -1, -1, false, "network");
				weights(network);
			}

			void weights(const SmallNetwork& n)
			{
				for (std::size_t h = 0; h < count; h++)
				{
					for (std::size_t i = 0; i < 2; i++) tr.edgeLabel(inWires[h * 2 + i], num(n.in[h][i]) + "|");
					tr.edgeLabel(outWires[h], num(n.out[h]) + "|");
				}
			}

			void clearUnits(const SmallNetwork& n)
			{
				for (int id : inputs) { tr.nodeLabel(id, ""); tr.node(id, NodeState::Idle); }
				for (std::size_t h = 0; h < count; h++) { tr.nodeLabel(hidden[h], "|" + num(n.hiddenShift[h]) + "|"); tr.node(hidden[h], NodeState::Idle); }
				tr.nodeLabel(output, "|" + num(n.outShift) + "|");
				tr.node(output, NodeState::Idle);
				wires(EdgeState::Idle);
			}

			void wires(EdgeState state) { for (int id : inWires) tr.edge(id, state); for (int id : outWires) tr.edge(id, state); }

			void setInputs(const Example& e)
			{
				for (std::size_t i = 0; i < 2; i++) { tr.nodeLabel(inputs[i], num(e.x[i])); tr.node(inputs[i], NodeState::Visited); }
			}

			//! All values of one example at once.
			void setAll(const SmallNetwork& n, const Example& e, const SmallNetwork::Pass& p)
			{
				setInputs(e);
				for (std::size_t h = 0; h < count; h++) { tr.nodeLabel(hidden[h], num(p.hidden[h]) + "|" + num(n.hiddenShift[h]) + "|"); tr.node(hidden[h], NodeState::Visited); }
				tr.nodeLabel(output, num(p.output) + "|" + num(n.outShift) + "|");
			}

			Tracer& tr;
			std::size_t count;
			std::vector<int> inputs, hidden, inWires, outWires;
			int output{ -1 }, index{ -1 };
		};
	}

	std::string neuralNetworkProblem(const Request& request)
	{
		if (request.data != "xor" && request.data != "and" && request.data != "or") return "Choose what the network should learn.";
		if (request.clusters < 2 || request.clusters > 4) return "Choose from 2 to 4 hidden units.";
		if (request.rate != "0.5" && request.rate != "1" && request.rate != "2") return "Choose a learning rate.";
		if (request.seed < 1 || request.seed > 1000000) return "Choose a seed from 1 to 1000000.";
		if (request.item < 1 || request.item > 4) return "Choose one of the four examples.";
		return "";
	}

	void runNeuralNetwork(const Request& request, Tracer& tr)
	{
		const std::vector<Example> examples = examplesOf(request.data);
		const Example& shown = examples[static_cast<std::size_t>(request.item - 1)];
		const double rate = request.rate == "0.5" ? 0.5 : request.rate == "1" ? 1 : 2;
		SmallNetwork network(static_cast<std::size_t>(request.clusters), request.seed);
		const std::string task = request.data == "and" ? "AND" : request.data == "or" ? "OR" : "XOR";
		const std::string rule = request.data == "and" ? "1 only when both inputs are 1" : request.data == "or" ? "1 when at least one input is 1" : "1 when exactly one input is 1";

		// Train a copy first: the loss curve needs to know how far its axis goes.
		std::vector<double> losses;
		SmallNetwork trained = network;
		int epochs = 0;
		bool learned = false;
		const auto worst = [&](const SmallNetwork& n)
		{
			double most = 0;
			for (const Example& e : examples) most = std::max(most, std::fabs(n.pass(e.x, e.wanted).output - e.wanted));
			return most;
		};
		const auto averageLoss = [&](const SmallNetwork& n)
		{
			double sum = 0;
			for (const Example& e : examples) sum += n.pass(e.x, e.wanted).loss;
			return sum / static_cast<double>(examples.size());
		};
		losses.push_back(averageLoss(trained));
		std::vector<SmallNetwork> history{ trained };
		while (epochs < maxEpochs && !learned)
		{
			for (const Example& e : examples) trained.update(e.x, trained.pass(e.x, e.wanted), rate);
			epochs++;
			losses.push_back(averageLoss(trained));
			history.push_back(trained);
			learned = worst(trained) < closeEnough;
		}

		// ---- One example in detail
		Drawing net(tr, network);
		net.clearUnits(network);
		PlotView plot(0, epochs, 0, std::max(0.16, *std::max_element(losses.begin(), losses.end()) * 1.1), "rounds of training", "loss");
		const int curve = plot.curve("Average loss");
		const int plotIndex = plot.addTo(tr, "The loss during training");
		tr.useView(net.index);
		tr.setPseudocode(pseudocode);
		tr.nodeLegend("current", "Being worked out");
		tr.nodeLegend("frontier", "Used in this step");
		tr.nodeLegend("visited", "Known value");
		tr.nodeLegend("path", "Right answer");
		tr.nodeLegend("cutside", "Wrong answer");
		tr.edgeLegend("considering", "Weight in use");
		std::vector<std::string> table;
		for (const Example& e : examples) table.push_back(inputText(e) + " \xE2\x86\x92 " + num(e.wanted));
		tr.panel("What to learn: " + task, table);
		tr.step(0, "This network should learn " + task + ": the answer is " + rule + ". Each line carries a weight, thick for a big one and dashed for a negative one. They start random, so it knows nothing yet. Under each unit, b is its own shift.");

		const SmallNetwork::Pass p = network.pass(shown.x, shown.wanted);
		net.setInputs(shown);
		tr.step(1, "Take one example: " + inputText(shown) + ", where the right answer is " + num(shown.wanted) + ". Put the two numbers on the inputs.");
		for (std::size_t h = 0; h < net.count; h++)
		{
			net.wires(EdgeState::Idle);
			for (std::size_t i = 0; i < 2; i++) { tr.edge(net.inWires[h * 2 + i], EdgeState::Considering); tr.node(net.inputs[i], NodeState::Frontier); }
			tr.nodeLabel(net.hidden[h], num(p.hidden[h]) + "|" + num(network.hiddenShift[h]) + "|");
			tr.node(net.hidden[h], NodeState::Current);
			tr.step(2, "Forward, hidden unit " + std::to_string(h + 1) + ": " + num(network.in[h][0]) + "\xC2\xB7" + num(shown.x[0]) + " + " + factor(network.in[h][1]) + "\xC2\xB7" + num(shown.x[1]) + " + " + factor(network.hiddenShift[h])
				+ " = " + num(p.hiddenSum[h]) + ". The sigmoid squeezes that between 0 and 1: " + num(p.hidden[h]) + ".");
			tr.node(net.hidden[h], NodeState::Visited);
		}
		net.wires(EdgeState::Idle);
		for (std::size_t i = 0; i < 2; i++) tr.node(net.inputs[i], NodeState::Visited);
		std::string sum;
		for (std::size_t h = 0; h < net.count; h++)
		{
			tr.edge(net.outWires[h], EdgeState::Considering);
			tr.node(net.hidden[h], NodeState::Frontier);
			sum += (h ? " + " + factor(network.out[h]) : num(network.out[h])) + "\xC2\xB7" + num(p.hidden[h]);
		}
		tr.nodeLabel(net.output, num(p.output) + "|" + num(network.outShift) + "|");
		tr.node(net.output, NodeState::Current);
		tr.step(2, "Forward, output: " + sum + " + " + factor(network.outShift) + " = " + num(p.outputSum) + ", and the sigmoid gives " + num(p.output) + ". That is the network's answer.");
		net.wires(EdgeState::Idle);
		for (int id : net.hidden) tr.node(id, NodeState::Visited);
		tr.step(3, "The right answer is " + num(shown.wanted) + ", so the loss is (" + num(shown.wanted) + " - " + num(p.output) + ")\xC2\xB2 / 2 = " + num(p.loss, 3) + ". Training means making this smaller.");

		tr.nodeLabel(net.output, num(p.output) + "|" + num(network.outShift) + "|" + num(p.outputDelta, 3));
		tr.step(4, "Backward, output: its delta (\xCE\xB4) says how the loss changes with its sum: (" + num(p.output) + " - " + num(shown.wanted) + ") \xC2\xB7 " + num(p.output) + " \xC2\xB7 (1 - " + num(p.output) + ") = " + num(p.outputDelta, 3) + ".");
		tr.node(net.output, NodeState::Visited);
		for (std::size_t h = 0; h < net.count; h++)
		{
			net.wires(EdgeState::Idle);
			tr.edge(net.outWires[h], EdgeState::Considering);
			tr.node(net.output, NodeState::Frontier);
			tr.nodeLabel(net.hidden[h], num(p.hidden[h]) + "|" + num(network.hiddenShift[h]) + "|" + num(p.hiddenDelta[h], 3));
			tr.node(net.hidden[h], NodeState::Current);
			tr.step(4, "Backward, hidden unit " + std::to_string(h + 1) + ": the output's delta comes back through the weight " + num(network.out[h]) + ": " + num(p.outputDelta, 3) + " \xC2\xB7 " + factor(network.out[h]) + " \xC2\xB7 " + num(p.hidden[h])
				+ " \xC2\xB7 (1 - " + num(p.hidden[h]) + ") = " + num(p.hiddenDelta[h], 3) + ". That is its share of the blame.");
			tr.node(net.hidden[h], NodeState::Visited);
		}
		tr.node(net.output, NodeState::Visited);
		net.wires(EdgeState::Considering);
		for (std::size_t h = 0; h < net.count; h++)
		{
			for (std::size_t i = 0; i < 2; i++) tr.edgeLabel(net.inWires[h * 2 + i], num(network.in[h][i]) + "|" + num(p.hiddenDelta[h] * shown.x[i], 3));
			tr.edgeLabel(net.outWires[h], num(network.out[h]) + "|" + num(p.outputDelta * p.hidden[h], 3));
		}
		tr.step(5, "Every weight's gradient is the delta of the unit it leads to, times what flows through it. An input of 0 gives a gradient of 0: that weight had no part in this answer.");
		const SmallNetwork old = network;
		network.update(shown.x, p, rate);
		net.weights(network);
		net.clearUnits(network);
		net.wires(EdgeState::Considering);
		tr.step(6, "Move every weight a little against its gradient, times the learning rate " + num(rate) + ". For example, the first weight to the output goes from " + num(old.out[0], 3) + " to " + num(network.out[0], 3) + ".");
		net.wires(EdgeState::Idle);
		const SmallNetwork::Pass again = network.pass(shown.x, shown.wanted);
		net.setAll(network, shown, again);
		tr.node(net.output, NodeState::Current);
		tr.step(3, "Try the same example again: the answer is now " + num(again.output, 3) + " instead of " + num(p.output, 3) + ", and the loss " + num(again.loss, 4) + " instead of " + num(p.loss, 4) + ". A tiny step, but in the right direction.");

		// ---- Training, summed up as a curve
		tr.useView(plotIndex);
		const auto answers = [&](const SmallNetwork& n)
		{
			std::vector<std::string> out;
			for (const Example& e : examples) out.push_back(inputText(e) + ": " + num(n.pass(e.x, e.wanted).output) + ", wanted " + num(e.wanted));
			return out;
		};
		std::vector<int> stops;
		for (int e : { 1, 2, 5, 10, 20, 50, 100, 200, 500, 1000, 2000 }) if (e < epochs) stops.push_back(e);
		stops.push_back(epochs);
		tr.clearPanels();
		for (int stop : stops)
		{
			std::vector<PlotPoint> points;
			for (int k = 0; k <= 80; k++)
			{
				const int e = static_cast<int>(std::lround(static_cast<double>(stop) * k / 80));
				if (points.empty() || points.back().x < e) points.push_back({ double(e), losses[static_cast<std::size_t>(e)] });
			}
			tr.nodeLabel(curve, plotCurve(points));
			tr.node(curve, NodeState::Path);
			tr.panel("Answers now", answers(history[static_cast<std::size_t>(stop)]));
			tr.step(stop == epochs ? 7 : 1, "After " + std::to_string(stop) + (stop == 1 ? " round" : " rounds") + " through all four examples the average loss is " + num(losses[static_cast<std::size_t>(stop)], 4)
				+ (stop != epochs ? "." : learned ? ", and every answer is close to the right one. Training stops." : ". The answers are still not all right, so training is stopped here."));
		}

		// ---- The trained network answers
		tr.useView(net.index);
		network = trained;
		net.weights(network);
		int right = 0;
		std::string outputs;
		for (const Example& e : examples)
		{
			const SmallNetwork::Pass answer = network.pass(e.x, e.wanted);
			const bool ok = (answer.output > 0.5) == (e.wanted > 0.5);
			right += ok;
			net.clearUnits(network);
			net.setAll(network, e, answer);
			tr.node(net.output, ok ? NodeState::Path : NodeState::CutSide);
			outputs += (outputs.empty() ? "" : " ") + num(answer.output, 4);
			tr.step(2, "The trained network on " + inputText(e) + ": it answers " + num(answer.output) + ", which rounds to " + num(answer.output > 0.5 ? 1 : 0) + ". " + (ok ? "Right." : "Wrong: it should be " + num(e.wanted) + "."));
		}
		const std::string rounds = std::to_string(epochs) + " rounds";
		const std::string outcome = learned
			? "After " + rounds + " of training the network answers all four examples of " + task + " correctly."
			: right == 4 ? "After " + rounds + " all four answers of " + task + " round to the right value, but not all of them are clear yet. A larger learning rate would get there sooner."
			: "After " + rounds + " the network still gets " + std::to_string(4 - right) + " of the four examples wrong. It is stuck in a poor valley of the loss; another seed or more hidden units usually helps.";
		tr.step(7, outcome + (request.data == "xor" ? " A single perceptron cannot do this, because no straight line separates the answers; the hidden units make it possible." : " This task is easy: even a single perceptron can learn it."), true);
		tr.setSummary(outcome);
		tr.result("learned", learned ? "true" : "false");
		tr.result("epochs", std::to_string(epochs));
		tr.result("right", std::to_string(right));
		tr.result("outputs", outputs);
		tr.result("firstLoss", num(p.loss, 6));
		tr.result("secondLoss", num(again.loss, 6));
	}
}
