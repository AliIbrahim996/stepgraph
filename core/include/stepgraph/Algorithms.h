//! @copyright 2022-2026 Ali Ibrahim. Licensed under the MIT License (see LICENSE).
//! @author Ali Ibrahim
//!
//! The public entry points of the core: the algorithm catalogue, the request format, and the
//! algorithms themselves.

#ifndef STEPGRAPH_ALGORITHMS_H
#define STEPGRAPH_ALGORITHMS_H

#include <array>
#include <cstdint>
#include <string>
#include <utility>
#include <vector>

#include "Graph.h"
#include "Trace.h"

namespace stepgraph
{
	//! Everything one simulation run needs.
	struct Request
	{
		//! Catalogue id of the algorithm to run ("bfs", "maxflow", "queens", ...).
		std::string algorithm;
		//! The graph to run on. Empty for puzzles that do not use one.
		Graph graph;
		//! Start vertex, or -1 when the algorithm does not need one.
		int source{ -1 };
		//! Goal vertex, or -1 for none (for BFS / DFS / Dijkstra: explore everything).
		int target{ -1 };
		//! "euclidean", "manhattan" or "zero" (A* and greedy best-first).
		std::string heuristic{ "euclidean" };
		//! Canvas units that count as one unit of edge weight for the heuristics.
		double heuristicScale{ 50.0 };
		//! How max-flow looks for augmenting paths: "bfs", "dfs" or "widest".
		std::string strategy{ "bfs" };
		//! Board size for the N-queens puzzle.
		int size{ 8 };
		//! TSP method: "exact", "nearest" or "2opt".
		std::string method{ "exact" };
		//! Cipher mode: "encrypt", "decrypt" or (Caesar only) "crack".
		std::string mode{ "encrypt" };
		//! SHA-256 view: "hash" or "avalanche"; round detail: "grouped" or "every".
		std::string rounds{ "grouped" };
		//! Password hashing: chosen account and PBKDF2 iteration count.
		std::string account{ "alice" };
		int iterations{ 4 };
		//! Caesar shift, 1 to 25.
		int shift{ 3 };
		//! Text a cipher works on (UTF-8). Read to the end of its line, so it may contain spaces.
		std::string message;
		//! Vigenère key; only its English letters count. Read to the end of its line.
		std::string key;
		//! Second message and crib for the XOR key reuse demonstration.
		std::string message2;
		std::string crib;
		//! HMAC verify mode: the key the receiver uses. Read to the end of its line.
		std::string key2;
		//! XOR key style, deterministic pad seed, and crib position.
		std::string pad{ "pad" };
		int seed{ 42 };
		int cribAt{ 0 };
		//! RSA: the primes p and q as typed (checked in validate()), and the public exponent
		//! ("auto" or a number from the drop-down). Diffie-Hellman uses p too.
		std::string primeP;
		std::string primeQ;
		std::string exponent{ "auto" };
		//! Diffie-Hellman: the public base g and the secret numbers, as typed. Digital signatures
		//! read Eve's guess for the private key from dhEve.
		std::string dhBase;
		std::string dhAlice;
		std::string dhBob;
		std::string dhEve;
		//! Merkle tree: the item (from 1) to prove or to change.
		int item{ 1 };
		//! Learning algorithms: the data set, typed points ("x y, x y"), and for k-means the number of
		//! clusters and how the first centres are placed. They share `seed`.
		std::string data;
		std::string points;
		int clusters{ 3 };
		std::string init{ "random" };
		//! Gradient descent: the learning rate, "small", "good" or "large"; for the neural network "0.5",
		//! "1" or "2". The network also reads its number of hidden units from `clusters`.
		std::string rate;
		//! Minimax: a tic-tac-toe board typed row by row (X, O and . for a free square), and whose turn it is.
		std::string board;
		std::string turn{ "X" };
		//! Q-learning: the typed grid (rows of S, G, T, # and . separated by spaces), the learning rate,
		//! the discount of later rewards, and how often a random move is tried.
		std::string map;
		double alpha{ 0.5 };
		double gamma{ 0.9 };
		double epsilon{ 0.2 };
		//! Decision tree: the typed table (rows separated by ;, values by commas, names first, result
		//! last) and a new example to classify (empty for a ready one).
		std::string table;
		std::string example;
	};

