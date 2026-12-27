// Runs every real-world demo (web/js/applications.js) through the WebAssembly core and checks
// the answer and its explanation, then a few edited versions of them. Needs the wasm build:
//   node tests/demos.js            (add --print to see every result and explanation)
'use strict';

const path = require('path');
const root = path.join(__dirname, '..');

global.window = {};
require(path.join(root, 'web/js/i18n.js'));
require(path.join(root, 'web/js/request.js'));
require(path.join(root, 'web/js/applications.js'));
require(path.join(root, 'web/js/models.js'));
require(path.join(root, 'web/js/scenes.js'));
const createStepgraph = require(path.join(root, 'web/wasm/stepgraph.js'));
const { graphFromSample, requestText, DEFAULT_SCALE } = window.STEPGRAPH_REQUEST;

// For each demo: values the outcome must have, and text the explanation must contain.
const EXPECTED = {
  binary: { colour: { hex: 'F2', says: ['The byte 242 is F2', '11110010'] } },
  modulo: { weekday: { remainder: '5', says: ['Full weeks: 5', 'Saturday'] } },
  'data-points': { checkout: { answer: 'apple', says: ['The till suggests: apple', 'Votes for apple: 2'] } },
  learning: { taxi: { outcome: 'learned', says: ['10.47', 'only 6 corrections'] } },
  recursion: { photo: { answer: '24', says: ['Different photos: 24', '3,628,800'] } },
  'insertion-sort': { cards: { sorted: '2, 4, 5, 6, 9, 10, 12', says: ['2, 4, 5, 6, 9, 10, 12', 'Comparisons'] } },
  'merge-sort': { exams: { merges: '7', says: ['120, 156, 203', 'only 3 rounds'] } },
  quicksort: { prices: { sorted: '5, 12, 18, 27, 35, 42, 60, 79', says: ['5, 12, 18', 'Swaps'] } },
  stack: { undo: { taken: 'picture, bold', says: ['picture, bold', 'typing, color'] } },
  queue: { printer: { taken: 'letter, essay', says: ['letter, essay', 'photos', 'waiting: 2'] } },
  heap: { emergency: { taken: '8, 12', says: ['8, 12', 'number 27'] } },
  'hash-table': { contacts: { found: 'true', says: ['Omar', 'bucket'] } },
  'algorithm-basics': { cheapest: { answer: '45', says: ['45', 'in shop 4', '7 comparisons'] } },
  'big-o': { growingapp: { logarithmic: '20', says: ['1,000,000,000,000', 'about 17 minutes'] } },
  arrays: { playlist: { moves: '4', says: ['Rain, Moon, Sun', '4 songs', '3 nodes'] } },
  searching: { library: { found: 'true', says: ['12 looks', '815'] } },
  graph: { metro: { busiest: 'Cen', degree: '4', says: ['4 tunnels', 'has a ring', 'Every station can be reached'] } },
  'graph-types': { courses: { cyclic: 'false', says: ['DAG'] } },
  tree: { folders: { tree: 'true', height: '3', says: ['Disk/Pics/Trip/Day1', '5 items'] } },
  'tree-types': { guess: { search: 'true', perfect: 'true', says: ['at most 4 guesses', 'It is balanced'] } },
  dtree: { printer: { prediction: 'Reconnect', says: ['Reconnect', 'Paper = ok'] } },
  qlearning: { vacuum: { solved: 'true', says: ['found its charger'] } },
  network: { stairs: { learned: 'true', right: '4', says: ['has learned how the light works', 'both down: light off', 'only upstairs up: light on', 'both up: light off'] } },
  minimax: { phonegame: { move: '5', value: '1', says: ['square 5', 'That wins', 'looked at 16 positions and plain minimax at 45'] } },
  perceptron: { ripe: { separated: 'true', says: ['has learned the rule'] } },
  kmeans: { customers: { settled: 'true', says: ['Group 1:', 'Group 3:'] } },
  merkle: { pieces: { valid: 'false', says: ['Throw the piece away', '3 hashes'] } },
  bfs: { friends: { found: true, distance: 3, says: ['You → Ann → Eli → Zoe', '3 links'] } },
  dfs: { garbage: { says: ['7 of the 9 objects', 'safe to free: Old, Tmp'] } },
  cycle: { deadlock: { cycle: true, says: ['Deadlock:', 'T2 → T3 → T4'] } },
  dijkstra: { ambulance: { cost: 13, says: ['Base → B → A → C → E → Hosp', '13 minutes over 5 streets'] } },
  greedy: { swamp: { cost: 17, optimalCost: 9, optimal: false, expanded: 8, says: ['17 seconds', 'fastest path takes 9 seconds'] } },
  vdp: { backup: { count: 3, says: ['3 routes', 'any 2 of the routers can fail'] } },
  queens: { sensors: { solved: true, size: 4, says: ['All 4 sensors'] } },
  tsp: { courier: { cost: 39, optimal: true, says: ['shortest round possible'] } },
  caesar: { spoiler: { says: ['Gur ohgyre qvq vg!', 'shift it by 13 again'] } },
  vigenere: { telegraph: { says: ['Eeaf zyhipzfd vd wuvrt', 'The letter “S” turned into E, Z, D'] } },
  xor: { raid: { says: ['19 06 19 1B 06 43 52 00 1A 14 01'] } },
  sha256: { download: { changedBits: 108, says: ['3c3f712a', 'f87f53ee', '108 of the 256 bits'] } },
  'password-hashing': { breach: { verified: false, says: ['The guess was wrong', '4 rounds of HMAC'] } },
  hmac: { payment: { verified: false, says: ['rejects the message', '32 of the 32 bytes'] } },
  rsa: { bank: { says: ['sees only 2183', 'reads 1234', 'n = 3233'] } },
  aes: { laptop: { text: '', says: ['The key does not fit'] } },
  signatures: { update: { valid: false, says: ['refuses the update'] } },
  'diffie-hellman': { chat: { says: ['saw 55 and 47', 'reached the key 82'] } },
  astar: {
    gps: { cost: 12, expanded: 5, dijkstraExpanded: 15, says: ['Home → Lib → Univ → Work', '12 km', 'saved 67%', 'straight-line distance never overestimates'] },
    game: { cost: 15, optimal: true, says: ['15 tiles', 'd5 → e5', 'saving is small', 'Manhattan distance never overestimates'] },
    warehouse: { cost: 11, says: ['11 seconds', 'drives around the busy aisle', 'saved 50%'] },
    maze: { cost: 23, says: ['In → A → C → J → K → Out', 'dead end'] },
    taxi: { cost: 13, expanded: 23, dijkstraExpanded: 35, says: ['13 blocks', 'd1 → e1', 'closer to the true distance'] },
    traveltime: { cost: 16, optimalCost: 13, optimal: false, admissible: false, says: ['16 minutes', 'fastest route takes 13 minutes', 'not admissible'] },
  },
  maxflow: {
    logistics: { maxFlow: 14, says: ['14 trucks per hour', 'J1→J3, J2→J4'] },
    matching: { maxFlow: 4, says: ['4 jobs', 'Every position is filled'] },
    segmentation: { maxFlow: 21, says: ['Object: P1, P2, P3.', 'P2 joins the object', 'P5 is treated as noise'] },
    evacuation: { maxFlow: 27, says: ['27 people per minute', '15 minutes', 'StA→ExN, ExS→Safe'] },
    projects: { maxFlow: 18, says: ['Take on: Web, App', 'pay for: Srv, Lic', '= 5'] },
    water: { maxFlow: 50, says: ['50 of the 53 L/s', 'short by 3', 'P2→DC'] },
    elimination: { maxFlow: 6, says: ['Philadelphia is eliminated', 'ATL, NY', '83.5'] },
    crews: { maxFlow: 4, says: ['4 of 5 flights', 'Without a crew: F5', 'Ben (1 spare)'] },
  },
};

