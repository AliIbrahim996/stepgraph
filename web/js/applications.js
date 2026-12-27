// Real-world uses of the algorithms, each with a demo that runs in the simulator.
// This file is data only: every demo runs the real C++ algorithm in the WebAssembly core.
//
// Keyed by catalogue id. Each use has:
//   field, title, summary   the card on the "Real-world uses" tab
//   mapping                 how the real problem becomes a graph: [term, meaning] pairs
//   story                   shown beside the canvas while the demo runs
//   key                     what the vertex labels stand for: [label, meaning] pairs
//   tryThis                 an experiment to make after the first run
//   options                 algorithm options and text inputs to use (optional)
//   graph                   same format as samples.js: nodes [label, x, y], edges [from, to, weight];
//                           left out for algorithms without a graph (queens, ciphers, hashes, keys)
//   explain(outcome)        HTML that reads the finished run in real-world terms
//
// `outcome` is what STEPGRAPH_OUTCOMES[algorithm](trace, run, options) reads from the finished trace;
// `run(overrides)` runs the same graph again (for example with { algorithm: 'dijkstra' }) and
// `options` are the options the trace ran with. For max flow:
//   { maxFlow, minCut, source, target,
//     nodes: [{ label, sourceSide }],                       sourceSide: on the source side of the min cut
//     edges: [{ u, v, from, to, flow, capacity, cut }] }     u -> v is the way the flow runs; cut: in the minimum cut
// For A*:
//   { found, path: [labels], cost, optimalCost, optimal, admissible, expanded, vertices,
//     explored: [labels expanded or on the path], heuristic: "euclidean" | "manhattan" | "zero",
//     dijkstraExpanded (computed on first use) }
// For the others, see the entry in STEPGRAPH_OUTCOMES: mostly the core's results by name, and the
// options the run used. Text the user can type (messages, keys) must go through esc() or ltr().
//
// tests/demos.js runs every demo through the core and checks its answer; update it with the demos.
(function () {
  'use strict';

  // The core's results by name, with the options of the run.
  function withOptions(trace, run, options) { return { ...trace.result, options }; }

  // A search from one vertex: the target's label ('' for "None"), the path, and which vertices
  // were reached.
  function search(trace) {
    const r = trace.result, view = trace.views[0];
    const nodes = view.nodes, last = trace.steps[trace.steps.length - 1];
    const reached = nodes.filter((n, i) => trace.nodeStates[last.ns[i]] !== 'idle').map(n => n.label);
    return {
      target: view.target >= 0 ? nodes[view.target].label : '',
      found: r.found === 'true', path: r.path ? r.path.split(' → ') : [],
      labels: nodes.map(n => n.label), reached, missed: nodes.map(n => n.label).filter(l => !reached.includes(l)),
    };
  }

  // How to read each algorithm's finished trace into an `outcome`. Add an entry when adding demos
  // for another algorithm.
  window.STEPGRAPH_OUTCOMES = {
    // From the last step: its edge labels read "flow/capacity" (on an undirected edge with flow,
    // followed by the direction, "3/5 A→B"), and the minimum cut is drawn as shaded vertices and
    // "cut" edges.
    maxflow(trace) {
      const view = trace.views[0];
      const last = trace.steps[trace.steps.length - 1];
      const nodes = view.nodes.map((n, i) => ({ label: n.label, sourceSide: trace.nodeStates[last.ns[i]] === 'cutside' }));
      const edges = view.edges.map((e, i) => {
        const match = /^(-?[\d.]+)\/([\d.]+)(?: (.+)→(.+))?$/.exec(last.el[i] || '');
        let { u, v } = e;
        if (!view.directed) {
          // Point the edge the way its flow runs; with no flow, away from the source / into the sink.
          const backwards = match && match[3] !== undefined
            ? match[3] === nodes[e.v].label && match[4] === nodes[e.u].label
            : e.v === view.source || e.u === view.target;
          if (backwards) [u, v] = [v, u];
        }
        return {
          u, v, from: nodes[u].label, to: nodes[v].label,
          flow: match ? Number(match[1]) : 0,
          capacity: match ? Number(match[2]) : Number(e.label),
          cut: trace.edgeStates[last.es[i]] === 'cut',
        };
      });
      return { maxFlow: Number(trace.result.maxFlow), minCut: Number(trace.result.minCut), source: view.source, target: view.target, nodes, edges };
    },

    // From the results and the last step (expanded vertices stay "visited", the path is "path").
    // The Dijkstra comparison runs only when an explanation asks for it.
    astar(trace, run, options = {}) {
      const r = trace.result;
      const view = trace.views[0];
      const last = trace.steps[trace.steps.length - 1];
      let dijkstraExpanded;
      return {
        found: r.found === 'true',
        path: r.path ? r.path.split(' → ') : [],
        cost: Number(r.cost),
        optimalCost: Number(r.optimalCost),
        optimal: r.optimal === 'true',
        admissible: r.admissible === 'true',
        expanded: Number(r.expanded),
        vertices: view.nodes.length,
        explored: view.nodes.filter((n, i) => ['visited', 'path'].includes(trace.nodeStates[last.ns[i]])).map(n => n.label),
        heuristic: options.heuristic || 'euclidean',
        get dijkstraExpanded() {
          if (dijkstraExpanded === undefined) {
            const dijkstra = run ? run({ algorithm: 'dijkstra' }) : null;
            dijkstraExpanded = dijkstra && !dijkstra.error ? Number(dijkstra.result.expanded) : NaN;
          }
          return dijkstraExpanded;
        },
      };
    },

    bfs: trace => ({ ...search(trace), distance: Number(trace.result.distance) }),
    dfs: trace => search(trace),
    dijkstra: trace => ({ ...search(trace), cost: Number(trace.result.cost) }),
    cycle: trace => ({
      cycle: trace.result.cycle === 'true',
      directed: trace.views[0].directed,
      vertices: trace.result.vertices || '',
      order: (trace.result.topologicalOrder || '').split(/, | → /).filter(Boolean),
    }),
    vdp: trace => ({ count: Number(trace.result.paths), routes: (trace.result.list || '').split('; ').filter(Boolean) }),
    queens: (trace, run, options) => ({
      solved: trace.result.solved === 'true', size: Number(options.size),
      placements: Number(trace.result.placements), backtracks: Number(trace.result.backtracks),
    }),
    tsp(trace) {
      const r = trace.result, cost = Number(r.cost), optimalCost = Number(r.optimalCost || r.cost);
      return { found: r.found === 'true', tour: r.tour || '', cost, optimalCost, optimal: r.optimal === 'true', extra: Math.round((cost - optimalCost) * 100) / 100 };
    },
    caesar: (trace, run, options) => ({ ...trace.result, options, mode: options.mode }),
    vigenere: withOptions,
    xor: withOptions,
    sha256: (trace, run, options) => ({ ...trace.result, options, changedBits: Number(trace.result.changedBits) }),
    'password-hashing': (trace, run, options) => ({ verified: trace.result.verified === 'true', iterations: Number(trace.result.iterations), options }),
    hmac: (trace, run, options) => ({ ...trace.result, options, verified: trace.result.verified === 'true', differentBytes: Number(trace.result.differentBytes) }),
    rsa: withOptions,
    'diffie-hellman': withOptions,
    aes: withOptions,
    'binary': withOptions,
    'modulo': withOptions,
    'data-points': withOptions,
    'learning': withOptions,
    'recursion': withOptions,
    'insertion-sort': withOptions,
    'merge-sort': withOptions,
    'quicksort': withOptions,
    'stack': withOptions,
    'queue': withOptions,
    'heap': withOptions,
    'hash-table': withOptions,
    'algorithm-basics': withOptions,
    'big-o': withOptions,
    arrays: withOptions,
    searching: withOptions,
    graph: withOptions,
    'graph-types': withOptions,
    tree: withOptions,
    'tree-types': withOptions,
    dtree: withOptions,
    qlearning: withOptions,
    network: withOptions,
    minimax: withOptions,
    perceptron: withOptions,
    kmeans: withOptions,
    merkle: withOptions,
    signatures: (trace, run, options) => ({ ...trace.result, options, valid: trace.result.valid === 'true' }),
  };
  window.STEPGRAPH_OUTCOMES.greedy = window.STEPGRAPH_OUTCOMES.astar;

  // Every text below goes through t() (js/i18n.js), so Arabic pages show it in Arabic. Vertex
  // labels (Port, J1, Ann, ...) stay as they are: the canvas, the looks and the tests use them.
  const { t, tn, rtl } = window.STEPGRAPH_I18N;
  const esc = text => String(text).replace(/[&<>"]/g, c => ({ '&': '&amp;', '<': '&lt;', '>': '&gt;', '"': '&quot;' }[c]));
  const ltr = text => `<bdi dir="ltr">${esc(text)}</bdi>`;
  const list = items => items.length ? items.map(esc).join(rtl ? '، ' : ', ') : t('none');

  // Edges that leave the source / enter the sink, and edges between two inner vertices.
  const fromSource = o => o.edges.filter(e => e.u === o.source);
  const intoSink = o => o.edges.filter(e => e.v === o.target);
  const inner = o => o.edges.filter(e => e.u !== o.source && e.v !== o.target);
  const sum = (edges, field) => edges.reduce((total, e) => total + e[field], 0);

  // Bipartite assignment (people to jobs, crews to flights): who got what, and what was left over.
  function assignment(o) {
    const pairs = inner(o).filter(e => e.flow > 0);
    const byPerson = new Map();
    for (const e of pairs) byPerson.set(e.from, [...(byPerson.get(e.from) || []), e.to]);
    const lines = [...byPerson].map(([person, got]) => `<li><b>${esc(person)}</b> → ${list(got)}</li>`).join('');
    const unserved = intoSink(o).filter(e => e.flow < e.capacity).map(e => e.from);
    const idle = fromSource(o).filter(e => e.flow < e.capacity).map(e => e.to);
    return { pairs, lines, unserved, idle };
  }

  // Brightness strip for the segmentation demo: one square per pixel.
  const PIXELS = [9, 4, 8, 2, 6, 1];
  function strip(values, mask) {
    return '<div class="pixels" dir="ltr">' + values.map((b, i) => {
      const grey = Math.round(255 * (1 - b / 10));
      const tag = mask ? (mask[i] ? 'fg' : 'bg') : '';
      return `<span class="pixel ${tag}" style="background:rgb(${grey},${grey},${grey})"><i>P${i + 1}</i><b>${mask ? (mask[i] ? t('object') : t('back')) : b}</b></span>`;
    }).join('') + '</div>';
  }

  // A grid of square cells named a1, b1, ... (column letter, row number), joined to the cells
  // left, right, above and below. `blocked` cells are left out; `closed` lists streets ("d2-e2")
  // to leave out; `weight(a, b)` gives the cost of a step between two named cells.
  function grid({ columns, rows, left, top, step, blocked = [], closed = [], weight = () => 1 }) {
    const name = (c, r) => String.fromCharCode(97 + c) + (r + 1);
    const nodes = [], index = new Map();
    for (let r = 0; r < rows; r++) {
      for (let c = 0; c < columns; c++) {
        if (blocked.includes(name(c, r))) continue;
        index.set(name(c, r), nodes.length);
        nodes.push([name(c, r), left + c * step, top + r * step]);
      }
    }
    const edges = [];
    const join = (a, b) => {
      if (index.has(a) && index.has(b) && !closed.includes(a + '-' + b)) edges.push([index.get(a), index.get(b), weight(a, b)]);
    };
    for (let r = 0; r < rows; r++) {
      for (let c = 0; c < columns; c++) {
        if (c + 1 < columns) join(name(c, r), name(c + 1, r));
        if (r + 1 < rows) join(name(c, r), name(c, r + 1));
      }
    }
    return { nodes, edges, at: label => index.get(label) };
  }

  // "16 junctions", "1 tile": the places an A* demo searches, counted.
  const PLACES = {
    junction: n => tn(n, '{n} junction', '{n} junctions'),
    tile: n => tn(n, '{n} tile', '{n} tiles'),
    spot: n => tn(n, '{n} spot', '{n} spots'),
    corner: n => tn(n, '{n} corner', '{n} corners'),
  };

  // The part every A* explanation shares: how much work the heuristic saved.
  function savings(o, place) {
    const all = PLACES[place](o.vertices);
    if (!Number.isFinite(o.dijkstraExpanded)) return t('<p>A* expanded {expanded} out of {total}.</p>', { expanded: PLACES[place](o.expanded), total: o.vertices });
    if (o.heuristic === 'zero') {
      return t('<p>With no heuristic, A* expanded <b>{expanded}</b> of the {all}: the same work as Dijkstra ({dijkstra}), because without an estimate it has no sense of direction either.</p>',
        { expanded: o.expanded, all, dijkstra: o.dijkstraExpanded });
    }
    const saved = o.dijkstraExpanded - o.expanded;
    return t('<p>A* expanded <b>{expanded}</b> of the {all}. Dijkstra, which has no sense of direction, expands <b>{dijkstra}</b> on the same map', { expanded: o.expanded, all, dijkstra: o.dijkstraExpanded })
      + (saved > 0 ? t(': the heuristic saved {percent}% of the work.</p>', { percent: Math.round(saved / o.dijkstraExpanded * 100) }) : t('.</p>'))
      + (saved < o.dijkstraExpanded / 4
        ? t('<p>The saving is small here: on a small map, or when walls force a detour, there is little to skip. On a map with millions of places A* typically skips almost all of them.</p>')
        : '');
  }
  const route = o => `<bdi dir="ltr">${o.path.map(esc).join(' → ')}</bdi>`;

  // Whether the answer is guaranteed to be the best one, for the heuristic that actually ran.
  const HEURISTIC_NAMES = { euclidean: t('The straight-line distance'), manhattan: t('Manhattan distance') };
  const COSTS = { route: t('route'), walk: t('walk'), drive: t('drive') };
  function guarantee(o, cost) {
    if (o.heuristic === 'zero') return t('<p>Like Dijkstra, it is still guaranteed to find the best {cost}.</p>', { cost: COSTS[cost] });
    if (!o.admissible) return t('<p>The heuristic overestimates somewhere on this map, so the answer is not guaranteed to be the best.</p>');
    return t('<p>{heuristic} never overestimates the {cost} here, so A* is guaranteed to return the best one.</p>', { heuristic: HEURISTIC_NAMES[o.heuristic] || t('The heuristic'), cost: COSTS[cost] });
  }

  const GAME = grid({ columns: 8, rows: 5, left: 100, top: 60, step: 100, blocked: ['d1', 'd2', 'd3', 'd4', 'f2', 'f3', 'f4', 'f5'] });
  const CONGESTED = ['b3-c3', 'c3-d3'];
  const WAREHOUSE = grid({
    columns: 8, rows: 5, left: 100, top: 60, step: 100,
    blocked: ['b2', 'c2', 'd2', 'f2', 'g2', 'b4', 'c4', 'd4', 'f4', 'g4'],
    weight: (a, b) => (CONGESTED.includes(a + '-' + b) ? 4 : 1),
  });
  const SWAMP_TILES = ['c3', 'd3', 'e3', 'f3'];
  const SWAMP = grid({
    columns: 8, rows: 5, left: 100, top: 60, step: 100,
    weight: (a, b) => (SWAMP_TILES.includes(a) || SWAMP_TILES.includes(b) ? 3 : 1),
  });
  // Every pair of n places, for the delivery round.
  const ALL_PAIRS = n => Array.from({ length: n }, (_, u) => Array.from({ length: n - u - 1 }, (_, k) => [u, u + k + 1])).flat();

  // Vigenere: a letter of the message that turned into more than one code letter, or null.
  function letterSpread(message, output) {
    const codes = new Map();
    const typed = Array.from(message.toUpperCase()), coded = Array.from(output.toUpperCase());
    typed.forEach((c, i) => { if (/[A-Z]/.test(c)) codes.set(c, new Set([...(codes.get(c) || []), coded[i]])); });
    const [letter, set] = [...codes].sort((a, b) => b[1].size - a[1].size)[0] || [];
    return set && set.size > 1 ? { letter, codes: [...set] } : null;
  }

  const TAXI = grid({
    columns: 8, rows: 5, left: 100, top: 60, step: 100,
    closed: ['d2-e2', 'd3-e3', 'd4-e4', 'd5-e5', 'f1-f2', 'g1-g2'],
  });

  // ---- How each demo looks: 3D models drawn by models.js instead of the plain vertex prisms.
  // look.nodes maps a vertex label (or '*' for any other) to a model kind, or { kind, ...options };
  // look.source / look.target override the model at the run's source and target. look.edges is the
  // edge style (road, pipe, corridor, lane, path, link; edges touching a beacon are always links).
  // Max-flow demos send look.tokens along every edge that carries flow; A* demos move
  // look.traveller along the route once it is found. look.scenery: [kind, x, y, options] drawn
  // behind the graph. Labels, not indexes, pick the models, so editing the graph keeps them right.
  const cell = name => [100 + (name.charCodeAt(0) - 97) * 100, 60 + (Number(name.slice(1)) - 1) * 100];
  const between = (a, b) => { const p = cell(a), q = cell(b); return [(p[0] + q[0]) / 2, (p[1] + q[1]) / 2]; };
  const BEACONS = labels => Object.fromEntries(labels.map(l => [l, 'beacon']));
  const named = (labels, kind, extra = () => ({})) => Object.fromEntries(labels.map((l, i) => [l, { kind, ...extra(l, i) }]));

  const CITY_BLOCKS = [];
  for (let c = 0; c < 7; c++) {
    for (let r = 0; r < 4; r++) {
      CITY_BLOCKS.push(['block', 150 + c * 100, 110 + r * 100,
        { h: 0.9 + ((c * 7 + r * 3) % 5) * 0.32, mat: (c + r) % 3 ? 'wall2' : 'glasstower', tree: (c * 5 + r) % 4 === 0 }]);
    }
  }

  // Sports elimination: wins so far, and the best record PHI can still reach.
  const WINS = { ATL: 83, NY: 78, MTL: 77 };
  const PHI_BEST = 83;

  window.STEPGRAPH_APPLICATIONS = {
    maxflow: {
      intro: t('Maximum flow answers “how much can get from here to there at most?” when every link has a limit. The same calculation, and the minimum cut that comes with it, solves problems that look nothing like pipes: matching people to jobs, separating an object from its background, or proving a team can no longer win.'),
      uses: [
        {
          id: 'logistics',
          field: t('Transportation & logistics'),
          title: t('Freight through a road network'),
          summary: t('How many trucks per hour can travel from the port to the distribution hub, and which roads hold the traffic back?'),
          mapping: [
            [t('Source'), t('the port where the goods arrive')],
            [t('Sink'), t('the distribution hub')],
            [t('Capacity'), t('trucks per hour a road can carry')],
            [t('Max flow'), t('the most trucks per hour the network can deliver')],
            [t('Min cut'), t('the bottleneck roads: widening any other road changes nothing')],
          ],
          story: t('Trucks leave the port and drive through four junctions to the hub. Each road carries a limited number of trucks per hour. Max flow finds the best way to spread the traffic over the roads, and the minimum cut shows the bottleneck.'),
          key: [['Port', t('container port (source)')], ['J1–J4', t('road junctions')], ['Hub', t('distribution hub (sink)')]],
          tryThis: t('Click the label of a road outside the cut, raise its capacity and run again: the answer does not change. Now raise a cut road.'),
          look: { nodes: { Port: 'port', Hub: 'warehouse', '*': 'junction' }, edges: 'road', tokens: 'truck' },
          graph: {
            directed: true, source: 0, target: 5,
            nodes: [['Port', 90, 260], ['J1', 310, 120], ['J2', 310, 400], ['J3', 580, 120], ['J4', 580, 400], ['Hub', 810, 260]],
            edges: [[0, 1, 12], [0, 2, 10], [1, 3, 8], [1, 2, 4], [2, 4, 6], [4, 3, 3], [3, 5, 10], [4, 5, 7]],
          },
          explain(o) {
            const roads = o.edges.filter(e => e.cut).map(e => `${e.from}→${e.to}`);
            return t('<p>The network delivers at most <b>{flow} trucks per hour</b> to the hub.</p>', { flow: o.maxFlow })
              + t('<p>Bottleneck roads (the minimum cut): <b>{roads}</b>. Together they carry {cut} trucks per hour and are completely full. Any route from the port to the hub uses one of them, so investing in other roads cannot raise the throughput.</p>', { roads: list(roads), cut: o.minCut });
          },
        },
        {
          id: 'matching',
          field: t('Bipartite matching'),
          title: t('Applicants to open positions'),
          summary: t('Four applicants, four jobs, and each applicant is qualified for only some of them. How many jobs can be filled?'),
          mapping: [
            [t('Source'), t('connected to every applicant with capacity 1 (one job each)')],
            [t('Sink'), t('connected from every job with capacity 1 (one person each)')],
            [t('Middle edges'), t('“is qualified for”, capacity 1')],
            [t('Max flow'), t('the largest number of applicant–job pairs; edges carrying flow are the pairs')],
          ],
          story: t('Ann can do Dev or QA, Bob only Dev, Cat QA or Ops, and Dan Ops or UX. Giving Ann the Dev job first leaves Bob without work. Watch how max flow undoes that choice: an augmenting path walks backwards along Ann→Dev and moves Ann to QA.'),
          key: [['Ann, Bob, Cat, Dan', t('applicants')], ['Dev, QA, Ops, UX', t('open positions')], ['S / T', t('added source and sink')]],
          tryThis: t('Delete the edge Cat→Ops and run again: one job must now stay empty, and the result says which one.'),
          look: { nodes: { ...BEACONS(['S', 'T']), ...named(['Ann', 'Bob', 'Cat', 'Dan'], 'person', (l, i) => ({ shirt: ['red', 'blue', 'go', 'amber'][i] })), ...named(['Dev', 'QA', 'Ops', 'UX'], 'desk') }, edges: 'link', tokens: 'spark' },
          graph: {
            directed: true, source: 0, target: 9,
            nodes: [['S', 80, 260], ['Ann', 320, 80], ['Bob', 320, 200], ['Cat', 320, 320], ['Dan', 320, 440],
              ['Dev', 600, 80], ['QA', 600, 200], ['Ops', 600, 320], ['UX', 600, 440], ['T', 830, 260]],
            edges: [[0, 1, 1], [0, 2, 1], [0, 3, 1], [0, 4, 1],
              [1, 5, 1], [1, 6, 1], [2, 5, 1], [3, 6, 1], [3, 7, 1], [4, 7, 1], [4, 8, 1],
              [5, 9, 1], [6, 9, 1], [7, 9, 1], [8, 9, 1]],
          },
          explain(o) {
            const a = assignment(o);
            return t('<p><b>{jobs}</b> can be filled at the same time:</p>', { jobs: tn(a.pairs.length, '{n} job', '{n} jobs') }) + `<ul>${a.lines}</ul>`
              + (a.unserved.length ? t('<p>No qualified applicant is left for: <b>{jobs}</b>.</p>', { jobs: list(a.unserved) }) : t('<p>Every position is filled.</p>'))
              + (a.idle.length ? t('<p>Without a job: <b>{people}</b>.</p>', { people: list(a.idle) }) : '');
          },
        },
        {
          id: 'segmentation',
          field: t('Image segmentation'),
          title: t('Separating an object from its background'),
          summary: t('Label each pixel of an image as object or background, trusting brightness but preferring neighbours to agree.'),
          mapping: [
            [t('Source'), t('“object”: an edge to each pixel, as strong as the pixel looks like the object (its brightness)')],
            [t('Sink'), t('“background”: an edge from each pixel, as strong as it looks like background (10 − brightness)')],
            [t('Neighbour edges'), t('capacity 3: the price of cutting two touching pixels apart')],
            [t('Min cut'), t('the cheapest labelling: pixels on the source side are the object')],
          ],
          story: t('A row of six pixels, brightness 0–10. A simple threshold would call P1, P3 and P5 the object. But P2 is surrounded by bright pixels, and P5 is a bright speck in a dark area. The minimum cut weighs both kinds of evidence at once.'),
          key: [['P1–P6', t('pixels, left to right')], ['Obj', t('object terminal (source)')], ['Bg', t('background terminal (sink)')]],
          keyHtml: strip(PIXELS),
          tryThis: t('Lower the neighbour capacities between P1, P2 and P3 to 1 and run again: P2 is now labelled by its own brightness.'),
          look: { nodes: { ...BEACONS(['Obj', 'Bg']), ...named(PIXELS.map((_, i) => `P${i + 1}`), 'pixel', (l, i) => ({ shade: PIXELS[i] })) }, edges: 'link' },
          graph: {
            directed: true, source: 0, target: 7,
            nodes: [['Obj', 450, 55], ...PIXELS.map((_, i) => [`P${i + 1}`, 140 + i * 124, 260]), ['Bg', 450, 465]],
            edges: [
              ...PIXELS.map((b, i) => [0, i + 1, b]),
              ...PIXELS.map((b, i) => [i + 1, 7, 10 - b]),
              ...PIXELS.slice(1).flatMap((_, i) => [[i + 1, i + 2, 3], [i + 2, i + 1, 3]]),
            ],
          },
          explain(o) {
            const mask = PIXELS.map((_, i) => {
              const node = o.nodes.find(n => n.label === `P${i + 1}`);
              return node ? node.sourceSide : false;
            });
            const object = mask.map((m, i) => (m ? `P${i + 1}` : null)).filter(Boolean);
            return strip(PIXELS, mask)
              + t('<p>Object: <b>{pixels}</b>. The labelling costs {cut}: the sum of the cut edges, the cheapest possible.</p>', { pixels: list(object), cut: o.minCut })
              + (mask[1] && PIXELS[1] < 5 ? t('<p>P2 joins the object although it is dark: cutting it away from two bright neighbours would cost more than its darkness saves.</p>') : '')
              + (!mask[4] && PIXELS[4] >= 5 ? t('<p>The bright speck P5 is treated as noise and left in the background, for the same reason.</p>') : '')
              + t('<p>Real tools solve the same cut for millions of pixels, with an edge between every pair of neighbours.</p>');
          },
        },
        {
          id: 'evacuation',
          field: t('Disaster management'),
          title: t('Evacuating a building'),
          summary: t('How many people per minute can leave a three-storey building through its stairs and exits?'),
          mapping: [
            [t('Source'), t('a “super source” linked to every floor: many starting points become one')],
            [t('Sink'), t('a “super sink” (Safe) linked from every exit')],
            [t('Capacity'), t('people per minute a corridor, staircase or door lets through')],
            [t('Max flow'), t('evacuation rate; the cut shows which stairs or doors to widen first')],
          ],
          story: t('Floors 3 and 2 reach the street by two staircases; floor 1 also has its own door to the south exit. With 400 people inside, the evacuation rate decides how long the building takes to empty.'),
          key: [['All', t('everyone in the building (super source)')], ['F1–F3', t('floors')], ['StA, StB', t('staircases')],
            ['ExN, ExS', t('north and south exits')], ['Safe', t('assembly point (super sink)')]],
          tryThis: t('Raise the south exit (ExS→Safe) from 15 to 25 and run again. How much faster is the evacuation, and what is the new bottleneck?'),
          look: { nodes: { All: 'beacon', F1: 'floor', F2: 'floor', F3: 'floor', StA: 'stairs', StB: 'stairs', ExN: 'exit', ExS: 'exit', Safe: 'flag' }, edges: 'corridor', tokens: 'runner' },
          graph: {
            directed: true, source: 0, target: 8,
            nodes: [['All', 70, 260], ['F3', 250, 90], ['F2', 250, 260], ['F1', 250, 430], ['StA', 480, 150], ['StB', 480, 320],
              ['ExN', 690, 150], ['ExS', 690, 360], ['Safe', 845, 260]],
            edges: [[0, 1, 20], [0, 2, 20], [0, 3, 20], [1, 4, 8], [1, 5, 6], [2, 4, 6], [2, 5, 8], [3, 7, 10],
              [4, 6, 12], [5, 7, 10], [6, 8, 15], [7, 8, 15]],
          },
          explain(o) {
            const people = 400;
            const limits = o.edges.filter(e => e.cut).map(e => `${e.from}→${e.to}`);
            return t('<p>At most <b>{flow} people per minute</b> reach safety.</p>', { flow: o.maxFlow })
              + (o.maxFlow > 0 ? t('<p>{people} people need at least <b>{minutes} minutes</b> to get out.</p>', { people, minutes: Math.ceil(people / o.maxFlow) }) : '')
              + t('<p>What limits the rate (the minimum cut): <b>{limits}</b>. These are where wider stairs or extra doors pay off.</p>', { limits: list(limits) });
          },
        },
        {
          id: 'projects',
          field: t('Project selection'),
          title: t('Choosing profitable projects'),
          summary: t('Projects earn money but need resources that cost money, and resources can be shared. Which projects should we take on?'),
          mapping: [
            [t('Source → project'), t('capacity = the project’s profit')],
            [t('Project → resource'), t('capacity “unlimited” (99): taking the project means paying for the resource')],
            [t('Resource → sink'), t('capacity = the resource’s cost')],
            [t('Min cut'), t('projects and resources on the source side are the plan; best profit = total profit − cut')],
          ],
          story: t('The website earns 8 and needs a server (cost 5). The mobile app earns 9 and needs the server and a licence (cost 7). The AI feature earns 6 but needs GPUs (cost 9). Shared costs make the choice hard to see by hand.'),
          key: [['Web, App, AI', t('projects')], ['Srv, Lic, GPU', t('resources: server, licence, GPUs')], ['S / T', t('added source and sink')], ['99', t('stands for “unlimited”')]],
          tryThis: t('Lower the GPU cost (GPU→T) to 4 and run again: the AI feature joins the plan.'),
          look: { nodes: { ...BEACONS(['S', 'T']), Web: { kind: 'project', accent: 'blue' }, App: { kind: 'project', accent: 'go' }, AI: { kind: 'project', accent: 'c3' }, Srv: 'server', Lic: 'licence', GPU: 'gpu' }, edges: 'link', tokens: 'coin' },
          graph: {
            directed: true, source: 0, target: 7,
            nodes: [['S', 80, 260], ['Web', 330, 110], ['App', 330, 260], ['AI', 330, 410], ['Srv', 600, 110], ['Lic', 600, 260], ['GPU', 600, 410], ['T', 830, 260]],
            edges: [[0, 1, 8], [0, 2, 9], [0, 3, 6], [1, 4, 99], [2, 4, 99], [2, 5, 99], [3, 6, 99], [4, 7, 5], [5, 7, 7], [6, 7, 9]],
          },
          explain(o) {
            const projects = fromSource(o);
            const resources = intoSink(o);
            const chosen = projects.filter(e => o.nodes[e.v].sourceSide).map(e => e.to);
            const bought = resources.filter(e => o.nodes[e.u].sourceSide).map(e => e.from);
            const profit = sum(projects, 'capacity') - o.minCut;
            return t('<p>Take on: <b>{projects}</b>, and pay for: <b>{resources}</b>.</p>', { projects: list(chosen), resources: list(bought) })
              + t('<p>Best profit = total profit of all projects ({total}) − minimum cut ({cut}) = <b>{profit}</b>.</p>', { total: sum(projects, 'capacity'), cut: o.minCut, profit })
              + t('<p>A project on the source side forces its resources onto the source side too: cutting an “unlimited” edge is never cheapest. So the cut pays for exactly the resources the chosen projects need, plus the profit of the projects left out.</p>');
          },
        },
        {
          id: 'water',
          field: t('Water & power distribution'),
          title: t('Supplying a city with water'),
          summary: t('Can the pipe network meet every district’s demand? If not, which district goes short and which pipe is to blame?'),
          mapping: [
            [t('Source'), t('the reservoir')],
            [t('Sink'), t('a “super sink” (Use) linked from every district')],
            [t('Pipe capacity'), t('litres per second a pipe can carry')],
            [t('District → sink'), t('capacity = the district’s demand, so a full edge means the demand is met')],
          ],
          story: t('Water flows from the reservoir through two pumping stations and a storage tank to three districts that need 20, 18 and 15 litres per second. The same model plans power grids, with line capacities instead of pipes.'),
          key: [['Res', t('reservoir (source)')], ['P1, P2', t('pumping stations')], ['Tnk', t('storage tank')], ['DA, DB, DC', t('districts')], ['Use', t('all consumers (super sink)')]],
          tryThis: t('Raise the pipe P2→DC to 15 and run again: does every district get its water now?'),
          look: { nodes: { Res: 'reservoir', P1: 'pump', P2: 'pump', Tnk: 'watertower', DA: 'houses', DB: 'houses', DC: 'houses', Use: 'beacon' }, edges: 'pipe', tokens: 'drop' },
          graph: {
            directed: true, source: 0, target: 7,
            nodes: [['Res', 80, 260], ['P1', 280, 140], ['P2', 280, 380], ['Tnk', 480, 260], ['DA', 680, 110], ['DB', 680, 260], ['DC', 680, 410], ['Use', 850, 260]],
            edges: [[0, 1, 30], [0, 2, 25], [1, 3, 15], [1, 4, 15], [2, 3, 10], [2, 6, 12], [3, 4, 6], [3, 5, 20], [4, 7, 20], [5, 7, 18], [6, 7, 15]],
          },
          explain(o) {
            const districts = intoSink(o);
            const demand = sum(districts, 'capacity');
            const lines = districts.map(e => `<li><b>${esc(e.from)}</b>: ${t('{flow} of {capacity} L/s', { flow: e.flow, capacity: e.capacity })}${e.flow < e.capacity ? ` <span class="short">${t('short by {amount}', { amount: Math.round((e.capacity - e.flow) * 100) / 100 })}</span>` : ''}</li>`).join('');
            const pipes = o.edges.filter(e => e.cut && e.v !== o.target).map(e => `${e.from}→${e.to}`);
            return t('<p>The network delivers <b>{flow} of the {demand} L/s</b> the city needs.</p>', { flow: o.maxFlow, demand }) + `<ul>${lines}</ul>`
              + (o.maxFlow < demand
                ? t('<p>Pipes that limit the supply (in the minimum cut): <b>{pipes}</b>.</p>', { pipes: list(pipes) })
                : t('<p>Every district gets all the water it needs.</p>'));
          },
        },
        {
          id: 'elimination',
          field: t('Sports analytics'),
          title: t('Is a team mathematically eliminated?'),
          summary: t('Philadelphia can reach at most 83 wins. Can the remaining games still end with nobody above them?'),
          mapping: [
            [t('Source → game'), t('capacity = games left between two other teams')],
            [t('Game → team'), t('unlimited (99): either team can win those games')],
            [t('Team → sink'), t('capacity = wins the team may still add without passing Philadelphia (83 − its wins)')],
            [t('Max flow'), t('if every remaining game fits (flow = games left), Philadelphia can still finish first')],
          ],
          story: t('Atlanta has 83 wins, New York 78 and Montreal 77. Philadelphia has 80 wins and 3 games left, so at best 83. Atlanta and New York still play each other 6 times, and Atlanta and Montreal once. Someone has to win those games.'),
          key: [['A-N, A-M', t('remaining games: Atlanta–New York (6), Atlanta–Montreal (1)')], ['ATL, NY, MTL', t('the other teams')], ['S / T', t('added source and sink')]],
          tryThis: t('Lower the Atlanta–New York games (S→A-N) from 6 to 5 and run again: Philadelphia is alive again.'),
          look: { nodes: { ...BEACONS(['S', 'T']), 'A-N': 'scoreboard', 'A-M': 'scoreboard', ATL: { kind: 'pennant', colour: 'red' }, NY: { kind: 'pennant', colour: 'blue' }, MTL: { kind: 'pennant', colour: 'c3' } }, edges: 'link', tokens: 'spark' },
          graph: {
            directed: true, source: 0, target: 6,
            nodes: [['S', 80, 260], ['A-N', 310, 170], ['A-M', 310, 350], ['ATL', 570, 260], ['NY', 570, 110], ['MTL', 570, 410], ['T', 830, 260]],
            edges: [[0, 1, 6], [0, 2, 1], [1, 3, 99], [1, 4, 99], [2, 3, 99], [2, 5, 99],
              [3, 6, PHI_BEST - WINS.ATL], [4, 6, PHI_BEST - WINS.NY], [5, 6, PHI_BEST - WINS.MTL]],
          },
          explain(o) {
            const games = sum(fromSource(o), 'capacity');
            if (o.maxFlow >= games) {
              return t('<p>All <b>{games} remaining games</b> can be given winners without anyone passing {best} wins: <b>Philadelphia is not eliminated</b> yet.</p>', { games, best: PHI_BEST });
            }
            const teams = intoSink(o).filter(e => o.nodes[e.u].sourceSide).map(e => e.from);
            const among = fromSource(o).filter(g => {
              const sides = o.edges.filter(e => e.u === g.v).map(e => e.to);
              return sides.length && sides.every(x => teams.includes(x));
            });
            const wins = teams.reduce((total, x) => total + (WINS[x] || 0), 0) + sum(among, 'capacity');
            const proof = teams.length
              ? t('<p>Proof from the minimum cut: {teams} already have {wins} wins and play each other {games} more times, so together they finish with {total} wins, an average of <b>{average}</b>. At least one of them must end above {best}.</p>', {
                teams: list(teams), wins: teams.reduce((total, x) => total + (WINS[x] || 0), 0), games: sum(among, 'capacity'), total: wins,
                average: Math.round(wins / teams.length * 100) / 100, best: PHI_BEST,
              })
              : '';
            return t('<p>Only {flow} of the {games} remaining games can be given a winner without someone passing {best} wins: <b>Philadelphia is eliminated</b>, even though it is not last in wins.</p>', { flow: o.maxFlow, games, best: PHI_BEST }) + proof;
          },
        },
        {
          id: 'crews',
          field: t('Airline scheduling'),
          title: t('Assigning crews to flights'),
          summary: t('Each crew may fly a limited number of flights a day and only the routes it is certified for. Can every flight be staffed?'),
          mapping: [
            [t('Source → crew'), t('capacity = flights the crew may fly today')],
            [t('Crew → flight'), t('“is certified for”, capacity 1')],
            [t('Flight → sink'), t('capacity 1: each flight needs one crew')],
            [t('Max flow'), t('the number of flights that can be staffed; flow edges are the roster')],
          ],
          story: t('Ana and Ben may fly two flights each, Cy only one. Ana is certified for F1 and F2, Ben for F1–F3, and Cy for F4 and F5. Unlike one-to-one matching, a crew can take several flights, set by its capacity from the source.'),
          key: [['Ana, Ben, Cy', t('crews')], ['F1–F5', t('today’s flights')], ['S / T', t('added source and sink')]],
          tryThis: t('Certify Ben for F5: add an edge Ben→F5 with capacity 1 and run again.'),
          look: { nodes: { ...BEACONS(['S', 'T']), ...named(['Ana', 'Ben', 'Cy'], 'pilot'), ...named(['F1', 'F2', 'F3', 'F4', 'F5'], 'plane') }, edges: 'link', tokens: 'spark' },
          graph: {
            directed: true, source: 0, target: 9,
            nodes: [['S', 80, 260], ['Ana', 320, 120], ['Ben', 320, 290], ['Cy', 320, 420],
              ['F1', 590, 60], ['F2', 590, 160], ['F3', 590, 260], ['F4', 590, 360], ['F5', 590, 460], ['T', 830, 260]],
            edges: [[0, 1, 2], [0, 2, 2], [0, 3, 1], [1, 4, 1], [1, 5, 1], [2, 4, 1], [2, 5, 1], [2, 6, 1], [3, 7, 1], [3, 8, 1],
              [4, 9, 1], [5, 9, 1], [6, 9, 1], [7, 9, 1], [8, 9, 1]],
          },
          explain(o) {
            const a = assignment(o);
            const spare = fromSource(o).filter(e => e.flow < e.capacity).map(e => t('{crew} ({n} spare)', { crew: e.to, n: e.capacity - e.flow }));
            return t('<p><b>{staffed} of {flights} flights</b> can be staffed:</p>', { staffed: a.pairs.length, flights: intoSink(o).length }) + `<ul>${a.lines}</ul>`
              + (a.unserved.length ? t('<p>Without a crew: <b>{flights}</b>.', { flights: list(a.unserved) }) + ' ' : t('<p>Every flight has a crew.') + ' ')
              + (spare.length ? t('Crews with time left but no certified flight free: {crews}.</p>', { crews: list(spare) }) : '</p>')
              + (a.unserved.length ? t('<p>Certifying a crew with spare time for an unstaffed route would fix the roster.</p>') : '');
          },
        },
      ],
    },

    astar: {
      intro: t('A* finds the cheapest route from one place to another, like Dijkstra, but it also estimates how far each place still is from the goal (the heuristic) and looks at the promising places first. As long as the estimate never overestimates, the route is still the best one. That is why it sits inside navigation apps, games and robots: they need the best route, and they need it fast.'),
      uses: [
        {
          id: 'gps',
          field: t('Navigation apps'),
          title: t('Driving directions across town'),
          summary: t('A navigation app has to find the shortest route through thousands of junctions in a fraction of a second.'),
          mapping: [
            [t('Vertex'), t('a junction or a place')],
            [t('Edge weight'), t('road length in km')],
            [t('Heuristic'), t('straight-line distance to the destination, which no road can beat')],
            [t('Result'), t('the shortest route, found while ignoring the part of town that leads away from the goal')],
          ],
          story: t('You drive from home to work. A* scores every junction by the distance driven so far plus the straight-line distance still to go, so it explores roads heading towards work first and barely looks at the other side of town.'),
          key: [['Home, Work', t('start and destination')], [t('Other labels'), t('junctions, named after a nearby place (library, station, university, …)')], [t('Weights'), t('road length in km')]],
          tryThis: t('Change the heuristic to “None” (that is Dijkstra) and run again: same route, but look how much more of the town gets explored.'),
          options: { heuristic: 'euclidean' },
          look: {
            nodes: { Home: 'home', Work: 'office', Fort: { kind: 'building', h: 1.0, w: 1.3, mat: 'stone' }, Lake: 'pond', Gym: { kind: 'building', h: 0.7, w: 1.5 },
              Zoo: 'park', Farm: 'barn', Pier: 'pond', Lib: { kind: 'building', h: 1.1, mat: 'wall' }, Mall: { kind: 'building', h: 0.8, w: 1.6, mat: 'wall' },
              Stn: { kind: 'building', h: 0.9, mat: 'roof2' }, Univ: { kind: 'building', h: 1.5 }, Hosp: { kind: 'building', h: 1.3, mat: 'wall' },
              Bank: { kind: 'building', h: 1.7, w: 1.0, mat: 'glasstower' }, Mkt: 'houses', Park: 'park' },
            edges: 'road', traveller: { kind: 'car', paint: 'blue' },
          },
          graph: {
            directed: false, geometric: true, source: 0, target: 15,
            nodes: [['Home', 330, 290], ['Fort', 190, 220], ['Lake', 170, 440], ['Gym', 280, 100], ['Zoo', 70, 110], ['Farm', 60, 330],
              ['Pier', 330, 470], ['Lib', 480, 200], ['Mall', 500, 370], ['Stn', 560, 70], ['Univ', 650, 190], ['Hosp', 640, 450],
              ['Bank', 730, 330], ['Mkt', 760, 80], ['Park', 420, 470], ['Work', 845, 230]],
            edges: [[0, 1], [0, 2], [0, 3], [1, 4], [1, 5], [3, 4], [5, 2], [2, 6], [0, 6], [1, 3],
              [0, 7], [0, 8], [3, 9], [7, 9], [7, 10], [8, 10], [8, 11], [9, 10], [9, 13], [13, 15], [10, 15], [11, 12], [12, 15], [10, 12], [6, 14], [14, 8], [14, 11]],
          },
          explain(o) {
            if (!o.found) return t('<p>Work cannot be reached from home on these roads.</p>');
            return t('<p>Shortest route: <b>{route}</b>, <b>{cost} km</b>.</p>', { route: route(o), cost: o.cost }) + savings(o, 'junction')
              + guarantee(o, 'route')
              + t('<p>Real apps add tricks on top (precomputed shortcuts, travel times), but the idea is the same.</p>');
          },
        },
        {
          id: 'game',
          field: t('Video games'),
          title: t('A game character finding its way'),
          summary: t('When you click on a spot, the character has to walk there around the walls, without wandering off.'),
          mapping: [
            [t('Vertex'), t('a floor tile; walls are simply missing tiles')],
            [t('Edge'), t('a step to a neighbouring tile, cost 1')],
            [t('Heuristic'), t('Manhattan distance: tiles left/right plus tiles up/down to the goal')],
            [t('Result'), t('the shortest walk; games repeat this for many characters every second')],
          ],
          story: t('The hero stands at a3 and the treasure is at h3, behind two walls. The direct way is blocked, so A* has to discover the gaps at the bottom of the first wall and the top of the second.'),
          key: [['a1 … h5', t('tiles: column letter, row number')], [t('Gaps'), t('walls fill columns d (rows 1–4) and f (rows 2–5)')], [t('Weights'), t('one step = 1')]],
          tryThis: t('Delete tile d5 to close the gap in the first wall and run again: the treasure becomes unreachable, and A* has to prove it by searching everything.'),
          options: { heuristic: 'manhattan', scale: 100 },
          look: { nodes: { '*': 'tile' }, source: 'start', target: 'chest', edges: 'path', traveller: 'hero', scenery: ['d1', 'd2', 'd3', 'd4', 'f2', 'f3', 'f4', 'f5'].map(n => ['wall', ...cell(n), { w: 3.4, d: 3.2, h: 1.5 }]) },
          graph: { directed: false, source: GAME.at('a3'), target: GAME.at('h3'), nodes: GAME.nodes, edges: GAME.edges },
          explain(o) {
            if (!o.found) return t('<p>The treasure cannot be reached: A* explored every tile it could get to before giving up. Games often check reachability first to avoid this costly search.</p>');
            return t('<p>The hero walks <b>{tiles}</b>: {route}.</p>', { tiles: PLACES.tile(o.cost), route: route(o) }) + savings(o, 'tile')
              + guarantee(o, 'walk');
          },
        },
        {
          id: 'warehouse',
          field: t('Robotics & warehouses'),
          title: t('A warehouse robot avoiding a busy aisle'),
          summary: t('Robots fetch goods between shelves. The shortest aisle is not the fastest when forklifts are working in it.'),
          mapping: [
            [t('Vertex'), t('a spot on the warehouse floor; shelves are missing spots')],
            [t('Edge weight'), t('seconds to drive one spot: 1, or 4 in the busy aisle')],
            [t('Heuristic'), t('Manhattan distance, as if every aisle were free')],
            [t('Result'), t('the fastest trip; slow aisles only raise the true cost, so the heuristic stays safe')],
          ],
          story: t('The robot at a3 must reach the packing station at h3. The straight middle aisle is shortest, but forklifts slow it down between b3 and d3.'),
          key: [['a1 … h5', t('floor spots: column letter, row number')], [t('Missing spots'), t('shelves in rows 2 and 4')], [t('Weight 4'), t('busy aisle b3–c3–d3')]],
          tryThis: t('Set the two busy edges (b3–c3, c3–d3) back to 1 and run again: the robot takes the middle aisle.'),
          options: { heuristic: 'manhattan', scale: 100 },
          look: { nodes: { '*': 'tile' }, source: 'dock', target: 'station', edges: 'lane', traveller: 'robot', scenery: [...['b2', 'c2', 'd2', 'f2', 'g2', 'b4', 'c4', 'd4', 'f4', 'g4'].map(n => ['shelf', ...cell(n), { w: 4.6 }]), ['forklift', 235, 232, { front: true }]] },
          graph: { directed: false, source: WAREHOUSE.at('a3'), target: WAREHOUSE.at('h3'), nodes: WAREHOUSE.nodes, edges: WAREHOUSE.edges },
          explain(o) {
            if (!o.found) return t('<p>The packing station cannot be reached.</p>');
            const busy = o.path.includes('c3');
            return t('<p>Fastest trip: <b>{seconds} seconds</b> along {route}.</p>', { seconds: o.cost, route: route(o) })
              + (busy ? t('<p>The robot goes through the busy aisle: the detour would take longer.</p>')
                : t('<p>It drives around the busy aisle: the detour is longer in distance but quicker in time.</p>'))
              + savings(o, 'spot');
          },
        },
        {
          id: 'maze',
          field: t('Puzzles & mazes'),
          title: t('Getting out of a maze'),
          summary: t('The corridor that points straight at the exit is a dead end. Does A* fall for it?'),
          mapping: [
            [t('Vertex'), t('a junction or the end of a corridor')],
            [t('Edge weight'), t('corridor length')],
            [t('Heuristic'), t('straight-line distance to the exit, ignoring walls')],
            [t('Result'), t('the shortest way out, even when the heuristic is misleading')],
          ],
          story: t('From the entrance three corridors branch off. The middle one heads straight for the exit and looks perfect to the heuristic, but it ends at a wall just before the exit. The real ways out go around the top or the bottom.'),
          key: [['In, Out', t('entrance and exit')], ['A–K', t('junctions')], ['F', t('the dead end next to the exit')]],
          tryThis: t('Knock through the wall: add an edge from F to Out and run again. The tempting corridor becomes the way out.'),
          options: { heuristic: 'euclidean' },
          look: { nodes: { In: 'door', Out: { kind: 'door', open: true }, '*': 'tile' }, edges: 'corridor', traveller: 'walker', scenery: [['wall', 752, 262, { w: 0.8, d: 3.4, h: 1.7 }]] },
          graph: {
            directed: false, geometric: true, source: 0, target: 12,
            nodes: [['In', 70, 260], ['A', 200, 260], ['B', 200, 100], ['C', 200, 420], ['D', 380, 260], ['E', 540, 260], ['F', 690, 260],
              ['G', 400, 80], ['H', 620, 80], ['I', 780, 140], ['J', 420, 440], ['K', 680, 440], ['Out', 830, 290]],
            edges: [[0, 1], [1, 2], [1, 3], [1, 4], [4, 5], [5, 6], [2, 7], [7, 8], [8, 9], [9, 12], [3, 10], [10, 11], [11, 12]],
          },
          explain(o) {
            if (!o.found) return t('<p>There is no way out of this maze.</p>');
            // Only claim the detour if A* really went down the dead end.
            const fooled = o.explored.includes('F') && !o.path.includes('F');
            return t('<p>Shortest way out: <b>{route}</b>, length {cost}.</p>', { route: route(o), cost: o.cost })
              + (fooled ? t('<p>A* first ran down the corridor towards the exit (D, E, F), because it looked closest. At the dead end its f = g + h values grew, so it went back and tried the other corridors. Unlike greedy search, it does not stop at the first way out it sees: it stops only when no other route could be shorter.</p>') : '')
              + savings(o, 'junction');
          },
        },
        {
          id: 'taxi',
          field: t('Ride hailing & delivery'),
          title: t('A taxi in a grid city with roadworks'),
          summary: t('In a city of straight streets, the right heuristic is the number of blocks, not the straight line.'),
          mapping: [
            [t('Vertex'), t('a street corner')],
            [t('Edge'), t('one block, cost 1; streets closed for roadworks are missing')],
            [t('Heuristic'), t('Manhattan distance: blocks east/west plus blocks north/south')],
            [t('Result'), t('the shortest drive; a heuristic closer to the true distance means less searching')],
          ],
          story: t('The taxi picks up at a5 and drops off at h3. Roadworks close the crossings between columns d and e except at the top, and two streets near the destination.'),
          key: [['a1 … h5', t('corners: avenue letter, street number')], [t('Missing edges'), t('streets closed for roadworks')], [t('Weights'), t('one block = 1')]],
          tryThis: t('Change the heuristic to “Straight line” and run again: the drive is still 13 blocks, but A* expands more corners, because the straight line underestimates more.'),
          options: { heuristic: 'manhattan', scale: 100 },
          look: { nodes: { '*': 'crossing' }, source: 'pickup', target: 'dropoff', edges: 'road', traveller: { kind: 'car', paint: 'amber', taxi: true }, scenery: [...CITY_BLOCKS, ...['d2-e2', 'd3-e3', 'd4-e4', 'd5-e5', 'f1-f2', 'g1-g2'].map(s => ['cone', ...between(...s.split('-')), {}])] },
          graph: { directed: false, source: TAXI.at('a5'), target: TAXI.at('h3'), nodes: TAXI.nodes, edges: TAXI.edges },
          explain(o) {
            if (!o.found) return t('<p>The drop-off cannot be reached with these streets closed.</p>');
            return t('<p>Shortest drive: <b>{blocks}</b>: {route}.</p>', { blocks: tn(o.cost, '{n} block', '{n} blocks'), route: route(o) }) + savings(o, 'corner')
              + (o.heuristic === 'manhattan'
                ? t('<p>Manhattan distance is closer to the true distance on a street grid than the straight line, so A* wastes less time on corners that only look promising.</p>')
                : o.heuristic === 'euclidean'
                  ? t('<p>The straight line is safe, but on a street grid it underestimates more than Manhattan distance, so A* expands corners it could have skipped.</p>')
                  : guarantee(o, 'drive'));
          },
        },
        {
          id: 'traveltime',
          field: t('Route planning pitfalls'),
          title: t('When the heuristic lies: travel time on a motorway'),
          summary: t('Measure cost in minutes but estimate in kilometres, and A* can miss the fastest route.'),
          mapping: [
            [t('Vertex'), t('a town or a motorway junction')],
            [t('Edge weight'), t('driving time in minutes')],
            [t('Heuristic'), t('straight-line distance in km: wrong units once a road is faster than 1 km per minute')],
            [t('Result'), t('with an overestimating heuristic, A* is no longer guaranteed the best route')],
          ],
          story: t('From the farm to the city there is a country road through town (8 + 8 minutes) and a longer motorway that is much faster (5 + 3 + 5 minutes). The heuristic counts kilometres, and on the motorway you cover more than a kilometre per minute.'),
          key: [['Farm, City', t('start and destination')], ['Town', t('country road through town')], ['On, Off', t('motorway junctions')], [t('Weights'), t('minutes')]],
          tryThis: t('Change the heuristic to “None” (Dijkstra) and run again: the motorway route is found. A heuristic must never overestimate the real cost.'),
          options: { heuristic: 'euclidean' },
          look: { nodes: { Farm: 'barn', Town: 'houses', City: 'city', On: 'sign', Off: 'sign' }, edges: 'road', traveller: { kind: 'car', paint: 'red' } },
          graph: {
            directed: false, source: 0, target: 2,
            nodes: [['Farm', 100, 260], ['Town', 450, 190], ['City', 800, 260], ['On', 160, 450], ['Off', 740, 450]],
            edges: [[0, 1, 8], [1, 2, 8], [0, 3, 5], [3, 4, 3], [4, 2, 5]],
          },
          explain(o) {
            if (!o.found) return t('<p>The city cannot be reached.</p>');
            let html = t('<p>A* returned <b>{route}</b>, taking <b>{minutes} minutes</b>.</p>', { route: route(o), minutes: o.cost });
            if (!o.optimal) {
              html += t('<p>But the fastest route takes <b>{minutes} minutes</b>. A* never tried it: the motorway junctions are far from the city in kilometres, so the heuristic made them look worse than they are, and A* reached the city by the country road first.</p>', { minutes: o.optimalCost });
            } else {
              html += t('<p>This is the fastest route.</p>');
            }
            html += o.admissible
              ? t('<p>The heuristic never overestimates on this map, so the answer is guaranteed to be optimal.</p>')
              : t('<p>The heuristic overestimates the remaining time somewhere on this map (it is not admissible). The fix is to estimate in the same unit as the cost: distance divided by the top speed gives minutes that can never be too high.</p>');
            return html;
          },
        },
      ],
    },

    // ---- One demo for each of the other algorithms. The ones without a graph (queens and the
    // security algorithms) set `options` only: the simulator shows their own canvas.

    bfs: {
      intro: t('Breadth-first search explores in rings: everything one step away, then two steps, then three. So the first time it reaches something, it has used the fewest possible steps. That answers “how far apart are they?” whenever every link counts the same.'),
      uses: [
        {
          id: 'friends',
          field: t('Social networks'),
          title: t('How are you connected to Zoe?'),
          summary: t('A social network wants to show the shortest chain of friends between you and someone you have never met.'),
          mapping: [
            [t('Vertex'), t('a person')],
            [t('Edge'), t('two people are friends')],
            [t('Result'), t('the shortest chain of introductions')],
          ],
          story: t('You would like to meet Zoe. BFS asks your friends first, then their friends, then the friends of those. The first chain that reaches her is a shortest one, because every shorter chain has already been checked.'),
          key: [['You, Zoe', t('the two people to connect')], ['Ann … Ivy', t('everyone in between')]],
          tryThis: t('Delete the edge Eli–Zoe and run again: they stop being direct friends, and the chain gets one step longer.'),
          look: { nodes: { '*': 'person', You: { kind: 'person', shirt: 'amber' }, Zoe: { kind: 'person', shirt: 'red' } }, edges: 'link', traveller: 'spark' },
          graph: {
            directed: false, source: 0, target: 10,
            nodes: [['You', 90, 260], ['Ann', 270, 110], ['Bob', 270, 270], ['Cat', 270, 430], ['Dan', 470, 70], ['Eli', 470, 200],
              ['Fay', 470, 330], ['Gus', 470, 460], ['Hal', 660, 110], ['Ivy', 660, 380], ['Zoe', 820, 240]],
            edges: [[0, 1, 1], [0, 2, 1], [0, 3, 1], [1, 4, 1], [1, 5, 1], [2, 6, 1], [3, 7, 1], [4, 8, 1], [5, 10, 1], [6, 9, 1], [7, 9, 1], [8, 10, 1], [9, 10, 1]],
          },
          explain(o) {
            if (!o.target) return t('<p>BFS met <b>{reached}</b> of the {total} people. Choose a target to see the chain that leads to one of them.</p>', { reached: o.reached.length, total: o.labels.length });
            if (!o.found) return t('<p>No chain of friends leads to {person}.</p>', { person: esc(o.target) });
            return t('<p>The shortest chain is <b>{route}</b>: <b>{links}</b>.</p>', { route: route(o), links: tn(o.distance, '{n} link', '{n} links') })
              + t('<p>No shorter chain exists, because BFS had already met everyone who is closer. Social networks use the same idea to suggest “people you may know”: those exactly two links away.</p>');
          },
        },
      ],
    },

    dfs: {
      intro: t('Depth-first search follows one trail as far as it goes, then steps back and tries the next one. It is a simple way to find everything that can be reached from a starting point, and so also everything that cannot.'),
      uses: [
        {
          id: 'garbage',
          field: t('Programming languages'),
          title: t('Finding memory a program no longer needs'),
          summary: t('A running program leaves objects behind that nothing uses any more. The garbage collector has to find them and free their memory.'),
          mapping: [
            [t('Vertex'), t('an object in memory')],
            [t('Edge'), t('one object holds a reference to another')],
            [t('Source'), t('the root: what the program can use directly')],
            [t('Result'), t('objects never reached are garbage')],
          ],
          story: t('Starting from Root, DFS follows every reference and marks what it finds. Old and Tmp still point at each other, but nothing in the program points at them, so DFS never gets there.'),
          key: [['Root', t('variables the program can use now')], ['Page, Cart, Item …', t('objects in use')], ['Old, Tmp', t('left over from an earlier page')]],
          tryThis: t('Delete the edge Root→Cart and run again: the cart becomes garbage, but Item1 stays, because Menu still uses it.'),
          graph: {
            directed: true, source: 0, target: -1,
            nodes: [['Root', 100, 230], ['Page', 290, 110], ['Cart', 290, 350], ['Menu', 490, 90], ['Item1', 520, 240], ['Item2', 490, 410],
              ['Logo', 700, 110], ['Old', 700, 310], ['Tmp', 800, 430]],
            edges: [[0, 1, 1], [0, 2, 1], [1, 3, 1], [3, 6, 1], [3, 4, 1], [2, 4, 1], [2, 5, 1], [7, 8, 1], [8, 7, 1]],
          },
          explain(o) {
            if (o.target) return t('<p>With a target, DFS stops as soon as it finds it, so it has not marked everything that is in use. Set the target to “None” to collect the garbage safely.</p>');
            return t('<p>DFS reached <b>{reached}</b> of the {total} objects. They stay in memory.</p>', { reached: o.reached.length, total: o.labels.length })
              + (o.missed.length
                ? t('<p>Never reached, so safe to free: <b>{objects}</b>. Counting references would miss objects that only point at each other; following them from the root does not.</p>', { objects: list(o.missed) })
                : t('<p>Everything is still in use, so there is nothing to free.</p>'));
          },
        },
      ],
    },

    cycle: {
      intro: t('A cycle is a trail that leads back to where it started. In a map that is harmless, but when the arrows mean “has to wait for”, a cycle means nobody can ever go first.'),
      uses: [
        {
          id: 'deadlock',
          field: t('Databases & operating systems'),
          title: t('Tasks that wait for each other forever'),
          summary: t('Six tasks run at once, and some wait for a file that another one has locked. Is anything stuck for good?'),
          mapping: [
            [t('Vertex'), t('a running task')],
            [t('Edge'), t('A → B: A waits for something B has locked')],
            [t('Cycle'), t('a deadlock: each task waits for the next, so none can continue')],
          ],
          story: t('Each arrow says who is waiting for whom. A task can finish once everything it waits for has finished. If the arrows form a loop, that moment never comes: this is a deadlock.'),
          key: [['T1 … T6', t('running tasks')], [t('Arrow'), t('is waiting for')]],
          tryThis: t('Delete the edge T4→T2, as if T4 gave up its request, and run again: the deadlock is gone.'),
          look: { nodes: { '*': 'server' }, edges: 'link' },
          graph: {
            directed: true, source: -1, target: -1,
            nodes: [['T1', 130, 150], ['T2', 360, 130], ['T3', 600, 130], ['T4', 480, 350], ['T5', 150, 390], ['T6', 780, 330]],
            edges: [[0, 1, 1], [1, 2, 1], [2, 3, 1], [3, 1, 1], [4, 0, 1], [2, 5, 1]],
          },
          explain(o) {
            if (!o.directed) return t('<p>Waiting has a direction, and this graph has none. Turn “Directed edges” back on and run again.</p>');
            if (o.cycle) {
              return t('<p><b>Deadlock:</b> {cycle}. Each of these tasks waits for the next one, so none of them can ever finish.</p>', { cycle: ltr(o.vertices) })
                + t('<p>Databases look for such a loop, cancel one of its tasks and let it try again later. Tasks outside the loop that wait for it are stuck too, until that happens.</p>');
            }
            return t('<p><b>No deadlock.</b> The tasks can finish in this order: <b>{order}</b>.</p>', { order: list(o.order.slice().reverse()) })
              + t('<p>Each task comes after everything it was waiting for.</p>');
          },
        },
      ],
    },

    dijkstra: {
      intro: t('Dijkstra finds the cheapest way from one place to every other when links have different costs: minutes, kilometres or money. It always settles the closest place next, so once a place is settled its distance is final.'),
      uses: [
        {
          id: 'ambulance',
          field: t('Emergency services'),
          title: t('The fastest way to the hospital'),
          summary: t('An ambulance has a patient on board. Which streets get it to the hospital in the fewest minutes?'),
          mapping: [
            [t('Vertex'), t('a junction')],
            [t('Edge weight'), t('minutes to drive that street now')],
            [t('Result'), t('the route with the fewest minutes in total')],
          ],
          story: t('The ambulance stands at Base. Some streets are long but clear, others short but jammed, so the weights are minutes, not distance. Dijkstra grows outwards from the base, always settling the junction it can reach soonest.'),
          key: [['Base', t('where the ambulance is')], ['A … E', t('junctions')], ['Hosp', t('the hospital')], [t('Weights'), t('minutes')]],
          tryThis: t('Click the label of the street B–E, change 12 to 8, and run again: a jam has cleared, and the route changes.'),
          look: { nodes: { Base: 'station', Hosp: { kind: 'building', h: 1.3, mat: 'wall' }, '*': 'junction' }, edges: 'road', traveller: { kind: 'car', paint: 'red' } },
          graph: {
            directed: false, source: 0, target: 6,
            nodes: [['Base', 90, 260], ['A', 270, 110], ['B', 270, 410], ['C', 460, 250], ['D', 640, 110], ['E', 640, 410], ['Hosp', 820, 260]],
            edges: [[0, 1, 4], [0, 2, 2], [2, 1, 1], [1, 3, 5], [2, 3, 8], [1, 4, 9], [3, 4, 2], [3, 5, 3], [2, 5, 12], [4, 6, 6], [5, 6, 2]],
          },
          explain(o) {
            if (!o.target) return t('<p>Dijkstra worked out the fastest way to every junction it can reach. Choose a target to see one route.</p>');
            if (!o.found) return t('<p>No open street leads to {place}.</p>', { place: esc(o.target) });
            return t('<p>Fastest route: <b>{route}</b>, <b>{minutes} minutes</b> over {streets}.</p>', { route: route(o), minutes: o.cost, streets: tn(o.path.length - 1, '{n} street', '{n} streets') })
              + t('<p>The route with the fewest streets is not always the fastest. Dijkstra compares minutes, and it is guaranteed to find the best total as long as no weight is negative.</p>');
          },
        },
      ],
    },

    greedy: {
      intro: t('Greedy best-first search always runs towards whatever looks closest to the goal and never adds up what the way there has cost. It is quick, and often good enough, but it can walk straight into trouble.'),
      uses: [
        {
          id: 'swamp',
          field: t('Video games'),
          title: t('A quick path for a crowd of monsters'),
          summary: t('Hundreds of monsters chase the player. The game needs a path for each of them right now, even if it is not the best one.'),
          mapping: [
            [t('Vertex'), t('a tile of the map')],
            [t('Edge weight'), t('seconds to cross: grass 1, swamp 3')],
            [t('Heuristic'), t('Manhattan distance to the player')],
            [t('Result'), t('a path found with very little work, but not always the fastest')],
          ],
          story: t('The monster at a3 wants to reach h3. A swamp lies in the middle of the straight line. Greedy search only looks at how close each tile is to the goal, so it never notices how slow the swamp is.'),
          key: [['a1 … h5', t('tiles: column letter, row number')], [t('Swamp'), t('tiles c3 to f3: 3 seconds a step')], [t('Other steps'), t('1 second')]],
          tryThis: t('Delete tile c3 and run again: pushed off the straight line, greedy search happens to miss the swamp. It got lucky; it did not plan it.'),
          options: { heuristic: 'manhattan', scale: 100 },
          look: { nodes: { '*': 'tile', c3: 'pond', d3: 'pond', e3: 'pond', f3: 'pond' }, source: 'start', target: 'flag', edges: 'path', traveller: 'walker' },
          graph: { directed: false, source: SWAMP.at('a3'), target: SWAMP.at('h3'), nodes: SWAMP.nodes, edges: SWAMP.edges },
          explain(o) {
            if (!o.found) return t('<p>The monster cannot reach the player.</p>');
            return t('<p>Greedy search looked at only <b>{expanded}</b> of the {all} and found a path that takes <b>{cost} seconds</b>.</p>', { expanded: o.expanded, all: PLACES.tile(o.vertices), cost: o.cost })
              + (o.optimal
                ? t('<p>This time it is also the fastest path, but nothing guarantees that.</p>')
                : t('<p>The fastest path takes <b>{best} seconds</b>: it walks around the swamp. For a crowd that has to move now, a decent path at once can be better than the best path later.</p>', { best: o.optimalCost }));
          },
        },
      ],
    },

    vdp: {
      intro: t('Vertex-disjoint paths share nothing but their two ends. Counting them tells you how many things can break in between before the two ends lose each other.'),
      uses: [
        {
          id: 'backup',
          field: t('Computer networks'),
          title: t('How many routers can fail?'),
          summary: t('Two data centres must stay connected. How many routers can break before the link between them is lost?'),
          mapping: [
            [t('Vertex'), t('a router')],
            [t('Edge'), t('a cable between two routers')],
            [t('Source'), t('the first data centre')],
            [t('Sink'), t('the second data centre')],
            [t('Result'), t('routes that share no router: if one route fails, the others still work')],
          ],
          story: t('Data travels from DC1 to DC2 through six routers. Two routes that use the same router fail together, so only routes with no router in common count as real backups.'),
          key: [['DC1, DC2', t('data centres')], ['R1 … R6', t('routers')]],
          tryThis: t('Delete router R3 and run again to see how much safety is left.'),
          look: { nodes: { DC1: 'server', DC2: 'server', '*': 'beacon' }, edges: 'link' },
          graph: {
            directed: false, source: 0, target: 7,
            nodes: [['DC1', 90, 260], ['R1', 300, 90], ['R2', 300, 260], ['R3', 300, 430], ['R4', 590, 90], ['R5', 590, 260], ['R6', 590, 430], ['DC2', 810, 260]],
            edges: [[0, 1, 1], [0, 2, 1], [0, 3, 1], [1, 4, 1], [1, 5, 1], [2, 5, 1], [3, 5, 1], [3, 6, 1], [4, 7, 1], [5, 7, 1], [6, 7, 1]],
          },
          explain(o) {
            if (!o.count) return t('<p>The two data centres are not connected.</p>');
            const direct = o.routes.some(r => r.split(' → ').length === 2);
            const items = o.routes.map(r => `<li>${ltr(r)}</li>`).join('');
            return t('<p>There are <b>{routes}</b> with no router in common:</p>', { routes: tn(o.count, '{n} route', '{n} routes') }) + `<ul>${items}</ul>`
              + (direct
                ? t('<p>One of them is a direct cable that needs no router, so no router failure can cut the link.</p>')
                : o.count > 1
                ? t('<p>So any {n} of the routers can fail and the data centres still reach each other. If {all} fail, the link can be lost.</p>', { n: o.count - 1, all: o.count })
                : t('<p>There is no backup: one failing router can cut the link.</p>'));
          },
        },
      ],
    },

    queens: {
      intro: t('The queens puzzle is a small model of many scheduling problems: place things one at a time, check the rules after each one, and step back when you get stuck. That method is called backtracking.'),
      uses: [
        {
          id: 'sensors',
          field: t('Planning with rules'),
          title: t('Placing sensors that must not see each other'),
          summary: t('Each row of a field needs one laser sensor, and no sensor may stand in another one’s beam.'),
          mapping: [
            [t('Square'), t('a possible place for a sensor')],
            [t('Queen'), t('a sensor; its beams run along the row, the column and both diagonals')],
            [t('Result'), t('one sensor per row, none in another’s beam')],
          ],
          story: t('The field is a grid of 4 by 4 places. The planner puts one sensor in each row, always in the first place that is out of every beam. When a row has no such place left, it goes back and moves the sensor before it.'),
          key: [[t('Queen'), t('a sensor')], [t('Marked squares'), t('covered by a beam')]],
          tryThis: t('Go back, choose size 3 and run again: some sets of rules have no solution, and backtracking proves it.'),
          options: { size: '4' },
          explain(o) {
            return (o.solved
              ? t('<p>All <b>{size}</b> sensors have a place where no beam touches another sensor.</p>', { size: o.size })
              : t('<p>There is <b>no way</b> to place {size} sensors on this field. The search tried every possibility, so this is a proof.</p>', { size: o.size }))
              + t('<p>The planner tried {placements} places and had to take a sensor back {backtracks} times. Exam timetables, staff rosters and sudoku solvers work the same way, with different rules.</p>', { placements: o.placements, backtracks: o.backtracks });
          },
        },
      ],
    },

    tsp: {
      intro: t('The travelling salesman problem asks for the shortest round trip that visits every stop once. With a few stops a computer can prove the best answer; with many, it settles for a very good one.'),
      uses: [
        {
          id: 'courier',
          field: t('Parcel delivery'),
          title: t('A courier’s daily round'),
          summary: t('A van leaves the depot, visits five customers and comes back. In which order should it drive?'),
          mapping: [
            [t('Vertex'), t('the depot or a customer')],
            [t('Edge weight'), t('kilometres between two stops')],
            [t('Result'), t('the shortest round trip')],
          ],
          story: t('Five parcels are on the van. The number of possible orders grows very fast with every extra stop, so the search drops an order as soon as it can no longer beat the best one found so far.'),
          key: [['Depot', t('start and end of the round')], ['C1 … C5', t('customers')], [t('Weights'), t('kilometres')]],
          tryThis: t('Change the method to nearest neighbour and run again: always driving to the closest stop is easy, but look at the total.'),
          options: { method: 'exact' },
          look: { nodes: { Depot: 'warehouse', '*': 'home' }, edges: 'road' },
          graph: {
            directed: false, geometric: true, source: 0, target: -1,
            nodes: [['Depot', 440, 260], ['C1', 330, 130], ['C2', 120, 110], ['C3', 620, 150], ['C4', 800, 380], ['C5', 180, 420]],
            edges: ALL_PAIRS(6),
          },
          explain(o) {
            if (!o.found) return t('<p>These roads do not allow a round trip through every stop.</p>');
            let html = t('<p>Round trip: <b>{tour}</b>, <b>{cost} km</b>.</p>', { tour: ltr(o.tour), cost: o.cost });
            if (o.optimal) html += t('<p>This is the shortest round possible.</p>');
            else html += t('<p>The shortest round is {best} km, so this one is {extra} km longer than it has to be.</p>', { best: o.optimalCost, extra: o.extra });
            return html + t('<p>Real delivery companies have hundreds of stops and time windows, so they start from a quick round and keep improving it, as the 2-opt method does.</p>');
          },
        },
      ],
    },

    caesar: {
      intro: t('The Caesar cipher moves every letter a fixed number of places along the alphabet. It protects nothing today, but it is still handy for text that should not be readable at first glance.'),
      uses: [
        {
          id: 'spoiler',
          field: t('Online forums'),
          title: t('Hiding a spoiler with ROT13'),
          summary: t('You want to discuss the end of a film without spoiling it for people who only scroll past.'),
          mapping: [
            [t('Message'), t('the spoiler')],
            [t('Shift'), t('13 places, half the alphabet, known to everyone')],
            [t('Result'), t('text nobody reads by accident')],
          ],
          story: t('Forums have used a shift of 13, called ROT13, since the 1980s. The alphabet has 26 letters, so shifting by 13 twice brings every letter home: the same step hides and reveals.'),
          key: [[t('Top row'), t('the spoiler')], [t('Bottom row'), t('what you post')]],
          tryThis: t('Copy the hidden text into the message box, change the mode to crack and run again: the computer finds the shift by itself, so never use this for a real secret.'),
          options: { mode: 'encrypt', shift: '13', message: 'The butler did it!' },
          explain(o) {
            if (o.mode === 'crack') return t('<p>The computer guessed a shift of <b>{shift}</b> and read: <b>{text}</b>. It only had to try 26 shifts.</p>', { shift: o.shift, text: ltr(o.output) });
            const text = t('<p>The text becomes <b>{text}</b>.</p>', { text: ltr(o.output) });
            if (o.mode === 'decrypt') return text + t('<p>If it still looks like nonsense, it was hidden with another shift. There are only 25 to try.</p>');
            return text + (Number(o.options.shift) === 13
              ? t('<p>Readers who want to know shift it by 13 again. This hides text from the eye, not from anyone who tries.</p>')
              : t('<p>To read it, shift back by {shift}. There are only 25 real shifts to try, so this hides text from the eye, not from anyone who tries.</p>', { shift: Number(o.options.shift) }));
          },
        },
      ],
    },

    vigenere: {
      intro: t('Vigenère uses a different shift for each letter, taken from a keyword. The same letter no longer always turns into the same code letter, which kept simple letter counting from working for centuries.'),
      uses: [
        {
          id: 'telegraph',
          field: t('History'),
          title: t('A field telegram in the 1860s'),
          summary: t('Telegraph wires can be tapped. Two camps share a key phrase and send their orders in code.'),
          mapping: [
            [t('Message'), t('the order to send')],
            [t('Key'), t('a phrase both camps know')],
            [t('Result'), t('what anyone tapping the wire reads')],
          ],
          story: t('In the American Civil War the Confederate side sent messages in Vigenère, and one of its key phrases was “Manchester Bluff”. Each letter of the order is shifted by the key letter written below it.'),
          key: [[t('Key row'), t('the key phrase, repeated under the message')], [t('Bottom row'), t('what goes over the wire')]],
          tryThis: t('Shorten the key to one letter and run again: every letter now moves by the same amount, and you are back at the Caesar cipher.'),
          options: { mode: 'encrypt', message: 'Send supplies by river', key: 'MANCHESTERBLUFF' },
          explain(o) {
            const shown = t('<p>The text becomes <b>{text}</b>.</p>', { text: ltr(o.output) });
            const spread = o.options.mode === 'encrypt' ? letterSpread(o.options.message, o.output) : null;
            return shown
              + (spread ? t('<p>The letter “{letter}” turned into {codes}: counting letters no longer gives it away at once.</p>', { letter: esc(spread.letter), codes: list(spread.codes) }) : '')
              + t('<p>It was still broken: a key that repeats leaves a rhythm in the code, and the Union side read many of these messages.</p>');
          },
        },
      ],
    },

    xor: {
      intro: t('XOR compares two bits and gives 1 when they differ. Doing it twice with the same value brings the original back. Ciphers use that, and so do disks that survive a crash.'),
      uses: [
        {
          id: 'raid',
          field: t('Data storage'),
          title: t('Rebuilding a broken disk'),
          summary: t('A server keeps three disks: two with data and one with their XOR. When a disk dies, nothing is lost.'),
          mapping: [
            [t('Message'), t('the data on disk A')],
            [t('Key'), t('the data on disk B')],
            [t('Result'), t('the parity, stored on disk C')],
          ],
          story: t('Disk C stores A XOR B, called the parity. If disk A breaks, C XOR B gives A back, and if disk B breaks, C XOR A gives B back. This is the idea behind RAID 5.'),
          key: [[t('Message row'), t('disk A')], [t('Key row'), t('disk B')], [t('Result row'), t('disk C, the parity')]],
          tryThis: t('Change one letter of disk A and run again: only the parity at that place changes, so updating it is cheap.'),
          options: { mode: 'encrypt', pad: 'repeat', message: 'Photo 7.jpg', key: 'Invoice.pdf' },
          explain(o) {
            if (o.options.mode !== 'encrypt' || o.options.pad !== 'repeat') {
              return t('<p>With these settings the simulator shows XOR as a cipher, not as a disk array. Press “Reset demo” to go back to the three disks.</p>');
            }
            return t('<p>Disk C stores <b>{hex}</b>. It takes the space of one disk, yet it protects both.</p>', { hex: ltr(o.hex) })
              + t('<p>XOR those bytes with disk B and disk A comes back exactly. With one parity disk, one broken disk is fine; two broken at once are not.</p>');
          },
        },
      ],
    },

    sha256: {
      intro: t('SHA-256 turns any data into a fingerprint of 256 bits. The same data always gives the same fingerprint, and the smallest change gives a completely different one.'),
      uses: [
        {
          id: 'download',
          field: t('Software downloads'),
          title: t('Is this file the real one?'),
          summary: t('A project publishes the SHA-256 of its installer. You compare it with the hash of the file you downloaded.'),
          mapping: [
            [t('Message'), t('the contents of the file')],
            [t('Digest'), t('the fingerprint shown on the download page')],
            [t('Result'), t('same fingerprint, same file')],
          ],
          story: t('The short text here stands for a whole file. The demo hashes it, then flips a single bit, as a damaged download would, and hashes it again.'),
          key: [[t('Original digest'), t('what the project published')], [t('Changed digest'), t('what your damaged copy gives')]],
          tryThis: t('Change the mode to hash and type any text: however long the text is, the digest stays the same length.'),
          options: { mode: 'avalanche', message: 'installer 2.1' },
          explain(o) {
            if (o.options.mode !== 'avalanche') {
              return t('<p>The fingerprint is <b>{digest}</b>. If your copy gives the same 64 characters, it is the same file.</p>', { digest: ltr(o.digest) });
            }
            return t('<p>The published fingerprint starts with <b>{first}</b>, the damaged file’s with <b>{second}</b>.</p>', { first: ltr(o.digest.slice(0, 8)), second: ltr(o.changedDigest.slice(0, 8)) })
              + t('<p>One changed bit in the file changed <b>{bits} of the 256 bits</b> of the fingerprint, so nobody could overlook it. The hash must come from a place you trust: whoever swaps the file could swap a hash beside it too.</p>', { bits: o.changedBits });
          },
        },
      ],
    },

    'password-hashing': {
      intro: t('Websites should never store your password, only a slow, salted hash of it. Then a stolen database does not hand over the passwords, and every guess costs the thief real work.'),
      uses: [
        {
          id: 'breach',
          field: t('Website security'),
          title: t('A thief with a stolen user database'),
          summary: t('Someone has copied a shop’s user table and tries common passwords against one account.'),
          mapping: [
            [t('Message'), t('the password Bob chose')],
            [t('Login attempt'), t('the thief’s guess')],
            [t('Salt'), t('random bytes, different for each user')],
            [t('Iterations'), t('how much work each guess costs')],
          ],
          story: t('Alice and Bob chose the same password, but their salts differ, so their stored hashes do too. The thief guesses “letmein” for Bob’s account and has to repeat the whole slow hash to check it.'),
          key: [['Alice, Bob, Carol, Dana', t('users in the stolen table')], ['PBKDF2', t('the slow, salted hash')]],
          tryThis: t('Change the guess to “sunshine”, which is Bob’s password, and run again. A strong hash cannot save a password that is easy to guess.'),
          options: { account: 'bob', iterations: '4', message: 'sunshine', key: 'letmein' },
          explain(o) {
            return (o.verified
              ? t('<p><b>The guess was right.</b> The hash did its job, but this password is on every list of common passwords.</p>')
              : t('<p><b>The guess was wrong,</b> and checking it still cost the full work.</p>'))
              + t('<p>Here one guess costs {work}. Real sites use hundreds of thousands, and the salt forces the thief to start again for every user.</p>', { work: tn(o.iterations, '{n} round of HMAC', '{n} rounds of HMAC') });
          },
        },
      ],
    },

    hmac: {
      intro: t('HMAC adds a tag to a message that only someone with the shared key could have made. It does not hide the message; it proves who sent it and that nobody changed it.'),
      uses: [
        {
          id: 'payment',
          field: t('Online payments'),
          title: t('Is this payment message real?'),
          summary: t('A payment service tells a shop “order 42 is paid”. How does the shop know the message is real?'),
          mapping: [
            [t('Shared key'), t('known only to the shop and the payment service')],
            [t('Message'), t('what the payment service sent')],
            [t('Message received'), t('what arrived at the shop')],
            [t('Result'), t('accept only when both tags match')],
          ],
          story: t('The payment service sends the amount together with its HMAC tag. On the way someone changes the amount from 10 to 99. The shop works out the tag again from what it received.'),
          key: [[t('Sent tag'), t('made by the payment service')], [t('New tag'), t('worked out by the shop')]],
          tryThis: t('Change the received message back to amount=10 and run again: the tags match, and the shop accepts it.'),
          options: { mode: 'verify', key: 'shop and bank key', message: 'order=42 amount=10', message2: 'order=42 amount=99', key2: 'shop and bank key' },
          explain(o) {
            if (o.options.mode !== 'verify') return t('<p>The tag is <b>{tag}</b>. The payment service sends it along with the message.</p>', { tag: ltr(o.tag) });
            return o.verified
              ? t('<p><b>The shop accepts the message.</b> All 32 bytes of the tag match, so it came from someone with the key and was not changed.</p>')
              : t('<p><b>The shop rejects the message.</b> {n} of the 32 bytes of the tag differ. Whoever changed it did not have the key, so they could not make a matching tag.</p>', { n: o.differentBytes });
          },
        },
      ],
    },

    rsa: {
      intro: t('RSA has two keys: a public one that locks and a private one that opens. So a stranger can send you a secret without ever meeting you first.'),
      uses: [
        {
          id: 'bank',
          field: t('Online banking'),
          title: t('Sending a code only the bank can read'),
          summary: t('You need to send a secret number to your bank over a network other people can watch.'),
          mapping: [
            [t('Public key'), t('(n, e): on the bank’s website, for everyone')],
            [t('Private key'), t('d: never leaves the bank')],
            [t('Message'), t('your secret number')],
          ],
          story: t('The bank picks two primes and publishes (n, e). You lock the number 1234 with it. Everyone can see the locked number, but only the bank has d, so only the bank can open it.'),
          key: [['p, q, d', t('the bank’s secrets')], ['n, e', t('public')], ['m', t('your number')], ['c', t('what the network sees')]],
          tryThis: t('Change the primes to 101 and 113 and run again: a bigger n is harder to split. Real keys use primes hundreds of digits long.'),
          options: { mode: 'number', exponent: 'auto', p: '61', q: '53', message: '1234' },
          explain(o) {
            return t('<p>The network sees only <b>{c}</b>. The bank opens it with its private key and reads <b>{m}</b>.</p>', { c: ltr(o.c), m: ltr(o.decrypted) })
              + t('<p>To open it too, a spy would have to split n = {n} into its two primes. That is easy here and hopeless at real sizes. In practice RSA carries a key or a signature, with random padding, and a faster cipher does the rest.</p>', { n: o.n });
          },
        },
      ],
    },

    'diffie-hellman': {
      intro: t('Diffie-Hellman lets two people agree on a secret key while everyone is listening. Chat apps and web browsers do something like it every time they open a secure connection.'),
      uses: [
        {
          id: 'chat',
          field: t('Private messaging'),
          title: t('Starting a private chat'),
          summary: t('Two phones that have never met need the same key, and the only way to talk is over the internet.'),
          mapping: [
            [t('Public numbers'), t('p and g, built into the app')],
            [t('Secret numbers'), t('one on each phone, never sent')],
            [t('Shared key'), t('locks every message of the chat')],
          ],
          story: t('Alice opens a chat with Bob. Each phone picks a secret number and sends one value made from it. The company running the servers sees both values, but not the key that the phones reach.'),
          key: [['Alice, Bob', t('the two phones')], ['Eve', t('anyone on the way, even the chat company')]],
          tryThis: t('Change the mode to man in the middle: this is why chat apps let you compare a security code with your friend.'),
          options: { mode: 'exchange', p: '101', g: '2', a: '37', b: '58' },
          explain(o) {
            if (o.options.mode === 'mitm') {
              return t('<p>Alice’s phone has the key {a} and Bob’s has {b}: Eve sits between them and reads everything.</p>', { a: o.keyAlice, b: o.keyBob })
                + t('<p>If the two compare a code made from their keys, in person or on a call, they notice at once.</p>');
            }
            return t('<p>The network saw <b>{A}</b> and <b>{B}</b>. Both phones reached the key <b>{key}</b>, which was never sent.</p>', { A: o.A, B: o.B, key: o.keyAlice })
              + t('<p>Many chat apps repeat this often, so a key stolen today does not open the messages of yesterday.</p>');
          },
        },
      ],
    },

    signatures: {
      intro: t('A digital signature proves who wrote something and that nobody changed it since. Anyone can check it, but only the owner of the private key can make it.'),
      uses: [
        {
          id: 'update',
          field: t('Software updates'),
          title: t('Is this update really from the maker?'),
          summary: t('Your phone downloads an update over a network it cannot trust. How does it know the update is genuine?'),
          mapping: [
            [t('Private key'), t('kept safe by the company that makes the phone')],
            [t('Public key'), t('built into every phone')],
            [t('Message'), t('the update')],
            [t('Result'), t('install it only when the signature is valid')],
          ],
          story: t('Alice stands for the company, and Bob for your phone. The company signs each update once. On the way someone swaps the update for one of their own, but the signature still belongs to the real one.'),
          key: [['Alice', t('the company')], ['Bob', t('your phone')], ['Eve', t('someone who controls the network')]],
          tryThis: t('Change the mode to sign and verify and run again: the untouched update is accepted.'),
          options: { mode: 'tamper', message: 'Update 5.2 from Alice', message2: 'Update 5.2 with a virus', p: '61', q: '53' },
          explain(o) {
            const rest = t('<p>The key on the phone does not have to be secret, because it can only check signatures, not make them. That is why millions of phones can carry the same public key.</p>');
            if (!o.valid) return t('<p><b>The phone refuses the update.</b> The signature opens to {opened}, but the update that arrived hashes to {own}.</p>', { opened: o.openedHash, own: o.ownHash }) + rest;
            const same = o.options.mode === 'sign' || (o.options.mode === 'tamper' && o.options.message === o.options.message2);
            return (same
              ? t('<p><b>The phone installs the update.</b> The signature and the update both give {own}, so it comes from the maker, unchanged.</p>', { own: o.ownHash })
              : t('<p><b>The phone is fooled.</b> Both give {own}, but only because the demo key is tiny. Real keys are far too big for this to happen.</p>', { own: o.ownHash })) + rest;
          },
        },
      ],
    },

    aes: {
      intro: t('AES is the cipher that locks most of the data you use: disks, Wi-Fi, web pages and chats. The same key locks and unlocks, and without it the bytes look like noise.'),
      uses: [
        {
          id: 'laptop',
          field: t('Disk encryption'),
          title: t('A thief opens a stolen laptop'),
          summary: t('A laptop is stolen and its disk is copied. Can the thief read the files on it?'),
          mapping: [
            [t('Block'), t('16 bytes of a file, as stored on the disk')],
            [t('Key'), t('made from the owner’s password')],
            [t('Result'), t('the file, but only with the right key')],
          ],
          story: t('The disk stores only ciphertext. The thief knows how AES works and tries a key that is almost right: a single letter differs. The demo decrypts one block with it.'),
          key: [[t('Ciphertext'), t('what is on the disk')], [t('Block after ten rounds'), t('what the thief gets')]],
          tryThis: t('Change the last letter of the key from 2 to 1, the owner’s real key, and run again.'),
          options: { mode: 'decrypt', rounds: 'grouped', message: '03ea414f709eb8569be6c6fb910f8943', key: 'laptop password2' },
          explain(o) {
            if (o.options.mode !== 'decrypt') return t('<p>This is what the disk stores instead of your text: <b>{hex}</b>.</p>', { hex: ltr(o.output) });
            return (o.text
              ? t('<p><b>The key fits.</b> The block reads <b>{text}</b>.</p>', { text: ltr(o.text) })
              : t('<p><b>The key does not fit.</b> The thief gets <b>{hex}</b>, which means nothing. An almost right key helps no more than a random one.</p>', { hex: ltr(o.output) }))
              + t('<p>So the weak point is the password, not AES. Real disk encryption makes the key with a slow password hash and uses a different tweak for every place on the disk.</p>');
          },
        },
      ],
    },

    merkle: {
      intro: t('A Merkle tree sums up a large set in one short hash. Later, a handful of hashes is enough to prove that one piece belongs to it, without having the rest.'),
      uses: [
        {
          id: 'pieces',
          field: t('File sharing'),
          title: t('Getting a big file from strangers'),
          summary: t('You download a film in pieces from people you do not know. How do you notice a fake piece at once?'),
          mapping: [
            [t('Item'), t('one piece of the file')],
            [t('Root'), t('a short hash from a source you trust')],
            [t('Proof'), t('a few hashes sent with each piece')],
            [t('Result'), t('keep the piece only when it leads to the root')],
          ],
          story: t('You trust only the root, which came with the link. Each stranger sends a piece and its proof. Piece 3 was swapped for something else on the way.'),
          key: [['Item 1 … Item 8', t('the pieces')], ['Root', t('the hash you trust')]],
          tryThis: t('Change the mode to build and prove an item and run again: the real piece leads to the root, so you keep it.'),
          options: { mode: 'tamper', item: '3', message: 'piece 1, piece 2, piece 3, piece 4, piece 5, piece 6, piece 7, piece 8', message2: 'virus' },
          explain(o) {
            const count = tn(Number(o.proofLength), '{n} hash', '{n} hashes');
            return (o.valid === 'true'
              ? t('<p><b>Keep the piece.</b> Its proof of {count} leads to the root you trust.</p>', { count })
              : t('<p><b>Throw the piece away.</b> With its proof of {count} it does not lead to the root you trust.</p>', { count }))
              + t('<p>You can check every piece as it arrives and ask someone else for a new one. Without a tree you would have to finish the whole download before you could check it.</p>');
          },
        },
      ],
    },

    kmeans: {
      intro: t('K-means finds groups in data that nobody has sorted. Give it points and a number of groups, and it places a centre in the middle of each.'),
      uses: [
        {
          id: 'customers',
          field: t('Shops & marketing'),
          title: t('Which kinds of customers do we have?'),
          summary: t('A shop knows how often each customer comes and how much they spend. Are there natural groups?'),
          mapping: [
            [t('Point'), t('one customer')],
            [t('x axis'), t('visits in a year')],
            [t('y axis'), t('money spent on each visit')],
            [t('Centre'), t('the typical customer of a group')],
          ],
          story: t('Each dot is a customer. Some drop in often and buy little, some come rarely but spend a lot, and some are in between. Nobody told the computer that; it only sees the dots.'),
          key: [[t('Numbers in the dots'), t('the group each customer was put in')], [t('Diamonds'), t('the group centres')]],
          tryThis: t('Change the number of clusters to 5 and run again. The total distance drops, but do five groups still mean something to the shop?'),
          options: { data: 'custom', k: '3', init: 'random', seed: '8', points: '8 38, 12 42, 10 33, 15 40, 17 36, 13 45, 38 22, 42 26, 45 20, 40 18, 47 25, 36 27, 68 8, 72 12, 75 6, 70 10, 78 9, 66 13, 80 11' },
          explain(o) {
            const groups = o.centres.split('; ').map((c, i) => { const [x, y] = c.split(' '); return { n: i + 1, x: Math.round(x), y: Math.round(y), size: Number(o.sizes.split(' ')[i]) }; });
            const items = groups.map(g => `<li>${t('Group {n}: {size} customers, about {x} visits a year and {y} spent each time', g)}</li>`).join('');
            return t('<p>K-means settled after {rounds} and found these typical customers:</p>', { rounds: tn(Number(o.rounds), '{n} round', '{n} rounds') }) + `<ul>${items}</ul>`
              + t('<p>The shop can now treat each group differently, for example with a loyalty card for the frequent ones. The names and the reasons still have to come from people.</p>');
          },
        },
      ],
    },

    perceptron: {
      intro: t('A perceptron learns a simple yes-or-no rule from examples. It weighs a few measurements, adds them up and looks at the sign. Whenever it is wrong, it corrects the weights a little.'),
      uses: [
        {
          id: 'ripe',
          field: t('Farming & food'),
          title: t('Is this mango ripe?'),
          summary: t('A sorting machine measures how red and how soft each mango is. Can it learn from examples which ones are ripe?'),
          mapping: [
            [t('Point'), t('one mango')],
            [t('x axis'), t('redder (right) or greener (left) than average')],
            [t('y axis'), t('softer (up) or harder (down) than average')],
            [t('Dividing line'), t('the rule the machine has learned')],
          ],
          story: t('A worker marked ten mangoes: + is ripe, − is not. The machine looks at them one by one. Each mistake moves the line until all ten are on the right side.'),
          key: [['+', t('ripe')], ['−', t('not ripe')], [t('Diamond'), t('the ripe side of the line')]],
          tryThis: t('Go back and change the sign of one ripe mango to − in the list of points, then run again: one wrong label can keep the machine from ever finishing.'),
          options: { mode: 'perceptron', data: 'custom', points: '2.5 -3.5 -, -3 2 -, -2 -0.5 -, 4.5 -2 +, 0.5 -1 -, 4.5 1.5 +, -3 0.5 -, 2 1 +, 0.5 1.5 +, 2.5 2.5 +' },
          explain(o) {
            if (o.options.mode !== 'perceptron') return t('<p>This mode shows the other half of learning: how to walk down a loss curve. Press “Reset demo” to go back to the mangoes.</p>');
            return o.separated === 'true'
              ? t('<p><b>The machine has learned the rule.</b> It needed {updates} and now sorts every example correctly.</p>', { updates: tn(Number(o.updates), '{n} correction', '{n} corrections') })
                + t('<p>For a new mango it only has to look at which side of the line it falls. Whether it is right depends on how good the examples were.</p>')
              : t('<p><b>The machine has not found a rule.</b> After {passes} it still makes mistakes, so either the examples contradict each other or a straight line is too simple.</p>', { passes: tn(Number(o.passes), '{n} pass', '{n} passes') });
          },
        },
      ],
    },

    minimax: {
      intro: t('Minimax lets a program plan ahead against someone who wants the opposite. It assumes the other side always answers as well as possible, and picks the move whose worst case is best.'),
      uses: [
        {
          id: 'phonegame',
          field: t('Video games'),
          title: t('The phone game that never loses'),
          summary: t('You play tic-tac-toe against your phone. How does it find the one move that saves the game?'),
          mapping: [
            [t('Position'), t('the board as it is now')],
            [t('Branch'), t('one possible move')],
            [t('Score'), t('+1 when the phone wins, 0 for a draw, −1 when you win')],
            [t('Result'), t('the move with the best worst case')],
          ],
          story: t('The phone plays X. You (O) already have two in a row and threaten to win. The phone looks at every way the game can end, and skips the branches that cannot change its mind.'),
          key: [['X', t('the phone')], ['O', t('you')], [t('Dashed boxes'), t('skipped, because they cannot matter')]],
          tryThis: t('Change the method to plain minimax and run again: the same move, but with almost three times as much work.'),
          options: { mode: 'alphabeta', data: 'win' },
          explain(o) {
            const square = Number(o.move);
            const outcome = Number(o.value) * (o.player === 'X' ? 1 : -1);
            return t('<p>{player} should take <b>square {square}</b>.</p>', { player: o.player, square })
              + (outcome > 0 ? t('<p>That wins, whatever the other side answers.</p>') : outcome < 0 ? t('<p>Even the best move loses if the other side plays well, but it still hopes for a mistake.</p>') : t('<p>That holds a draw, which is the best possible here.</p>'))
              + t('<p>Alpha-beta looked at {few} positions and plain minimax at {all}. In chess the same trick lets a program look roughly twice as many moves ahead.</p>', { few: o.alphaBetaVisited, all: o.minimaxVisited });
          },
        },
      ],
    },

    network: {
      intro: t('A neural network is made of simple units joined by weights. Nobody writes the rule down: the network finds the weights by itself, by looking at examples and correcting its mistakes.'),
      uses: [
        {
          id: 'stairs',
          field: t('Smart homes'),
          title: t('One light, two switches'),
          summary: t('The light on the stairs has a switch upstairs and one downstairs. Can a network learn from examples when the light is on?'),
          mapping: [
            [t('Input 1'), t('the switch downstairs: 0 or 1')],
            [t('Input 2'), t('the switch upstairs: 0 or 1')],
            [t('Output'), t('the light: near 1 for on, near 0 for off')],
          ],
          story: t('The light is on when exactly one switch is up. That sounds simple, but no single straight line separates “on” from “off”. The hidden units together can do it.'),
          key: [['Input 1, Input 2', t('the two switches')], ['Hidden', t('helpers that find a useful in-between step')], ['Output', t('the light')]],
          tryThis: t('Change the number of hidden units to 2 and try different seeds: with so few helpers, some networks get stuck.'),
          options: { data: 'xor', k: '3', rate: '2', seed: '1', item: '3' },
          explain(o) {
            const names = [t('both down'), t('only upstairs up'), t('only downstairs up'), t('both up')];
            const items = o.outputs.split(' ').map((v, i) => `<li>${names[i]}: ${Number(v) > 0.5 ? t('light on') : t('light off')} (${Number(v).toFixed(2)})</li>`).join('');
            return (o.learned === 'true'
              ? t('<p><b>The network has learned how the light works</b> after {n} rounds of practice:</p>', { n: o.epochs })
              : t('<p><b>The network got stuck.</b> After {n} rounds it still answers like this:</p>', { n: o.epochs })) + `<ul>${items}</ul>`
              + t('<p>Networks that recognise faces or speech learn in the same way. They only have millions or billions of weights instead of a handful.</p>');
          },
        },
      ],
    },

    qlearning: {
      intro: t('In reinforcement learning nobody shows the right answer. The learner only gets rewards, good or bad, often much later. Q-learning keeps a score for every move in every place and improves it with each try.'),
      uses: [
        {
          id: 'vacuum',
          field: t('Robots'),
          title: t('A robot vacuum finds its charger'),
          summary: t('A new robot vacuum does not know the flat. It has to learn the way to its charger without falling down the stairs.'),
          mapping: [
            [t('Square'), t('a spot in the flat')],
            [t('Reward'), t('+10 at the charger, −10 on the stairs, −1 for every move (battery)')],
            [t('Arrow'), t('the best move the robot knows there')],
            [t('Result'), t('the way it takes once it has learned')],
          ],
          story: t('The robot starts in one corner, the charger is at the other end, and the stairs lie between them. It tries things out for 300 days. Falls hurt, so it soon learns to stay away from the edge.'),
          key: [['START', t('where it wakes up')], ['GOAL', t('the charger')], ['TRAP', t('the stairs')]],
          tryThis: t('Set the random moves to 0% and run again: a robot that never tries anything new can still be lucky here, but it learns less about the rest of the flat.'),
          options: { data: 'cliff', alpha: '0.5', gamma: '0.9', epsilon: '0.2', seed: '1' },
          explain(o) {
            if (o.solved !== 'true') return t('<p><b>The robot has not learned the way yet.</b> Following its best moves it does not get to the charger. More random tries or another seed would help.</p>');
            return t('<p><b>The robot found its charger.</b> It now takes {moves}: {route}.</p>', { moves: tn(Number(o.moves), '{n} move', '{n} moves'), route: ltr(o.route) })
              + (Number(o.moves) === Number(o.shortest)
                ? t('<p>No way is shorter.</p>')
                : t('<p>The shortest way has {n} moves, so it still takes a small detour.</p>', { n: o.shortest }))
              + t('<p>Real robots and game-playing programs learn in the same spirit, but a table is far too small for them: a neural network estimates the values instead.</p>');
          },
        },
      ],
    },

    dtree: {
      intro: t('A decision tree is a list of questions that leads to an answer, like a game of twenty questions. The computer works out from examples which question to ask first.'),
      uses: [
        {
          id: 'printer',
          field: t('Help desks'),
          title: t('What is wrong with my printer?'),
          summary: t('A help desk has notes from eight earlier calls. Can it learn which questions to ask, and in which order?'),
          mapping: [
            [t('Row'), t('one earlier call')],
            [t('Column'), t('a question the help desk can ask')],
            [t('Last column'), t('what fixed the problem')],
            [t('Leaf'), t('the advice to give')],
          ],
          story: t('Each call was noted down: is the light on, is there paper, does the Wi-Fi work, and what helped in the end. The tree finds the shortest useful set of questions for the next caller.'),
          key: [['Light', t('is the power light on?')], ['Paper', t('is there paper, or is it jammed?')], ['WiFi', t('is the printer connected?')], ['Fix', t('what helped')]],
          tryThis: t('Type on, empty, ok as the new example and run again: after one question the tree already knows what to do.'),
          options: { data: 'custom', table: 'Light, Paper, WiFi, Fix; off, ok, ok, Plug in; off, jam, ok, Plug in; off, ok, lost, Plug in; on, jam, ok, Clear jam; on, jam, lost, Clear jam; on, empty, ok, Add paper; on, empty, lost, Add paper; on, ok, lost, Reconnect', example: 'on, ok, lost' },
          explain(o) {
            const asked = o.route ? o.route.split(' → ').length : 0;
            return t('<p>The first question is <b>{question}</b>, because its answer tells the most.</p>', { question: ltr(o.root || '–') })
              + (o.unknown === 'true'
                ? t('<p>No earlier call had this answer, so the best guess is <b>{answer}</b>.</p>', { answer: ltr(o.prediction) })
                : t('<p>The advice for this caller, after {questions}, is <b>{answer}</b>: {route}.</p>', { questions: tn(asked, '{n} question', '{n} questions'), answer: ltr(o.prediction), route: ltr(o.route) }))
              + t('<p>Unlike a neural network, a decision tree can be read and checked by a person. That is why doctors, banks and help desks like it.</p>');
          },
        },
      ],
    },

    graph: {
      intro: t('Many everyday things are graphs in disguise. Once you see what the vertices and the edges are, simple counting already answers useful questions.'),
      uses: [
        {
          id: 'metro',
          field: t('Public transport'),
          title: t('Reading a metro map'),
          summary: t('A metro map is a graph. Which station is the busiest junction, and is there a way round when a tunnel closes?'),
          mapping: [
            [t('Vertex'), t('a station')],
            [t('Edge'), t('a tunnel between two stations')],
            [t('Degree'), t('how many tunnels meet at a station')],
            [t('Cycle'), t('a ring: if one tunnel closes, trains can go the other way round')],
          ],
          story: t('Every station is a vertex and every tunnel an edge. The run counts the tunnels at each station, walks one path, looks for a ring and checks that you can reach every station.'),
          key: [['Cen', t('the central station')], ['Air, Mkt, Mus, Uni', t('stations next to the centre')], ['Zoo, Hbr, Std', t('last stops')]],
          tryThis: t('Delete the edge Air–Cen and run again: the airport is cut off, and the map falls into two pieces.'),
          look: { nodes: { '*': 'station' }, edges: 'link' },
          graph: {
            directed: false, source: -1, target: -1,
            nodes: [['Air', 100, 130], ['Cen', 350, 220], ['Mkt', 560, 100], ['Zoo', 790, 110], ['Mus', 590, 290], ['Hbr', 800, 330], ['Uni', 290, 400], ['Std', 530, 450]],
            edges: [[0, 1, 1], [1, 2, 1], [1, 4, 1], [1, 6, 1], [2, 3, 1], [2, 4, 1], [4, 5, 1], [6, 7, 1]],
          },
          explain(o) {
            return t('<p>The busiest junction is <b>{station}</b>, where {tunnels} meet. It is the best place for a big station, and the worst place for a breakdown.</p>', { station: esc(o.busiest), tunnels: tn(Number(o.degree), '{n} tunnel', '{n} tunnels') })
              + (o.cycle === 'true' ? t('<p>The map has a ring, so on that part trains can go round a closed tunnel.</p>') : t('<p>The map has no ring: closing any tunnel cuts some stations off.</p>'))
              + (o.pieces === '1' ? t('<p>Every station can be reached from every other.</p>') : t('<p>The map is in <b>{n}</b> pieces: some stations cannot be reached by metro.</p>', { n: o.pieces }));
          },
        },
      ],
    },

    'graph-types': {
      intro: t('Knowing the type of a graph often answers the question by itself. A list of tasks can be finished exactly when its graph is a DAG.'),
      uses: [
        {
          id: 'courses',
          field: t('Studying'),
          title: t('Can these courses be taken in some order?'),
          summary: t('Some courses need others first. If the rules go round in a circle, nobody can ever finish.'),
          mapping: [
            [t('Vertex'), t('a course')],
            [t('Edge'), t('A → B: take A before B')],
            [t('DAG'), t('the courses can be taken in some order')],
            [t('Cycle'), t('courses that each need the next one first: impossible')],
          ],
          story: t('Each arrow says which course comes first. The run asks what type of graph this is. The answer that matters is whether it has a cycle.'),
          key: [['Math, Code', t('courses you can start with')], ['Algo, Stat, Data, AI', t('courses that need others first')], ['Final', t('the final project')]],
          tryThis: t('Add an edge from AI to Math and run again: now Math needs AI, AI needs Math, and nobody can start either.'),
          look: { nodes: { '*': 'desk', Final: 'flag' }, edges: 'link' },
          graph: {
            directed: true, source: -1, target: -1,
            nodes: [['Math', 110, 150], ['Code', 110, 380], ['Stat', 330, 90], ['Algo', 340, 260], ['Data', 360, 430], ['AI', 580, 180], ['Final', 800, 280]],
            edges: [[0, 2, 1], [0, 3, 1], [1, 3, 1], [1, 4, 1], [2, 5, 1], [3, 5, 1], [5, 6, 1], [4, 6, 1]],
          },
          explain(o) {
            if (o.options.mode === 'tour') return t('<p>This was the tour of all types. Choose “Check my graph” to look at the courses.</p>');
            if (o.directed !== 'true') return t('<p>Without arrows the drawing does not say which course comes first. Tick “Directed edges” and run again.</p>');
            return o.cyclic === 'true'
              ? t('<p><b>These rules cannot work.</b> {cycle} is a circle: each of these courses needs the one before it first.</p>', { cycle: ltr(o.cycle) })
              : t('<p>The graph is a <b>DAG</b>, so there is an order in which every course can be taken. Schools, build tools and spreadsheets make this check before they start.</p>');
          },
        },
      ],
    },

    tree: {
      intro: t('A tree is the shape of everything that is sorted into boxes inside boxes. There is one way in and exactly one way to every item.'),
      uses: [
        {
          id: 'folders',
          field: t('Computers & phones'),
          title: t('The folders on your disk'),
          summary: t('Every file has exactly one address. Why does that always work, and what would a shortcut change?'),
          mapping: [
            [t('Root'), t('the disk itself')],
            [t('Child'), t('something inside a folder')],
            [t('Leaf'), t('a file or an empty folder')],
            [t('Depth'), t('how many folders you open to get there')],
          ],
          story: t('Start at the disk and open one folder after another. Because folders form a tree, there is only one way to each file, and that way is its address.'),
          key: [['Disk', t('the disk, the root of the tree')], ['Docs, Pics, Trip', t('folders')], ['CV, Tax, Cat, Day1, Game', t('files')]],
          tryThis: t('Add an edge between CV and Trip, like a shortcut, and run again: now there are two ways to the same place, and it is no longer a tree.'),
          graph: {
            directed: false, source: 0, target: -1,
            nodes: [['Disk', 450, 70], ['Docs', 200, 190], ['Pics', 470, 190], ['Game', 740, 190], ['CV', 110, 320], ['Tax', 290, 320], ['Trip', 400, 320], ['Cat', 580, 320], ['Day1', 400, 450]],
            edges: [[0, 1, 1], [0, 2, 1], [0, 3, 1], [1, 4, 1], [1, 5, 1], [2, 6, 1], [2, 7, 1], [6, 8, 1]],
          },
          explain(o) {
            if (o.tree !== 'true') return t('<p>This is <b>not a tree</b> any more. Some item has two addresses, or none at all, so a program that counts files could count one twice or miss it.</p>');
            return t('<p>The longest address is <b>{path}</b>, and it is the only way there.</p>', { path: ltr(o.deepest.split(' → ').join('/')) })
              + t('<p>There are <b>{leaves}</b> at the ends of the tree: {list}. To find a file, a program walks this tree with depth-first or breadth-first search.</p>', { leaves: tn(Number(o.leaves), '{n} item', '{n} items'), list: ltr(o.leafList) });
          },
        },
      ],
    },

    'tree-types': {
      intro: t('The rules of a tree decide what it is good at. A search tree is good at finding things, because every step rules out a whole side.'),
      uses: [
        {
          id: 'guess',
          field: t('Games'),
          title: t('Guess my number in four questions'),
          summary: t('A friend picks one of fifteen numbers and only answers “smaller” or “larger”. How do you always find it in four guesses?'),
          mapping: [
            [t('Root'), t('your first guess, the middle number')],
            [t('Left child'), t('the next guess after “smaller”')],
            [t('Right child'), t('the next guess after “larger”')],
            [t('Height'), t('how many more guesses you may need')],
          ],
          story: t('Always guess the middle of what is left. Written down, those guesses form a binary search tree: smaller numbers are on the left, larger ones on the right.'),
          key: [['8', t('the first guess')], ['4, 12', t('the second guess')], ['1, 3, 5 …', t('the last guess')]],
          tryThis: t('Rename 6 to 9 and run again: 9 is now on the smaller side of 8, so it is not a search tree, and you would never find 9.'),
          graph: {
            directed: false, source: 0, target: -1,
            nodes: [['8', 450, 80], ['4', 230, 190], ['12', 670, 190], ['2', 120, 310], ['6', 340, 310], ['10', 560, 310], ['14', 780, 310],
              ['1', 65, 440], ['3', 175, 440], ['5', 285, 440], ['7', 395, 440], ['9', 505, 440], ['11', 615, 440], ['13', 725, 440], ['15', 835, 440]],
            edges: [[0, 1, 1], [0, 2, 1], [1, 3, 1], [1, 4, 1], [2, 5, 1], [2, 6, 1], [3, 7, 1], [3, 8, 1], [4, 9, 1], [4, 10, 1], [5, 11, 1], [5, 12, 1], [6, 13, 1], [6, 14, 1]],
          },
          explain(o) {
            if (o.options.mode === 'tour') return t('<p>This was the tour of all types. Choose “Check my tree” to look at the guesses.</p>');
            if (o.tree !== 'true') return t('<p>This is no longer a tree, so it is not a plan for guessing: from some number there is no clear next question.</p>');
            if (o.search !== 'true') return t('<p><b>This is not a search tree.</b> Some number is on the wrong side, and “smaller” or “larger” would lead you away from it.</p>');
            const guesses = Number(o.height) + 1;
            return t('<p>This is a <b>search tree</b>. You find any number after at most <b>{guesses}</b>.</p>', { guesses: tn(guesses, '{n} guess', '{n} guesses') })
              + (o.balanced === 'true'
                ? t('<p>It is balanced, so every answer rules out about half of the numbers. With 20 guesses you could find one number in a million.</p>')
                : t('<p>It is not balanced: some numbers take many more guesses than others.</p>'));
          },
        },
      ],
    },

    'algorithm-basics': {
      intro: t('You follow small algorithms every day without noticing. Written down as exact steps, a computer can do them for you, millions of times.'),
      uses: [
        {
          id: 'cheapest',
          field: t('Shopping'),
          title: t('Finding the cheapest offer'),
          summary: t('Eight shops sell the same headphones. How does a price comparison site find the best price?'),
          mapping: [
            [t('Input'), t('the price in every shop')],
            [t('Remembered value'), t('the lowest price so far')],
            [t('Output'), t('the lowest price')],
          ],
          story: t('The site looks at one price after another and remembers only the lowest one. It never has to look back.'),
          key: [['0 … 7', t('the shops')], ['smallest', t('the best price so far')]],
          tryThis: t('Change one price to 25 and run again, or work out the sum instead: only one line of the algorithm changes.'),
          options: { mode: 'smallest', message: '59, 64, 49, 72, 45, 58, 51, 47' },
          explain(o) {
            const n = tn(Number(o.count), '{n} price', '{n} prices');
            if (o.options.mode !== 'smallest') return t('<p>The answer is <b>{answer}</b>, from {n}. Choose the smallest number to find the best offer.</p>', { answer: ltr(o.answer), n });
            return t('<p>The best offer is <b>{answer}</b>, in shop {shop}.</p>', { answer: ltr(o.answer), shop: o.index })
              + t('<p>The site looked at {n} and made {work}. For a million shops it would need about a million: the work grows in step with the list.</p>', { n, work: tn(Number(o.work), '{n} comparison', '{n} comparisons') });
          },
        },
      ],
    },

    'big-o': {
      intro: t('Programs often feel fast while there is little data and become slow later. Big-O tells you beforehand whether that will happen.'),
      uses: [
        {
          id: 'growingapp',
          field: t('Apps & websites'),
          title: t('Why did the app become slow?'),
          summary: t('An app was quick with 100 users. Now it has a million, and one page does not load any more. What went wrong?'),
          mapping: [
            [t('Input size n'), t('the number of users')],
            ['O(log n)', t('finding one user in a sorted list')],
            ['O(n)', t('sending a message to every user')],
            ['O(n²)', t('comparing every user with every other one to suggest friends')],
          ],
          story: t('Nobody changed the program, only the number of users grew. Compare how much work each kind of page has to do now.'),
          key: [['O(log n)', t('the page that finds a user')], ['O(n²)', t('the page that suggests friends')]],
          tryThis: t('Compare at n = 100 and run again: with so few users even the slowest page is fast, so nobody noticed the problem.'),
          options: { size: '1000000' },
          explain(o) {
            const seconds = Number(o.quadratic) / 1e9;
            const number = value => ltr(Number(value).toLocaleString('en-US'));
            return t('<p>With {n} users, finding one takes about <b>{log}</b> steps. Suggesting friends takes <b>{square}</b>.</p>', { n: number(o.size), log: number(o.logarithmic), square: number(o.quadratic) })
              + (seconds >= 60
                ? t('<p>At a billion steps a second that is about {minutes} minutes for one page. A faster server hardly helps: the page needs a better algorithm.</p>', { minutes: Math.round(seconds / 60) })
                : t('<p>At a billion steps a second even that takes less than a second, so everything still feels fast.</p>'));
          },
        },
      ],
    },

    arrays: {
      intro: t('How a program stores a list decides what it can do quickly. Reading by position and adding in the middle want different things.'),
      uses: [
        {
          id: 'playlist',
          field: t('Music'),
          title: t('Adding a song to the playlist'),
          summary: t('You add a song to play next. Does the app have to move all the songs after it?'),
          mapping: [
            [t('Item'), t('a song')],
            [t('Array'), t('songs stored side by side')],
            [t('Linked list'), t('every song knows only the next one')],
            [t('Position'), t('where the new song goes')],
          ],
          story: t('Moon, the second song, is playing and you add Sun to play next. See what each way of storing the playlist has to do.'),
          key: [['Rain … Fire', t('the songs in the playlist')], ['Sun', t('the song you add')]],
          tryThis: t('Choose position 5 and run again: near the end the array has almost nothing to move, but the linked list has to walk all the way.'),
          options: { item: '2', message: 'Rain, Moon, Road, Home, Wind, Fire', message2: 'Sun' },
          explain(o) {
            return t('<p>The playlist is now {items}.</p>', { items: ltr(o.items) })
              + t('<p>The array had to move <b>{moves}</b>. The linked list moved none, but had to visit {visits} to get to position {position}.</p>',
                { moves: tn(Number(o.moves), '{n} song', '{n} songs'), visits: tn(Number(o.listVisits), '{n} node', '{n} nodes'), position: o.position })
              + t('<p>With a few hundred songs you notice no difference. With millions of items the choice matters.</p>');
          },
        },
      ],
    },

    searching: {
      intro: t('Searching is one of the things computers do most. If the data is sorted, they hardly have to look at any of it.'),
      uses: [
        {
          id: 'library',
          field: t('Libraries'),
          title: t('Finding a book by its number'),
          summary: t('Books come back in any order and are later put on the shelf by number. How much does the order on the shelf help?'),
          mapping: [
            [t('Unsorted list'), t('the pile of returned books')],
            [t('Sorted list'), t('the shelf, ordered by number')],
            [t('Target'), t('the book you want')],
            [t('Look'), t('reading the number on one book')],
          ],
          story: t('First you search the pile, one book after another. Then you search the shelf: open it in the middle and decide whether to go left or right.'),
          key: [['815', t('the book you want')], [t('Top row'), t('the pile')], [t('Bottom row'), t('the shelf')]],
          tryThis: t('Look for 500, which is not there: in the pile you have to check every book to be sure, on the shelf only a few.'),
          options: { message: '412, 230, 947, 118, 655, 301, 760, 522, 189, 874, 603, 815', key: '815' },
          explain(o) {
            const linear = tn(Number(o.linear), '{n} look', '{n} looks'), binary = tn(Number(o.binary), '{n} look', '{n} looks');
            return (o.found === 'true'
              ? t('<p>You found book {target}: after <b>{linear}</b> in the pile, but after only <b>{binary}</b> on the shelf.</p>', { target: ltr(o.target), linear, binary })
              : t('<p>Book {target} is not there. The pile needed <b>{linear}</b> to be sure, the shelf <b>{binary}</b>.</p>', { target: ltr(o.target), linear, binary }))
              + t('<p>A library with a million books would need at most 20 looks. That is why shelves, phone books and database indexes are sorted.</p>');
          },
        },
      ],
    },

    'stack': {
      intro: t('Programs often have to go back to where they were a moment ago. A stack remembers the way.'),
      uses: [
        {
          id: 'undo',
          field: t('Office'),
          title: t('How does Undo work?'),
          summary: t('You type, make a word bold and add a picture. Then you press Undo twice. Which changes disappear?'),
          mapping: [[t('Item'), t('one change to the text')], [t('Push'), t('making a change')], [t('Pop'), t('pressing Undo')], [t('Top of the stack'), t('the newest change')]],
          story: t('Every change goes on top of the stack. Undo takes the top one off and reverses it. Follow what happens to the text.'),
          key: [['typing … color', t('the changes, in the order you made them')], ['remove', t('pressing Undo')]],
          tryThis: t('Add another remove at the end and run again: Undo now takes back one more, older change.'),
          options: { message: 'typing, bold, picture, remove, remove, color' },
          explain(o) {
            return t('<p>Undo took back: <b>{taken}</b>.</p>', { taken: ltr(o.taken || '–') })
              + t('<p>Still in the text: <b>{left}</b>.</p>', { left: ltr(o.left || '–') })
              + t('<p>The newest change always goes first. That is why you cannot undo an old change and keep the newer ones.</p>');
          },
        },
      ],
    },

    'queue': {
      intro: t('Whenever work arrives faster than it can be done, it has to wait somewhere. A queue keeps the order fair.'),
      uses: [
        {
          id: 'printer',
          field: t('Office'),
          title: t('Whose document is printed next?'),
          summary: t('Four people send documents to the same printer while it is still busy. In which order do the pages come out?'),
          mapping: [[t('Item'), t('a document waiting to be printed')], [t('Enqueue'), t('pressing Print')], [t('Dequeue'), t('the printer takes the next document')], [t('Front of the queue'), t('the document that is printed next')]],
          story: t('The printer can only do one document at a time. The others wait in a queue, in the order in which they were sent.'),
          key: [['letter … poster', t('the documents')], ['remove', t('the printer starts the next document')]],
          tryThis: t('Add another remove at the end and run again: the printer takes the next document in the line.'),
          options: { message: 'letter, essay, remove, photos, remove, poster' },
          explain(o) {
            return t('<p>Printed so far: <b>{taken}</b>.</p>', { taken: ltr(o.taken || '–') })
              + (o.front
                ? t('<p>Next in line: <b>{front}</b>. Documents waiting: {waiting}.</p>', { front: ltr(o.front), waiting: o.waiting })
                : t('<p>Nothing is waiting any more.</p>'))
              + t('<p>Nobody can jump the line. If urgent documents should go first, you need a priority queue.</p>');
          },
        },
      ],
    },

    'heap': {
      intro: t('Some things cannot wait. A priority queue always knows what is most urgent, even while new work keeps coming.'),
      uses: [
        {
          id: 'emergency',
          field: t('Health'),
          title: t('Who is treated first in the emergency room?'),
          summary: t('Patients arrive one after another, and a nurse gives each a number: the smaller, the more urgent. Who is called in first?'),
          mapping: [[t('Number'), t('how urgent the patient is: 1 cannot wait at all')], [t('Add'), t('a patient arrives')], [t('Remove'), t('a doctor is free')], [t('Root of the tree'), t('the patient who is called next')]],
          story: t('Six patients arrive, and then a doctor is free twice. The heap finds the most urgent patient without looking at everybody.'),
          key: [['30, 12, 45 …', t('the patients, in the order they arrive')], ['remove', t('a doctor calls the next patient')]],
          tryThis: t('Put 1 before the first remove and run again: that patient came last but is called first.'),
          options: { message: '30, 12, 45, 8, 27, 60, remove, remove' },
          explain(o) {
            return t('<p>Called in, one after another: <b>{taken}</b>.</p>', { taken: ltr(o.taken || '–') })
              + (o.next
                ? t('<p>The next patient is number <b>{next}</b>. Patients waiting: {left}.</p>', { next: ltr(o.next), left: o.left })
                : t('<p>Nobody is waiting any more.</p>'))
              + t('<p>The order of arrival did not matter, only the number.</p>');
          },
        },
      ],
    },

    'hash-table': {
      intro: t('Computers look things up all the time: names, files, web pages. A hash table does it without searching.'),
      uses: [
        {
          id: 'contacts',
          field: t('Phones'),
          title: t('How does your phone find a contact at once?'),
          summary: t('You tap a name and the number is there, whether you have 8 contacts or 8000. How is that possible?'),
          mapping: [[t('Word'), t('the name of a contact')], [t('Bucket'), t('a small group of contacts')], [t('Sum of the letters'), t('the number that picks the group')], [t('Collision'), t('two names in the same group')]],
          story: t('Eight contacts are put into seven buckets. Then the phone looks for Omar: it does one small sum and opens one bucket.'),
          key: [['Omar', t('the contact you look for')], ['0 … 6', t('the buckets')]],
          tryThis: t('Choose 2 buckets and run again: every bucket holds more names, so finding one takes more comparisons.'),
          options: { size: '7', message: 'Lina, Omar, Sara, Adam, Noor, Yusuf, Mia, Hana', key: 'Omar' },
          explain(o) {
            const looks = o.looks;
            return (o.found === 'true'
              ? t('<p><b>{target}</b> is in bucket {bucket}. Comparisons needed: <b>{looks}</b>.</p>', { target: ltr(o.target), bucket: o.bucket, looks })
              : t('<p><b>{target}</b> is not in your contacts. It would be in bucket {bucket}. Comparisons needed: {looks}.</p>', { target: ltr(o.target), bucket: o.bucket, looks }))
              + t('<p>Contacts: {count}. Largest bucket: {longest}. The phone never has to look at more names than that.</p>', { count: o.count, longest: o.longest });
          },
        },
      ],
    },

    'recursion': {
      intro: t('Recursion solves a problem by solving a smaller one of the same kind first. Counting possibilities is a good example.'),
      uses: [
        {
          id: 'photo',
          field: t('Everyday life'),
          title: t('In how many orders can friends stand for a photo?'),
          summary: t('Four friends line up for a photo. They want to try every order. How many photos is that?'),
          mapping: [['fact(4)', t('all orders for four friends')], [t('A smaller problem'), t('once one friend has a place, the others line up')], [t('Simplest case'), t('one friend has only one way to stand')]],
          story: t('Any of the four friends can stand first. For each choice, the other three line up in every possible way. That is the same problem with one friend less.'),
          key: [['fact(3)', t('all orders for three friends')]],
          tryThis: t('Choose n = 5 and run again: one more friend makes five times as many photos.'),
          options: { mode: 'factorial', item: '4' },
          explain(o) {
            if (o.options.mode !== 'factorial') return t('<p>The answer is <b>{answer}</b>. Choose the factorial to count the photos.</p>', { answer: ltr(o.answer) });
            return t('<p>Friends: {n}. Different photos: <b>{answer}</b>.</p>', { n: o.n, answer: ltr(o.answer) })
              + t('<p>The number grows very quickly: ten friends could stand in 3,628,800 orders. That is why trying everything soon becomes impossible.</p>');
          },
        },
      ],
    },

    'insertion-sort': {
      intro: t('You probably use insertion sort already: whenever you put a new thing into a row that is in order.'),
      uses: [
        {
          id: 'cards',
          field: t('Games'),
          title: t('Sorting the cards in your hand'),
          summary: t('You pick up seven cards one after another and want them in order. How do you do it with few moves?'),
          mapping: [[t('Number'), t('the value of a card')], [t('Sorted part'), t('the cards already in your hand')], [t('Number in hand'), t('the card you have just picked up')], [t('Move'), t('pushing a card one place along')]],
          story: t('Pick up one card at a time. Push the larger cards along until the new card fits.'),
          key: [['5, 9, 2 …', t('the cards, in the order you pick them up')]],
          tryThis: t('Type 2, 4, 5, 6, 9, 10, 12 and run again: cards that come in order need no move at all.'),
          options: { message: '5, 9, 2, 12, 6, 10, 4' },
          explain(o) {
            return t('<p>Your hand is sorted: <b>{sorted}</b>.</p>', { sorted: ltr(o.sorted) })
              + t('<p>Comparisons: <b>{comparisons}</b>. Cards pushed along: <b>{moves}</b>.</p>', { comparisons: o.comparisons, moves: o.moves })
              + t('<p>For a hand of cards this is ideal. For a million records it would take far too long.</p>');
          },
        },
      ],
    },

    'merge-sort': {
      intro: t('Merge sort shares out the work. That makes it a good way for a team, or for many computers, to sort together.'),
      uses: [
        {
          id: 'exams',
          field: t('School'),
          title: t('Sorting exam papers as a team'),
          summary: t('Eight exam papers have to be put in order by student number. How can several people do this together?'),
          mapping: [[t('Split'), t('sharing out the pile')], [t('Single number'), t('one paper in each hand')], [t('Merge'), t('two people join their sorted piles')]],
          story: t('Split the pile until everyone holds one paper. Then two people at a time join their piles, always putting the smaller number on first.'),
          key: [['417, 203 …', t('the student numbers on the papers')]],
          tryThis: t('Type the same numbers in order and run again: the splits and merges stay the same, because merge sort does not care how mixed up the pile is.'),
          options: { message: '417, 203, 388, 156, 299, 471, 120, 342' },
          explain(o) {
            return t('<p>The papers are in order: <b>{sorted}</b>.</p>', { sorted: ltr(o.sorted) })
              + t('<p>Merges: <b>{merges}</b>. Comparisons: <b>{comparisons}</b>.</p>', { merges: o.merges, comparisons: o.comparisons })
              + t('<p>Merges on the same level can happen at the same time. With enough helpers there are only {levels} rounds of merging.</p>', { levels: o.levels });
          },
        },
      ],
    },

    'quicksort': {
      intro: t('Sorting long lists quickly is one of the most common jobs of a computer. Quicksort does it without a second copy.'),
      uses: [
        {
          id: 'prices',
          field: t('Shopping'),
          title: t('Sorting a shop by price'),
          summary: t('You click “cheapest first” in an online shop. What happens before the new list appears?'),
          mapping: [[t('Number'), t('the price of a product')], [t('Pivot'), t('the price that all others are compared with')], [t('Left side'), t('cheaper products')], [t('Right side'), t('products that cost the same or more')]],
          story: t('The shop picks one price and moves everything cheaper in front of it. Then it does the same with both parts until every product is in its place.'),
          key: [['35, 12 …', t('the prices, in the old order')]],
          tryThis: t('Type 5, 12, 18, 27, 35, 42, 60, 79 and run again, first with the last number as pivot and then with the middle one. Compare the number of comparisons.'),
          options: { mode: 'last', message: '35, 12, 79, 5, 42, 18, 60, 27' },
          explain(o) {
            return t('<p>Cheapest first: <b>{sorted}</b>.</p>', { sorted: ltr(o.sorted) })
              + t('<p>Comparisons: <b>{comparisons}</b>. Swaps: <b>{swaps}</b>.</p>', { comparisons: o.comparisons, swaps: o.swaps })
              + t('<p>A list that is sorted already is the worst case when the last number is the pivot. Real shops choose the pivot more cleverly.</p>');
          },
        },
      ],
    },

    'binary': {
      intro: t('Every colour on a screen, every letter and every key is stored in bytes. Web colours show them in hex.'),
      uses: [
        {
          id: 'colour',
          field: t('Web design'),
          title: t('Why is an orange written #F2A541?'),
          summary: t('Web pages describe a colour with a code such as #F2A541. What do these signs mean?'),
          mapping: [['F2', t('how much red, as one byte')], ['A5', t('how much green')], ['41', t('how much blue')]],
          story: t('The code is three bytes, one each for red, green and blue. The red byte is F2 in hex. Let us see which number that is.'),
          key: [['242', t('the amount of red, from 0 to 255')]],
          tryThis: t('Type 165 for the green part, then 65 for the blue part, and find both in the code.'),
          options: { message: '242' },
          explain(o) {
            return t('<p>The byte {number} is <b>{hex}</b> in hex and {bits} in bits.</p>', { number: o.number, hex: ltr(o.hex), bits: ltr(o.bits) })
              + t('<p>Three bytes give 256 × 256 × 256 colours, more than 16 million.</p>');
          },
        },
      ],
    },

    'modulo': {
      intro: t('Everything that goes round in a circle can be worked out with a remainder: hours, weekdays, seats at a table.'),
      uses: [
        {
          id: 'weekday',
          field: t('Everyday life'),
          title: t('Which day of the week is it in 40 days?'),
          summary: t('Today is Monday and your exam is in 40 days. Which day will that be?'),
          mapping: [[t('Row'), t('one full week')], [t('Column'), t('the day of the week')], ['0', t('today, Monday')]],
          story: t('A week has seven days, so whole weeks change nothing. Only what is left over after the full weeks matters.'),
          key: [['40', t('the days until the exam')]],
          tryThis: t('Type 14 and run again: without a remainder it is the same day as today.'),
          options: { mode: 'remainder', size: '7', message: '40' },
          explain(o) {
            if (o.options.mode !== 'remainder' || o.by !== '7') return t('<p>Choose remainders and divide by 7 to work out the day of the week.</p>');
            const days = [t('Monday'), t('Tuesday'), t('Wednesday'), t('Thursday'), t('Friday'), t('Saturday'), t('Sunday')];
            return t('<p>Full weeks: {quotient}. Days left over: <b>{remainder}</b>. It will be <b>{day}</b>.</p>', { quotient: o.quotient, remainder: o.remainder, day: days[Number(o.remainder)] })
              + t('<p>Computers find the day of the week for any date in the same way.</p>');
          },
        },
      ],
    },

    'data-points': {
      intro: t('Shops, music apps and doctors all use the same idea: look at the most similar known cases.'),
      uses: [
        {
          id: 'checkout',
          field: t('Shopping'),
          title: t('How does a self-checkout recognise fruit?'),
          summary: t('You put a fruit on the scales, and the screen already suggests what it is. How does it know?'),
          mapping: [[t('Point'), t('a fruit the shop already knows')], [t('Two axes'), t('the features: size and sweetness')], [t('New point'), t('the fruit on the scales')]],
          story: t('The till compares your fruit with known examples and asks the nearest ones what they are.'),
          key: [['k = 3', t('three neighbours vote')]],
          tryThis: t('Ask only one neighbour and run again: an unusually large, sweet lemon misleads the till.'),
          options: { k: '3', points: '6 6' },
          explain(o) {
            return t('<p>The till suggests: <b>{fruit}</b>.</p>', { fruit: o.answer === 'apple' ? t('apple') : t('lemon') })
              + t('<p>Votes for lemon: {lemons}. Votes for apple: {apples}.</p>', { lemons: o.lemons, apples: o.apples })
              + t('<p>Real tills use a camera and features such as colour, shape and pattern instead of sweetness.</p>');
          },
        },
      ],
    },

    'learning': {
      intro: t('Many apps estimate a number before you decide: a price, a delivery time, tomorrow’s temperature. They learned it from examples.'),
      uses: [
        {
          id: 'taxi',
          field: t('Transport'),
          title: t('How does a taxi app estimate the price?'),
          summary: t('You enter where you want to go, and the app shows a price before the ride starts. Where does this number come from?'),
          mapping: [[t('Point'), t('a trip from the past')], [t('Line'), t('what the model would charge')], ['w', t('the price of one kilometre')]],
          story: t('The app has seen earlier trips with their prices. It adjusts its price per kilometre until the guesses fit.'),
          key: [['3.5 km', t('your trip, which was not among the examples')]],
          tryThis: t('Choose the corrections that are too large and run again: instead of getting better, the guesses get wilder.'),
          options: { rate: 'good' },
          explain(o) {
            const guess = t('<p>For your 3.5 km the app estimates <b>{guess}</b>. The right price is 10.5.</p>', { guess: ltr(o.guess) });
            if (o.outcome === 'learned') return guess + t('<p>It learned from only {updates} corrections. Real apps also learn from the time of day, the traffic and the weather.</p>', { updates: o.updates });
            return guess + (o.outcome === 'slow' ? t('<p>The corrections are too small: it needs many more rounds.</p>') : t('<p>The corrections are too large: every one overshoots.</p>'));
          },
        },
      ],
    },
  };
})();