	//! Whether an algorithm needs a source or target vertex.
	enum class Need
	{
		No,       //!< not used; the UI hides the picker
		Optional, //!< may be left empty (-1)
		Required  //!< must be set; validate() rejects the request otherwise
	};

	//! One entry of a drop-down.
	struct Choice
	{
		std::string id;    //!< value sent in the request
		std::string label; //!< text shown in the drop-down
	};

	//! A drop-down the UI should offer for an algorithm.
	struct Option
	{
		Option(std::string keyValue, std::string labelValue, std::vector<Choice> choicesValue,
			std::vector<std::string> modesValue = {}, std::string optionKeyValue = {}, std::string optionValueValue = {})
			: key(std::move(keyValue)), label(std::move(labelValue)), choices(std::move(choicesValue)), modes(std::move(modesValue)),
			optionKey(std::move(optionKeyValue)), optionValue(std::move(optionValueValue)) {}

		std::string key;             //!< request keyword it sets: "heuristic", "strategy", "size", "method", "mode" or "shift"
		std::string label;           //!< text shown next to the drop-down
		std::vector<Choice> choices; //!< the first one is the default
		std::vector<std::string> modes; //!< operation modes in which this control is shown; empty means all
		std::string optionKey;       //!< optional other option that controls visibility
		std::string optionValue;     //!< value required for optionKey to show this control
	};

	//! A text box the UI should offer for an algorithm (a message, a key).
	struct TextInput
	{
		TextInput(std::string keyValue, std::string labelValue, std::string defaultValueValue, int maxLengthValue,
			std::vector<Choice> byModeValue, std::vector<std::string> modesValue = {},
			std::string optionKeyValue = {}, std::string optionValueValue = {}, std::string unitValue = "characters",
			std::vector<Choice> maxLengthByModeValue = {}, std::vector<Choice> unitByModeValue = {})
			: key(std::move(keyValue)), label(std::move(labelValue)), defaultValue(std::move(defaultValueValue)), maxLength(maxLengthValue),
			byMode(std::move(byModeValue)), modes(std::move(modesValue)), optionKey(std::move(optionKeyValue)), optionValue(std::move(optionValueValue)),
			unit(std::move(unitValue)), maxLengthByMode(std::move(maxLengthByModeValue)), unitByMode(std::move(unitByModeValue)) {}

		std::string key;          //!< request keyword it sets: "message" or "key"
		std::string label;        //!< text shown next to the box
		std::string defaultValue; //!< initial text
		int maxLength{ 64 };      //!< most characters allowed
		//! Initial text for particular values of the "mode" option (choice id, text), for example a
		//! ciphertext to crack instead of a plaintext to encrypt.
		std::vector<Choice> byMode;
		std::vector<std::string> modes; //!< operation modes in which this field is shown; empty means all
		std::string optionKey;           //!< optional other option that controls visibility
		std::string optionValue;         //!< value required for optionKey to show this field
		std::string unit;                //!< how the page counts the input: characters or bytes
		std::vector<Choice> maxLengthByMode; //!< maxLength overrides keyed by operation mode
		std::vector<Choice> unitByMode;   //!< count unit overrides keyed by operation mode
	};

	//! Catalogue entry: what the UI needs to know to offer an algorithm.
	struct AlgorithmInfo
	{
		std::string id;          //!< value of Request::algorithm
		std::string name;        //!< display name
		std::string category;    //!< group in the algorithm menu
		std::string description; //!< plain-language explanation shown under the menu
		std::string complexity;  //!< time / space complexity as text
		Need source{ Need::No };
		Need target{ Need::No };
		bool usesWeights{ false }; //!< edge weights matter: the UI shows and edits them
		std::string weightName;    //!< what a weight means here: "weight", "capacity" or "distance"
		std::vector<Option> options;
		//! The implementation. Called only with a request that passed validate().
		void (*run)(const Request&, Tracer&) { nullptr };
		//! false for puzzles that do not work on the drawn graph (N-queens, ciphers).
		bool usesGraph{ true };
		//! Text boxes, for algorithms that work on text.
		std::vector<TextInput> inputs{};
		//! How the canvas shows it before a run: "graph", "board" or "strip".
		std::string layout{ "graph" };
	};