// Graph edits for the variants, on the page's graph format.
const byLabel = (graph, label) => graph.nodes.findIndex(n => n.label === label);
function deleteEdge(graph, a, b) {
  const [u, v] = [byLabel(graph, a), byLabel(graph, b)];
  graph.edges = graph.edges.filter(e => !((e.u === u && e.v === v) || (e.u === v && e.v === u)));
}
function deleteNode(graph, label, ends) {
  const index = byLabel(graph, label);
  graph.nodes.splice(index, 1);
  graph.edges = graph.edges.filter(e => e.u !== index && e.v !== index)
    .map(e => ({ ...e, u: e.u > index ? e.u - 1 : e.u, v: e.v > index ? e.v - 1 : e.v }));
  for (const key of ['source', 'target']) if (ends[key] > index) ends[key]--;
}

// Demos as the user changes them, following a "Try this" or poking at the explanation.
const VARIANTS = [
  { algorithm: 'binary', use: 'colour', options: { message: '165' }, expect: { hex: 'A5' }, says: ['The byte 165 is A5'] },
  { algorithm: 'modulo', use: 'weekday', options: { message: '14' }, expect: { remainder: '0' }, says: ['Days left over: 0', 'Monday'] },
  { algorithm: 'modulo', use: 'weekday', options: { mode: 'primes' }, expect: { count: '15' }, says: ['Choose remainders'] },
  { algorithm: 'data-points', use: 'checkout', options: { k: '1' }, expect: { answer: 'lemon' }, says: ['The till suggests: lemon'] },
  { algorithm: 'learning', use: 'taxi', options: { rate: 'large' }, expect: { outcome: 'worse' }, says: ['every one overshoots'] },
  { algorithm: 'learning', use: 'taxi', options: { rate: 'small' }, expect: { outcome: 'slow' }, says: ['many more rounds'] },
  { algorithm: 'recursion', use: 'photo', options: { item: '5' }, expect: { answer: '120' }, says: ['Friends: 5', '120'] },
  { algorithm: 'insertion-sort', use: 'cards', options: { message: '2, 4, 5, 6, 9, 10, 12' }, expect: { moves: '0' }, says: ['Cards pushed along: 0'] },
  { algorithm: 'merge-sort', use: 'exams', options: { message: '2, 1' }, expect: { merges: '1' }, says: ['1, 2'] },
  { algorithm: 'quicksort', use: 'prices', options: { message: '5, 12, 18, 27, 35, 42, 60, 79' }, expect: { comparisons: '28' }, says: ['Comparisons: 28'] },
  { algorithm: 'stack', use: 'undo', options: { message: 'typing, bold, remove, remove' }, expect: { left: '' }, says: ['bold, typing'] },
  { algorithm: 'queue', use: 'printer', options: { message: 'letter, remove' }, expect: { waiting: '0' }, says: ['Nothing is waiting'] },
  { algorithm: 'heap', use: 'emergency', options: { message: '30, 12, 45, 1, remove' }, expect: { taken: '1' }, says: ['number 12'] },
  { algorithm: 'hash-table', use: 'contacts', options: { key: 'Zain' }, expect: { found: 'false' }, says: ['not in your contacts'] },
  { algorithm: 'algorithm-basics', use: 'cheapest', options: { mode: 'sum' }, expect: { answer: '445' }, says: ['445', '8 prices'] },
  { algorithm: 'big-o', use: 'growingapp', options: { size: '100' }, expect: { quadratic: '10000' }, says: ['less than a second'] },
  { algorithm: 'arrays', use: 'playlist', options: { item: '5' }, expect: { moves: '1' }, says: ['1 song', '6 nodes'] },
  { algorithm: 'searching', use: 'library', options: { key: '500' }, expect: { found: 'false' }, says: ['is not there', '12 looks'] },
  { algorithm: 'graph', use: 'metro', edit: g => deleteEdge(g, 'Air', 'Cen'), expect: { pieces: '2' }, says: ['in 2 pieces'] },
  { algorithm: 'graph', use: 'metro', edit: g => deleteEdge(g, 'Mkt', 'Mus'), expect: { cycle: 'false' }, says: ['has no ring'] },
  { algorithm: 'graph-types', use: 'courses', edit: g => g.edges.push({ u: byLabel(g, 'AI'), v: byLabel(g, 'Math'), w: 1 }), expect: { cyclic: 'true' }, says: ['These rules cannot work', 'Math'] },
  { algorithm: 'graph-types', use: 'courses', edit: g => { g.directed = false; }, expect: {}, says: ['Without arrows'] },
  { algorithm: 'graph-types', use: 'courses', options: { mode: 'tour' }, expect: { examples: '8' }, says: ['the tour of all types'] },
  { algorithm: 'tree', use: 'folders', edit: g => g.edges.push({ u: byLabel(g, 'CV'), v: byLabel(g, 'Trip'), w: 1 }), expect: { tree: 'false' }, says: ['not a tree'], lacks: ['undefined'] },
  { algorithm: 'tree-types', use: 'guess', edit: g => { g.nodes[byLabel(g, '6')].label = '9'; }, expect: { search: 'false' }, says: ['not a search tree'] },
  { algorithm: 'tree-types', use: 'guess', edit: g => deleteEdge(g, '8', '4'), expect: { tree: 'false' }, says: ['no longer a tree'], lacks: ['undefined'] },
  { algorithm: 'tree-types', use: 'guess', options: { mode: 'tour' }, expect: { examples: '9' }, says: ['the tour of all types'] },
  { algorithm: 'dtree', use: 'printer', options: { example: 'on, empty, ok' }, expect: { prediction: 'Add paper' }, says: ['after 1 question, is Add paper'] },
  { algorithm: 'dtree', use: 'printer', options: { example: 'on, ok, <b>' }, expect: {}, says: ['Reconnect'], lacks: ['undefined'] },
  { algorithm: 'dtree', use: 'printer', options: { data: 'tennis', example: '' }, expect: { prediction: 'No' }, says: ['Outlook'] },
  { algorithm: 'qlearning', use: 'vacuum', options: { data: 'maze' }, expect: { solved: 'true' }, says: ['found its charger'], lacks: ['undefined'] },
  { algorithm: 'network', use: 'stairs', options: { data: 'and' }, expect: { learned: 'true' }, says: ['both up: light on'], lacks: ['NaN'] },
  { algorithm: 'minimax', use: 'phonegame', options: { mode: 'minimax' }, expect: { move: '5' }, says: ['That wins'] },
  { algorithm: 'minimax', use: 'phonegame', options: { data: 'lost' }, expect: { value: '-1' }, says: ['Even the best move loses'] },
  { algorithm: 'minimax', use: 'phonegame', options: { data: 'draw' }, expect: { value: '0' }, says: ['holds a draw'] },
  { algorithm: 'perceptron', use: 'ripe', options: { points: '2.5 -3.5 -, -3 2 -, -2 -0.5 -, 4.5 -2 +, 0.5 -1 -, 4.5 1.5 +, -3 0.5 -, 2 1 +, 0.5 1.5 +, 2.5 2.5 -' }, expect: { separated: 'false' }, says: ['has not found a rule'] },
  { algorithm: 'perceptron', use: 'ripe', options: { mode: 'descent' }, expect: { outcome: 'converged' }, says: ['Reset demo'], lacks: ['undefined'] },
  { algorithm: 'kmeans', use: 'customers', options: { k: '5' }, expect: { settled: 'true' }, says: ['Group 5:'], lacks: ['NaN'] },
  { algorithm: 'kmeans', use: 'customers', options: { data: 'moons', k: '2' }, expect: { settled: 'true' }, says: ['Group 2:'], lacks: ['NaN'] },
  { algorithm: 'merkle', use: 'pieces', options: { mode: 'prove' }, expect: { valid: 'true' }, says: ['Keep the piece'] },
  { algorithm: 'merkle', use: 'pieces', options: { message2: 'piece 3' }, expect: { valid: 'true' }, says: ['Keep the piece'] },
  { algorithm: 'aes', use: 'laptop', options: { key: 'laptop password1' }, expect: { text: 'card pin is 4096' }, says: ['The key fits', 'card pin is 4096'] },
  { algorithm: 'aes', use: 'laptop', options: { mode: 'encrypt', message: 'card pin is 4096', key: 'laptop password1' }, expect: { output: '03ea414f709eb8569be6c6fb910f8943' }, says: ['what the disk stores'], lacks: ['does not fit'] },
  { algorithm: 'signatures', use: 'update', options: { mode: 'sign' }, expect: { valid: true }, says: ['installs the update'] },
  { algorithm: 'signatures', use: 'update', options: { message2: 'Update 5.2 from Alice' }, expect: { valid: true }, says: ['installs the update'], lacks: ['fooled'] },
  { algorithm: 'signatures', use: 'update', options: { mode: 'forge', e: '2753' }, expect: { valid: true }, says: ['The phone is fooled'] },
  { algorithm: 'bfs', use: 'friends', edit: (g, ends) => { ends.target = -1; }, expect: { target: '' }, says: ['11 of the 11 people'], lacks: ['No chain'] },
  { algorithm: 'dfs', use: 'garbage', edit: (g, ends) => { ends.target = 3; }, expect: { target: 'Menu' }, says: ['stops as soon as it finds it'], lacks: ['safe to free'] },
  { algorithm: 'dijkstra', use: 'ambulance', edit: (g, ends) => { ends.target = -1; }, expect: {}, says: ['Choose a target'], lacks: ['No open street'] },
  { algorithm: 'cycle', use: 'deadlock', edit: g => { g.directed = false; }, expect: {}, says: ['Waiting has a direction'], lacks: ['Deadlock:', 'No deadlock'] },
  { algorithm: 'vdp', use: 'backup', edit: g => { g.edges.push({ u: 0, v: 7, w: 1 }); }, expect: { count: 4 }, says: ['direct cable'], lacks: ['the link can be lost'] },
  { algorithm: 'caesar', use: 'spoiler', options: { mode: 'decrypt', shift: '5' }, expect: {}, says: ['another shift'], lacks: ['shift back by'] },
  { algorithm: 'xor', use: 'raid', options: { mode: 'reuse', message: 'Meet', message2: 'a map' }, expect: {}, says: ['Reset demo'], lacks: ['undefined'] },
  { algorithm: 'xor', use: 'raid', options: { pad: 'pad' }, expect: {}, says: ['Reset demo'], lacks: ['Disk C stores'] },
  { algorithm: 'bfs', use: 'friends', edit: g => deleteEdge(g, 'Eli', 'Zoe'), expect: { distance: 4 }, says: ['4 links'] },
  { algorithm: 'dfs', use: 'garbage', edit: g => deleteEdge(g, 'Root', 'Cart'), expect: {}, says: ['5 of the 9 objects', 'Cart, Item2, Old, Tmp'] },
  { algorithm: 'cycle', use: 'deadlock', edit: g => deleteEdge(g, 'T4', 'T2'), expect: { cycle: false }, says: ['No deadlock', 'finish in this order: '], lacks: ['Deadlock:'] },
  { algorithm: 'dijkstra', use: 'ambulance', edit: g => { g.edges.find(e => e.u === 2 && e.v === 5).w = 8; }, expect: { cost: 12 }, says: ['Base → B → E → Hosp', '3 streets'] },
  { algorithm: 'vdp', use: 'backup', edit: (g, ends) => deleteNode(g, 'R3', ends), expect: { count: 2 }, says: ['any 1 of the routers'] },
  { algorithm: 'greedy', use: 'swamp', edit: (g, ends) => deleteNode(g, 'c3', ends), expect: { cost: 9, optimal: true }, says: ['also the fastest path'] },
  { algorithm: 'queens', use: 'sensors', options: { size: '3' }, expect: { solved: false }, says: ['no way to place 3'], lacks: ['All 3'] },
  { algorithm: 'tsp', use: 'courier', options: { method: 'nearest' }, expect: { cost: 41, extra: 2 }, says: ['shortest round is 39 km', '2 km longer'] },
  { algorithm: 'caesar', use: 'spoiler', options: { mode: 'crack', message: 'Gur ohgyre qvq vg!' }, expect: {}, says: ['guessed a shift of 13'] },
  { algorithm: 'caesar', use: 'spoiler', options: { message: '<img src=x onerror=alert(1)>' }, expect: {}, says: ['&lt;'] },
  { algorithm: 'vigenere', use: 'telegraph', options: { key: 'M' }, expect: {}, says: ['The text becomes'], lacks: ['turned into'] },
  { algorithm: 'sha256', use: 'download', options: { mode: 'hash' }, expect: {}, says: ['3c3f712ae8d6bd98'], lacks: ['undefined', 'NaN'] },
  { algorithm: 'password-hashing', use: 'breach', options: { key: 'sunshine' }, expect: { verified: true }, says: ['The guess was right'] },
  { algorithm: 'hmac', use: 'payment', options: { message2: 'order=42 amount=10' }, expect: { verified: true }, says: ['accepts the message'] },
  { algorithm: 'hmac', use: 'payment', options: { mode: 'tag' }, expect: {}, says: ['The tag is'], lacks: ['undefined'] },
  { algorithm: 'rsa', use: 'bank', options: { p: '101', q: '113' }, expect: {}, says: ['reads 1234', 'n = 11413'] },
  { algorithm: 'diffie-hellman', use: 'chat', options: { mode: 'mitm' }, expect: {}, says: ['Eve sits between them'] },
  { algorithm: 'astar', use: 'gps', options: { heuristic: 'zero' }, expect: { cost: 12 },
    says: ['With no heuristic, A* expanded 15', 'Like Dijkstra, it is still guaranteed'], lacks: ['straight-line distance never', 'saving is small'] },
  { algorithm: 'astar', use: 'taxi', options: { heuristic: 'euclidean' }, expect: { cost: 13 },
    says: ['13 blocks', 'underestimates more'], lacks: ['closer to the true distance'] },
  { algorithm: 'astar', use: 'maze', edit: g => deleteEdge(g, 'A', 'D'), expect: { cost: 23 },
    says: ['In → A → C → J → K → Out'], lacks: ['dead end', 'ran down the corridor'] },
  { algorithm: 'astar', use: 'game', edit: (g, ends) => deleteNode(g, 'd5', ends), expect: { found: false },
    says: ['treasure cannot be reached'] },
  { algorithm: 'maxflow', use: 'matching', edit: g => { g.directed = false; }, expect: { maxFlow: 4 },
    says: ['4 jobs', 'Bob → Dev'], lacks: ['Dev →', 'QA →', 'Ops →', 'UX →'] },
];

