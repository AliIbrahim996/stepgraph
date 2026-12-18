// The landing page: a small town where breadth-first search finds the way and a car drives it,
// plus scroll reveals, counters, the algorithm grid and the demo band.
(function () {
  'use strict';

  const MODELS = window.STEPGRAPH_MODELS;
  const SVGNS = 'http://www.w3.org/2000/svg';
  const reduced = window.matchMedia('(prefers-reduced-motion: reduce)');
  const $ = id => document.getElementById(id);
  const sleep = ms => new Promise(resolve => setTimeout(resolve, ms));

  function el(tag, attrs = {}, parent) {
    const node = document.createElementNS(SVGNS, tag);
    for (const [key, value] of Object.entries(attrs)) node.setAttribute(key, value);
    if (parent) parent.appendChild(node);
    return node;
  }

  // Old links to the simulator's tabs or a shared scenario now open app.html (the head script
  // does this on load; this covers a hash set while the page is open).
  window.addEventListener('hashchange', () => {
    if (/^#(uses|scenario=|simulator)/.test(location.hash)) location.replace('app.html' + location.hash);
  });

  // ---- Theme toggle (the same saved choice as the simulator)

  $('theme').addEventListener('click', () => {
    const theme = document.documentElement.dataset.theme === 'light' ? 'dark' : 'light';
    document.documentElement.dataset.theme = theme;
    try { localStorage.setItem('stepgraph-theme', theme); } catch (error) { /* private mode */ }
  });

  // ---- The hero town

  const TOWN = {
    nodes: [
      { label: 'Home', kind: 'home', x: 92, y: 290 },
      { label: 'Junction', kind: 'junction', x: 230, y: 214 },
      { label: 'Park', kind: 'park', x: 214, y: 356 },
      { label: 'Port', kind: 'port', x: 118, y: 120 },
      { label: 'Library', kind: 'building', x: 360, y: 118 },
      { label: 'Market', kind: 'junction', x: 372, y: 282 },
      { label: 'Warehouse', kind: 'warehouse', x: 512, y: 176 },
      { label: 'Office', kind: 'office', x: 548, y: 318 },
    ],
    edges: [[0, 1], [0, 2], [0, 3], [3, 4], [1, 4], [1, 5], [2, 5], [4, 6], [5, 6], [5, 7], [6, 7]],
    source: 0,
    target: 7,
  };
  const UNIT = 18;

  function buildTown(svg) {
    svg.textContent = '';
    const roads = el('g', { class: 'heroRoads' }, svg);
    const nodes = el('g', {}, svg);
    const edges = TOWN.edges.map(([u, v]) => {
      const a = TOWN.nodes[u], b = TOWN.nodes[v];
      const g = el('g', { class: 'heroEdge' }, roads);
      const line = attrs => el('line', { x1: a.x, y1: a.y, x2: b.x, y2: b.y, ...attrs }, g);
      line({ class: 'road' });
      line({ class: 'lane' });
      line({ class: 'trace' });
      return { u, v, g };
    });
    const parts = TOWN.nodes.map(n => {
      const g = el('g', { class: 'heroNode', transform: `translate(${n.x},${n.y})` }, nodes);
      const model = el('g', { transform: `translate(0,${UNIT * 0.35})` }, g);
      MODELS.drawVertex(model, n.kind, UNIT, {});
      const name = el('text', { class: 'heroName', y: UNIT * 1.75, 'text-anchor': 'middle' }, g);
      name.textContent = n.label;
      return g;
    });
    const car = el('g', { class: 'heroCar' }, svg);
    MODELS.draw(car, 'car', UNIT * 0.85, { paint: 'blue' });
    return { edges, parts, car };
  }

  function setNode(scene, i, state) { scene.parts[i].dataset.state = state; }
  function setEdge(scene, u, v, state) {
    const edge = scene.edges.find(e => (e.u === u && e.v === v) || (e.u === v && e.v === u));
    if (edge) edge.g.dataset.state = state;
  }
  function setLine(line) {
    [...$('heroCode').children].forEach((li, i) => li.classList.toggle('active', i === line));
  }
  function caption(step, text) {
    $('heroStep').textContent = step;
    $('heroText').textContent = text;
  }

  // Breadth-first search on the town, as a list of steps to play.
  function bfsSteps() {
    const n = TOWN.nodes.length;
    const adj = Array.from({ length: n }, () => []);
    for (const [u, v] of TOWN.edges) { adj[u].push(v); adj[v].push(u); }
    const parent = Array(n).fill(-1);
    const seen = new Set([TOWN.source]);
    const queue = [TOWN.source];
    const steps = [];
    while (queue.length) {
      const u = queue.shift();
      if (u === TOWN.target) { steps.push({ u, found: true }); break; }
      const found = [];
      for (const v of adj[u]) if (!seen.has(v)) { seen.add(v); parent[v] = u; queue.push(v); found.push(v); }
      steps.push({ u, found });
    }
    const path = [TOWN.target];
    while (parent[path[0]] >= 0) path.unshift(parent[path[0]]);
    return { steps, path };
  }

  // Drive the car along the path's points.
  function drive(scene, points, ms) {
    return new Promise(resolve => {
      const lengths = points.slice(1).map((p, i) => Math.hypot(p.x - points[i].x, p.y - points[i].y));
      const total = lengths.reduce((a, b) => a + b, 0);
      const start = performance.now();
      const frame = now => {
        let d = Math.min(1, (now - start) / ms) * total;
        let i = 0;
        while (i < lengths.length - 1 && d > lengths[i]) { d -= lengths[i]; i++; }
        const t = lengths[i] ? Math.min(1, d / lengths[i]) : 1;
        const x = points[i].x + (points[i + 1].x - points[i].x) * t;
        const y = points[i].y + (points[i + 1].y - points[i].y) * t;
        // The car model points to the right: mirror it on roads going left, and tilt it with the road.
        const dx = points[i + 1].x - points[i].x, dy = points[i + 1].y - points[i].y;
        const flip = dx < 0 ? -1 : 1;
        const tilt = Math.max(-35, Math.min(35, Math.atan2(dy, Math.abs(dx)) * 180 / Math.PI)) * 0.6;
        scene.car.setAttribute('transform', `translate(${x.toFixed(1)},${(y - 4).toFixed(1)}) scale(${flip},1) rotate(${tilt.toFixed(1)})`);
        if ((now - start) < ms) requestAnimationFrame(frame); else resolve();
      };
      requestAnimationFrame(frame);
    });
  }

  // The final picture: the path found, the car at the Office. Used when motion is reduced.
  function showResult(scene, run) {
    run.steps.forEach(s => setNode(scene, s.u, 'visited'));
    run.path.forEach((v, i) => {
      setNode(scene, v, 'path');
      if (i) setEdge(scene, run.path[i - 1], v, 'path');
    });
    const end = TOWN.nodes[TOWN.target];
    scene.car.setAttribute('transform', `translate(${end.x},${end.y - 4})`);
    scene.car.style.opacity = 1;
    setLine(3);
    caption('DONE', `Shortest route by roads: ${run.path.map(i => TOWN.nodes[i].label).join(' → ')}`);
  }

  // The loop waits while the hero is off screen or the tab is hidden, and stops when the
  // reduced-motion setting is turned on (showing the finished route instead).
  let heroOnScreen = true;
  let waiting = [];
  const running = () => heroOnScreen && !document.hidden;
  const wake = () => { if (running()) { waiting.forEach(resolve => resolve()); waiting = []; } };
  if ('IntersectionObserver' in window) {
    new IntersectionObserver(entries => { heroOnScreen = entries[0].isIntersecting; wake(); }).observe($('heroScene'));
  }
  document.addEventListener('visibilitychange', wake);
  const STOP = {};
  async function pause(ms) {
    await sleep(ms);
    while (!running()) await new Promise(resolve => waiting.push(resolve));
    if (reduced.matches) throw STOP;
  }

  let playing = false;
  async function playTown() {
    if (playing) return;
    playing = true;
    const svg = $('heroScene');
    const run = bfsSteps();
    try {
      if (reduced.matches) throw STOP;
      await loopTown(svg, run);
    } catch (error) {
      if (error !== STOP) throw error;
      showResult(buildTown(svg), run);
    } finally {
      playing = false;
    }
  }
  reduced.addEventListener('change', () => { if (!reduced.matches) playTown(); });

  async function loopTown(svg, run) {
    let scene;
    for (;;) {
      scene = buildTown(svg);
      scene.car.style.opacity = 0;
      const start = TOWN.nodes[TOWN.source];
      scene.car.setAttribute('transform', `translate(${start.x},${start.y - 4})`);
      setNode(scene, TOWN.source, 'frontier');
      setLine(0);
      caption('STEP 0', 'Put Home in the queue');
      await pause(1200);
      let k = 1;
      for (const step of run.steps) {
        const name = TOWN.nodes[step.u].label;
        setNode(scene, step.u, 'current');
        setLine(2);
        caption(`STEP ${k++}`, `Take ${name} from the queue`);
        await pause(850);
        if (step.found === true) {
          setLine(3);
          caption(`STEP ${k++}`, `${name} is the target: stop`);
          await pause(900);
          break;
        }
        setLine(5);
        step.found.forEach(v => { setNode(scene, v, 'frontier'); setEdge(scene, step.u, v, 'tree'); });
        caption(`STEP ${k++}`, step.found.length
          ? `New roads from ${name}: queue ${step.found.map(v => TOWN.nodes[v].label).join(', ')}`
          : `Every neighbour of ${name} is already queued`);
        await pause(900);
        setNode(scene, step.u, 'visited');
      }
      // Follow the parents back, then drive the route.
      for (let i = 0; i < run.path.length; i++) {
        setNode(scene, run.path[i], 'path');
        if (i) setEdge(scene, run.path[i - 1], run.path[i], 'path');
        await pause(260);
      }
      caption('ROUTE', `Shortest by number of roads: ${run.path.map(i => TOWN.nodes[i].label).join(' → ')}`);
      setLine(-1);
      scene.car.style.opacity = 1;
      await drive(scene, run.path.map(i => TOWN.nodes[i]), 2600);
      await pause(2200);
    }
  }

  // ---- The algorithm grid

  const ALGORITHMS = [
    ['Traversal', 'Breadth-first search', 'Explores in rings around the source; finds the path with the fewest edges.', 'O(V + E)'],
    ['Traversal', 'Depth-first search', 'Goes as deep as it can, then backs up: the heart of backtracking.', 'O(V + E)'],
    ['Traversal', 'Cycle detection', 'Finds a loop by spotting an edge back to a vertex still being explored.', 'O(V + E)'],
    ['Shortest path', 'Dijkstra', 'Always settles the closest unsettled vertex next. Needs non-negative weights.', 'O((V + E) log V)'],
    ['Shortest path', 'A* search', 'Dijkstra with a sense of direction: a heuristic pulls it towards the goal.', 'heuristic-dependent'],
    ['Shortest path', 'Greedy best-first', 'Chases whatever looks closest to the goal; fast, but can be fooled.', 'heuristic-dependent'],
    ['Network flow', 'Maximum flow', 'Pushes as much as the network can carry, then proves it with a minimum cut.', 'O(V E²)'],
    ['Network flow', 'Vertex-disjoint paths', 'Routes that never share a junction, found by splitting every vertex in two.', 'O(V E)'],
    ['Combinatorial', 'Eight queens', 'Backtracking on a board: place, check, undo, try the next square.', 'exponential'],
    ['Combinatorial', 'Travelling salesman', 'The shortest tour through every city, with pruning to skip hopeless tours.', 'O(n!) worst case'],
  ];

  function fillAlgorithms() {
    const grid = $('algoGrid');
    ALGORITHMS.forEach(([category, name, text, cost], i) => {
      const card = document.createElement('article');
      card.className = 'algoCard reveal';
      card.style.setProperty('--d', `${(i % 5) * 70}ms`);
      const parts = [['p', 'algoCat', category], ['h3', '', name], ['p', '', text], ['p', 'algoCost', cost]];
      for (const [tag, cls, value] of parts) {
        const node = document.createElement(tag);
        if (cls) node.className = cls;
        node.textContent = value;
        card.appendChild(node);
      }
      grid.appendChild(card);
    });
  }

  // ---- The band of demos

  const DEMOS = ['Driving directions across town', 'Freight through roads', 'Building evacuation', 'Applicants to jobs', 'Warehouse robot',
    'Image segmentation', 'Water distribution', 'Getting out of a maze', 'Project selection', 'Sports elimination', 'Taxi with roadworks',
    'Airline crews', 'A game character around walls', 'When the heuristic lies'];

  function fillMarquee() {
    const track = $('marquee');
    // Two copies, so the band can loop without a gap.
    for (let copy = 0; copy < 2; copy++) {
      for (const name of DEMOS) {
        const chip = document.createElement('span');
        chip.className = 'demoChip';
        chip.textContent = name;
        if (copy) chip.setAttribute('aria-hidden', 'true');
        track.appendChild(chip);
      }
    }
  }

  // ---- Scroll reveals and counters

  function countUp(node) {
    const to = Number(node.dataset.count);
    if (!to || reduced.matches) return;
    const start = performance.now();
    const frame = now => {
      const t = Math.min(1, (now - start) / 900);
      node.textContent = String(Math.round(to * (1 - Math.pow(1 - t, 3))));
      if (t < 1) requestAnimationFrame(frame);
    };
    requestAnimationFrame(frame);
  }

  function reveal() {
    const items = document.querySelectorAll('.reveal');
    if (reduced.matches || !('IntersectionObserver' in window)) {
      items.forEach(item => item.classList.add('in'));
      return;
    }
    const observer = new IntersectionObserver(entries => {
      for (const entry of entries) {
        if (!entry.isIntersecting) continue;
        entry.target.classList.add('in');
        entry.target.querySelectorAll('[data-count]').forEach(countUp);
        observer.unobserve(entry.target);
      }
    }, { threshold: 0.15 });
    items.forEach(item => observer.observe(item));
  }

  fillAlgorithms();
  fillMarquee();
  reveal();
  if (MODELS) playTown();
})();
