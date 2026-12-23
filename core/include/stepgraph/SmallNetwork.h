//! @copyright 2022-2026 Ali Ibrahim. Licensed under the MIT License (see LICENSE).
//! @author Ali Ibrahim
//!
//! A neural network with two inputs, one hidden layer and one output, all sigmoid units, trained
//! by backpropagation on one example at a time. Small enough to follow every number.

#ifndef STEPGRAPH_SMALL_NETWORK_H
#define STEPGRAPH_SMALL_NETWORK_H

#include <array>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <random>
#include <vector>

namespace stepgraph
{
	class SmallNetwork
	{
	public:
		using Input = std::array<double, 2>;

		//! What one example leads to: the units' outputs, the loss (y - output)^2 / 2, and each
		//! unit's delta (how the loss changes with its weighted sum).
		struct Pass
		{
			std::vector<double> hiddenSum, hidden, hiddenDelta;
			double outputSum{ 0 }, output{ 0 }, loss{ 0 }, outputDelta{ 0 };
		};

		//! Weights and shifts start between -1 and 1, from the seed.
		SmallNetwork(std::size_t hiddenUnits, int seed) : in(hiddenUnits), hiddenShift(hiddenUnits), out(hiddenUnits)
		{
			std::mt19937 engine(static_cast<std::uint32_t>(seed));
			const auto next = [&]() { return static_cast<double>(engine()) / 2147483648.0 - 1; };
			for (Input& weights : in) for (double& w : weights) w = next();
			for (double& b : hiddenShift) b = next();
			for (double& w : out) w = next();
			outShift = next();
		}

		static double sigmoid(double x) { return 1 / (1 + std::exp(-x)); }

		//! Forward and backward for one example, without changing the weights.
		Pass pass(const Input& x, double wanted) const
		{
			Pass p;
			p.outputSum = outShift;
			for (std::size_t h = 0; h < in.size(); h++)
			{
				p.hiddenSum.push_back(in[h][0] * x[0] + in[h][1] * x[1] + hiddenShift[h]);
				p.hidden.push_back(sigmoid(p.hiddenSum[h]));
				p.outputSum += out[h] * p.hidden[h];
			}
			p.output = sigmoid(p.outputSum);
			p.loss = (wanted - p.output) * (wanted - p.output) / 2;
			p.outputDelta = (p.output - wanted) * p.output * (1 - p.output);
			for (std::size_t h = 0; h < in.size(); h++) p.hiddenDelta.push_back(p.outputDelta * out[h] * p.hidden[h] * (1 - p.hidden[h]));
			return p;
		}

		//! One step of gradient descent with the gradients of `p`: a weight's gradient is the delta
		//! of the unit it leads to, times what flows through it.
		void update(const Input& x, const Pass& p, double rate)
		{
			for (std::size_t h = 0; h < in.size(); h++)
			{
				in[h][0] -= rate * p.hiddenDelta[h] * x[0];
				in[h][1] -= rate * p.hiddenDelta[h] * x[1];
				hiddenShift[h] -= rate * p.hiddenDelta[h];
				out[h] -= rate * p.outputDelta * p.hidden[h];
			}
			outShift -= rate * p.outputDelta;
		}

		std::vector<Input> in;           //!< in[h][i]: from input i to hidden unit h
		std::vector<double> hiddenShift; //!< the shift (bias) of each hidden unit
		std::vector<double> out;         //!< out[h]: from hidden unit h to the output
		double outShift{ 0 };
	};
}
#endif // !STEPGRAPH_SMALL_NETWORK_H