	//! @returns every available algorithm, in menu order.
	const std::vector<AlgorithmInfo>& catalog();

	//! @returns the catalogue as JSON, as the web page reads it (everything except `run`).
	std::string catalogJson();

	//! Parse the line-based request format (see README): one `keyword value...` per line, such as
	//! `algorithm bfs`, `node 100 50 A` or `edge 0 1 4`. Blank lines and `#` comments are ignored.
	//! @param[in]  text    The request.
	//! @param[out] request Filled from the text; fields not mentioned keep their defaults.
	//! @param[out] error   Set to a message naming the bad line when parsing fails.
	//! @returns false on an unknown keyword or a value that cannot be read.
	bool parseRequest(const std::string& text, Request& request, std::string& error);

	//! Check the request against the algorithm's needs: known algorithm, a non-empty graph of at
	//! most 200 vertices, valid edge endpoints, non-negative weights where they matter, and the
	//! required source / target. Some algorithms add their own checks (TSP, N-queens).
	//! @param[in] request The request to check.
	//! @returns "" when the request can be run, otherwise a message for the user.
	std::string validate(const Request& request);

	//! Validate the request, run the algorithm and serialise its trace.
	//! @param[in] request The request.
	//! @returns the trace as JSON (see Tracer::toJson()), or {"error": "..."} if validation fails.
	std::string run(const Request& request);

	//! parseRequest() followed by run(). This is what the web page calls.
	//! @param[in] text A request in the line-based format.
	//! @returns the trace as JSON, or {"error": "..."} if the text cannot be parsed or validated.
	std::string runFromText(const std::string& text);

	// The algorithms. Each one assumes a validated request and records its steps on `tracer`.
	// Besides the steps, each sets a summary and results that the tests check.

	//! What a graph is, on the drawn graph: vertices, edges, neighbours, degrees, a path, a cycle, pieces.
	//! Results: "vertices", "edges", "busiest", "degree", "path", "cycle" ("true"/"false"), "pieces".
	//! @param[in]     request The validated request.
	//! @param[in,out] tracer  Receives the steps.
	void runGraphBasics(const Request& request, Tracer& tracer);

	//! Types of graphs. Mode "tour" shows an example of each type; any other mode checks the drawn graph.
	//! Results of a check: "directed", "weighted", "connected", "cyclic", "bipartite", "complete"
	//! ("true"/"false"), "pieces", "cycle" (the walk, if there is one) and "types" (as a sentence).
	//! @param[in]     request The validated request.
	//! @param[in,out] tracer  Receives the steps.
	void runGraphTypes(const Request& request, Tracer& tracer);

	//! What a tree is: check that the drawn graph is one, then hang it from `source` as the root.
	//! Results: "tree" ("true"/"false"), "reason" when it is not one, otherwise "height", "leaves",
	//! "leafList", "deepest" (path from the root) and "path" (between two leaves).
	//! @param[in]     request The validated request.
	//! @param[in,out] tracer  Receives the steps.
	void runTreeBasics(const Request& request, Tracer& tracer);

	//! Types of trees. Mode "tour" shows an example of each type; any other mode checks the drawn tree
	//! with `source` as the root. Left and right are read from the drawing.
	//! Results of a check: "tree", "height", "binary", "full", "complete", "perfect", "balanced", "search", "heap"
	//! ("true"/"false"; the later ones only where they apply) and "types" (as a sentence).
	//! @param[in]     request The validated request.
	//! @param[in,out] tracer  Receives the steps.
	void runTreeTypes(const Request& request, Tracer& tracer);

	//! Breadth-first search from `source`, stopping at `target` if one is set.
	//! Results: "visited"; with a target also "found", "distance" (edges) and "path".
	//! @param[in]     request The validated request.
	//! @param[in,out] tracer  Receives the steps.
	void runBfs(const Request& request, Tracer& tracer);

	//! Depth-first search from `source`, stopping at `target` if one is set. Labels each vertex
	//! with its discovery/finish times and classifies every edge.
	//! Results: "visited"; with a target also "found" and "path".
	//! @param[in]     request The validated request.
	//! @param[in,out] tracer  Receives the steps.
	void runDfs(const Request& request, Tracer& tracer);