let catalog = []; // the core's algorithms, filled in before the checks run

// The request the page sends for a demo (graph and options as startDemo() sets them up).
function demoRequest(algorithm, use, { options = {}, edit } = {}) {
  // An algorithm without a graph starts from its drop-downs' and text boxes' first values, as on the page.
  if (!use.graph) {
    const algo = catalog.find(a => a.id === algorithm);
    const all = { ...Object.fromEntries([...algo.options.map(o => [o.key, o.choices[0].id]), ...algo.inputs.map(i => [i.key, i.default])]), ...(use.options || {}), ...options };
    return overrides => ({ text: requestText({ algorithm, graph: { directed: false }, source: -1, target: -1, options: { ...all, ...overrides }, usesGraph: false }), options: { ...all, ...overrides } });
  }
  const merged = { ...(use.options || {}), ...options };
  const graph = graphFromSample(use.graph, Number(merged.scale) || DEFAULT_SCALE);
  const ends = { source: use.graph.source, target: use.graph.target };
  if (edit) edit(graph, ends);
  return overrides => {
    const { algorithm: run = algorithm, ...all } = { ...merged, ...overrides };
    return { text: requestText({ algorithm: run, graph, source: ends.source, target: ends.target, options: all }), options: all };
  };
}

// Custom scenarios (web/js/scenes.js): a saved file loads back the same, hostile files are
// cleaned up or refused, share links survive the round trip, and a loaded scenario runs.
function checkScenarios(check, core) {
  const S = window.STEPGRAPH_SCENES;
  const has = window.STEPGRAPH_MODELS.has;
  // The designer's palette: every object is a real model with a name; every connection a real edge style.
  for (const group of S.OBJECT_GROUPS) {
    for (const o of group.objects) check(has(o.kind) && !!S.MODEL_NAMES[o.kind], `palette ${group.id}: unknown or unnamed object ${o.kind}`);
  }
  for (const c of S.CONNECTIONS) {
    check(S.EDGE_STYLES.includes(c.id) && has(c.tokens.kind) && has(c.traveller.kind), `connections ${c.id}: unknown style or model`);
  }
  for (const theme of S.THEMES) {
    for (const m of theme.models || []) check(has(m.kind), `scene ${theme.id}: unknown model ${m.kind}`);
    for (const id of theme.props || []) check(S.PROPS.some(p => p.id === id), `scene ${theme.id}: unknown prop ${id}`);
    for (const key of ['fallback', 'tokens', 'traveller']) if (theme[key]) check(has(theme[key].kind), `scene ${theme.id}: unknown ${key}`);
  }
  for (const prop of S.PROPS) check(has(prop.kind), `prop ${prop.id}: unknown model ${prop.kind}`);
  for (const kind of Object.keys(S.MODEL_NAMES)) check(has(kind), `model name for unknown kind ${kind}`);

  const scene = { ...S.themeScene('city'), props: [{ kind: 'block', x: 300, y: 200, opts: { h: 1.5, tree: true } }], scale: 100 };
  const graph = {
    directed: true,
    nodes: [{ label: 'City Hall', x: 100, y: 100, model: { kind: 'office' } }, { label: 'Depot', x: 400, y: 120 }, { label: 'Café ☕', x: 700, y: 300 }],
    edges: [{ u: 0, v: 1, w: 5 }, { u: 1, v: 2, w: 7 }],
  };
  const file = S.toFile({ graph, source: 0, target: 2, scene, algorithm: 'dijkstra' });
  const back = S.fromFile(JSON.parse(JSON.stringify(file)), has);
  check(JSON.stringify(back.graph) === JSON.stringify(graph), 'scenario: graph changed on the way through a file');
  check(JSON.stringify(back.scene) === JSON.stringify(scene), 'scenario: scene changed on the way through a file');
  check(back.source === 0 && back.target === 2 && back.algorithm === 'dijkstra', 'scenario: endpoints or algorithm lost');
  const shared = S.fromFile(S.decodeShare(S.encodeShare(file)), has);
  check(JSON.stringify(shared.graph) === JSON.stringify(graph), 'scenario: share link changed the graph');

  // A loaded scenario runs, labels with spaces included.
  const text = window.STEPGRAPH_REQUEST.requestText({ algorithm: 'dijkstra', graph: back.graph, source: 0, target: 2 });
  const trace = JSON.parse(core.ccall('stepgraph_run', 'string', ['string'], [text]));
  check(!trace.error && trace.views && trace.views[0].nodes[0].label === 'City Hall', 'scenario: does not run, or lost the label "City Hall"');

  // Hostile input.
  const evil = S.fromFile({
    format: 'stepgraph-scenario',
    nodes: [
      { label: 'A\nedge 0 0 1', x: 1e9, y: -5, model: { kind: 'office', mat: 'url(http://x)', h: 99 } },
      { label: 'A\nedge 0 0 1', x: 'x', y: 10, model: { kind: 'nope' } },
      { label: '', x: 10, y: 10 },
    ],
    edges: [[0, 1, 3], [0, 9, 1], [1, 1, 1], [0, 1, 4], ['0', 2, 1], [1, 2, Infinity]],
    source: 7, target: 2, algorithm: 'x; drop',
    scene: { theme: 'evil', edges: 'lava', fallback: 'nope', tokens: { kind: 'truck', paint: 'red;fill:url(x)' }, props: [{ kind: 'nope' }, { kind: 'wall', x: -9, y: 9999, opts: { w: 'big' } }] },
  }, has);
  check(evil.graph.nodes.every(n => !/[\n\r]/.test(n.label)), 'scenario: a label kept a line break');
  check(new Set(evil.graph.nodes.map(n => n.label)).size === 3, 'scenario: duplicate labels were kept');
  check(evil.graph.nodes[0].x === 900 && evil.graph.nodes[0].y === 0, 'scenario: coordinates not clamped');
  check(!('mat' in evil.graph.nodes[0].model) && evil.graph.nodes[0].model.h === 10, 'scenario: model options not cleaned');
  check(!evil.graph.nodes[1].model, 'scenario: unknown model kept');
  check(evil.graph.edges.length === 2 && evil.graph.edges[1].w === 1, 'scenario: bad edges kept: ' + JSON.stringify(evil.graph.edges));
  check(evil.source === -1 && evil.target === 2 && evil.algorithm === null, 'scenario: bad endpoints or algorithm kept');
  check(evil.scene.theme === 'custom' && evil.scene.edges === 'link' && evil.scene.fallback === null, 'scenario: bad scene fields kept');
  check(!('paint' in evil.scene.tokens), 'scenario: CSS-looking option kept');
  check(evil.scene.props.length === 1 && evil.scene.props[0].y === 520 && !('w' in evil.scene.props[0].opts), 'scenario: bad props kept');
  let refused = 0;
  for (const bad of [null, {}, { format: 'other', nodes: [], edges: [] }, { format: 'stepgraph-scenario', nodes: new Array(S.LIMITS.nodes + 1).fill({}), edges: [] }]) {
    try { S.fromFile(bad, has); } catch (error) { refused++; }
  }
  check(refused === 4, 'scenario: a file that is not a scenario was accepted');
  let damaged = false;
  try { S.decodeShare('%%%'); } catch (error) { damaged = true; }
  check(damaged, 'scenario: a damaged share link was accepted');
  check(S.cleanLabel('  a\u2028b\tc  ') === 'a b c' && S.cleanLabel('x'.repeat(40)).length === S.LIMITS.label, 'scenario: cleanLabel');
  {
    // A long name is cut by code points, so an emoji at the cut is kept whole or dropped, never split.
    const cut = S.cleanLabel('x'.repeat(23) + '\u{1F600}\u{1F600}');
    check(cut === 'x'.repeat(23) + '\u{1F600}' && !/[\uD800-\uDFFF]/u.test(cut.replace(/\u{1F600}/gu, '')), 'scenario: cleanLabel keeps emoji whole');
  }
}

