// Real-world uses of the algorithms, each with a demo that runs in the simulator.
// This file is data only: every demo runs the real C++ algorithm in the WebAssembly core.
//
// Keyed by catalogue id. Each use has:
//   field, title, summary   the card on the "Real-world uses" tab
//   mapping                 how the real problem becomes a graph: [term, meaning] pairs
//   story                   shown beside the canvas while the demo runs
//   key                     what the vertex labels stand for: [label, meaning] pairs
//   tryThis                 an experiment to make after the first run
//   options                 algorithm options to use (optional)
//   graph                   same format as samples.js: nodes [label, x, y], edges [from, to, weight]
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
//
// tests/demos.js runs every demo through the core and checks its answer; update it with the demos.
(function () {
  'use strict';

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
  };

  // Every text below goes through t() (js/i18n.js), so Arabic pages show it in Arabic. Vertex
  // labels (Port, J1, Ann, ...) stay as they are: the canvas, the looks and the tests use them.
  const { t, tn, rtl } = window.STEPGRAPH_I18N;
  const esc = text => String(text).replace(/[&<>"]/g, c => ({ '&': '&amp;', '<': '&lt;', '>': '&gt;', '"': '&quot;' }[c]));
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
  };
})();