	//! Cycle detection by three-colour DFS over the whole graph.
	//! Results: "cycle"; if found also "length" and "vertices"; for a DAG "topologicalOrder".
	//! @param[in]     request The validated request (source and target are ignored).
	//! @param[in,out] tracer  Receives the steps.
	void runCycleDetection(const Request& request, Tracer& tracer);

	//! Dijkstra's shortest paths from `source` (to `target` if one is set).
	//! Results: "expanded"; with a target also "found", "cost", "optimalCost", "optimal" and "path".
	//! @param[in]     request The validated request; weights are non-negative.
	//! @param[in,out] tracer  Receives the steps.
	void runDijkstra(const Request& request, Tracer& tracer);

	//! A* search from `source` to `target`, using `heuristic` measured on the canvas.
	//! Results: as runDijkstra(), plus "admissible".
	//! @param[in]     request The validated request; weights are non-negative.
	//! @param[in,out] tracer  Receives the steps.
	void runAStar(const Request& request, Tracer& tracer);

	//! Greedy best-first search from `source` to `target`, guided by `heuristic` alone.
	//! Results: as runAStar().
	//! @param[in]     request The validated request; weights are non-negative.
	//! @param[in,out] tracer  Receives the steps.
	void runGreedyBestFirst(const Request& request, Tracer& tracer);

	//! Maximum flow from `source` to `target` by augmenting paths (see `strategy`), followed by
	//! the minimum cut. Edge weights are capacities.
	//! Results: "maxFlow", "minCut", "cutEdges".
	//! @param[in]     request The validated request; source and target differ.
	//! @param[in,out] tracer  Receives the steps.
	void runMaxFlow(const Request& request, Tracer& tracer);

	//! Maximum number of vertex-disjoint paths from `source` to `target`, by splitting every
	//! inner vertex and running max-flow on the result. Uses two views.
	//! Results: "paths" (the count) and "list".
	//! @param[in]     request The validated request; source and target differ.
	//! @param[in,out] tracer  Receives the steps.
	void runVertexDisjointPaths(const Request& request, Tracer& tracer);

	//! N-queens on a `size` x `size` board by row-by-row backtracking (no graph needed).
	//! Results: "solved", "placements", "backtracks"; if solved also "columns" (1-based, per row).
	//! @param[in]     request The validated request; only `size` is used.
	//! @param[in,out] tracer  Receives the steps.
	void runEightQueens(const Request& request, Tracer& tracer);

	//! Travelling salesman tour from `source` over the drawn undirected roads, by `method`:
	//! branch and bound, nearest neighbour, or nearest neighbour + 2-opt.
	//! Results: "found"; if found also "cost", "tour" and "optimal"; heuristics add "optimalCost".
	//! @param[in]     request The validated request: undirected, 3 to 10 cities.
	//! @param[in,out] tracer  Receives the steps.
	void runTravellingSalesman(const Request& request, Tracer& tracer);

	//! Caesar cipher: shift every English letter by `shift`, or back by it to decrypt; "crack"
	//! tries all 26 shifts and keeps the one whose letter counts are closest to English.
	//! Results: "output"; when cracking also "shift". Other characters pass through unchanged.
	void runCaesar(const Request& request, Tracer& tracer);