createStepgraph().then(core => {
  catalog = JSON.parse(core.ccall('stepgraph_catalog', 'string', [], []));
  let checks = 0, failures = 0;
  const check = (ok, what) => {
    checks++;
    if (!ok) { failures++; console.error('FAIL ' + what); }
  };
  const plain = html => html.replace(/<[^>]+>/g, ' ').replace(/\s+/g, ' ').replace(/ ([.,:])/g, '$1').trim();

  // Run one demo (or variant) and check its outcome and explanation.
  function runCase(name, algorithm, use, setup, expect, says = [], lacks = []) {
    const outcome = window.STEPGRAPH_OUTCOMES[algorithm];
    const request = demoRequest(algorithm, use, setup);
    const run = overrides => JSON.parse(core.ccall('stepgraph_run', 'string', ['string'], [request(overrides).text]));
    const trace = run({});
    check(!trace.error, `${name}: ${trace.error}`);
    if (trace.error || !outcome) return;
    const result = outcome(trace, run, request({}).options);
    for (const [key, value] of Object.entries(expect)) check(result[key] === value, `${name}: ${key} = ${result[key]}, expected ${value}`);
    const text = plain(use.explain(result));
    if (process.argv.includes('--print')) console.log(`\n${name}: ${text}`);
    for (const phrase of says) check(text.includes(phrase), `${name}: explanation lacks "${phrase}": ${text}`);
    for (const phrase of lacks) check(!text.includes(phrase), `${name}: explanation should not say "${phrase}": ${text}`);
  }

  // A demo's look must name models that exist and labels that are in its graph, or the page
  // quietly falls back to plain prisms.
  function checkLook(name, use) {
    const look = use.look;
    if (!look) return;
    const models = window.STEPGRAPH_MODELS;
    const kind = spec => (typeof spec === 'string' ? spec : spec && spec.kind);
    const labels = new Set(use.graph.nodes.map(n => n[0]));
    for (const [label, spec] of Object.entries(look.nodes || {})) {
      check(models.has(kind(spec)), `${name}: look gives ${label} an unknown model "${kind(spec)}"`);
      check(label === '*' || labels.has(label), `${name}: look names ${label}, which is not a vertex`);
    }
    for (const role of ['source', 'target', 'tokens', 'traveller']) {
      if (look[role]) check(models.has(kind(look[role])), `${name}: look.${role} is an unknown model "${kind(look[role])}"`);
    }
    for (const [prop] of look.scenery || []) check(models.has(prop), `${name}: unknown scenery "${prop}"`);
  }

  for (const [algorithm, group] of Object.entries(window.STEPGRAPH_APPLICATIONS)) {
    check(typeof window.STEPGRAPH_OUTCOMES[algorithm] === 'function', `${algorithm}: no STEPGRAPH_OUTCOMES entry`);
    for (const use of group.uses) {
      const name = `${algorithm}/${use.id}`;
      for (const field of ['field', 'title', 'summary', 'story']) check(!!use[field], `${name}: missing ${field}`);
      checkLook(name, use);
      const expected = (EXPECTED[algorithm] || {})[use.id];
      check(!!expected, `${name}: no expectation in tests/demos.js`);
      if (!expected) continue;
      const { says, ...values } = expected;
      runCase(name, algorithm, use, {}, values, says);
    }
  }

  for (const algo of catalog) {
    const group = window.STEPGRAPH_APPLICATIONS[algo.id];
    check(!!group && group.uses.length > 0, `${algo.id}: no real-world demo`);
    for (const use of (group && group.uses) || []) check(!!use.graph === algo.usesGraph, `${algo.id}/${use.id}: ${algo.usesGraph ? 'needs a graph' : 'must not have a graph'}`);
  }

  for (const variant of VARIANTS) {
    const use = window.STEPGRAPH_APPLICATIONS[variant.algorithm].uses.find(u => u.id === variant.use);
    runCase(`${variant.algorithm}/${variant.use} (edited)`, variant.algorithm, use, variant, variant.expect, variant.says, variant.lacks);
  }

  checkScenarios(check, core);
  checkArabic(check, core, demoRequest);

  console.log(`${checks - failures} of ${checks} demo checks passed`);
  process.exit(failures ? 1 : 0);
});