	//! Vigenère cipher: each English letter is shifted by the next letter of the repeating key.
	//! Results: "output" and "key" (the key's letters in capitals).
	void runVigenere(const Request& request, Tracer& tracer);
	//! XOR encryption, decryption, and a demonstration of one-time pad key reuse.
	void runXor(const Request& request, Tracer& tracer);
	//! SHA-256 digest over UTF-8 bytes; used by both the trace and test vectors.
	std::array<std::uint8_t, 32> sha256(const std::string& message);
	//! SHA-256 hashing and avalanche-effect visualization.
	void runSha256(const Request& request, Tracer& tracer);
	//! HMAC-SHA-256 for arbitrary binary keys and messages; reused by PBKDF2 and HMAC.
	std::array<std::uint8_t, 32> hmacSha256(const std::string& key, const std::string& message);
	//! PBKDF2-HMAC-SHA-256; the caller selects the small work factor and derived-key length.
	std::vector<std::uint8_t> pbkdf2HmacSha256(const std::string& password, const std::string& salt,
		int iterations, std::size_t length);
	//! HMAC-SHA-256 step by step: padded key, ipad and opad, the two hashes, and (verify mode) the tag check.
	void runHmac(const Request& request, Tracer& tracer);
	//! Plain hashes, salted hashes, PBKDF2 stretching and login verification.
	void runPasswordHashing(const Request& request, Tracer& tracer);
	//! RSA with small primes: key generation, d by the extended Euclidean algorithm, and
	//! encryption and decryption by square and multiply (mode "number"), or a word encrypted
	//! letter by letter (mode "word"). Results: "n", "phi", "e", "d", "c", "decrypted".
	void runRsa(const Request& request, Tracer& tracer);
	//! @returns "" when the RSA inputs can be run, otherwise a message for the user.
	std::string rsaProblem(const Request& request);
	//! An RSA key pair with its primes.
	struct RsaKeys
	{
		std::uint64_t p{ 0 }, q{ 0 }, n{ 0 }, phi{ 0 }, e{ 0 }, d{ 0 };
	};
	//! @returns the keys for primeP, primeQ and exponent of a request that rsaProblem() accepts.
	RsaKeys rsaKeys(const Request& request);
	//! Diffie-Hellman key exchange with small numbers (mode "exchange"), or Eve swapping the
	//! messages (mode "mitm"). Results: "A", "B", "keyAlice", "keyBob", "generator", and in
	//! "mitm" mode "E", "eveWithAlice" and "eveWithBob".
	void runDiffieHellman(const Request& request, Tracer& tracer);
	//! @returns "" when the Diffie-Hellman inputs can be run, otherwise a message for the user.
	std::string diffieHellmanProblem(const Request& request);
	//! Digital signatures with small RSA keys: sign and verify (mode "sign"), a message changed on
	//! the way (mode "tamper", message2 is what arrives), or Eve signing with a guessed key (mode
	//! "forge"). Results: "h", "signature", "ownHash", "openedHash", "valid", "n", "e", "d".
	void runSignatures(const Request& request, Tracer& tracer);
	//! @returns "" when the signature inputs can be run, otherwise a message for the user.
	std::string signatureProblem(const Request& request);
	//! AES-128 on one 16-byte block (FIPS-197). Teaching code: not constant-time, no mode of operation.
	std::array<std::uint8_t, 16> aesEncryptBlock(const std::array<std::uint8_t, 16>& block, const std::array<std::uint8_t, 16>& key);
	std::array<std::uint8_t, 16> aesDecryptBlock(const std::array<std::uint8_t, 16>& block, const std::array<std::uint8_t, 16>& key);
	//! AES-128 step by step (mode "encrypt" or "decrypt"; rounds "grouped", or "detail" to show the
	//! first round byte by byte). Results: "output" (hex), "text" (when readable), "lastRoundKey".
	void runAes(const Request& request, Tracer& tracer);
	//! @returns "" when the AES inputs can be run, otherwise a message for the user.
	std::string aesProblem(const Request& request);
	//! Decision tree learning by information gain (ID3): data "tennis", "animals" or "custom"
	//! (`table`), then the new `example` is classified. Results: "root", "gains" (of the first
	//! question, 4 decimals), "questions", "leaves", "prediction", "route", "unknown", "right", "rows".
	void runDecisionTree(const Request& request, Tracer& tracer);
	//! @returns "" when a tree can be learned, otherwise a message for the user.
	std::string decisionTreeProblem(const Request& request);
	//! Q-learning in a grid world: data "room", "cliff", "maze" or "custom" (`map`), with `alpha`,
	//! `gamma`, `epsilon` and `seed`. Results: "solved", "moves", "shortest", "reward", "route",
	//! "episodes", "startValue", "goalMove" (the best value of a move into the goal).
	void runQLearning(const Request& request, Tracer& tracer);
	//! @returns "" when the agent can be trained, otherwise a message for the user.
	std::string qLearningProblem(const Request& request);
	//! A 2-n-1 network learns data "xor", "and" or "or" with `clusters` hidden units (2 to 4), the
	//! learning rate `rate` and `seed`; example `item` (1 to 4) is shown in detail. Results: "learned",
	//! "epochs", "right", "outputs", "firstLoss", "secondLoss".
	void runNeuralNetwork(const Request& request, Tracer& tracer);
	//! @returns "" when the network can be trained, otherwise a message for the user.
	std::string neuralNetworkProblem(const Request& request);
	//! Minimax (mode "minimax") or alpha-beta (mode "alphabeta") on a tic-tac-toe position with at
	//! most 4 free squares: data "win", "draw", "lost" or "custom" (`board` and `turn`). Results:
	//! "move" (1 to 9), "value", "player", "positions", "visited", "minimaxVisited", "alphaBetaVisited".
	void runMinimax(const Request& request, Tracer& tracer);
	//! @returns "" when the position can be searched, otherwise a message for the user.
	std::string minimaxProblem(const Request& request);
	//! The perceptron on labelled points (mode "perceptron"; data "separable", "xor" or "custom"
	//! with points "x y +, x y -"), or gradient descent on a loss curve (mode "descent"; `rate`).
	//! Results: "separated", "updates", "passes", "w1", "w2", "b"; or "w", "best", "loss", "steps", "outcome".
	void runPerceptron(const Request& request, Tracer& tracer);
	//! @returns "" when the inputs can be run, otherwise a message for the user.
	std::string perceptronProblem(const Request& request);
	//! K-means clustering: data "blobs", "moons", "noise" or "custom" (request.points), `clusters`
	//! groups, first centres placed at random or by k-means++ from `seed`. Results: "total",
	//! "otherTotal" (the other way to start), "totals", "rounds", "settled", "centres", "sizes".
	void runKMeans(const Request& request, Tracer& tracer);
	//! @returns "" when the k-means inputs can be run, otherwise a message for the user.
	std::string kMeansProblem(const Request& request);
	//! What is an algorithm? Finds the largest number (mode "largest"), the smallest ("smallest") or the
	//! sum ("sum") of the numbers in `message`. Results: "answer", "index" (of the answer, "" for a sum),
	//! "work" (comparisons or additions), "changes" (new best values), "count".
	void runAlgorithmBasics(const Request& request, Tracer& tracer);
	//! @returns "" when the list can be used, otherwise a message for the user.
	std::string algorithmBasicsProblem(const Request& request);
	//! Big-O: the usual growth curves, and the steps each needs for `size` items.
	//! Results: "size", "logarithmic", "linear", "nlogn", "quadratic".
	void runBigO(const Request& request, Tracer& tracer);
	//! @returns "" when the size can be shown, otherwise a message for the user.
	std::string bigOProblem(const Request& request);
	//! Arrays and linked lists: read place `item` (from 0) of the items in `message`, then add message2
	//! there, in both. Results: "items" (afterwards), "listVisits", "moves", "position", "added", "wanted".
	void runArrays(const Request& request, Tracer& tracer);
	//! @returns "" when the items can be used, otherwise a message for the user.
	std::string arraysProblem(const Request& request);
	//! Linear and binary search for `key` in the numbers in `message`; binary search uses a sorted copy.
	//! Results: "found", "linear" and "binary" (items looked at), "count", "target".
	void runSearching(const Request& request, Tracer& tracer);
	//! @returns "" when the list and the target can be used, otherwise a message for the user.
	std::string searchingProblem(const Request& request);
	//! Stack: `message` lists items to push, and the word "remove" pops one (at most 14 entries, 6 on the
	//! stack at a time). Results: "taken", "left", "top", "added", "removed", "most", "misses" (pops of an empty stack).
	void runStack(const Request& request, Tracer& tracer);
	//! @returns "" when the list can be shown, otherwise a message for the user.
	std::string stackProblem(const Request& request);
	//! Queue: like the stack, first in first out, at most 8 items in all.
	//! Results: "taken", "left", "front", "added", "removed", "waiting", "misses".
	void runQueue(const Request& request, Tracer& tracer);
	//! @returns "" when the list can be shown, otherwise a message for the user.
	std::string queueProblem(const Request& request);
	//! Priority queue as a binary min-heap: numbers are added, "remove" takes the smallest.
	//! Results: "taken", "heap" (in array order), "next", "removed", "left", "swaps", "misses".
	void runHeap(const Request& request, Tracer& tracer);
	//! @returns "" when the list can be shown, otherwise a message for the user.
	std::string heapProblem(const Request& request);
	//! Hash table with chains: adds the words in `message` to `size` buckets, then looks for `key`.
	//! Results: "found", "looks", "bucket", "collisions", "longest", "count", "size", "target".
	void runHashTable(const Request& request, Tracer& tracer);
	//! @returns "" when the words can be used, otherwise a message for the user.
	std::string hashTableProblem(const Request& request);
	//! Recursion: works out fact(n) (mode "factorial") or fib(n) ("fibonacci") for n = `item`, 1 to 5.
	//! Results: "answer", "calls", "depth" (most open calls), "repeated" (calls whose answer was known), "n".
	void runRecursion(const Request& request, Tracer& tracer);
	//! @returns "" when n can be shown, otherwise a message for the user.
	std::string recursionProblem(const Request& request);
	//! Insertion sort of 2 to 10 numbers in `message`. Results: "sorted", "before", "comparisons", "moves", "count".
	void runInsertionSort(const Request& request, Tracer& tracer);
	//! @returns "" when the list can be used, otherwise a message for the user.
	std::string insertionSortProblem(const Request& request);
	//! Merge sort of 2 to 8 numbers in `message`. Results: "sorted", "comparisons", "merges", "levels", "count".
	void runMergeSort(const Request& request, Tracer& tracer);
	//! @returns "" when the list can be used, otherwise a message for the user.
	std::string mergeSortProblem(const Request& request);
	//! Quicksort of 2 to 10 numbers in `message`; mode "last" or "middle" chooses the pivot.
	//! Results: "sorted", "comparisons", "swaps", "depth", "count".
	void runQuicksort(const Request& request, Tracer& tracer);
	//! @returns "" when the list can be used, otherwise a message for the user.
	std::string quicksortProblem(const Request& request);
	//! One byte in bits and hex: `message` is a number from 0 to 255 or one ASCII character.
	//! Results: "number", "bits", "hex", "ones", "character".
	void runBinary(const Request& request, Tracer& tracer);
	//! @returns "" when the byte can be read, otherwise a message for the user.
	std::string binaryProblem(const Request& request);
	//! Mode "remainder": the number in `message` divided by `size` (5 to 12). Results: "number", "by", "quotient",
	//! "remainder", "same". Mode "primes": the primes up to 50. Results: "count", "primes".
	void runModulo(const Request& request, Tracer& tracer);
	//! @returns "" when the numbers can be used, otherwise a message for the user.
	std::string moduloProblem(const Request& request);
	//! k nearest neighbours: classifies the fruit "size sweetness" in `points` with `clusters` (1, 3 or 5) neighbours.
	//! Results: "answer", "lemons", "apples", "nearest", "k".
	void runDataPoints(const Request& request, Tracer& tracer);
	//! @returns "" when the fruit can be used, otherwise a message for the user.
	std::string dataPointsProblem(const Request& request);
	//! A one-number model learns a price from three examples; `rate` is "good", "small" or "large".
	//! Results: "w", "rounds", "updates", "guess", "rate", "outcome" ("learned", "slow" or "worse").
	void runLearning(const Request& request, Tracer& tracer);
	//! Merkle tree over 4 to 8 items given in `message`, separated by commas: build the root and
	//! prove item `item` (mode "prove"), or change it to message2 (mode "tamper"). Results: "root",
	//! "proofLength", "valid", and in "tamper" mode "newRoot".
	void runMerkleTree(const Request& request, Tracer& tracer);
	//! @returns "" when the Merkle tree inputs can be run, otherwise a message for the user.
	std::string merkleProblem(const Request& request);
	//! @returns the parts of a comma-separated list, without the spaces around them.
	std::vector<std::string> splitItems(const std::string& text);

	//! @param[in] text UTF-8 text.
	//! @returns the number of characters (code points) in it.
	std::size_t characterCount(const std::string& text);
	//! Decode space-separated or compact hexadecimal bytes. Clears out on invalid input.
	bool parseHexBytes(const std::string& text, std::vector<unsigned char>& out);

	//! @param[in] text UTF-8 text.
	//! @returns whether it contains at least one letter A-Z or a-z.
	bool hasEnglishLetter(const std::string& text);
}
#endif // !STEPGRAPH_ALGORITHMS_H