// The Arabic pages load js/ar.js and js/ar-demos.js and pick their words with STEPGRAPH_LANG.
// Reload the demo modules in Arabic and check every demo reads in Arabic, with every {value}
// filled in and the same numbers as the English explanation.
function checkArabic(check, core, demoRequest) {
  const english = {};
  for (const [algorithm, group] of Object.entries(window.STEPGRAPH_APPLICATIONS)) english[algorithm] = group.uses;
  const reload = file => { const full = path.join(root, file); delete require.cache[require.resolve(full)]; require(full); };
  window.STEPGRAPH_LANG = 'ar';
  ['web/js/ar.js', 'web/js/ar-demos.js', 'web/js/i18n.js', 'web/js/applications.js'].forEach(reload);
  const arabic = /[\u0600-\u06FF]/;
  const plain = html => html.replace(/<[^>]+>/g, ' ').replace(/\s+/g, ' ').trim();
  const numbers = text => (text.match(/\d+(\.\d+)?/g) || []).sort().join(' ');
  for (const [algorithm, group] of Object.entries(window.STEPGRAPH_APPLICATIONS)) {
    check(arabic.test(group.intro || ''), `ar ${algorithm}: intro is not in Arabic`);
    group.uses.forEach((use, i) => {
      const name = `ar ${algorithm}/${use.id}`;
      for (const field of ['field', 'title', 'summary', 'story']) check(arabic.test(use[field]), `${name}: ${field} is not in Arabic: ${use[field]}`);
      const request = demoRequest(algorithm, use, {});
      const run = overrides => JSON.parse(core.ccall('stepgraph_run', 'string', ['string'], [request(overrides).text]));
      const result = window.STEPGRAPH_OUTCOMES[algorithm](run({}), run, request({}).options);
      const text = plain(use.explain(result));
      check(arabic.test(text), `${name}: explanation is not in Arabic: ${text}`);
      check(!/[{}]/.test(text), `${name}: explanation has an unfilled value: ${text}`);
      const en = plain(english[algorithm][i].explain(result));
      check(numbers(text) === numbers(en), `${name}: numbers differ from English:\n  ${numbers(text)}\n  ${numbers(en)}`);
    });
  }
}
