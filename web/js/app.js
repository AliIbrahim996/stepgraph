// Stepgraph front end: graph editor, renderer and step player.
// It contains no algorithm logic. It sends the graph to the C++ core (WebAssembly) as text and
// plays back the list of steps the core returns.
(function () {
  'use strict';

  const WIDTH = 900;
  const HEIGHT = 520;
  const RADIUS = 20;
  const REQUEST = window.STEPGRAPH_REQUEST; // request.js: request text and length weights
  const SCENES = window.STEPGRAPH_SCENES;   // scenes.js: scene looks and the scenario file format
  const I18N = window.STEPGRAPH_I18N;       // i18n.js: the page language; t() gives text in it
  const { t, tn } = I18N;
  const SAVE_KEY = 'stepgraph-scenario';
  // app.html?embed=lesson: the canvas alone, driven by a Learn page's lesson player (lesson.js).
  const EMBED = new URLSearchParams(location.search).get('embed') === 'lesson';
  if (EMBED) document.documentElement.classList.add('embed');
  const SVGNS = 'http://www.w3.org/2000/svg';

  const $ = id => document.getElementById(id);
  const svg = $('canvas');

  const state = {
    core: null,
    catalog: [],
    algo: null,
    graph: { directed: false, nodes: [], edges: [] }, // nodes {label, x, y}, edges {u, v, w}
    source: -1,
    target: -1,
    options: {},
    sampleId: null,
    demo: null,        // the real-world demo being shown: { algo, use } from applications.js
    scenario: null,    // the user's own scene look (scenes.js), or null for plain prisms
    scenarioVersion: 0, // bumped when the look or its props change, so the canvas is rebuilt
    hasSaved: false,   // a scenario is saved in this browser
    ownScenario: false, // the user is working on a scenario (look, models, props): only then is it saved
    object: null,      // the palette object the "object" tool places, { kind, ...options }
    objectGroup: 'town', // the palette group on show
    dragProp: null,
    usesAlgo: null,    // algorithm whose real-world uses are listed
    edited: false,     // the user changed the example graph
    tool: 'move',
    pendingFrom: null, // first endpoint chosen with the "Add edge" tool
    drag: null,
    pointer: null,
    trace: null,
    step: 0,
    timer: null,
  };

  // ---- Small helpers -------------------------------------------------------------------------

  const escapeHtml = text => String(text).replace(/[&<>"]/g, c => ({ '&': '&amp;', '<': '&lt;', '>': '&gt;', '"': '&quot;' }[c]));
  const formatNumber = value => String(Math.round(value * 100) / 100);
  const clamp = (value, low, high) => Math.min(high, Math.max(low, value));
  const distance = (a, b) => Math.hypot(a.x - b.x, a.y - b.y);
  // Canvas units per unit of weight. A demo may set its own with a "scale" option.
  // A scenario made from such a demo keeps that scale.
  const heuristicScale = () => Number(state.options.scale) || (state.scenario && state.scenario.scale) || REQUEST.DEFAULT_SCALE;
  const lengthWeight = (a, b) => REQUEST.lengthWeight(a, b, heuristicScale());

  function nextLabel() {
    const used = new Set(state.graph.nodes.map(n => n.label));
    for (let round = 0; ; round++) {
      for (let i = 0; i < 26; i++) {
        const label = String.fromCharCode(65 + i) + (round ? round : '');
        if (!used.has(label)) return label;
      }
    }
  }

  // ---- Talking to the C++ core ---------------------------------------------------------------

  // The request for the current graph and options. `overrides` replaces the algorithm or options,
  // for example { algorithm: 'dijkstra' } to compare a demo's run with another algorithm.
  function buildRequest(overrides = {}) {
    const scale = state.scenario && state.scenario.scale ? { scale: state.scenario.scale } : {};
    const { algorithm = state.algo.id, ...options } = { ...scale, ...state.options, ...overrides };
    return REQUEST.requestText({
      algorithm, graph: state.graph, source: state.source, target: state.target, options, usesGraph: state.algo.usesGraph,
    });
  }

  const runCore = request => JSON.parse(state.core.ccall('stepgraph_run', 'string', ['string'], [request]));

  function runSimulation() {
    stopPlaying();
    closeWeightEditor();
    const result = runCore(buildRequest());
    if (result.error) {
      showError(result.error);
      return;
    }
    showError('');
    state.trace = result;
    state.step = 0;
    state.pendingFrom = null;
    renderAll();
    if (result.steps.length > 1) startPlaying();
  }

  // On phones the Run button sits below the canvas, so after a run bring the canvas back into view,
  // just under the sticky header.
  const phoneLayout = window.matchMedia('(max-width: 800px)');
  function scrollToStage() {
    const header = document.querySelector('.top');
    const top = document.querySelector('.stage').getBoundingClientRect().top + window.scrollY
      - (header ? header.offsetHeight : 0) - 8;
    window.scrollTo({ top: Math.max(0, top), behavior: reducedMotion.matches ? 'auto' : 'smooth' });
  }

  function clearTrace() {
    stopPlaying();
    state.trace = null;
    state.step = 0;
  }

  // The algorithm's drop-downs at their first choice and its text boxes at their initial text.
  function defaultOptions(algo) {
    const options = {};
    for (const option of algo.options) options[option.key] = option.choices[0].id;
    for (const input of algo.inputs || []) options[input.key] = input.default;
    return options;
  }

  function showError(text) {
    $('error').textContent = text;
    $('error').hidden = !text;
  }

  // ---- Editing the graph ---------------------------------------------------------------------

  // Stop showing a real-world demo, and drop the options it added that the algorithm does not
  // offer (such as its own heuristic scale). The graph stays as it is.
  function leaveDemo() {
    state.demo = null;
    const offered = new Set([...state.algo.options.map(o => o.key), ...(state.algo.inputs || []).map(i => i.key)]);
    for (const key of Object.keys(state.options)) if (!offered.has(key)) delete state.options[key];
  }

  function loadSample(id) {
    const sample = window.STEPGRAPH_SAMPLES.find(s => s.id === id);
    if (!sample) return;
    leaveDemo();
    dropProps();
    loadGraph(sample);
    state.sampleId = id;
    renderControls();
  }

  // Replace the graph with one in the samples.js format (an example, or a demo from applications.js).
  function loadGraph(sample) {
    state.graph = REQUEST.graphFromSample(sample, heuristicScale());
    state.source = sample.source;
    state.target = sample.target;
    state.sampleId = null;
    state.edited = false;
    graphChanged(false);
  }

  function randomGraph() {
    leaveDemo();
    dropProps();
    const columns = 4, rows = 3, count = 9 + Math.floor(Math.random() * 3);
    const cells = Array.from({ length: columns * rows }, (_, i) => i).sort(() => Math.random() - 0.5).slice(0, count).sort((a, b) => a - b);
    const cellWidth = (WIDTH - 120) / columns, cellHeight = (HEIGHT - 100) / rows;
    const nodes = cells.map((cell, i) => ({
      label: String.fromCharCode(65 + i),
      x: Math.round(60 + (cell % columns + 0.2 + Math.random() * 0.6) * cellWidth),
      y: Math.round(50 + (Math.floor(cell / columns) + 0.2 + Math.random() * 0.6) * cellHeight),
    }));
    nodes.sort((a, b) => a.x - b.x).forEach((n, i) => { n.label = String.fromCharCode(65 + i); });

    const directed = state.graph.directed;
    const edges = [];
    const has = (u, v) => edges.some(e => (e.u === u && e.v === v) || (e.u === v && e.v === u));
    nodes.forEach((n, u) => {
      const nearest = nodes.map((m, v) => v).filter(v => v !== u).sort((a, b) => distance(n, nodes[a]) - distance(n, nodes[b]));
      for (const v of nearest.slice(0, 2)) {
        if (has(u, v)) continue;
        // Directed edges point left to right, so flows and paths have somewhere to go.
        const [from, to] = directed && nodes[u].x > nodes[v].x ? [v, u] : [u, v];
        edges.push({ u: from, v: to, w: lengthWeight(nodes[u], nodes[v]) });
      }
    });
    state.graph = { directed, nodes, edges };
    state.source = 0;
    state.target = nodes.length - 1;
    state.sampleId = null;
    state.edited = true;
    graphChanged(false);
  }

  // Call after any change to the graph: the old simulation no longer applies.
  function graphChanged(byUser = true) {
    if (byUser) {
      state.edited = true;
      state.sampleId = null;
    }
    clearTrace();
    showError('');
    fixEndpoints();
    renderAll();
    saveScenario();
  }

  function fixEndpoints() {
    const n = state.graph.nodes.length;
    const algo = state.algo;
    if (state.source >= n) state.source = -1;
    if (state.target >= n) state.target = -1;
    if (!algo) return;
    if (algo.source === 'required' && state.source < 0 && n > 0) state.source = 0;
    if (algo.target === 'required' && state.target < 0 && n > 1) state.target = n - 1;
    if (algo.target === 'required' && state.target === state.source && n > 1) state.target = state.source === n - 1 ? 0 : n - 1;
  }

  function addNode(point) {
    state.graph.nodes.push({ label: nextLabel(), x: Math.round(point.x), y: Math.round(point.y) });
    graphChanged();
  }

  function addEdge(u, v) {
    const g = state.graph;
    if (u === v) return;
    const exists = g.edges.some(e => (e.u === u && e.v === v) || (!g.directed && e.u === v && e.v === u));
    if (exists) return;
    const w = state.algo.usesWeights ? lengthWeight(g.nodes[u], g.nodes[v]) : 1;
    g.edges.push({ u, v, w });
    graphChanged();
  }

  function deleteNode(index) {
    const g = state.graph;
    g.nodes.splice(index, 1);
    g.edges = g.edges.filter(e => e.u !== index && e.v !== index)
      .map(e => ({ ...e, u: e.u > index ? e.u - 1 : e.u, v: e.v > index ? e.v - 1 : e.v }));
    const shift = value => (value === index ? -1 : value > index ? value - 1 : value);
    state.source = shift(state.source);
    state.target = shift(state.target);
    graphChanged();
  }

  function deleteEdge(index) {
    state.graph.edges.splice(index, 1);
    graphChanged();
  }

  function setDirected(directed) {
    const g = state.graph;
    g.directed = directed;
    if (!directed) {
      // Two opposite directed edges collapse into one undirected edge.
      const seen = new Set();
      g.edges = g.edges.filter(e => {
        const key = Math.min(e.u, e.v) + '-' + Math.max(e.u, e.v);
        if (seen.has(key)) return false;
        seen.add(key);
        return true;
      });
    }
    graphChanged();
  }

  let weightEditor = null;

  function closeWeightEditor(commit = false) {
    if (!weightEditor) return;
    const { input, edge } = weightEditor;
    weightEditor = null;
    const value = Number(input.value);
    input.remove();
    if (commit && input.value.trim() !== '' && Number.isFinite(value) && value >= 0 && state.graph.edges[edge]) {
      state.graph.edges[edge].w = Math.round(value * 100) / 100;
      graphChanged();
    }
  }

  function openWeightEditor(edgeIndex) {
    closeWeightEditor(true);
    const label = svg.querySelector(`[data-edge="${edgeIndex}"] text`);
    if (!label) return;
    const wrap = $('canvasWrap').getBoundingClientRect();
    const box = label.getBoundingClientRect();
    const input = document.createElement('input');
    input.type = 'number';
    input.min = '0';
    input.step = 'any';
    input.className = 'weightInput';
    input.value = state.graph.edges[edgeIndex].w;
    input.setAttribute('aria-label', t('Edge {weight}', { weight: state.algo.weightName || t('weight') }));
    input.style.left = (box.left + box.width / 2 - wrap.left) + 'px';
    input.style.top = (box.top + box.height / 2 - wrap.top) + 'px';
    $('canvasWrap').appendChild(input);
    weightEditor = { input, edge: edgeIndex };
    input.focus();
    input.select();
    input.addEventListener('keydown', event => {
      if (event.key === 'Enter') closeWeightEditor(true);
      if (event.key === 'Escape') closeWeightEditor(false);
      event.stopPropagation();
    });
    input.addEventListener('blur', () => closeWeightEditor(true));
  }

  // ---- Pointer interaction on the canvas -----------------------------------------------------

  function toCanvas(event) {
    const point = new DOMPoint(event.clientX, event.clientY).matrixTransform(svg.getScreenCTM().inverse());
    return { x: clamp(point.x, RADIUS + 4, WIDTH - RADIUS - 4), y: clamp(point.y, RADIUS + 4, HEIGHT - RADIUS - 18) };
  }

  function hit(event) {
    const element = document.elementFromPoint(event.clientX, event.clientY);
    const node = element && element.closest && element.closest('[data-node]');
    if (node && svg.contains(node)) return { node: Number(node.dataset.node) };
    const edge = element && element.closest && element.closest('[data-edge]');
    if (edge && svg.contains(edge)) return { edge: Number(edge.dataset.edge), onLabel: element.tagName === 'text' };
    const prop = element && element.closest && element.closest('[data-prop]');
    if (prop && svg.contains(prop)) return { prop: Number(prop.dataset.prop), element: prop };
    return {};
  }

  svg.addEventListener('pointerdown', event => {
    if (state.trace || event.button !== 0 || !state.algo.usesGraph) return;
    closeWeightEditor(true);
    closeVertexEditor();
    const target = hit(event);
    const point = toCanvas(event);
    state.pointer = point;

    if (target.node !== undefined) {
      if (state.tool === 'model') { openVertexEditor(target.node); return; }
      if (state.tool === 'object' && state.object) { ensureScene(); setVertexModel(target.node, state.object); return; }
      if (state.tool === 'delete') { deleteNode(target.node); return; }
      if (state.tool === 'edge') {
        if (state.pendingFrom !== null && state.pendingFrom !== target.node) {
          const from = state.pendingFrom;
          state.pendingFrom = null;
          addEdge(from, target.node);
          renderAll();
          return;
        }
        state.pendingFrom = target.node;
        svg.setPointerCapture(event.pointerId);
        renderGraph();
        return;
      }
      if (state.tool === 'move') {
        const node = state.graph.nodes[target.node];
        state.drag = { node: target.node, dx: node.x - point.x, dy: node.y - point.y, moved: false };
        svg.setPointerCapture(event.pointerId);
      }
      return;
    }

    if (target.prop !== undefined && state.scenario && !state.demo) {
      if (state.tool === 'delete') { removeProp(target.prop); return; }
      const prop = state.scenario.props[target.prop];
      state.dragProp = { index: target.prop, dx: prop.x - point.x, dy: prop.y - point.y, moved: false, element: target.element };
      svg.setPointerCapture(event.pointerId);
      return;
    }

    if (state.tool === 'object' && state.object) { placeObject(state.object, point); return; }

    if (target.edge !== undefined) {
      if (state.tool === 'delete') { deleteEdge(target.edge); return; }
      if (state.algo.usesWeights) { event.preventDefault(); openWeightEditor(target.edge); }
      return;
    }

    if (state.tool === 'node') { addNode(point); return; }
    if (state.pendingFrom !== null) { state.pendingFrom = null; renderGraph(); }
  });

  svg.addEventListener('pointermove', event => {
    if (state.trace) return;
    const point = toCanvas(event);
    state.pointer = point;
    if (state.dragProp) {
      // Move the prop's drawing directly; the canvas is rebuilt once, when it is dropped.
      const drag = state.dragProp, prop = state.scenario.props[drag.index];
      prop.x = Math.round(clamp(point.x + drag.dx, 0, WIDTH));
      prop.y = Math.round(clamp(point.y + drag.dy, 0, HEIGHT));
      drag.moved = true;
      if (drag.element) drag.element.setAttribute('transform', `translate(${prop.x},${prop.y + scene.sceneryU * 0.4})`);
    } else if (state.drag) {
      const node = state.graph.nodes[state.drag.node];
      node.x = Math.round(clamp(point.x + state.drag.dx, RADIUS + 4, WIDTH - RADIUS - 4));
      node.y = Math.round(clamp(point.y + state.drag.dy, RADIUS + 4, HEIGHT - RADIUS - 18));
      state.drag.moved = true;
      renderGraph();
    } else if (state.tool === 'edge' && state.pendingFrom !== null) {
      renderGraph();
    }
  });

  svg.addEventListener('pointerup', event => {
    if (state.trace) return;
    if (state.dragProp) {
      const moved = state.dragProp.moved;
      state.dragProp = null;
      if (moved) scenarioChanged();
      return;
    }
    if (state.drag) {
      const moved = state.drag.moved;
      state.drag = null;
      if (moved) { state.edited = true; state.sampleId = null; renderAll(); saveScenario(); }
      return;
    }
    if (state.tool === 'edge' && state.pendingFrom !== null) {
      const target = hit(event);
      if (target.node !== undefined && target.node !== state.pendingFrom) {
        const from = state.pendingFrom;
        state.pendingFrom = null;
        addEdge(from, target.node);
        renderAll();
      }
      // Released on the same vertex: keep it selected so the edge can be finished with a second click.
    }
  });

  // Double-click a vertex to rename it or pick its model, whatever tool is active (desktop shortcut;
  // on a touch screen the "Name & model" tool does the same with one tap).
  svg.addEventListener('dblclick', event => {
    if (state.trace || !state.algo.usesGraph || state.tool === 'delete') return;
    const target = hit(event);
    if (target.node !== undefined) openVertexEditor(target.node);
  });

  // ---- Drawing -------------------------------------------------------------------------------
  //
  // The canvas keeps its elements between renders. When the structure is unchanged (same view,
  // same vertices and edges) a render only updates classes, labels and positions, so colours fade
  // through CSS transitions, and stepping forward one step adds motion on top: a pulse travels
  // along each edge the algorithm just used, vertices pop when they change state, and numbers
  // count up to their new value.

  const svgEl = (tag, attrs, parent) => {
    const el = document.createElementNS(SVGNS, tag);
    for (const [key, value] of Object.entries(attrs || {})) el.setAttribute(key, value);
    if (parent) parent.appendChild(el);
    return el;
  };
  const reducedMotion = window.matchMedia('(prefers-reduced-motion: reduce)');
  const scene = { key: null, picture: null, layers: null, nodes: [], edges: [], squares: [], r: 0 };

  // Geometry of one edge: a quadratic curve (straight unless it has a twin running the other way).
  function edgeShape(a, b, radius, directed, bend) {
    const dx = b.x - a.x, dy = b.y - a.y;
    const length = Math.hypot(dx, dy) || 1;
    const px = -dy / length, py = dx / length;
    const control = { x: (a.x + b.x) / 2 + px * bend, y: (a.y + b.y) / 2 + py * bend };
    const toward = (from, to, amount) => {
      const d = Math.hypot(to.x - from.x, to.y - from.y) || 1;
      return { x: from.x + (to.x - from.x) / d * amount, y: from.y + (to.y - from.y) / d * amount };
    };
    const start = toward(a, control, radius);
    const tip = toward(b, control, radius + 1);
    const end = directed ? toward(b, control, radius + 9) : tip;
    let head = '';
    if (directed) {
      const hx = (tip.x - control.x), hy = (tip.y - control.y);
      const hl = Math.hypot(hx, hy) || 1;
      const ux = hx / hl, uy = hy / hl;
      const base = { x: tip.x - ux * 11, y: tip.y - uy * 11 };
      head = `${tip.x},${tip.y} ${base.x - uy * 5.5},${base.y + ux * 5.5} ${base.x + uy * 5.5},${base.y - ux * 5.5}`;
    }
    const mid = { x: 0.25 * start.x + 0.5 * control.x + 0.25 * end.x, y: 0.25 * start.y + 0.5 * control.y + 0.25 * end.y };
    return {
      path: `M${start.x},${start.y} Q${control.x},${control.y} ${end.x},${end.y}`,
      full: `M${a.x},${a.y} Q${control.x},${control.y} ${b.x},${b.y}`,
      head,
      label: { x: mid.x + px * (bend ? 12 : 0), y: mid.y + py * (bend ? 12 : 0) },
    };
  }

  // A hexagonal prism seen from above at an angle: a squashed hexagon on top and three visible
  // side faces below it. `r` is the half-width; (0, 0) is the middle of the prism.
  function prismGeometry(r) {
    const ry = r * 0.6, h = r * 0.62, top = -h / 2;
    const p = angle => {
      const a = angle * Math.PI / 180;
      return [r * Math.cos(a), ry * Math.sin(a) + top];
    };
    const points = list => list.map(([x, y]) => `${x.toFixed(2)},${y.toFixed(2)}`).join(' ');
    const down = ([x, y]) => [x, y + h];
    const face = (a, b) => points([p(a), p(b), down(p(b)), down(p(a))]);
    return {
      r, ry, h, top,
      topFace: points([0, 60, 120, 180, 240, 300].map(p)),
      left: face(180, 120),
      front: face(120, 60),
      right: face(60, 0),
      shadow: { cx: 0, cy: h / 2 + ry * 0.55, rx: r * 1.08, ry: ry * 0.75 },
      sheen: { cx: -r * 0.28, cy: top - ry * 0.28, rx: r * 0.42, ry: ry * 0.32 },
      halo: { cx: 0, cy: top, rx: r * 1.45, ry: ry * 1.45 },
    };
  }

  // A rounded label pill, sized to its text. Positioned by x/y so it can be animated by CSS.
  function setPill(group, text, x, y, size = 12) {
    const rect = group.firstChild, label = group.lastChild;
    if (label.textContent !== text) label.textContent = text;
    const width = Math.max(18, text.length * size * 0.62 + 12), height = size + 9;
    rect.setAttribute('x', x - width / 2);
    rect.setAttribute('y', y - height / 2);
    rect.setAttribute('width', width);
    rect.setAttribute('height', height);
    rect.setAttribute('rx', height / 2);
    label.setAttribute('x', x);
    label.setAttribute('y', y + 0.5);
    group.style.display = text ? '' : 'none';
  }

  // The 3D look of the graph on screen, as { id, look }: a real-world demo's, the user's own
  // scene, or null for plain prisms.
  function activeLook() {
    const demo = state.demo;
    if (demo) return demo.algo === state.algo.id && demo.use.look ? { id: demo.use.id, look: demo.use.look } : null;
    return scenarioLook();
  }

  // The user's scene in the same shape as a demo's look. Cached, so the traveller keeps its object.
  let lookCache = { version: -1, scenario: null, look: null };
  function scenarioLook() {
    const s = state.scenario;
    if (!s || s.theme === 'plain') return null;
    if (lookCache.version !== state.scenarioVersion || lookCache.scenario !== s) {
      lookCache = {
        version: state.scenarioVersion,
        scenario: s,
        look: {
          nodes: s.fallback ? { '*': s.fallback } : {},
          edges: s.edges,
          tokens: s.tokens,
          traveller: s.traveller,
          scenery: s.props.map(p => [p.kind, p.x, p.y, p.opts]),
        },
      };
    }
    return { id: 'scene' + state.scenarioVersion, look: lookCache.look };
  }

  // What to draw right now: the graph being edited, or one step of the simulation.
  function currentPicture() {
    const picture = basicPicture();
    const active = picture.layout === 'graph' ? activeLook() : null;
    picture.look = active ? active.look : null;
    if (active) {
      picture.key = `look-${active.id}-${picture.key}`;
      // A vertex's own model is kept on the graph's vertex; the trace lists the same vertices in order.
      picture.nodes.forEach((n, i) => {
        const vertex = state.graph.nodes[i];
        if (vertex && vertex.model && vertex.label === n.label) n.model = vertex.model;
      });
    }
    return picture;
  }

  function basicPicture() {
    const g = state.graph;
    if (!state.trace && state.algo.layout === 'strip') {
      // The message, one character per cell, laid out as the core will lay it out.
      const chars = Array.from(state.options.message || '');
      return {
        key: 'strip-preview-' + chars.length,
        editable: false,
        layout: 'strip',
        nodes: [
          ...chars.map((c, i) => ({ label: c, x: i % STRIP_COLUMNS, y: Math.floor(i / STRIP_COLUMNS) * 4, state: 'idle', sub: c })),
          ...Array.from({ length: Math.ceil(chars.length / STRIP_COLUMNS) }, (_, line) => ({ label: 'Message', x: -1, y: line * 4, state: 'idle', sub: '' })),
        ],
        edges: [],
        source: -1,
        target: -1,
      };
    }
    if (!state.trace && state.algo.layout === 'numbers') {
      // The rows the core will fill in, with the numbers typed so far.
      const typed = { p: state.options.p, q: state.options.q, m: state.options.message };
      return {
        key: 'numbers-preview',
        editable: false,
        layout: 'numbers',
        nodes: NUMBER_ROWS.map((name, i) => ({ label: name, x: 0, y: i, state: 'idle', sub: typed[name] ? `${name} = ${typed[name]}` : '?' })),
        edges: [],
        source: -1,
        target: -1,
      };
    }
    if (!state.trace && state.algo.layout === 'pipeline') {
      // The people, the public numbers and the secrets typed so far.
      const o = state.options;
      const attack = o.mode === 'mitm';
      const cell = (label, x, y, sub = '') => ({ label, x, y, state: 'idle', sub });
      if (state.algo.id === 'signatures') {
        const forge = o.mode === 'forge';
        return {
          key: 'pipeline-preview-signatures-' + o.mode,
          editable: false,
          layout: 'pipeline',
          nodes: [
            cell(forge ? 'Alice' : 'Alice signs', 0, 0), cell(o.mode === 'sign' ? 'Public channel' : 'Channel, run by Eve', 1, 0), cell('Bob checks', 2, 0),
            cell(forge ? "Eve's message" : 'Message', forge ? 1 : 0, 2, o.message || '?'),
            cell('Verdict', 2, 6),
          ],
          edges: [],
          source: -1,
          target: -1,
        };
      }
      return {
        key: 'pipeline-preview-' + o.mode,
        editable: false,
        layout: 'pipeline',
        nodes: [
          cell('Alice', 0, 0), cell(attack ? 'Channel, run by Eve' : 'Channel, Eve listens', 1, 0), cell('Bob', 2, 0),
          ...(attack ? [cell("Eve's secret", 1, 1, `e = ${o.e || '?'}`)] : []),
          cell("Alice's secret", 0, 2, `a = ${o.a || '?'}`),
          cell('Public numbers', 1, 2, `p = ${o.p || '?'}, g = ${o.g || '?'}`),
          cell("Bob's secret", 2, 2, `b = ${o.b || '?'}`),
        ],
        edges: [],
        source: -1,
        target: -1,
      };
    }
    if (!state.trace && state.algo.layout === 'tree') return (state.algo.id !== 'merkle' && corePreview()) || treePreview();
    if (!state.trace && state.algo.layout === 'plot') return corePreview() || plotPreview();
    if (!state.trace && state.algo.layout === 'network') return corePreview();
    if (!state.trace && state.algo.layout === 'world') return corePreview() || worldPreview();
    if (!state.trace && state.algo.layout === 'table') return corePreview() || tablePreview();
    if (!state.trace && state.algo.layout === 'grids') {
      // The key and the block as bytes, as soon as they are 16 bytes long.
      const grid = (at, title, bytes) => [{ label: '', x: at * 5, y: -1, state: 'idle', sub: title },
        ...Array.from({ length: 16 }, (_, i) => ({ label: '', x: at * 5 + Math.floor(i / 4), y: i % 4, state: 'idle', sub: bytes ? bytes[i] : '' }))];
      return {
        key: 'grids-preview',
        editable: false,
        layout: 'grids',
        nodes: [...grid(0, 'Key', blockBytes(state.options.key)), ...grid(1, state.options.mode === 'decrypt' ? 'Ciphertext' : 'Block', blockBytes(state.options.message)), ...grid(2, ''),
          ...Array.from({ length: 11 }, (_, i) => ({ label: `Round ${i}`, x: i, y: 5, state: 'idle', sub: String(i) }))],
        edges: [],
        source: -1,
        target: -1,
      };
    }
    if (!state.trace && !state.algo.usesGraph) {
      // An empty board of the chosen size until the puzzle is run.
      const n = Number(state.options.size) || 8;
      return {
        key: 'board-empty-' + n,
        editable: false,
        layout: 'board',
        nodes: Array.from({ length: n * n }, (_, i) => ({ label: '', x: i % n, y: Math.floor(i / n), state: 'idle', sub: '' })),
        edges: [],
        source: -1,
        target: -1,
      };
    }
    if (!state.trace) {
      const algo = state.algo;
      return {
        key: `edit-${g.nodes.length}-${g.edges.length}-${g.directed}`,
        layout: 'graph',
        editable: true,
        directed: g.directed,
        nodes: g.nodes.map(n => ({ ...n, state: 'idle', sub: '' })),
        edges: g.edges.map(e => ({ u: e.u, v: e.v, state: 'idle', label: algo.usesWeights ? formatNumber(e.w) : '' })),
        source: algo.source !== 'no' ? state.source : -1,
        target: algo.target !== 'no' ? state.target : -1,
      };
    }
    return tracePicture(state.trace, state.step);
  }

  // One step of a trace, ready to draw.
  function tracePicture(trace, index) {
    const step = trace.steps[index];
    const view = trace.views[step.view];
    return {
      key: `trace-${step.view}-${view.nodes.length}-${view.edges.length}-${view.layout}`,
      editable: false,
      layout: view.layout,
      directed: view.directed,
      nodes: view.nodes.map((n, i) => ({ ...n, state: trace.nodeStates[step.ns[i]], sub: step.nl[i] })),
      edges: view.edges.map((e, i) => ({
        u: e.u, v: e.v, state: trace.edgeStates[step.es[i]],
        label: step.el[i] || (view.showEdgeLabels ? e.label : ''),
      })),
      source: view.source,
      target: view.target,
    };
  }

  // Draw the current picture. `animate` is set when the player moved forward by exactly one step.
  function renderGraph(animate = false) {
    const picture = currentPicture();
    const previous = scene.picture;
    const fresh = scene.key !== picture.key || scene.trace !== state.trace;
    const draw = LAYOUTS[picture.layout] || LAYOUTS.graph;
    if (fresh) draw.build(picture);
    draw.update(picture);
    if (picture.layout === 'graph') updateAmbient(picture);
    else stopAmbient();
    if (animate && !fresh && previous && !reducedMotion.matches) draw.animate(previous, picture);
    scene.key = picture.key;
    scene.trace = state.trace;
    scene.picture = picture;
    svg.classList.toggle('editable', picture.editable);
  }

  // ---- Graph scene

  function buildGraph(picture) {
    svg.textContent = '';
    const layers = {
      scenery: svgEl('g', { class: 'scenery' }, svg),
      edges: svgEl('g', { class: 'edges' }, svg),
      tokens: svgEl('g', { class: 'tokens' }, svg),
      pulses: svgEl('g', { class: 'pulses' }, svg),
      nodes: svgEl('g', { class: 'nodes' }, svg),
      actors: svgEl('g', { class: 'actors' }, svg),
      overlay: svgEl('g', { class: 'overlay' }, svg),
    };
    scene.layers = layers;
    scene.r = 0;
    scene.sceneryU = 0;
    stopAmbient();
    scene.edges = picture.edges.map((e, i) => {
      const g = svgEl('g', { 'data-edge': i }, layers.edges);
      const parts = {
        g,
        bed: svgEl('path', { class: 'bed' }, g),
        mark: svgEl('path', { class: 'mark' }, g),
        glow: svgEl('path', { class: 'glow' }, g),
        hit: svgEl('path', { class: 'hit' }, g),
        line: svgEl('path', { class: 'line' }, g),
        head: svgEl('polygon', { class: 'head' }, g),
        pill: svgEl('g', { class: 'pill' }, g),
      };
      svgEl('rect', {}, parts.pill);
      svgEl('text', {}, parts.pill);
      return parts;
    });
    scene.nodes = picture.nodes.map((n, i) => {
      const g = svgEl('g', { 'data-node': i }, layers.nodes);
      const title = svgEl('title', {}, g);
      const shape = svgEl('g', { class: 'shape' }, g);
      const parts = {
        g, title, shape,
        shadow: svgEl('ellipse', { class: 'shadow' }, shape),
        halo: svgEl('ellipse', { class: 'halo' }, shape),
        left: svgEl('polygon', { class: 'left' }, shape),
        front: svgEl('polygon', { class: 'front' }, shape),
        right: svgEl('polygon', { class: 'right' }, shape),
        top: svgEl('polygon', { class: 'top' }, shape),
        sheen: svgEl('ellipse', { class: 'sheen' }, shape),
        rim: svgEl('polygon', { class: 'rim' }, shape),
        model: svgEl('g', { class: 'model' }, shape),
        name: svgEl('text', { class: 'name' }, shape),
        sub: svgEl('g', { class: 'sub' }, g),
        role: svgEl('g', { class: 'role' }, g),
      };
      svgEl('rect', {}, parts.sub);
      svgEl('text', {}, parts.sub);
      svgEl('rect', {}, parts.role);
      svgEl('text', {}, parts.role);
      return parts;
    });
    scene.empty = svgEl('text', { class: 'emptyNote', x: WIDTH / 2, y: HEIGHT / 2 }, layers.overlay);
    scene.rubber = svgEl('line', { class: 'rubber' }, layers.overlay);
  }

  function updateGraph(picture) {
    const { nodes, edges } = picture;

    // Shrink the vertices when they sit close together (the split network of vertex-disjoint paths).
    let nearest = Infinity;
    for (let i = 0; i < nodes.length; i++) {
      for (let j = i + 1; j < nodes.length; j++) nearest = Math.min(nearest, distance(nodes[i], nodes[j]));
    }
    const radius = clamp(Math.floor(nearest / 2 - 8), 13, RADIUS + 3);
    if (radius !== scene.r) {
      scene.r = radius;
      scene.geometry = prismGeometry(radius * 1.22);
      for (const parts of scene.nodes) {
        parts.modelKey = null;
        setPrism(parts, scene.geometry);
      }
    }
    const geo = scene.geometry;
    const look = picture.look;
    const unit = geo.r * MODEL_SCALE; // screen pixels per model unit
    const specs = nodes.map((n, i) => (look ? modelSpec(look, n, i, picture) : null));
    if (look && look.scenery && scene.sceneryU !== geo.r * SCENERY_SCALE) drawScenery(look.scenery, geo.r * SCENERY_SCALE);

    const pairs = new Set(edges.map(e => e.u + '>' + e.v));
    edges.forEach((e, i) => {
      const parts = scene.edges[i];
      const twin = picture.directed && pairs.has(e.v + '>' + e.u);
      const shape = edgeShape(nodes[e.u], nodes[e.v], geo.r * 0.92, picture.directed, twin ? 26 : 0);
      const style = look ? edgeStyle(look, specs[e.u], specs[e.v]) : '';
      parts.g.setAttribute('class', `edge e-${e.state}${style ? ' styled style-' + style : ''}`);
      for (const path of [parts.glow, parts.hit, parts.line]) path.setAttribute('d', shape.path);
      if (style) for (const path of [parts.bed, parts.mark]) path.setAttribute('d', shape.full);
      parts.head.setAttribute('points', shape.head);
      parts.head.style.display = shape.head ? '' : 'none';
      setPill(parts.pill, e.label || '', shape.label.x, shape.label.y);
    });

    nodes.forEach((n, i) => {
      const parts = scene.nodes[i];
      const pending = picture.editable && state.pendingFrom === i ? ' pending' : '';
      const role = i === picture.source ? 'S' : i === picture.target ? 'T' : '';
      const spec = specs[i];
      parts.g.setAttribute('class', `node n-${n.state}${pending}${spec ? ' modelled' : ''}`);
      parts.g.setAttribute('transform', `translate(${n.x},${n.y})`);
      parts.title.textContent = n.label + (role === 'S' ? ' (source)' : role === 'T' ? ' (target)' : '');
      if (parts.name.textContent !== n.label) parts.name.textContent = n.label;
      const modelKey = spec ? JSON.stringify(spec) + unit : '';
      if (parts.modelKey !== modelKey) {
        parts.modelKey = modelKey;
        parts.model.textContent = '';
        setPrism(parts, geo);
        if (spec) setModel(parts, spec, unit);
      }
      if (spec) {
        const top = -parts.modelHeight * unit + MODEL_LIFT * unit;
        parts.name.setAttribute('font-size', 10.5);
        setPill(parts.sub, n.sub || '', 0, top - 14);
        setPill(parts.role, role, unit * 1.45, Math.min(top, -unit * 0.4), 9);
      } else {
        parts.name.setAttribute('font-size', n.label.length > 3 ? 10.5 : radius >= 18 ? 15 : 12);
        setPill(parts.sub, n.sub || '', 0, geo.top - geo.ry - 13);
        setPill(parts.role, role, geo.r * 0.95, geo.top - geo.ry * 0.95, 9);
      }
    });

    const pending = picture.editable && state.tool === 'edge' && state.pendingFrom !== null && state.pointer && nodes[state.pendingFrom];
    scene.rubber.style.display = pending ? '' : 'none';
    if (pending) {
      const from = nodes[state.pendingFrom];
      scene.rubber.setAttribute('x1', from.x);
      scene.rubber.setAttribute('y1', from.y);
      scene.rubber.setAttribute('x2', state.pointer.x);
      scene.rubber.setAttribute('y2', state.pointer.y);
    }
    scene.empty.textContent = nodes.length ? '' : t('The canvas is empty. Choose “Add vertex” and click here, or load an example.');
  }

  function setPrism(parts, geo) {
    parts.top.setAttribute('points', geo.topFace);
    parts.rim.setAttribute('points', geo.topFace);
    parts.left.setAttribute('points', geo.left);
    parts.front.setAttribute('points', geo.front);
    parts.right.setAttribute('points', geo.right);
    for (const [el, e] of [[parts.shadow, geo.shadow], [parts.sheen, geo.sheen], [parts.halo, geo.halo]]) {
      el.setAttribute('cx', e.cx);
      el.setAttribute('cy', e.cy);
      el.setAttribute('rx', e.rx);
      el.setAttribute('ry', e.ry);
    }
    parts.name.setAttribute('y', geo.top);
  }

  // ---- Real-world demo models (models.js)

  const MODELS = window.STEPGRAPH_MODELS;
  const MODEL_LIFT = 0.3; // models sit a little below the vertex point, so their mass is centred on it
  const MODEL_SCALE = 0.95;  // model units per vertex radius
  const SCENERY_SCALE = 0.72; // scenery is sized to map cells, which do not grow with the vertices

  // The model for vertex `i` under a look, as { kind, ...options }, or null for a plain prism: the
  // demo's model for the source or target, then the vertex's own model (set with the "Name & model"
  // tool), then the look's model for its label, then the look's '*' model.
  function modelSpec(look, node, i, picture) {
    const byRole = i === picture.source ? look.source : i === picture.target ? look.target : null;
    const own = key => (Object.prototype.hasOwnProperty.call(look.nodes, key) ? look.nodes[key] : null);
    const raw = byRole || node.model || own(node.label) || own('*');
    const spec = typeof raw === 'string' ? { kind: raw } : raw;
    return spec && MODELS && MODELS.has(spec.kind) ? spec : null;
  }

  // Edges to or from a beacon (an added source or sink, not a real place) are drawn as plain links.
  function edgeStyle(look, a, b) {
    if ((a && a.kind === 'beacon') || (b && b.kind === 'beacon')) return 'link';
    return look.edges || 'link';
  }

  function setModel(parts, spec, unit) {
    const { kind, ...options } = spec;
    parts.model.setAttribute('transform', `translate(0,${MODEL_LIFT * unit})`);
    parts.modelHeight = MODELS.drawVertex(parts.model, kind, unit, options).height;
    // The ripple and the name follow the plate instead of the prism.
    parts.halo.setAttribute('cx', 0);
    parts.halo.setAttribute('cy', MODEL_LIFT * unit);
    parts.halo.setAttribute('rx', unit * 1.7);
    parts.halo.setAttribute('ry', unit * 0.95);
    parts.name.setAttribute('y', MODEL_LIFT * unit + unit * 0.75 + 11);
  }

  // Props behind the graph; one with { front: true } stands in front of it (the warehouse forklift).
  function drawScenery(items, unit) {
    scene.layers.scenery.textContent = '';
    for (const prop of scene.layers.actors.querySelectorAll('.prop')) prop.remove();
    scene.sceneryU = unit;
    // Drawn from the back to the front; data-prop keeps the prop's place in the list for editing.
    const order = items.map((item, index) => ({ item, index })).sort((a, b) => a.item[2] - b.item[2]);
    for (const { item: [kind, x, y, options = {}], index } of order) {
      if (!MODELS || !MODELS.has(kind)) continue;
      const layer = options.front ? scene.layers.actors : scene.layers.scenery;
      const g = svgEl('g', { class: 'prop', 'data-prop': index, transform: `translate(${x},${y + unit * 0.4})` }, layer);
      MODELS.draw(g, kind, unit, options);
    }
  }

  // ---- Things that keep moving in a demo: tokens along the edges that carry flow (max flow) and
  // the traveller that drives the route once A* has found it. One animation loop serves them all;
  // it is rebuilt from the picture on every render and stops when there is nothing to move, when
  // the scene is rebuilt, or when the simulator is not on screen.

  const ambient = { items: [], running: false, templates: new Map() };

  function stopAmbient() {
    ambient.items = [];
    ambient.templates.clear();
    if (scene.traveller) scene.traveller.remove();
    scene.traveller = null;
    scene.travellerRoute = null;
  }

  function actorTemplate(spec, unit) {
    const { kind, ...options } = typeof spec === 'string' ? { kind: spec } : spec;
    const key = JSON.stringify([kind, options, unit]);
    if (!ambient.templates.has(key)) {
      const g = document.createElementNS(SVGNS, 'g');
      if (MODELS && MODELS.has(kind)) MODELS.draw(g, kind, unit, options);
      ambient.templates.set(key, g);
    }
    return ambient.templates.get(key).cloneNode(true);
  }

  // The flow on an edge from its label: "f/c" on a directed edge, "f/c A→B" on an undirected one,
  // where A→B is the way the flow runs. `reverse`: it runs from the edge's v to its u.
  function flowOf(edge, nodes) {
    const match = /^(-?[\d.]+)\/([\d.]+)(?: (.+)→(.+))?$/.exec(edge.label || '');
    if (!match) return { flow: 0, reverse: false };
    const reverse = match[3] !== undefined && match[3] === nodes[edge.v].label && match[4] === nodes[edge.u].label;
    return { flow: Math.max(0, Number(match[1])), reverse };
  }

  function updateAmbient(picture) {
    const layers = scene.layers;
    const look = picture.look;
    const items = [];
    const unit = scene.geometry ? scene.geometry.r * MODEL_SCALE : 24;
    if (look && look.tokens && !reducedMotion.matches) {
      const flowing = picture.edges.map(e => flowOf(e, picture.nodes));
      const flows = flowing.map(f => f.flow);
      const most = Math.max(0, ...flows);
      scene.edges.forEach((parts, i) => {
        // Up to three tokens per edge, in proportion to its flow; a flow of 1 gets one token.
        const count = flows[i] > 0 ? clamp(Math.ceil(flows[i] / Math.max(1, most / 3)), 1, 3) : 0;
        parts.tokens = parts.tokens || [];
        while (parts.tokens.length > count) parts.tokens.pop().remove();
        while (parts.tokens.length < count) {
          const token = actorTemplate(look.tokens, unit * 0.5);
          token.setAttribute('class', 'token');
          layers.tokens.appendChild(token);
          parts.tokens.push(token);
        }
        parts.tokens.forEach((token, k) => items.push({ token, path: parts.line, length: parts.line.getTotalLength(), offset: k / count, reverse: flowing[i].reverse }));
      });
    } else {
      for (const parts of scene.edges) for (const token of parts.tokens || []) token.remove();
      for (const parts of scene.edges) parts.tokens = [];
    }

    const route = look && look.traveller ? travellerRoute(picture) : null;
    if (route) {
      if (!scene.traveller || scene.travellerFor !== look) {
        if (scene.traveller) scene.traveller.remove();
        scene.traveller = actorTemplate(look.traveller, unit * 0.7);
        scene.traveller.setAttribute('class', 'traveller');
        scene.travellerFor = look;
        layers.actors.appendChild(scene.traveller);
      }
      // Keep the drive going across re-renders; start it again only when the route changes.
      const routeKey = route.map(p => `${p.x},${p.y}`).join(' ');
      if (scene.travellerRoute !== routeKey) {
        scene.travellerRoute = routeKey;
        scene.travellerStarted = performance.now();
      }
      const traveller = { traveller: scene.traveller, points: route, started: scene.travellerStarted };
      if (route.length < 2 || reducedMotion.matches) placeActor(scene.traveller, route[route.length - 1], route[route.length - 2] || null);
      else items.push(traveller);
    } else if (scene.traveller) {
      scene.traveller.remove();
      scene.traveller = null;
      scene.travellerRoute = null;
    }

    ambient.items = items;
    if (items.length && !ambient.running) {
      ambient.running = true;
      requestAnimationFrame(tickAmbient);
    }
  }

  // The route as points from the source: the whole path once every edge of it is marked as the
  // path (or the whole tour when there is no target), otherwise just the source, where the
  // traveller waits while the algorithm searches.
  function travellerRoute(picture) {
    const { nodes, edges, source, target } = picture;
    if (source < 0 || !nodes[source]) return null;
    const next = new Map();
    for (const e of edges) {
      if (e.state !== 'path') continue;
      next.set(e.u, [...(next.get(e.u) || []), e.v]);
      if (!picture.directed) next.set(e.v, [...(next.get(e.v) || []), e.u]);
    }
    const order = [source];
    const seen = new Set(order);
    while (order[order.length - 1] !== target) {
      const last = order[order.length - 1];
      const step = (next.get(last) || []).find(v => !seen.has(v));
      if (step === undefined) {
        // No target (a travelling-salesman tour): drive the loop back to the start.
        if (target < 0 && order.length > 2 && (next.get(last) || []).includes(source)) order.push(source);
        break;
      }
      seen.add(step);
      order.push(step);
    }
    const done = target >= 0 ? order[order.length - 1] === target : order.length > 2 && order[order.length - 1] === source;
    if (!done) return [nodes[source]];
    return order.map(i => nodes[i]);
  }

  function placeActor(el, point, from) {
    const facing = from && point.x < from.x ? -1 : 1;
    el.setAttribute('transform', `translate(${point.x.toFixed(1)},${(point.y + 4).toFixed(1)}) scale(${facing},1)`);
  }

  const TOKEN_SPEED = 46;     // canvas units per second
  const TRAVELLER_SPEED = 120;
  function tickAmbient(now) {
    const items = ambient.items;
    if (!items.length || $('simulatorView').hidden || !svg.isConnected) {
      ambient.running = false;
      return;
    }
    for (const item of items) {
      if (item.token) {
        if (!item.token.isConnected) continue;
        const length = item.length;
        if (!length) continue;
        const run = ((now / 1000) * TOKEN_SPEED / length + item.offset) % 1;
        const at = item.reverse ? 1 - run : run;
        const point = item.path.getPointAtLength(at * length);
        const ahead = item.path.getPointAtLength(clamp(at * length + (item.reverse ? -2 : 2), 0, length));
        placeActor(item.token, point, { x: point.x - (ahead.x - point.x), y: point.y });
        // Fade out at both ends and while passing the capacity label in the middle.
        const gap = Math.min(at, 1 - at, Math.abs(at - 0.5) - 0.06);
        item.token.style.opacity = clamp(gap / 0.06, 0, 1).toFixed(2);
      } else if (item.traveller && item.traveller.isConnected) {
        const points = item.points;
        if (!item.lengths) {
          item.lengths = points.slice(1).map((p, k) => distance(points[k], p));
          item.total = item.lengths.reduce((a, b) => a + b, 0);
        }
        const travel = item.total / TRAVELLER_SPEED * 1000, rest = 900;
        let along = ((now - item.started) % (travel + rest)) / travel;
        along = Math.min(1, along) * item.total;
        let k = 0;
        while (k < item.lengths.length - 1 && along > item.lengths[k]) along -= item.lengths[k++];
        const a = points[k], b = points[k + 1], t = item.lengths[k] ? Math.min(1, along / item.lengths[k]) : 1;
        placeActor(item.traveller, { x: a.x + (b.x - a.x) * t, y: a.y + (b.y - a.y) * t }, a);
      }
    }
    requestAnimationFrame(tickAmbient);
  }

  // How long one step's motion lasts: most of the time between steps, within limits.
  const motionTime = () => clamp(Number($('speed').value) * 0.55, 180, 650);

  // Edge states that mean "the algorithm just used this edge", and the colour of their pulse.
  const PULSE_COLOUR = {
    considering: 'current', tree: 'visited', path: 'path', pathreverse: 'path', flow: 'flow', saturated: 'saturated',
    cycle: 'cycle', back: 'cycle', path0: 'p0', path1: 'p1', path2: 'p2', path3: 'p3', path4: 'p4', path5: 'p5',
  };
  const DRAW_ON = new Set(['tree', 'path', 'cycle', 'flow', 'saturated', 'path0', 'path1', 'path2', 'path3', 'path4', 'path5']);
  const POP = new Set(['current', 'path', 'cycle', 'frontier', 'cutside', 'path0', 'path1', 'path2', 'path3', 'path4', 'path5']);
  const PROGRESS = { idle: 0, frontier: 1, current: 3, visited: 2, path: 2, cycle: 2, cutside: 1 };

  function animateGraph(before, after) {
    const time = motionTime();
    after.edges.forEach((e, i) => {
      const was = before.edges[i];
      if (!was) return;
      const parts = scene.edges[i];
      if (was.state !== e.state && PULSE_COLOUR[e.state]) {
        // Which way the pulse runs: along the edge, unless it is walked backwards or, on an
        // undirected edge, the far end is the one the algorithm is working from.
        const rank = v => PROGRESS[after.nodes[v].state] ?? 2;
        let reverse = e.state === 'pathreverse';
        if (!after.directed) reverse = rank(e.v) > rank(e.u);
        pulse(parts.line, reverse, PULSE_COLOUR[e.state], time);
        if (DRAW_ON.has(e.state)) drawOn(parts.line, reverse, time);
      }
      if (was.label !== e.label && e.label) pop(parts.pill, 1.25, time);
    });
    after.nodes.forEach((n, i) => {
      const was = before.nodes[i];
      if (!was) return;
      const parts = scene.nodes[i];
      if (was.state !== n.state) {
        if (POP.has(n.state)) pop(parts.shape, 1.16, time);
        if (n.state === 'current') ripple(parts.halo, time);
      }
      if (was.sub !== n.sub && n.sub) {
        pop(parts.sub, 1.3, time);
        countUp(parts.sub.lastChild, was.sub, n.sub, time);
      }
    });
  }

  // A glowing dot that travels along `path`.
  function pulse(path, reverse, colour, time) {
    const length = path.getTotalLength();
    if (!length) return;
    const dot = svgEl('circle', { class: 'pulse', r: 5.5 }, scene.layers.pulses);
    dot.style.setProperty('--pulse', `var(--${colour})`);
    const started = performance.now();
    const frame = now => {
      const t = Math.min(1, (now - started) / time);
      const eased = 1 - Math.pow(1 - t, 3);
      const point = path.getPointAtLength(length * (reverse ? 1 - eased : eased));
      dot.setAttribute('cx', point.x);
      dot.setAttribute('cy', point.y);
      dot.setAttribute('opacity', t < 0.85 ? 1 : (1 - t) / 0.15);
      if (t < 1 && dot.isConnected) requestAnimationFrame(frame);
      else dot.remove();
    };
    requestAnimationFrame(frame);
  }

  // The edge's new colour grows along it from the end the pulse leaves.
  function drawOn(path, reverse, time) {
    const length = path.getTotalLength();
    path.animate([
      { strokeDasharray: `${length} ${length}`, strokeDashoffset: reverse ? -length : length },
      { strokeDasharray: `${length} ${length}`, strokeDashoffset: 0 },
    ], { duration: time, easing: 'cubic-bezier(.2,.7,.2,1)' });
  }

  function pop(element, scale, time) {
    element.animate([
      { transform: 'scale(1)' },
      { transform: `scale(${scale})`, offset: 0.4 },
      { transform: 'scale(1)' },
    ], { duration: Math.max(260, time * 0.8), easing: 'cubic-bezier(.3,1.4,.5,1)' });
  }

  function ripple(halo, time) {
    halo.animate([
      { opacity: 0.8, transform: 'scale(0.7)' },
      { opacity: 0, transform: 'scale(1.8)' },
    ], { duration: Math.max(420, time * 1.2), easing: 'ease-out' });
  }

  // Count the last number in a label up (or down) to its new value, keeping the text around it:
  // "d=∞" → "d=7", "d=4" → "d=7", "2+5.4=7.4" → "3+4.4=7.4". A run stops as soon as anything else
  // writes the label (the next step, a step back, a jump), so it never overwrites a newer value.
  const lastNumber = text => /(-?\d+(?:\.\d+)?)(?!.*\d)/.exec(text || '');
  let countRuns = 0;
  function countUp(text, from, to, time) {
    const target = lastNumber(to);
    if (!target) return;
    const source = lastNumber(from);
    const end = Number(target[1]);
    const start = source ? Number(source[1]) : 0;
    if (start === end) return;
    const before = to.slice(0, target.index), after = to.slice(target.index + target[1].length);
    const decimals = (target[1].split('.')[1] || '').length;
    const run = String(++countRuns);
    text.dataset.count = run;
    let written = before + start.toFixed(decimals) + after; // start from the old value, no flash of the new one
    text.textContent = written;
    const began = performance.now();
    const frame = now => {
      if (!text.isConnected || text.dataset.count !== run || text.textContent !== written) return;
      const t = Math.min(1, (now - began) / time);
      const value = start + (end - start) * (1 - Math.pow(1 - t, 3));
      written = t < 1 ? before + value.toFixed(decimals) + after : to;
      text.textContent = written;
      if (t < 1) requestAnimationFrame(frame);
    };
    requestAnimationFrame(frame);
  }

  // ---- Board scene (N-queens)

  function buildBoard(picture) {
    svg.textContent = '';
    const n = Math.round(Math.sqrt(picture.nodes.length));
    const size = Math.floor((HEIGHT - 60) / n);
    const left = (WIDTH - size * n) / 2;
    const top = (HEIGHT - size * n) / 2 - 8;
    const layer = svgEl('g', { class: 'board' }, svg);
    scene.layers = { board: layer };
    scene.squares = picture.nodes.map(node => {
      const x = left + node.x * size, y = top + node.y * size;
      const g = svgEl('g', {}, layer);
      const title = svgEl('title', {}, g);
      svgEl('rect', { x, y, width: size, height: size, rx: Math.min(6, size * 0.08) }, g);
      const piece = svgEl('g', { class: 'piece' }, g);
      const text = svgEl('text', { x: x + size / 2, y: y + size / 2 + size * 0.02, 'font-size': Math.round(size * 0.62) }, piece);
      return { g, title, piece, text, shade: (node.x + node.y) % 2 ? 'dark' : 'light' };
    });
    for (let c = 0; c < n; c++) svgEl('text', { class: 'coord', x: left + (c + 0.5) * size, y: top + n * size + 16 }, layer).textContent = String.fromCharCode(97 + c);
    for (let r = 0; r < n; r++) svgEl('text', { class: 'coord', x: left - 14, y: top + (r + 0.5) * size }, layer).textContent = String(n - r);
    svgEl('rect', { class: 'frame', x: left, y: top, width: size * n, height: size * n, rx: 6 }, layer);
  }

  function updateBoard(picture) {
    picture.nodes.forEach((node, i) => {
      const square = scene.squares[i];
      square.g.setAttribute('class', `square ${square.shade} n-${node.state}`);
      square.title.textContent = node.label;
      if (square.text.textContent !== (node.sub || '')) square.text.textContent = node.sub || '';
    });
  }

  function animateBoard(before, after) {
    const time = motionTime();
    after.nodes.forEach((node, i) => {
      const was = before.nodes[i];
      if (!was) return;
      const piece = scene.squares[i].piece;
      if (!was.sub && node.sub) {
        // A queen drops onto the square.
        piece.animate([
          { transform: 'translateY(-40px) scale(0.8)', opacity: 0 },
          { transform: 'translateY(4px) scale(1.04)', opacity: 1, offset: 0.7 },
          { transform: 'none', opacity: 1 },
        ], { duration: Math.max(280, time), easing: 'cubic-bezier(.3,.9,.4,1)' });
      } else if (was.state !== node.state && node.state === 'cycle' && node.sub) {
        // A queen in conflict shakes.
        piece.animate([
          { transform: 'translateX(0)' }, { transform: 'translateX(-4px)' }, { transform: 'translateX(4px)' },
          { transform: 'translateX(-3px)' }, { transform: 'translateX(0)' },
        ], { duration: Math.max(260, time * 0.8) });
      }
    });
  }

  // ---- Strip scene (ciphers): rows of character cells, row headings at column -1

  const STRIP_COLUMNS = 20; // matches `columns` in core/src/algorithms/Ciphers.cpp

  function buildStrip(picture) {
    svg.textContent = '';
    const cells = picture.nodes.filter(n => n.x >= 0);
    const columns = Math.max(1, ...cells.map(n => n.x + 1));
    const rows = Math.max(1, ...picture.nodes.map(n => n.y + 1));
    const headWidth = 76;
    const size = Math.min(44, Math.floor((WIDTH - headWidth - 40) / columns), Math.floor((HEIGHT - 40) / rows));
    const left = (WIDTH - headWidth - size * columns) / 2 + headWidth;
    const top = (HEIGHT - size * rows) / 2;
    const layer = svgEl('g', { class: 'strip' }, svg);
    scene.layers = { strip: layer };
    scene.squares = picture.nodes.map(node => {
      if (node.x < 0) {
        const head = svgEl('text', { class: 'rowHead', x: left - 12, y: top + (node.y + 0.5) * size }, layer);
        head.textContent = node.sub || node.label;
        return { head };
      }
      const x = left + node.x * size + 2, y = top + node.y * size + 2, inner = size - 4;
      const g = svgEl('g', {}, layer);
      const title = svgEl('title', {}, g);
      svgEl('rect', { x, y, width: inner, height: inner, rx: Math.min(6, inner * 0.16) }, g);
      const piece = svgEl('g', { class: 'piece' }, g);
      const text = svgEl('text', { x: x + inner / 2, y: y + inner / 2 + 1, 'font-size': Math.round(inner * 0.5) }, piece);
      return { g, title, piece, text };
    });
  }

  function updateStrip(picture) {
    picture.nodes.forEach((node, i) => {
      const cell = scene.squares[i];
      if (!cell || cell.head) {
        const heading = node.sub || node.label;
        if (cell && cell.head.textContent !== heading) cell.head.textContent = heading;
        return;
      }
      cell.g.setAttribute('class', `cell n-${node.state}${node.sub ? '' : ' empty'}`);
      cell.title.textContent = node.sub ? `${node.sub}` : '';
      if (cell.text.textContent !== (node.sub || '')) cell.text.textContent = node.sub || '';
    });
  }

  function animateStrip(before, after) {
    const time = motionTime();
    after.nodes.forEach((node, i) => {
      const was = before.nodes[i];
      const cell = scene.squares[i];
      if (!was || !cell || cell.head || !node.sub || was.sub === node.sub) return;
      // A character appears or changes: it pops into its cell.
      cell.piece.animate([
        { transform: 'translateY(-10px) scale(0.6)', opacity: 0 },
        { transform: 'translateY(1px) scale(1.08)', opacity: 1, offset: 0.7 },
        { transform: 'none', opacity: 1 },
      ], { duration: Math.max(240, time * 0.8), easing: 'cubic-bezier(.3,.9,.4,1)' });
    });
  }

  // ---- Numbers scene (RSA): one row per named value, its equation or value beside the name

  const NUMBER_ROWS = ['p', 'q', 'n', 'φ(n)', 'e', 'd', 'm', 'c', 'decrypted']; // as in core/src/algorithms/Rsa.cpp
  // Words beside a row, so its state is never shown by colour alone.
  const NUMBER_TAGS = { frontier: t('used here'), current: t('working'), path: t('result'), cycle: t('leak') };

  // Set the font size so `value` fits in `room`: from the letter count for the usual monospace
  // text, then from the drawn width, since Chinese letters and emoji are wider.
  function fitText(element, value, room, least, most) {
    const size = Math.max(least, Math.min(most, Math.floor(room / (0.62 * Math.max(1, Array.from(value).length)))));
    element.setAttribute('font-size', size);
    const width = element.getComputedTextLength(); // 0 while the canvas is hidden
    if (width > room) element.setAttribute('font-size', Math.max(6, Math.floor(size * room / width * 10) / 10));
  }

  function buildNumbers(picture) {
    svg.textContent = '';
    const rows = Math.max(1, ...picture.nodes.map(n => n.y + 1));
    const height = Math.min(52, Math.floor((HEIGHT - 32) / rows));
    const left = 28, nameWidth = 128, width = WIDTH - left * 2;
    const top = (HEIGHT - height * rows) / 2;
    const layer = svgEl('g', { class: 'numbers' }, svg);
    scene.layers = { numbers: layer };
    scene.squares = picture.nodes.map(node => {
      const y = top + node.y * height;
      const g = svgEl('g', {}, layer);
      const title = svgEl('title', {}, g);
      svgEl('rect', { x: left, y: y + 3, width, height: height - 6, rx: 8 }, g);
      svgEl('text', { class: 'rowName', x: left + 16, y: y + height / 2 }, g).textContent = node.label;
      const piece = svgEl('g', { class: 'piece' }, g);
      const text = svgEl('text', { class: 'rowValue', x: left + nameWidth, y: y + height / 2 }, piece);
      const tag = svgEl('text', { class: 'rowTag', x: left + width - 14, y: y + height / 2 }, g);
      return { g, title, piece, text, tag, size: Math.round(Math.min(24, height * 0.46)), room: width - nameWidth - 90 };
    });
  }

  function updateNumbers(picture) {
    picture.nodes.forEach((node, i) => {
      const row = scene.squares[i];
      if (!row) return;
      const value = node.sub || '';
      row.g.setAttribute('class', `cell n-${node.state}`);
      row.title.textContent = `${node.label}: ${value}`;
      if (row.text.textContent !== value) {
        row.text.textContent = value;
        // Long values (a word's codes, a big equation) shrink to fit the row.
        fitText(row.text, value, row.room, 10, row.size);
      }
      row.tag.textContent = NUMBER_TAGS[node.state] || '';
    });
  }

  function animateNumbers(before, after) {
    const time = motionTime();
    after.nodes.forEach((node, i) => {
      const was = before.nodes[i];
      const row = scene.squares[i];
      if (!was || !row || was.sub === node.sub) return;
      row.piece.animate([
        { transform: 'translateX(-12px)', opacity: 0 },
        { transform: 'none', opacity: 1 },
      ], { duration: Math.max(220, time * 0.7), easing: 'cubic-bezier(.3,.9,.4,1)' });
    });
  }

  // ---- Pipeline scene (Diffie-Hellman, digital signatures): people and the channel between them as columns of cells;
  // messages travel along the edges. Row 0 holds the column headings.

  const PIPELINE_ROWS = 5; // the fewest rows under the headings, as in core/src/algorithms/DiffieHellman.cpp
  const PIPELINE_TAGS = { ...NUMBER_TAGS, path: t('key'), cycle: t('Eve') };
  const SIGNATURE_TAGS = { ...PIPELINE_TAGS, path: t('match'), cutside: t('no match') };

  function buildPipeline(picture) {
    svg.textContent = '';
    const columns = Math.max(1, ...picture.nodes.map(n => n.x + 1));
    const rows = Math.max(PIPELINE_ROWS, ...picture.nodes.map(n => n.y));
    const gap = 46, side = 14, headHeight = 40;
    const width = (WIDTH - side * 2 - gap * (columns - 1)) / columns;
    const pitch = Math.min(94, (HEIGHT - headHeight - 14) / rows);
    const height = pitch - 14;
    const box = node => ({ x: side + node.x * (width + gap), y: headHeight + (node.y - 1) * pitch + 7 });
    const layer = svgEl('g', { class: 'pipeline' }, svg);
    const lanes = svgEl('g', { class: 'lanes' }, layer);
    const wires = svgEl('g', {}, layer);
    const cells = svgEl('g', {}, layer);
    scene.layers = { pipeline: layer, messages: svgEl('g', {}, layer) };
    scene.squares = picture.nodes.map(node => {
      const { x, y } = box(node);
      if (node.y === 0) {
        svgEl('rect', { class: 'lane', x: x - 7, y: 4, width: width + 14, height: HEIGHT - 8, rx: 10 }, lanes);
        const head = svgEl('text', { class: 'laneHead', x: x + width / 2, y: headHeight / 2 + 6 }, lanes);
        head.textContent = node.label;
        return { head };
      }
      const g = svgEl('g', {}, cells);
      const title = svgEl('title', {}, g);
      svgEl('rect', { x, y, width, height, rx: 8 }, g);
      svgEl('text', { class: 'cellName', x: x + 12, y: y + 17 }, g).textContent = node.label;
      const tag = svgEl('text', { class: 'cellTag', x: x + width - 12, y: y + 17 }, g);
      const piece = svgEl('g', { class: 'piece' }, g);
      const text = svgEl('text', { class: 'cellValue', x: x + width / 2, y: y + height * 0.66 }, piece);
      return { g, title, tag, piece, text, room: width - 20, cx: x + width / 2, cy: y + height / 2, left: x, right: x + width };
    });
    scene.wires = picture.edges.map(edge => {
      const from = scene.squares[edge.u], to = scene.squares[edge.v];
      const sign = to.cx > from.cx ? 1 : -1;
      const start = sign > 0 ? from.right : from.left, end = sign > 0 ? to.left : to.right;
      const g = svgEl('g', {}, wires);
      svgEl('path', { class: 'line', d: `M${start + 4 * sign},${from.cy} L${end - 12 * sign},${to.cy}` }, g);
      svgEl('path', { class: 'head', d: `M${end - 3 * sign},${to.cy} l${-11 * sign},-7 l0,14 Z` }, g);
      return { g, from, to };
    });
  }

  function updatePipeline(picture) {
    const tags = state.algo.id === 'signatures' ? SIGNATURE_TAGS : PIPELINE_TAGS;
    scene.layers.messages.textContent = ''; // a message still on its way belongs to the step before
    picture.nodes.forEach((node, i) => {
      const cell = scene.squares[i];
      if (!cell || !cell.g) return;
      const value = node.sub || '';
      cell.g.setAttribute('class', `cell n-${node.state}${value ? '' : ' empty'}`);
      cell.title.textContent = `${node.label}: ${value}`;
      if (cell.text.textContent !== value) {
        cell.text.textContent = value;
        fitText(cell.text, value, cell.room, 11, 25);
      }
      cell.tag.textContent = tags[node.state] || '';
    });
    picture.edges.forEach((edge, i) => { if (scene.wires[i]) scene.wires[i].g.setAttribute('class', `edge e-${edge.state}`); });
  }

  function animatePipeline(before, after) {
    const time = Math.max(260, motionTime());
    const arriving = new Set();
    after.edges.forEach((edge, i) => {
      const was = before.edges[i], wire = scene.wires[i];
      if (!was || !wire || edge.state !== 'considering' || was.state === 'considering') return;
      arriving.add(edge.v);
      const message = svgEl('g', { class: 'message' }, scene.layers.messages);
      const width = Math.max(60, edge.label.length * 11 + 22);
      svgEl('rect', { x: -width / 2, y: -17, width, height: 34, rx: 17 }, message);
      svgEl('text', { x: 0, y: 1 }, message).textContent = edge.label;
      message.animate([
        { transform: `translate(${wire.from.cx}px, ${wire.from.cy}px)` },
        { transform: `translate(${wire.to.cx}px, ${wire.to.cy}px)` },
      ], { duration: time, easing: 'cubic-bezier(.4,.1,.3,1)', fill: 'both' }).onfinish = () => message.remove();
    });
    after.nodes.forEach((node, i) => {
      const was = before.nodes[i], cell = scene.squares[i];
      if (!was || !cell || !cell.piece || was.sub === node.sub || !node.sub) return;
      // A value that arrives with a message appears when the message does.
      cell.piece.animate([{ opacity: 0, transform: 'scale(.8)' }, { opacity: 1, transform: 'none' }],
        { duration: 220, delay: arriving.has(i) ? time * 0.8 : 0, fill: 'backwards', easing: 'ease-out' });
    });
  }

  // ---- Grids scene (AES): three 4 x 4 grids of bytes side by side, and one cell per round.
  // As in core/src/algorithms/Aes.cpp: grid g has its bytes at x = 5g to 5g + 3, y = 0 to 3 and its
  // title at y = -1; x = 4 and 9 hold the sign between two grids; y = 5 is the row of rounds.

  // The 16 bytes of a block as typed (32 hex digits, or 16 bytes of text) in hex, or null.
  function blockBytes(text) {
    const digits = String(text || '').replace(/ /g, '');
    if (/^[0-9a-f]{32}$/i.test(digits)) return digits.toLowerCase().match(/../g);
    const bytes = [...new TextEncoder().encode(text || '')];
    return bytes.length === 16 ? bytes.map(b => b.toString(16).padStart(2, '0')) : null;
  }

  function buildGrids(picture) {
    svg.textContent = '';
    const size = 66, gap = 40, left = (WIDTH - size * 12 - gap * 2) / 2, top = 92;
    const layer = svgEl('g', { class: 'grids' }, svg);
    scene.layers = { grids: layer };
    const roundTop = top + size * 4 + 64, pitch = (WIDTH - left * 2) / 11;
    svgEl('text', { class: 'gridTitle', x: left, y: roundTop - 18 }, layer).textContent = t('Rounds');
    scene.squares = picture.nodes.map(node => {
      const gridLeft = left + Math.floor(node.x / 5) * (size * 4 + gap);
      if (node.y < 0) return { head: svgEl('text', { class: 'gridTitle', x: gridLeft, y: top - 22 }, layer) };
      if (node.y < 4 && node.x % 5 === 4) {
        return { head: svgEl('text', { class: 'gridSign', x: gridLeft + size * 4 + gap / 2, y: top + size * 2 }, layer) };
      }
      const round = node.y === 5;
      const width = round ? pitch - 8 : size - 4, height = round ? 44 : size - 4;
      const x = round ? left + node.x * pitch + 4 : gridLeft + (node.x % 5) * size + 2;
      const y = round ? roundTop : top + node.y * size + 2;
      const g = svgEl('g', {}, layer);
      const title = svgEl('title', {}, g);
      svgEl('rect', { x, y, width, height, rx: 7 }, g);
      const piece = svgEl('g', { class: 'piece' }, g);
      const text = svgEl('text', { x: x + width / 2, y: y + height / 2 + 1, 'font-size': round ? 20 : 28 }, piece);
      return { g, title, piece, text, x, y };
    });
  }

  function updateGrids(picture) {
    picture.nodes.forEach((node, i) => {
      const cell = scene.squares[i];
      if (!cell) return;
      const value = node.sub || '';
      if (cell.head) { cell.head.textContent = value; return; }
      cell.g.setAttribute('class', `cell n-${node.state}${value ? '' : ' empty'}`);
      cell.title.textContent = node.label || value;
      cell.text.textContent = value;
    });
  }

  function animateGrids(before, after) {
    const time = motionTime();
    const sliding = new Set();
    // ShiftRows: each byte slides to its new place from where it sits in its own row.
    after.edges.forEach((edge, i) => {
      if (edge.state !== 'considering' || (before.edges[i] && before.edges[i].state === 'considering')) return;
      const from = scene.squares[edge.u], to = scene.squares[edge.v];
      sliding.add(edge.v);
      to.piece.animate([{ transform: `translate(${from.x - to.x}px, ${from.y - to.y}px)` }, { transform: 'none' }],
        { duration: Math.max(300, time), easing: 'cubic-bezier(.4,.1,.3,1)' });
    });
    after.nodes.forEach((node, i) => {
      const was = before.nodes[i], cell = scene.squares[i];
      if (!was || !cell || !cell.piece || sliding.has(i) || was.sub === node.sub || !node.sub || node.x < 10 || node.y > 3) return;
      // The result fills in column by column.
      cell.piece.animate([{ opacity: 0, transform: 'scale(.6)' }, { opacity: 1, transform: 'none' }],
        { duration: 220, delay: (node.x - 10) * Math.min(90, time / 6), fill: 'backwards', easing: 'ease-out' });
    });
  }

  // What the first step of a run with the current options looks like, for algorithms whose data
  // comes from the core. Null when the options cannot be run yet. The last one is kept.
  let previewCache = { request: '', picture: null };
  function corePreview() {
    const request = buildRequest();
    if (previewCache.request !== request) {
      const trace = runCore(request);
      previewCache = { request, picture: trace.error ? null : { ...tracePicture(trace, 0), key: 'core-preview-' + request } };
    }
    return previewCache.picture;
  }

  // ---- Plot scene (k-means): axes with points, moving markers, lines and curves. The vertex
  // names and labels are described in core/src/algorithms/Plot.h.

  const PLOT = { left: 52, right: 14, top: 14, bottom: 40 };
  const plotKind = node => { const cut = node.label.indexOf('|'); return [node.label.slice(0, cut), node.label.slice(cut + 1)]; };
  const plotNumbers = text => text.split(/[ ,]+/).filter(Boolean).map(Number);

  // The points typed so far, on the axes of the k-means plot, when they cannot be run yet.
  function plotPreview() {
    const points = String(state.options.points || '').split(',').map(plotNumbers).filter(p => p.length === 2 && p.every(Number.isFinite));
    return {
      key: 'plot-preview-' + points.join(';'), editable: false, layout: 'plot', edges: [], source: -1, target: -1,
      nodes: [{ label: 'axes|', x: 0, y: 0, state: 'idle', sub: '0,90,0,50|x|y' }, ...points.map(([x, y]) => ({ label: 'point|', x, y, state: 'idle', sub: '' }))],
    };
  }

  function buildPlot(picture) {
    svg.textContent = '';
    const [range, xName = '', yName = ''] = picture.nodes[0].sub.split('|');
    const [x0, x1, y0, y1] = plotNumbers(range);
    const px = x => PLOT.left + (x - x0) / (x1 - x0) * (WIDTH - PLOT.left - PLOT.right);
    const py = y => HEIGHT - PLOT.bottom - (y - y0) / (y1 - y0) * (HEIGHT - PLOT.top - PLOT.bottom);
    const layer = svgEl('g', { class: 'plot' }, svg);
    scene.layers = { plot: layer };
    scene.plot = { px, py, x0, x1, y0, y1 };
    const axes = svgEl('g', { class: 'axes' }, layer);
    const step = span => { const rough = span / 6, power = 10 ** Math.floor(Math.log10(rough)); return [1, 2, 5, 10].map(m => m * power).find(s => s >= rough); };
    const tick = v => String(Math.round(v * 1000) / 1000);
    for (let s = step(x1 - x0), v = Math.ceil(x0 / s) * s; v <= x1 + 1e-9; v += s) {
      svgEl('line', { x1: px(v), x2: px(v), y1: py(y0), y2: py(y1) }, axes);
      svgEl('text', { x: px(v), y: py(y0) + 16, 'text-anchor': 'middle' }, axes).textContent = tick(v);
    }
    for (let s = step(y1 - y0), v = Math.ceil(y0 / s) * s; v <= y1 + 1e-9; v += s) {
      svgEl('line', { x1: px(x0), x2: px(x1), y1: py(v), y2: py(v) }, axes);
      svgEl('text', { x: px(x0) - 8, y: py(v), 'text-anchor': 'end', 'dominant-baseline': 'central' }, axes).textContent = tick(v);
    }
    svgEl('text', { class: 'axisName', x: px((x0 + x1) / 2), y: py(y0) + 33, 'text-anchor': 'middle' }, axes).textContent = xName;
    svgEl('text', { class: 'axisName', x: px(x0) + 6, y: py(y1) + 8, 'dominant-baseline': 'central' }, axes).textContent = yName;
    // Nothing may be drawn outside the axes.
    const clip = svgEl('clipPath', { id: 'plotClip' }, layer);
    svgEl('rect', { x: px(x0), y: py(y1), width: px(x1) - px(x0), height: py(y0) - py(y1) }, clip);
    const clipped = svgEl('g', { 'clip-path': 'url(#plotClip)' }, layer), front = svgEl('g', {}, layer);
    scene.squares = picture.nodes.map(node => {
      const [kind, name] = plotKind(node);
      if (kind === 'axes') return null;
      // A curve whose name says how it grows, such as O(n), carries that name at its end.
      if (kind === 'line' || kind === 'curve') return { kind, name, g: svgEl('path', {}, clipped), tag: name.startsWith('O(') ? svgEl('text', {}, front) : null };
      const g = svgEl('g', {}, front);
      const title = svgEl('title', {}, g);
      if (kind === 'marker') {
        svgEl('path', { d: 'M0,-17 L17,0 L0,17 L-17,0 Z' }, g);
        svgEl('text', { y: 1 }, g).textContent = name;
        title.textContent = name;
        return { kind, name, g };
      }
      g.setAttribute('transform', `translate(${px(node.x)}, ${py(node.y)})`);
      svgEl('circle', { r: 10 }, g);
      title.textContent = `${node.x}, ${node.y}`;
      return { kind, name, g, text: svgEl('text', { y: 1, class: name ? 'sign' : '' }, g) };
    });
  }

  function updatePlot(picture) {
    const { px, py } = scene.plot;
    picture.nodes.forEach((node, i) => {
      const part = scene.squares[i];
      if (!part) return;
      part.g.setAttribute('class', `plot-${part.kind} n-${node.state}${part.kind !== 'point' && !node.sub ? ' off' : ''}`);
      if (part.kind === 'point') {
        // The cluster's number (or the point's own sign), so colour is never the only clue.
        const cluster = /^path(\d)$/.exec(node.state);
        part.text.textContent = part.name.replace('-', '−') || (cluster ? Number(cluster[1]) + 1 : '');
      } else if (node.sub) {
        const n = plotNumbers(node.sub);
        if (part.kind === 'marker') part.g.setAttribute('transform', `translate(${px(n[0])}, ${py(n[1])})`);
        else part.g.setAttribute('d', 'M' + n.reduce((all, v, k) => all + (k % 2 ? ',' + py(v) : (k ? ' L' : '') + px(v)), ''));
        if (part.tag) {
          let end = 0;
          for (let k = 0; k < n.length; k += 2) if (n[k + 1] <= scene.plot.y1) end = k;
          part.tag.setAttribute('x', px(n[end]) - 6);
          part.tag.setAttribute('y', Math.max(py(scene.plot.y1) + 16, py(n[end + 1]) - 11));
        }
      }
      if (part.tag) {
        part.tag.setAttribute('class', `curveName n-${node.state}${node.sub ? '' : ' off'}`);
        part.tag.textContent = part.name;
      }
    });
  }

  function animatePlot(before, after) {
    const { px, py } = scene.plot;
    const time = Math.max(250, motionTime());
    after.nodes.forEach((node, i) => {
      const was = before.nodes[i], part = scene.squares[i];
      if (!was || !part || part.kind !== 'marker' || !node.sub || was.sub === node.sub) return;
      const at = text => { const [x, y] = plotNumbers(text); return `translate(${px(x)}px, ${py(y)}px)`; };
      part.g.animate(was.sub ? [{ transform: at(was.sub) }, { transform: at(node.sub) }]
        : [{ transform: at(node.sub) + ' scale(2)', opacity: 0 }, { transform: at(node.sub), opacity: 1 }], { duration: time, easing: 'cubic-bezier(.4,.1,.3,1)' });
    });
  }

  // Clicking the plot before a run adds a point of your own; clicking a point removes it.
  svg.addEventListener('click', event => {
    if (state.trace || !state.algo || state.algo.id !== 'kmeans' || EMBED || !scene.plot) return;
    const point = toCanvas(event), { px, py, x0, x1, y0, y1 } = scene.plot;
    const x = x0 + (point.x - px(x0)) / (px(x1) - px(x0)) * (x1 - x0), y = y0 + (point.y - py(y0)) / (py(y1) - py(y0)) * (y1 - y0);
    if (x < x0 || x > x1 || y < y0 || y > y1) return;
    // The points on screen, whichever data set they come from, become your own.
    const points = scene.picture.nodes.filter(n => n.label.startsWith('point|')).map(n => [n.x, n.y]);
    const near = points.findIndex(p => Math.hypot(px(p[0]) - point.x, py(p[1]) - point.y) < 13);
    if (near >= 0) points.splice(near, 1);
    else if (points.length < 40) points.push([Math.round(x * 10) / 10, Math.round(y * 10) / 10]);
    state.options.data = 'custom';
    state.options.points = points.map(p => p.join(' ')).join(', ');
    showError('');
    renderAll();
  });

  // ---- Tree scene (Merkle tree): boxes joined by lines, each centred at its x, y on the canvas.
  // A label is the box's text; anything after a line break in it is shown only in the tooltip.

  const TREE_TAGS = {
    merkle: { path: t('proof'), cycle: t('changed'), current: t('working') },
    minimax: { cutside: t('skipped') },
    dtree: { current: t('working'), path: t('new example') },
  };

  // Boxes without a value and idle lines stay hidden here, and lines get an arrowhead here.
  const treeGrows = algo => algo.id === 'dtree' || algo.track === 'foundations';
  const TREE_ARROWS = new Set(['algorithm-basics', 'arrays', 'hash-table', 'recursion']);

  // What to show before a run.
  function treePreview() {
    const box = (label, x, y, sub) => ({ label, x, y, state: 'idle', sub });
    const nodes = [];
    if (state.algo.id === 'merkle') {
      const items = String(state.options.message || '').split(',').slice(0, 8).map(item => item.trim());
      items.forEach((item, i) => nodes.push(box(`Item ${i + 1}`, 10 + 880 / items.length * (i + 0.5), 476, item)));
    }
    if (state.algo.id === 'minimax') {
      typedBoard().forEach((mark, i) => nodes.push(box('#' + (i + 1), 34 + (i % 3) * 42, 32 + Math.floor(i / 3) * 42, mark === '.' ? '' : mark)));
    }
    return { key: `tree-preview-${state.algo.id}-${nodes.length}`, editable: false, layout: 'tree', nodes, edges: [], source: -1, target: -1 };
  }

  // The nine squares of the tic-tac-toe board as typed; anything unreadable is a free square.
  function typedBoard() {
    const marks = [...String(state.options.board || '').replace(/[ /]/g, '').toUpperCase()].map(c => (c === '0' ? 'O' : 'XO'.includes(c) ? c : '.'));
    return Array.from({ length: 9 }, (_, i) => marks[i] || '.');
  }

  // Clicking a square of the board before a run changes it: free, X, O, and free again.
  svg.addEventListener('click', event => {
    const square = event.target.closest && event.target.closest('[data-square]');
    if (state.trace || !square || !state.algo || state.algo.id !== 'minimax' || EMBED) return;
    const marks = scene.picture.nodes.filter(n => n.label.startsWith('#')).map(n => n.sub || '.');
    const at = Number(square.dataset.square) - 1;
    marks[at] = { '.': 'X', X: 'O', O: '.' }[marks[at]];
    const count = mark => marks.filter(m => m === mark).length;
    state.options.data = 'custom';
    state.options.board = [0, 3, 6].map(r => marks.slice(r, r + 3).join('')).join(' ');
    // Whoever has fewer marks moves next; with equal marks the choice stays.
    if (count('X') !== count('O')) state.options.turn = count('X') < count('O') ? 'X' : 'O';
    showError('');
    renderAll();
  });

  function buildTree(picture) {
    svg.textContent = '';
    const layer = svgEl('g', { class: 'tree' }, svg);
    const lines = svgEl('g', {}, layer), boxes = svgEl('g', {}, layer);
    scene.layers = { tree: layer };
    // Boxes are as wide as the closest neighbour on their row allows, and as high as the rows allow.
    const rows = new Map();
    // Names that start with # are squares of a small board beside the tree.
    const onBoard = n => n.label.startsWith('#');
    // Names that start with @ are headings.
    const heading = n => n.label.startsWith('@');
    for (const n of picture.nodes) if (!onBoard(n) && !heading(n)) rows.set(n.y, [...(rows.get(n.y) || []), n.x]);
    const closest = list => list.sort((a, b) => a - b).reduce((least, v, i) => (i ? Math.min(least, v - list[i - 1]) : least), Infinity);
    const height = Math.min(58, closest([...rows.keys()]) * 0.62);
    // Boxes joined to a neighbour on their own row leave room for the arrow.
    const linked = new Set(picture.edges.filter(e => picture.nodes[e.u].y === picture.nodes[e.v].y).map(e => picture.nodes[e.u].y));
    const widths = new Map([...rows].map(([y, xs]) => [y, Math.min(170, closest(xs) - (linked.has(y) ? 40 : 8))]));
    scene.squares = picture.nodes.map(node => {
      if (heading(node)) {
        svgEl('text', { class: 'rowTitle', x: node.x, y: node.y }, boxes).textContent = node.label.slice(1);
        return null;
      }
      if (onBoard(node)) {
        const g = svgEl('g', { 'data-square': node.label.slice(1), class: 'cell' }, boxes);
        const title = svgEl('title', {}, g);
        svgEl('rect', { x: node.x - 20, y: node.y - 20, width: 40, height: 40, rx: 5 }, g);
        svgEl('text', { class: 'squareNumber', x: node.x - 16, y: node.y - 12 }, g).textContent = node.label.slice(1);
        const piece = svgEl('g', { class: 'piece' }, g);
        return { g, title, piece, text: svgEl('text', { x: node.x, y: node.y + 2 }, piece), tag: null, room: 36, most: 26, x: node.x, top: node.y - 20, bottom: node.y + 20, half: 20 };
      }
      const width = Math.min(widths.get(node.y), 2 * (node.x - 10), 2 * (890 - node.x)), x = node.x - width / 2, y = node.y - height / 2;
      const g = svgEl('g', {}, boxes);
      const title = svgEl('title', {}, g);
      svgEl('rect', { x, y, width, height, rx: Math.min(8, height / 5) }, g);
      const roomy = height >= 40;
      if (roomy) svgEl('text', { class: 'cellName', x: x + Math.min(7, width / 6), y: y + 13 }, g).textContent = node.label;
      const tag = svgEl('text', { class: 'cellTag', x: x + width - 7, y: y + 13 }, g);
      const piece = svgEl('g', { class: 'piece' }, g);
      const text = svgEl('text', { x: node.x, y: roomy ? y + height * 0.68 : node.y + 1 }, piece);
      return { g, title, piece, text, tag: roomy && width > 84 ? tag : null, room: width - 10, most: roomy ? Math.min(21, height * 0.42) : Math.max(9, height * 0.62), x: node.x, top: y, bottom: y + height, half: width / 2 };
    });
    scene.wires = picture.edges.map(edge => {
      const from = scene.squares[edge.u], to = scene.squares[edge.v];
      const g = svgEl('g', {}, lines);
      const down = to.top > from.top, level = to.top === from.top, side = Math.sign(to.x - from.x);
      const a = level ? [from.x + side * from.half, (from.top + from.bottom) / 2] : [from.x, down ? from.bottom : from.top];
      const b = level ? [to.x - side * to.half, (to.top + to.bottom) / 2] : [to.x, down ? to.top : to.bottom];
      svgEl('path', { class: 'line', d: `M${a} L${b}` }, g);
      if (TREE_ARROWS.has(state.algo.id)) {
        const turn = Math.atan2(b[1] - a[1], b[0] - a[0]) * 180 / Math.PI;
        svgEl('path', { class: 'tip', d: 'M0,0 L-13,-7 L-13,7 Z', transform: `translate(${b}) rotate(${turn})` }, g);
      }
      return { g };
    });
  }

  function updateTree(picture) {
    const tags = TREE_TAGS[state.algo.id] || {}, growing = treeGrows(state.algo);
    picture.nodes.forEach((node, i) => {
      const box = scene.squares[i];
      if (!box) return;
      const [value, more] = (node.sub || '').split('\n');
      box.g.setAttribute('class', `cell n-${node.state}${value ? '' : growing ? ' off' : ' empty'}`);
      box.title.textContent = `${node.label}: ${more || value}`;
      if (box.text.textContent !== value) {
        box.text.textContent = value;
        fitText(box.text, value, box.room, 9, box.most);
      }
      if (box.tag) box.tag.textContent = tags[node.state] || '';
    });
    picture.edges.forEach((edge, i) => { if (scene.wires[i]) scene.wires[i].g.setAttribute('class', `edge e-${edge.state}${growing && edge.state === 'idle' ? ' off' : ''}`); });
  }

  function animateTree(before, after) {
    const time = Math.max(200, motionTime() * 0.5);
    after.nodes.forEach((node, i) => {
      const was = before.nodes[i], box = scene.squares[i];
      if (!was || !box || was.sub === node.sub || !node.sub) return;
      box.piece.animate([{ opacity: 0, transform: 'scale(.6)' }, { opacity: 1, transform: 'none' }], { duration: time, easing: 'ease-out' });
    });
  }

  // ---- Network scene (tiny neural network): units in columns, joined by weights. A unit's label is
  // "value|shift|delta" and a wire's "weight|gradient", as in core/src/algorithms/NeuralNetwork.cpp.
  // A wire is thicker for a bigger weight and dashed for a negative one.

  function buildNetwork(picture) {
    svg.textContent = '';
    const layer = svgEl('g', { class: 'network' }, svg);
    const lines = svgEl('g', {}, layer), tags = svgEl('g', {}, layer), units = svgEl('g', {}, layer);
    // Four units in a column need smaller circles, to leave room for the notes between them.
    const column = Math.max(...picture.nodes.map(n => picture.nodes.filter(m => m.x === n.x).length));
    const UNIT = column > 3 ? 29 : 38;
    scene.layers = { network: layer };
    scene.squares = picture.nodes.map(node => {
      const g = svgEl('g', {}, units);
      const title = svgEl('title', {}, g);
      svgEl('circle', { cx: node.x, cy: node.y, r: UNIT }, g);
      svgEl('text', { class: 'unitName', x: node.x, y: node.y - UNIT - 11 }, g).textContent = node.label;
      const piece = svgEl('g', { class: 'piece' }, g);
      const text = svgEl('text', { class: 'unitValue', x: node.x, y: node.y + 1 }, piece);
      const shift = svgEl('text', { class: 'unitNote', x: node.x, y: node.y + UNIT + 13 }, g);
      const delta = svgEl('text', { class: 'unitDelta', x: node.x, y: node.y + UNIT + 29 }, g);
      return { g, title, piece, text, shift, delta };
    });
    scene.wires = picture.edges.map((edge, i) => {
      const a = picture.nodes[edge.u], b = picture.nodes[edge.v];
      const length = Math.hypot(b.x - a.x, b.y - a.y), ux = (b.x - a.x) / length, uy = (b.y - a.y) / length;
      const line = svgEl('path', { d: `M${a.x + ux * UNIT},${a.y + uy * UNIT} L${b.x - ux * UNIT},${b.y - uy * UNIT}` }, lines);
      // Weights of neighbouring wires sit at two different places, so they do not cover each other.
      const along = a.x > 200 ? 0.36 : Math.floor(i / 2) % 2 ? 0.44 : 0.24;
      const x = a.x + (b.x - a.x) * along, y = a.y + (b.y - a.y) * along;
      const tag = svgEl('g', { class: 'wireTag' }, tags);
      const box = svgEl('rect', { x: x - 30, y: y - 12, width: 60, height: 24, rx: 6 }, tag);
      const weight = svgEl('text', { x, y: y + 1 }, tag), gradient = svgEl('text', { class: 'gradient', x, y: y + 17 }, tag);
      return { line, tag, box, weight, gradient };
    });
  }

  function updateNetwork(picture) {
    picture.nodes.forEach((node, i) => {
      const unit = scene.squares[i];
      const [value = '', shift = '', delta = ''] = (node.sub || '').split('|');
      unit.g.setAttribute('class', `unit n-${node.state}`);
      unit.title.textContent = `${node.label}: ${value}`;
      unit.text.textContent = value;
      unit.shift.textContent = shift ? 'b = ' + shift : '';
      unit.delta.textContent = delta ? 'δ = ' + delta : '';
    });
    picture.edges.forEach((edge, i) => {
      const wire = scene.wires[i];
      const [weight = '', gradient = ''] = (edge.label || '').split('|');
      wire.line.setAttribute('class', `wire ${Number(weight) < 0 ? 'minus' : 'plus'}${edge.state === 'considering' ? ' on' : ''}`);
      wire.line.setAttribute('stroke-width', Math.min(10, 1.5 + Math.abs(Number(weight)) * 1.4));
      wire.weight.textContent = weight;
      wire.gradient.textContent = gradient;
      wire.box.setAttribute('height', gradient ? 40 : 24);
    });
  }

  function animateNetwork(before, after) {
    const time = Math.max(200, motionTime() * 0.5);
    after.nodes.forEach((node, i) => {
      const was = before.nodes[i];
      const value = n => (n.sub || '').split('|')[0];
      if (!was || value(was) === value(node) || !value(node)) return;
      scene.squares[i].piece.animate([{ opacity: 0, transform: 'scale(.6)' }, { opacity: 1, transform: 'none' }], { duration: time, easing: 'ease-out' });
    });
  }

  // ---- World scene (Q-learning): a grid of squares, each with the value of its four moves, an arrow
  // for the best one, and the agent. The vertex names and labels are described in
  // core/src/algorithms/QLearning.cpp.

  const WORLD_KINDS = { S: 'start', G: 'goal', T: 'trap', '#': 'wall' };
  const WORLD_WORDS = { start: t('START'), goal: t('GOAL'), trap: t('TRAP') };
  const ARROWS = { U: 0, R: 90, D: 180, L: 270 };

  // The grid as typed, while it cannot be run yet.
  function worldPreview() {
    const rows = String(state.options.map || '').toUpperCase().split(/[ /,]+/).filter(Boolean).slice(0, 6).map(row => [...row].slice(0, 6));
    const nodes = rows.flatMap((row, y) => row.map((c, x) => ({ label: `${String.fromCharCode(97 + x)}${y + 1}|${WORLD_KINDS[c] || 'free'}`, x, y, state: 'idle', sub: '||' })));
    return { key: 'world-preview-' + rows.map(r => r.join('')).join('/'), editable: false, layout: 'world', nodes, edges: [], source: -1, target: -1 };
  }

  function buildWorld(picture) {
    svg.textContent = '';
    const columns = Math.max(1, ...picture.nodes.map(n => n.x + 1)), rows = Math.max(1, ...picture.nodes.map(n => n.y + 1));
    const size = Math.min(124, Math.floor((HEIGHT - 44) / rows), Math.floor((WIDTH - 60) / columns));
    const left = (WIDTH - size * columns) / 2 + 10, top = (HEIGHT - size * rows) / 2 + 10;
    const layer = svgEl('g', { class: 'world' }, svg);
    scene.layers = { world: layer };
    for (let c = 0; c < columns; c++) svgEl('text', { class: 'coord', x: left + (c + 0.5) * size, y: top - 12 }, layer).textContent = String.fromCharCode(97 + c);
    for (let r = 0; r < rows; r++) svgEl('text', { class: 'coord', x: left - 14, y: top + (r + 0.5) * size }, layer).textContent = String(r + 1);
    scene.squares = picture.nodes.map(node => {
      const [name, kind] = node.label.split('|');
      const x = left + node.x * size, y = top + node.y * size, cx = x + size / 2, cy = y + size / 2;
      const g = svgEl('g', { 'data-world': name }, layer);
      const title = svgEl('title', {}, g);
      title.textContent = `${name} ${WORLD_WORDS[kind] || ''}`.trim();
      svgEl('rect', { x: x + 2, y: y + 2, width: size - 4, height: size - 4, rx: 7 }, g);
      if (kind === 'trap') svgEl('path', { class: 'cross', d: `M${cx - 14},${cy - 26} l28,28 m0,-28 l-28,28` }, g);
      if (kind === 'goal') svgEl('path', { class: 'flag', d: `M${cx - 10},${cy + 6} v-36 l26,10 l-26,10` }, g);
      if (WORLD_WORDS[kind] && kind !== 'start') svgEl('text', { class: 'word', x: cx, y: cy + 24 }, g).textContent = WORLD_WORDS[kind];
      if (kind === 'start') svgEl('text', { class: 'word', x: cx, y: cy + size * 0.24 }, g).textContent = WORLD_WORDS.start;
      const at = [[cx, y + 14], [x + size - 7, cy], [cx, y + size - 13], [x + 7, cy]];
      const values = at.map(([vx, vy], i) => svgEl('text', { class: 'value', x: vx, y: vy, 'text-anchor': ['middle', 'end', 'middle', 'start'][i] }, g));
      const arrow = svgEl('path', { class: 'arrow', d: 'M0,-17 L12,1 L5,1 L5,15 L-5,15 L-5,1 L-12,1 Z' }, g);
      return { g, kind, values, arrow, cx, cy };
    });
    const agent = svgEl('g', { class: 'agent' }, layer);
    svgEl('circle', { r: size * 0.2 }, agent);
    svgEl('circle', { class: 'eye', cx: -size * 0.07, cy: -size * 0.03, r: size * 0.032 }, agent);
    svgEl('circle', { class: 'eye', cx: size * 0.07, cy: -size * 0.03, r: size * 0.032 }, agent);
    scene.agent = agent;
  }

  const agentSquare = picture => picture.nodes.findIndex(n => (n.sub || '').endsWith('@'));

  function updateWorld(picture) {
    picture.nodes.forEach((node, i) => {
      const square = scene.squares[i];
      const [values = '', best = ''] = (node.sub || '').split('|');
      square.g.setAttribute('class', `square-${square.kind} n-${node.state}`);
      values.split(',').forEach((v, k) => { if (square.values[k]) square.values[k].textContent = v; });
      square.values.forEach((v, k) => v.classList.toggle('best', !!best && 'URDL'[k] === best));
      square.arrow.style.display = best ? '' : 'none';
      if (best) square.arrow.setAttribute('transform', `translate(${square.cx}, ${square.cy}) rotate(${ARROWS[best]})`);
    });
    const at = agentSquare(picture);
    scene.agent.style.display = at < 0 ? 'none' : '';
    if (at >= 0) scene.agent.setAttribute('transform', `translate(${scene.squares[at].cx}, ${scene.squares[at].cy})`);
  }

  function animateWorld(before, after) {
    const from = agentSquare(before), to = agentSquare(after);
    if (from < 0 || to < 0 || from === to) return;
    const place = i => `translate(${scene.squares[i].cx}px, ${scene.squares[i].cy}px)`;
    scene.agent.animate([{ transform: place(from) }, { transform: place(to) }], { duration: Math.max(200, motionTime() * 0.7), easing: 'cubic-bezier(.4,.1,.3,1)' });
  }

  // Clicking a square before a run turns it into a wall, then a trap, then free again.
  svg.addEventListener('click', event => {
    const target = event.target.closest && event.target.closest('[data-world]');
    if (state.trace || !target || !state.algo || state.algo.id !== 'qlearning' || EMBED) return;
    const letters = { start: 'S', goal: 'G', trap: 'T', wall: '#', free: '.' };
    const rows = [];
    for (const n of scene.picture.nodes) {
      const [name, kind] = n.label.split('|');
      const next = name !== target.dataset.world ? letters[kind] : { free: '#', wall: 'T', trap: '.' }[kind] || letters[kind];
      (rows[n.y] = rows[n.y] || [])[n.x] = next;
    }
    state.options.data = 'custom';
    state.options.map = rows.map(row => row.join('')).join(' ');
    showError('');
    renderAll();
  });

  // ---- Table scene (decision tree): rows of words under column names. A vertex's name is
  // "head|column" or "cell|column", x is the column and y the row.

  // The table as typed, while it cannot be used yet.
  function tablePreview() {
    const rows = String(state.options.table || '').split(';').map(r => r.split(',').map(v => v.trim())).filter(r => r.some(Boolean)).slice(0, 15).map(r => r.slice(0, 6));
    const nodes = rows.flatMap((row, y) => row.map((value, x) => ({ label: (y ? 'cell|' : 'head|') + (rows[0][x] || ''), x, y, state: 'idle', sub: value })));
    return { key: 'table-preview-' + JSON.stringify(rows), editable: false, layout: 'table', nodes, edges: [], source: -1, target: -1 };
  }

  function buildTable(picture) {
    svg.textContent = '';
    const columns = Math.max(1, ...picture.nodes.map(n => n.x + 1)), rows = Math.max(1, ...picture.nodes.map(n => n.y + 1));
    const height = Math.min(44, Math.floor((HEIGHT - 60) / rows)), width = Math.min(180, Math.floor((WIDTH - 40) / columns));
    const left = (WIDTH - width * columns) / 2, top = Math.max(52, (HEIGHT - height * rows) / 2); // below the view's title
    const layer = svgEl('g', { class: 'table' }, svg);
    scene.layers = { table: layer };
    scene.squares = picture.nodes.map(node => {
      const head = node.label.startsWith('head|');
      const x = left + node.x * width, y = top + node.y * height;
      const g = svgEl('g', head ? {} : { 'data-cell': `${node.x},${node.y}` }, layer);
      const title = svgEl('title', {}, g);
      svgEl('rect', { x: x + 1.5, y: y + 1.5, width: width - 3, height: height - 3, rx: 5 }, g);
      const text = svgEl('text', { x: x + width / 2, y: y + height / 2 + 1 }, g);
      return { g, title, text, head, last: node.x === columns - 1, room: width - 14, most: Math.min(20, height * 0.56) };
    });
  }

  function updateTable(picture) {
    picture.nodes.forEach((node, i) => {
      const cell = scene.squares[i];
      cell.g.setAttribute('class', `${cell.head ? 'tableHead' : 'tableCell'}${cell.last ? ' result' : ''} n-${node.state}`);
      cell.title.textContent = `${node.label.split('|')[1]}: ${node.sub}`;
      if (cell.text.textContent === node.sub) return;
      cell.text.textContent = node.sub;
      fitText(cell.text, node.sub, cell.room, 9, cell.most);
    });
  }

  // Clicking a cell before a run changes it to the next value that its column uses.
  svg.addEventListener('click', event => {
    const target = event.target.closest && event.target.closest('[data-cell]');
    if (state.trace || !target || !state.algo || state.algo.id !== 'dtree' || EMBED) return;
    const [x, y] = target.dataset.cell.split(',').map(Number);
    const rows = [];
    for (const n of scene.picture.nodes) (rows[n.y] = rows[n.y] || [])[n.x] = n.sub;
    const values = [...new Set(rows.slice(1).map(r => r[x]))];
    // The first row to use a value may be the only one: keep the order stable by sorting.
    values.sort();
    rows[y][x] = values[(values.indexOf(rows[y][x]) + 1) % values.length];
    state.options.data = 'custom';
    state.options.table = rows.map(r => r.join(', ')).join('; ');
    showError('');
    renderAll();
  });

  const LAYOUTS = {
    table: { build: buildTable, update: updateTable, animate() {} },
    world: { build: buildWorld, update: updateWorld, animate: animateWorld },
    network: { build: buildNetwork, update: updateNetwork, animate: animateNetwork },
    plot: { build: buildPlot, update: updatePlot, animate: animatePlot },
    tree: { build: buildTree, update: updateTree, animate: animateTree },
    grids: { build: buildGrids, update: updateGrids, animate: animateGrids },
    pipeline: { build: buildPipeline, update: updatePipeline, animate: animatePipeline },
    numbers: { build: buildNumbers, update: updateNumbers, animate: animateNumbers },
    graph: { build: buildGraph, update: updateGraph, animate: animateGraph },
    board: { build: buildBoard, update: updateBoard, animate: animateBoard },
    strip: { build: buildStrip, update: updateStrip, animate: animateStrip },
  };

  const HINTS = {
    move: t('Drag a vertex to move it.'),
    node: t('Click an empty spot to add a vertex.'),
    edge: t('Click or drag from one vertex to another to connect them.'),
    delete: t('Click a vertex or an edge to remove it.'),
    model: t('Click a vertex to rename it or pick its 3D model. Double-click does the same with every tool but Delete.'),
    object: t('Click the canvas to place the object, or click a vertex to turn it into one. Pick a tool to stop.'),
  };

  const NODE_LEGEND = {
    frontier: t('Discovered, waiting'), current: t('Being processed'), visited: t('Finished'), path: t('On the path'),
    cycle: t('On the cycle'), cutside: t('Source side of the cut'),
  };
  const EDGE_LEGEND = {
    considering: t('Being examined'), tree: t('Search tree'), back: t('Back edge'), cross: t('Forward / cross edge'),
    path: t('Path'), pathreverse: t('Path, walked backwards'), flow: t('Carries flow'), saturated: t('Full (saturated)'),
    cycle: t('Cycle'), cut: t('Minimum cut'),
  };

  function renderLegend() {
    const trace = state.trace;
    $('legendCard').hidden = !trace;
    if (!trace) return;
    const nodeStates = new Set(), edgeStates = new Set();
    for (const step of trace.steps) {
      step.ns.forEach(s => nodeStates.add(trace.nodeStates[s]));
      // The grids view draws no edges: they only say where a byte slides to.
      if (trace.views[step.view].layout !== 'grids') step.es.forEach(s => edgeStates.add(trace.edgeStates[s]));
    }
    // The core may name a state for this algorithm (in English); coreWord gives it in the page language.
    const own = trace.legend || {};
    const local = table => Object.fromEntries(Object.entries(table || {}).map(([state, text]) => [state, I18N.coreWord(text)]));
    const words = { node: local(own.node), edge: local(own.edge) };
    const board = trace.views.some(view => view.layout === 'board');
    const strip = trace.views.some(view => ['strip', 'numbers', 'pipeline', 'grids', 'tree', 'plot', 'network', 'world', 'table'].includes(view.layout));
    const tree = trace.views.some(view => view.layout === 'tree') ? ' class="tree"' : ''; // boxes there have their own look
    let html = '';
    for (const [name, text] of Object.entries(NODE_LEGEND)) {
      if (!nodeStates.has(name)) continue;
      const swatch = strip
        ? `<g${tree}><g class="cell n-${name}"><rect x="6" y="1" width="14" height="14" rx="3"/></g></g>`
        : board
        ? `<g class="square light n-${name}"><rect x="6" y="1" width="14" height="14" rx="3"/></g>`
        : `<g class="node n-${name}"><polygon class="front" points="5,8 21,8 21,11 13,15 5,11"/><polygon class="top" points="13,2 21,6 21,8 13,12 5,8 5,6"/></g>`;
      html += `<li><svg viewBox="0 0 26 16">${swatch}</svg>${escapeHtml(words.node[name] || text)}</li>`;
    }
    for (const [name, text] of Object.entries(EDGE_LEGEND)) {
      if (edgeStates.has(name)) {
        html += `<li><svg viewBox="0 0 26 16"><g class="edge e-${name}"><path class="line" d="M2,8 L24,8"/></g></svg>${escapeHtml(words.edge[name] || text)}</li>`;
      }
    }
    if ([...edgeStates].some(s => /^path\d$/.test(s))) {
      html += '<li><svg viewBox="0 0 26 16"><g class="edge e-path0"><path class="line" d="M2,4 L24,4"/></g><g class="edge e-path1"><path class="line" d="M2,12 L24,12"/></g></svg>' + escapeHtml(t('One colour per path')) + '</li>';
    }
    $('legend').innerHTML = html;
    $('legendCard').hidden = html === '';
  }

  function renderSide() {
    const algo = state.algo;
    const trace = state.trace;
    const step = trace ? trace.steps[state.step] : null;

    // Pseudocode comes from the core with the trace; before the first run there is none yet.
    const code = trace ? trace.pseudocode : pseudocodeFor(algo);
    $('pseudocode').innerHTML = code.length
      ? code.map((line, i) => `<li class="${step && step.line === i ? 'active' : ''}"><span>${escapeHtml(line)}</span></li>`).join('')
      : `<li>${escapeHtml(t('Run the simulation to see the pseudocode.'))}</li>`;

    // Entries that were not in the same panel one step earlier slide in.
    const panels = step ? step.panels : [];
    const before = step && state.step > 0 ? trace.steps[state.step - 1].panels : [];
    const known = title => new Set(((before.find(p => p.title === title) || {}).items) || []);
    $('panelsCard').hidden = panels.length === 0;
    $('panels').innerHTML = panels.map(panel => {
      const old = known(panel.title);
      return `<div class="panel"><h3>${escapeHtml(panel.title)}</h3><div class="chips">`
        + (panel.items.length
          ? panel.items.map(item => `<span class="chip${state.animateNext && !old.has(item) ? ' enter' : ''}">${escapeHtml(item)}</span>`).join('')
          : `<span class="empty">${escapeHtml(t('empty'))}</span>`)
        + '</div></div>';
    }).join('');

    const finished = trace && state.step === trace.steps.length - 1;
    $('resultCard').hidden = !finished || !trace.summary;
    $('result').textContent = finished ? trace.summary : '';
    const meaning = finished ? demoMeaning(trace) : '';
    $('meaning').innerHTML = meaning ? `<h3>${escapeHtml(t('What this means'))}</h3>` + meaning : '';
    $('meaning').hidden = !meaning;

    const message = $('message');
    message.classList.toggle('idle', !step);
    const text = step ? step.msg
      : t('Edit the graph or pick an example, then press “Run simulation”. Each step explains what the algorithm just did and why.');
    if (message.textContent !== text) {
      message.textContent = text;
      message.classList.remove('fresh');
      void message.offsetWidth; // restart the entrance animation
      message.classList.add('fresh');
    }
    $('stepNo').textContent = trace ? t('Step {step} of {total}', { step: state.step + 1, total: trace.steps.length }) : t('Ready');
    $('stepLine').hidden = !(step && step.line >= 0);
    $('stepLine').textContent = step && step.line >= 0 ? t('line {line}', { line: step.line + 1 }) : '';

    const view = step ? trace.views[step.view] : null;
    $('viewTitle').hidden = !(trace && trace.views.length > 1);
    $('viewTitle').textContent = view ? view.title : '';
  }

  function renderPlayer() {
    const trace = state.trace;
    const last = trace ? trace.steps.length - 1 : 0;
    for (const id of ['first', 'prev', 'play', 'next', 'last']) $(id).disabled = !trace;
    if (trace) {
      $('first').disabled = $('prev').disabled = state.step === 0;
      $('next').disabled = $('last').disabled = state.step === last;
    }
    $('counter').textContent = trace ? `${state.step + 1} / ${last + 1}` : '–';
    $('play').textContent = state.timer ? t('Pause') : (trace && state.step === last ? t('Replay') : t('Play'));
    // Before a run, the step card's Next button starts one.
    $('stepBack').disabled = !trace || state.step === 0;
    $('stepNext').disabled = !!trace && state.step === last;
    $('stepNext').textContent = trace ? t('Next →') : t('Run →');
    drawRibbon();
  }

  // ---- The ribbon: one bar per step, coloured by its pseudocode line ---------------------------

  const ribbon = $('ribbon');
  // The bars depend only on the trace, the size and the theme, so they are painted once onto an
  // offscreen canvas; each step then copies it (dim, then bright up to the current step) and adds
  // the marker.
  const ribbonCache = { key: null, bars: null, marker: '', glow: '' };

  function ribbonBars(trace, width, height) {
    const theme = document.documentElement.dataset.theme;
    const key = [trace.steps.length, width, height, theme].join('|');
    if (ribbonCache.trace === trace && ribbonCache.key === key) return ribbonCache.bars;
    const css = getComputedStyle(document.documentElement);
    const colours = ['--p0', '--p2', '--p3', '--p1', '--p4', '--p5', '--frontier', '--visited'].map(v => css.getPropertyValue(v).trim());
    const faint = css.getPropertyValue('--border-strong').trim();
    const bars = document.createElement('canvas');
    bars.width = width;
    bars.height = height;
    const ctx = bars.getContext('2d');
    const bar = width / trace.steps.length;
    trace.steps.forEach((step, i) => {
      ctx.fillStyle = step.line >= 0 ? colours[step.line % colours.length] : faint;
      const x = Math.floor(i * bar);
      ctx.fillRect(x, height * 0.18, Math.max(1, Math.floor((i + 1) * bar) - x - (bar > 4 ? 1 : 0)), height * 0.64);
    });
    Object.assign(ribbonCache, {
      trace, key, bars,
      marker: css.getPropertyValue('--text').trim(),
      glow: css.getPropertyValue('--accent').trim(),
    });
    return bars;
  }

  function drawRibbon() {
    const box = ribbon.getBoundingClientRect();
    if (!box.width) return;
    const ratio = window.devicePixelRatio || 1;
    const width = Math.round(box.width * ratio), height = Math.round(box.height * ratio);
    if (ribbon.width !== width || ribbon.height !== height) { ribbon.width = width; ribbon.height = height; }
    const ctx = ribbon.getContext('2d');
    ctx.clearRect(0, 0, width, height);
    const trace = state.trace;
    const total = trace ? trace.steps.length : 0;
    ribbon.setAttribute('aria-valuemax', String(Math.max(1, total)));
    ribbon.setAttribute('aria-valuenow', String(trace ? state.step + 1 : 1));
    if (!trace) return;
    const bars = ribbonBars(trace, width, height);
    const bar = width / total;
    const done = Math.min(width, Math.floor((state.step + 1) * bar));
    ctx.globalAlpha = 0.3;
    ctx.drawImage(bars, 0, 0);
    ctx.clearRect(0, 0, done, height);
    ctx.globalAlpha = 0.95;
    if (done > 0) ctx.drawImage(bars, 0, 0, done, height, 0, 0, done, height);
    ctx.globalAlpha = 1;
    const x = (state.step + 0.5) * bar;
    ctx.fillStyle = ribbonCache.marker;
    ctx.shadowColor = ribbonCache.glow;
    ctx.shadowBlur = 8 * ratio;
    ctx.fillRect(x - ratio, 0, 2 * ratio, height);
    ctx.shadowBlur = 0;
  }

  function seekRibbon(event) {
    if (!state.trace) return;
    const box = ribbon.getBoundingClientRect();
    manualStep(Math.floor((event.clientX - box.left) / box.width * state.trace.steps.length));
  }

  function renderControls() {
    const algo = state.algo;
    const g = state.graph;
    const tracing = !!state.trace;

    $('algoName').textContent = algo.name;
    $('algoCategory').textContent = algo.category;
    $('algoDescription').textContent = algo.description;
    $('algoComplexity').textContent = algo.complexity;
    for (const item of document.querySelectorAll('[data-algo]')) {
      item.classList.toggle('active', item.dataset.algo === algo.id);
      item.setAttribute('aria-current', item.dataset.algo === algo.id ? 'true' : 'false');
    }
    $('directed').checked = g.directed;
    $('graphCard').hidden = !algo.usesGraph;
    renderDemoCard();
    let demoOption = $('sample').querySelector('option[value="demo"]');
    if (state.demo) {
      if (!demoOption) {
        demoOption = document.createElement('option');
        demoOption.value = 'demo';
        $('sample').insertBefore(demoOption, $('sample').options[1] || null);
      }
      demoOption.textContent = state.edited ? t('Demo: {title} (edited)', { title: state.demo.use.title }) : t('Demo: {title}', { title: state.demo.use.title });
    } else if (demoOption) {
      demoOption.remove();
    }
    $('sample').value = state.demo ? 'demo' : state.sampleId || '';
    $('geometric').hidden = !algo.usesWeights;

    // The scene: its look, its connections, and the object palette.
    const look = algo.usesGraph ? activeLook() : null;
    if (state.tool === 'object' && !state.object) state.tool = 'move';
    $('sceneCard').hidden = !algo.usesGraph;
    const demoLook = !!(state.demo && look);
    // Hidden and disabled: Safari shows hidden options.
    const showOption = (value, show) => {
      const option = $('sceneTheme').querySelector(`[value="${value}"]`);
      option.hidden = option.disabled = !show;
    };
    showOption('demo', demoLook);
    showOption('custom', !!(state.scenario && state.scenario.theme === 'custom'));
    $('sceneTheme').value = demoLook ? 'demo' : state.scenario ? state.scenario.theme : 'plain';
    $('sceneEdges').value = look ? look.look.edges || 'link' : 'link';
    $('palette').hidden = !algo.usesGraph || tracing;
    renderPalette();
    svg.classList.toggle('sceneEditing', !tracing && !!look && !state.demo && ['move', 'delete'].includes(state.tool));
    // A run, or a new graph (an example, Random, a demo), closes the panel without renaming
    // anything: its vertex is gone, and a name typed was already taken when the input lost focus.
    if (vertexEditor && (tracing || state.graph.nodes[vertexEditor.index] !== vertexEditor.node)) closeVertexEditor(false);
    let savedOption = $('sample').querySelector('option[value="saved"]');
    if (state.hasSaved && !savedOption) {
      savedOption = document.createElement('option');
      savedOption.value = 'saved';
      savedOption.textContent = t('My saved scenario');
      $('sample').insertBefore(savedOption, $('sample').options[1] || null);
    } else if (!state.hasSaved && savedOption) savedOption.remove();

    for (const track of document.querySelectorAll('.algoTrack')) {
      if (track.dataset.track === algo.track) track.open = true;
      else if (!openTracks.has(track.dataset.track)) track.open = false;
    }
    // The graph tools mean nothing on the other canvases.
    document.querySelector('.tools').hidden = !algo.usesGraph;
    for (const button of document.querySelectorAll('[data-tool]')) {
      button.classList.toggle('active', !tracing && algo.usesGraph && button.dataset.tool === state.tool);
      button.disabled = tracing || !algo.usesGraph;
    }
    $('edit').hidden = !tracing;
    $('hint').textContent = algo.id === 'dtree' ? (tracing ? t('Go back to editing to change the table.') : t('Click a cell to change its value. Then press “Run simulation”.'))
      : algo.id === 'qlearning' ? (tracing ? t('Go back to editing to change the grid.') : t('Click a square to make it a wall, a trap or free again. Then press “Run simulation”.'))
      : algo.id === 'minimax' ? (tracing ? t('Go back to editing to change the position.') : t('Click the squares of the board to set up a position with at most 4 free squares. Then press “Run simulation”.'))
      : ['perceptron', 'network', 'big-o', 'recursion', 'binary', 'modulo', 'data-points', 'learning'].includes(algo.id) ? (tracing ? t('Go back to editing to change the options.') : t('Pick the options, then press “Run simulation”.'))
      : algo.track === 'foundations' && algo.layout === 'tree' ? (tracing ? t('Go back to editing to change the list.') : t('Type the list, then press “Run simulation”.'))
      : algo.id === 'kmeans' ? (tracing ? t('Go back to editing to change the points.') : t('Click the plot to add a point, or click a point to remove it. Then press “Run simulation”.'))
      : algo.id === 'merkle' ? (tracing ? t('Go back to editing to change the items.') : t('Type the items, pick one and press “Run simulation”.'))
      : algo.layout === 'grids' ? (tracing ? t('Go back to editing to change the message.') : t('Type a block and a key of 16 letters each, pick the options and press “Run simulation”.'))
      : algo.layout === 'pipeline' ? (tracing ? t('Go back to editing to change the numbers.') : algo.id === 'signatures' ? t('Type a message, pick the options and press “Run simulation”.') : t('Type the public numbers and the secrets, pick a mode and press “Run simulation”.'))
      : algo.layout === 'numbers' ? (tracing ? t('Go back to editing to change the numbers.') : t('Type the primes and the message, pick the options and press “Run simulation”.'))
      : algo.layout === 'strip' ? (tracing ? t('Go back to editing to change the message.') : t('Type a message, pick the options and press “Run simulation”.'))
      : !algo.usesGraph ? (tracing ? t('Go back to choose another board size.') : t('This puzzle has its own board. Choose a size and press “Run simulation”.'))
      : tracing ? t('Simulation running. Go back to editing to change the graph.')
      : HINTS[state.tool] + (algo.usesWeights ? ' ' + t('Click an edge to change its {weight}.', { weight: algo.weightName }) : '');

    // Source / target / option pickers for the chosen algorithm.
    const vertexOptions = (selected, optional) =>
      (optional ? `<option value="-1"${selected < 0 ? ' selected' : ''}>${escapeHtml(t('None (explore everything)'))}</option>` : '')
      + g.nodes.map((n, i) => `<option value="${i}"${i === selected ? ' selected' : ''}>${escapeHtml(n.label)}</option>`).join('');
    let html = '';
    if (algo.source !== 'no') {
      html += `<label class="field"><span>${escapeHtml(t('Source'))}</span><select data-field="source">${vertexOptions(state.source, false)}</select></label>`;
    }
    if (algo.target !== 'no') {
      html += `<label class="field"><span>${escapeHtml(t('Target'))}</span><select data-field="target">${vertexOptions(state.target, algo.target === 'optional')}</select></label>`;
    }
    const visibleControl = control => (!control.modes || !control.modes.length || control.modes.includes(state.options.mode))
      && (!control.optionKey || state.options[control.optionKey] === control.optionValue);
    for (const option of algo.options) {
      if (!visibleControl(option)) continue;
      html += `<label class="field"><span>${escapeHtml(option.label)}</span><select data-option="${option.key}">`
        + option.choices.map(c => `<option value="${c.id}"${state.options[option.key] === c.id ? ' selected' : ''}>${escapeHtml(c.label)}</option>`).join('')
        + '</select></label>';
    }
    for (const input of algo.inputs || []) {
      if (!visibleControl(input)) continue;
      const limit = Number((input.maxLengthByMode || {})[state.options.mode] || input.maxLength);
      const unit = (input.unitByMode || {})[state.options.mode] || input.unit || 'characters';
      const value = state.options[input.key] || '';
      const count = unit === 'bytes' ? new TextEncoder().encode(value).length : Array.from(value).length;
      html += `<label class="field textField"><span>${escapeHtml(input.label)}</span><input type="text" data-input="${input.key}" data-max="${limit}" data-unit="${unit}" maxlength="${limit}"`
        + ` value="${escapeHtml(state.options[input.key] || '')}" spellcheck="false" autocomplete="off"${tracing ? ' disabled' : ''}>`
        + `<small class="count" data-count-for="${input.key}" dir="ltr">${count} / ${limit} ${escapeHtml(I18N.translate(unit))}</small></label>`;
    }
    if (!html) html = `<p class="complexity">${escapeHtml(t('This algorithm inspects the whole graph, so there is nothing to choose.'))}</p>`;
    $('runFields').innerHTML = html;
  }

  function renderAll() {
    renderControls();
    renderGraph();
    renderSide();
    renderPlayer();
    renderLegend();
  }

  // Pseudocode to show before the first run. It can depend on the options (TSP method, max-flow
  // strategy), so ask the core with the current options on a tiny input: a triangle, and a 1 x 1
  // board for the queens. Cached per algorithm and option combination.
  const pseudocodeCache = new Map();
  function pseudocodeFor(algo) {
    // Text boxes are probed with their initial text: the pseudocode does not depend on what is typed,
    // and an empty or invalid message must not blank the panel.
    const typed = new Set((algo.inputs || []).map(input => input.key));
    const probeOptions = { ...state.options };
    for (const input of algo.inputs || []) probeOptions[input.key] = (input.byMode || {})[state.options.mode] || input.default;
    const options = Object.entries(probeOptions).map(([key, value]) => `${key} ${value}\n`).join('');
    const key = algo.id + '|' + Object.entries(state.options).filter(([k]) => !typed.has(k)).map(([k, v]) => `${k} ${v}`).join('|');
    if (!pseudocodeCache.has(key)) {
      const probe = `algorithm ${algo.id}\ndirected 0\nsource 0\ntarget 1\n${options}size 1\n`
        + 'node 0 0 A\nnode 100 0 B\nnode 50 80 C\nedge 0 1 1\nedge 1 2 1\nedge 2 0 1\n';
      let result = runCore(probe);
      // An option can clash with the initial text (RSA's e = 3 with p = 61): ask again with the
      // options at their first choice, keeping the mode.
      if (result.error) {
        const first = algo.options.filter(o => o.key !== 'mode').map(o => `${o.key} ${o.choices[0].id}\n`).join('');
        result = runCore(probe + first);
      }
      pseudocodeCache.set(key, result.pseudocode || []);
    }
    return pseudocodeCache.get(key);
  }

  // ---- Real-world uses and their demos -------------------------------------------------------

  // The demo's explanation of a finished run (applications.js), or '' when there is none.
  // Computed once per trace: an outcome may run the graph again with another algorithm.
  const meanings = new WeakMap();
  function demoMeaning(trace) {
    const demo = state.demo;
    const outcome = (window.STEPGRAPH_OUTCOMES || {})[demo && demo.algo];
    if (!demo || demo.algo !== state.algo.id || !outcome) return '';
    if (!meanings.has(trace)) {
      let html = '';
      try {
        html = demo.use.explain(outcome(trace, overrides => runCore(buildRequest(overrides)), state.options));
      } catch (error) {
        // The user may have edited the graph into something the explanation does not expect.
        console.warn('Could not explain the demo result:', error);
      }
      meanings.set(trace, html);
    }
    return meanings.get(trace);
  }

  const applications = () => window.STEPGRAPH_APPLICATIONS || {};

  function renderDemoCard() {
    const demo = state.demo;
    $('demoCard').hidden = !demo;
    if (!demo) return;
    const use = demo.use;
    $('demoField').textContent = use.field;
    $('demoTitle').textContent = use.title;
    $('demoStory').textContent = use.story;
    $('demoKey').innerHTML = (use.keyHtml || '')
      + '<dl class="keyList">' + use.key.map(([label, text]) => `<dt>${escapeHtml(label)}</dt><dd>${escapeHtml(text)}</dd>`).join('') + '</dl>';
    $('demoTry').innerHTML = use.tryThis ? `<b>${escapeHtml(t('Try this:'))}</b> ` + escapeHtml(use.tryThis) : '';
    $('demoTry').hidden = !use.tryThis;
  }

  function renderUses() {
    const groups = applications();
    const ids = state.catalog.map(a => a.id).filter(id => groups[id]);
    if (!ids.includes(state.usesAlgo)) state.usesAlgo = ids[0] || null;
    const nameOf = id => (state.catalog.find(a => a.id === id) || { name: id }).name;
    const trackOf = id => state.catalog.find(a => a.id === id).track;
    const track = state.usesAlgo && trackOf(state.usesAlgo);
    $('usesTracks').innerHTML = Object.entries(TRACKS).map(([key, name]) => {
      const count = ids.filter(id => trackOf(id) === key).length;
      return count ? `<button type="button" data-uses-track="${key}" aria-pressed="${key === track}">${escapeHtml(name)} <small>${count}</small></button>` : '';
    }).join('');
    $('usesPicker').innerHTML = ids.filter(id => trackOf(id) === track).map(id =>
      `<button type="button" data-uses="${id}" class="${id === state.usesAlgo ? 'active' : ''}" aria-pressed="${id === state.usesAlgo}">${escapeHtml(nameOf(id))}</button>`).join('')
      + (ids.length < state.catalog.length ? `<span class="usesMore">${escapeHtml(t('More algorithms coming soon'))}</span>` : '');
    const group = groups[state.usesAlgo];
    $('usesIntro').textContent = group ? group.intro : '';
    $('usesGrid').innerHTML = group ? group.uses.map((use, i) => `
      <article class="card useCard" style="--i:${i}">
        <p class="demoField">${escapeHtml(use.field)}</p>
        <h3>${escapeHtml(use.title)}</h3>
        <p>${escapeHtml(use.summary)}</p>
        <dl class="keyList">${use.mapping.map(([term, text]) => `<dt>${escapeHtml(term)}</dt><dd>${escapeHtml(text)}</dd>`).join('')}</dl>
        <button type="button" class="primary" data-demo="${use.id}">${escapeHtml(t('Run the demo'))}</button>
      </article>`).join('') : '';
  }

  // Load a demo into the simulator and run it. Launched from the list, it adds a history entry,
  // so the browser's Back button returns to the list.
  function startDemo(algoId, useId) {
    const group = applications()[algoId];
    const use = group && group.uses.find(u => u.id === useId);
    const algo = state.catalog.find(a => a.id === algoId);
    if (!use || !algo) return;
    state.algo = algo;
    state.options = defaultOptions(algo);
    Object.assign(state.options, use.options || {});
    state.demo = { algo: algoId, use };
    if (use.graph) {
      state.ownScenario = false;
      state.scenario = null;
      state.scenarioVersion++;
      loadGraph(use.graph);
    } else {
      // An algorithm with its own canvas: the user's graph stays as it is.
      clearTrace();
      showError('');
    }
    if (location.hash === '#uses') history.pushState(null, '', location.pathname + location.search);
    showView('simulator');
    runSimulation();
    window.scrollTo({ top: 0 });
  }

  // Switch between the simulator and the real-world uses. The URL hash keeps the choice: the tabs
  // are links, so each switch is a history entry; this only tidies an empty "#" away.
  function showView(name) {
    const uses = name === 'uses';
    if ($('siteNav').hidePopover) $('siteNav').hidePopover(); // the phone menu
    $('usesView').hidden = !uses;
    $('simulatorView').hidden = uses;
    $('footer').hidden = uses;
    for (const [id, active] of [['tabSimulator', !uses], ['tabUses', uses]]) {
      $(id).classList.toggle('active', active);
      $(id).setAttribute('aria-selected', String(active));
    }
    const hash = uses ? '#uses' : '';
    if (location.hash !== hash) history.replaceState(null, '', hash || location.pathname + location.search);
    if (uses) {
      stopPlaying();
      renderPlayer();
      renderUses();
    } else if (state.core) {
      renderGraph(); // restarts the demo's moving tokens, which stop while the view is hidden
    }
  }

  // ---- Playback ------------------------------------------------------------------------------

  function goTo(index) {
    if (!state.trace) return;
    const next = clamp(index, 0, state.trace.steps.length - 1);
    state.animateNext = next === state.step + 1;
    state.step = next;
    renderGraph(state.animateNext);
    renderSide();
    renderPlayer();
    state.animateNext = false;
  }

  function stopPlaying() {
    clearInterval(state.timer);
    state.timer = null;
  }

  function startPlaying() {
    if (!state.trace) return;
    stopPlaying();
    if (state.step >= state.trace.steps.length - 1) state.step = 0;
    state.timer = setInterval(() => {
      if (state.step >= state.trace.steps.length - 1) {
        stopPlaying();
        renderPlayer();
        return;
      }
      goTo(state.step + 1);
      if (state.step >= state.trace.steps.length - 1) { stopPlaying(); renderPlayer(); }
    }, Number($('speed').value));
    goTo(state.step);
  }

  function togglePlaying() {
    if (state.timer) { stopPlaying(); renderPlayer(); } else startPlaying();
  }

  function manualStep(index) {
    stopPlaying();
    goTo(index);
  }

  // ---- The user's own scenario: a scene look, models and props (scenes.js) --------------------

  // A new graph (an example, Random, Clear) replaces the old one, so the props and the heuristic
  // scale that belonged to it go; the look itself stays. It is not the saved scenario either.
  function dropProps() {
    state.ownScenario = false;
    const s = state.scenario;
    if (s && (s.props.length || s.scale)) {
      s.props = [];
      delete s.scale;
      state.scenarioVersion++;
    }
  }

  // Turn the demo on screen into the user's own scenario, so its look can be edited: each vertex
  // keeps the model the demo gives it, and the props stay where they are.
  function forkDemoLook() {
    const active = state.demo ? activeLook() : null;
    const scale = Number(state.options.scale) || null; // a demo's own heuristic scale (one map cell = 1)
    leaveDemo();
    if (!active) return;
    const look = active.look;
    const ends = { source: state.source, target: state.target };
    state.graph.nodes.forEach((n, i) => {
      const spec = modelSpec(look, n, i, ends);
      if (spec) n.model = { ...spec };
    });
    const copy = value => (typeof value === 'string' ? { kind: value } : value ? { ...value } : null);
    state.scenario = {
      theme: 'custom',
      fallback: copy(look.nodes['*']),
      edges: look.edges || 'link',
      tokens: copy(look.tokens),
      traveller: copy(look.traveller),
      props: (look.scenery || []).map(([kind, x, y, options = {}]) => {
        const { front, ...opts } = options; // the user's props all stand behind the graph, where they can be picked
        return { kind, x, y, opts };
      }),
    };
    if (scale) state.scenario.scale = scale;
    state.scenarioVersion++;
    state.edited = true;
    state.sampleId = null;
    state.ownScenario = true;
  }

  // The look or its props changed: rebuild the canvas and save.
  function scenarioChanged() {
    state.scenarioVersion++;
    state.ownScenario = true;
    state.edited = true;
    state.sampleId = null;
    renderAll();
    saveScenario();
  }

  function setLook(themeId) {
    if (state.demo) forkDemoLook();
    if (themeId === 'custom' || themeId === 'demo') { renderAll(); return; }
    // "Plain prisms" keeps the props and the scale, hidden, so picking a look again brings them back.
    const next = SCENES.themeScene(themeId) || (state.scenario ? { ...state.scenario, theme: 'plain' } : null);
    if (next && state.scenario) {
      next.props = state.scenario.props; // vertex models stay on the vertices
      if (state.scenario.scale) next.scale = state.scenario.scale;
    }
    state.scenario = next;
    scenarioChanged();
  }

  // ---- The designer: drop objects from the palette; each one is a vertex with that model

  // Make sure the graph is drawn as a scene, so placed objects show as models. Plain prisms
  // become a custom scene with the chosen connections; a demo becomes the user's own scenario.
  function ensureScene() {
    if (state.demo) forkDemoLook();
    const s = state.scenario;
    if (s && s.theme !== 'plain') return;
    const kit = SCENES.CONNECTIONS.find(c => c.id === (s && s.edges)) || SCENES.CONNECTIONS[0];
    state.scenario = {
      theme: 'custom', fallback: null, edges: kit.id, tokens: { ...kit.tokens }, traveller: { ...kit.traveller },
      props: s ? s.props : [], ...(s && s.scale ? { scale: s.scale } : {}),
    };
    state.scenarioVersion++;
  }

  // A free name for a new object: "Warehouse", then "Warehouse 2", "Warehouse 3", ...
  function objectLabel(spec) {
    const base = SCENES.cleanLabel(SCENES.MODEL_NAMES[spec.kind] || spec.kind) || nextLabel();
    const used = new Set(state.graph.nodes.map(n => n.label));
    let label = base;
    for (let k = 2; used.has(label); k++) label = base + ' ' + k;
    return label;
  }

  function placeObject(spec, point) {
    if (state.graph.nodes.length >= SCENES.LIMITS.nodes) { showError(t('A scenario can have at most {n} vertices.', { n: SCENES.LIMITS.nodes })); return; }
    ensureScene();
    state.graph.nodes.push({
      label: objectLabel(spec), model: { ...spec },
      x: Math.round(clamp(point.x, RADIUS + 4, WIDTH - RADIUS - 4)), y: Math.round(clamp(point.y, RADIUS + 4, HEIGHT - RADIUS - 18)),
    });
    state.ownScenario = true;
    state.scenarioVersion++;
    graphChanged();
  }

  // Change what the connections are: roads, pipes, corridors, ... and what moves along them.
  function setConnections(id) {
    const kit = SCENES.CONNECTIONS.find(c => c.id === id);
    if (!kit) return;
    ensureScene();
    Object.assign(state.scenario, { edges: kit.id, tokens: { ...kit.tokens }, traveller: { ...kit.traveller } });
    if (state.scenario.theme !== 'custom') state.scenario.theme = 'custom';
    scenarioChanged();
  }

  const sameSpec = (a, b) => !!a && !!b && JSON.stringify(a) === JSON.stringify(b);

  // The palette: group tabs and the objects of the group on show. Built once per group; later
  // calls only mark the chosen object.
  let paletteGroup = null;
  function renderPalette() {
    if ($('palette').hidden) return;
    if (paletteGroup !== state.objectGroup) {
      paletteGroup = state.objectGroup;
      const groups = $('paletteGroups');
      groups.textContent = '';
      for (const group of SCENES.OBJECT_GROUPS) {
        const tab = document.createElement('button');
        tab.type = 'button';
        tab.setAttribute('role', 'tab');
        tab.dataset.group = group.id;
        tab.textContent = group.name;
        groups.appendChild(tab);
      }
      const items = $('paletteItems');
      items.textContent = '';
      const group = SCENES.OBJECT_GROUPS.find(g => g.id === state.objectGroup) || SCENES.OBJECT_GROUPS[0];
      group.objects.forEach((spec, i) => {
        const item = document.createElement('button');
        item.type = 'button';
        item.className = 'paletteItem';
        item.dataset.index = i;
        item.setAttribute('aria-label', modelName(spec));
        item.appendChild(modelPreview(spec));
        const name = document.createElement('span');
        name.textContent = modelName(spec);
        item.appendChild(name);
        items.appendChild(item);
      });
    }
    for (const tab of $('paletteGroups').children) tab.setAttribute('aria-selected', String(tab.dataset.group === state.objectGroup));
    const group = SCENES.OBJECT_GROUPS.find(g => g.id === state.objectGroup) || SCENES.OBJECT_GROUPS[0];
    for (const item of $('paletteItems').children) {
      item.classList.toggle('active', state.tool === 'object' && sameSpec(group.objects[item.dataset.index], state.object));
    }
  }

  function chooseObject(spec) {
    state.object = { ...spec };
    state.tool = 'object';
    state.pendingFrom = null;
    renderControls();
    renderGraph();
  }

  // Click an object to choose it, or drag it straight onto the canvas.
  function bindPalette() {
    $('paletteGroups').addEventListener('click', event => {
      const tab = event.target.closest('[data-group]');
      if (!tab) return;
      state.objectGroup = tab.dataset.group;
      renderPalette();
    });
    let drag = null;
    const endDrag = () => {
      if (drag && drag.ghost) drag.ghost.remove();
      drag = null;
    };
    $('paletteItems').addEventListener('pointerdown', event => {
      const item = event.target.closest('.paletteItem');
      if (!item || event.button !== 0) return;
      const group = SCENES.OBJECT_GROUPS.find(g => g.id === state.objectGroup) || SCENES.OBJECT_GROUPS[0];
      drag = { spec: group.objects[item.dataset.index], item, x: event.clientX, y: event.clientY, ghost: null };
    });
    window.addEventListener('pointermove', event => {
      if (!drag) return;
      if (!drag.ghost) {
        if (Math.hypot(event.clientX - drag.x, event.clientY - drag.y) < 8) return;
        drag.ghost = drag.item.querySelector('svg').cloneNode(true);
        drag.ghost.classList.add('paletteGhost');
        document.body.appendChild(drag.ghost);
      }
      drag.ghost.style.left = event.clientX + 'px';
      drag.ghost.style.top = event.clientY + 'px';
    });
    window.addEventListener('pointerup', event => {
      if (!drag) return;
      const { spec, ghost } = drag;
      endDrag();
      if (!ghost) { chooseObject(spec); return; } // a click
      const over = document.elementFromPoint(event.clientX, event.clientY);
      if (over && svg.contains(over) && !state.trace && state.algo.usesGraph) {
        state.object = { ...spec };
        state.tool = 'object';
        placeObject(spec, toCanvas(event));
      }
    });
    window.addEventListener('pointercancel', endDrag);
  }

  function removeProp(index) {
    state.scenario.props.splice(index, 1);
    scenarioChanged();
  }

  // ---- Saving, files and share links

  function scenarioFile() {
    return SCENES.toFile({ graph: state.graph, source: state.source, target: state.target, scene: state.scenario, algorithm: state.algo.id });
  }

  // Keep the scenario the user is working on in this browser, so it is still there after a
  // reload. Only working on a scenario (a look, a model, a prop, a name) replaces the saved one:
  // trying out an example, a demo or Random does not.
  function saveScenario() {
    if (EMBED || state.demo || !state.ownScenario || !state.algo || !state.algo.usesGraph) return;
    try {
      localStorage.setItem(SAVE_KEY, JSON.stringify(scenarioFile()));
      state.hasSaved = true;
    } catch (error) { /* private mode, or storage full */ }
  }

  function savedScenario() {
    try {
      const text = localStorage.getItem(SAVE_KEY);
      const saved = text ? SCENES.fromFile(JSON.parse(text), MODELS.has) : null;
      state.hasSaved = !!saved;
      return saved;
    } catch (error) {
      state.hasSaved = false; // damaged, or from a format this page cannot read
      return null;
    }
  }

  // Load a checked scenario (SCENES.fromFile) as the user's own graph, with its algorithm. One
  // from a file or a link replaces the saved scenario only once the user changes it (`save` false).
  function applyScenario(loaded, save = true) {
    closeVertexEditor();
    leaveDemo();
    state.graph = loaded.graph;
    state.source = loaded.source;
    state.target = loaded.target;
    state.scenario = loaded.scene;
    state.scenarioVersion++;
    state.edited = true;
    state.sampleId = null;
    state.ownScenario = save;
    const algo = loaded.algorithm && state.catalog.find(a => a.id === loaded.algorithm && a.usesGraph);
    if (algo && algo !== state.algo) selectAlgorithm(algo.id); // keeps the graph, because it is edited
    else graphChanged(false);
    state.ownScenario = true; // from now on, changes are saved
  }

  function setSceneStatus(text, link) {
    $('sceneStatus').textContent = text;
    $('sceneStatus').hidden = !text;
    $('shareLink').hidden = !link;
    if (link) {
      $('shareLink').value = link;
      $('shareLink').select();
    }
  }

  // A demo is downloaded or shared as a scenario, but that alone does not replace the saved one.
  function forkForExport() {
    if (!state.demo) return;
    forkDemoLook();
    state.ownScenario = false;
  }

  function downloadScenario() {
    forkForExport();
    const url = URL.createObjectURL(new Blob([JSON.stringify(scenarioFile(), null, 1)], { type: 'application/json' }));
    const link = document.createElement('a');
    link.href = url;
    link.download = 'stepgraph-scenario.json';
    document.body.appendChild(link);
    link.click();
    link.remove();
    setTimeout(() => URL.revokeObjectURL(url), 2000);
    renderAll();
    saveScenario();
    setSceneStatus(t('Downloaded as stepgraph-scenario.json. Open it here later with “Open file”.'));
  }

  async function openScenarioFile(file) {
    if (!file) return;
    try {
      if (file.size > 5e6) throw new Error(t('The file is too large to be a scenario.'));
      let data;
      try { data = JSON.parse(await file.text()); } catch (error) { throw new Error(t('The file is not valid JSON.')); }
      applyScenario(SCENES.fromFile(data, MODELS.has), false);
      setSceneStatus(t('Opened {file}. It replaces your saved scenario once you change it.', { file: file.name }));
    } catch (error) {
      setSceneStatus(error.message);
    }
  }

  async function shareScenario() {
    forkForExport();
    renderAll();
    saveScenario();
    const link = location.href.split('#')[0] + SCENES.SHARE_PREFIX + SCENES.encodeShare(scenarioFile());
    let copied = false;
    try { await navigator.clipboard.writeText(link); copied = true; } catch (error) { /* no clipboard access */ }
    setSceneStatus((copied ? t('Link copied.') : t('Copy this link.')) + ' ' + t('Whoever opens it gets this scenario; it travels in the link itself, not through a server.'), link);
  }

  // Open the scenario in a share link (#scenario=…), then take it out of the address bar.
  function importShare() {
    const text = location.hash.slice(SCENES.SHARE_PREFIX.length);
    history.replaceState(null, '', location.pathname + location.search);
    try {
      applyScenario(SCENES.fromFile(SCENES.decodeShare(text), MODELS.has), false);
      setSceneStatus(t('Opened a shared scenario. It replaces your saved scenario once you change it.'));
    } catch (error) {
      showError(error.message);
    }
  }

  // ---- The vertex panel: rename a vertex and pick its 3D model

  let vertexEditor = null;

  // Close the vertex panel. `commit` keeps a name typed but not yet taken, as long as the panel's
  // vertex is still in the graph at the same place.
  function closeVertexEditor(commit = true) {
    if (!vertexEditor) return;
    const { panel, index, input, node } = vertexEditor;
    vertexEditor = null;
    panel.remove();
    if (commit && state.graph.nodes[index] === node) renameVertex(index, input.value, true);
  }

  // Rename a vertex. Returns an error message, or '' when the name was taken (or unchanged).
  function renameVertex(index, text, quiet = false) {
    const node = state.graph.nodes[index];
    if (!node) return '';
    const label = SCENES.cleanLabel(text);
    if (label === node.label) return '';
    if (!label) return quiet ? '' : t('A vertex needs a name.');
    if (state.graph.nodes.some((n, i) => i !== index && n.label === label)) return quiet ? '' : t('Another vertex is already called “{name}”.', { name: label });
    // A renamed demo is the user's own scenario: its explanation expects the demo's names.
    if (state.demo) forkDemoLook();
    node.label = label;
    state.ownScenario = true;
    graphChanged();
    return '';
  }

  // A small picture of a model for the picker.
  function modelPreview(spec) {
    const preview = svgEl('svg', { viewBox: '-24 -36 48 48', class: 'modelPreview', 'aria-hidden': 'true' });
    const { kind, ...options } = spec;
    MODELS.drawVertex(svgEl('g', {}, preview), kind, 10, options);
    return preview;
  }

  const SHIRTS = { red: t('red'), blue: t('blue'), go: t('green'), amber: t('amber') };
  const modelName = spec => (SCENES.MODEL_NAMES[spec.kind] || spec.kind)
    + (spec.kind === 'door' && spec.open ? ' ' + t('(open)') : '')
    + (spec.mat === 'glasstower' ? ' ' + t('(glass)') : '')
    + (spec.shirt ? ` (${SHIRTS[spec.shirt] || spec.shirt})` : '');

  function openVertexEditor(index) {
    closeVertexEditor();
    closeWeightEditor(true);
    const node = state.graph.nodes[index];
    const element = svg.querySelector(`[data-node="${index}"]`);
    if (!node || !element) return;

    const panel = document.createElement('div');
    panel.className = 'vertexEditor';
    panel.setAttribute('role', 'dialog');
    panel.setAttribute('aria-label', t('Vertex {name}', { name: node.label }));
    panel.innerHTML = `<label class="field"><span>${escapeHtml(t('Name'))}</span><input type="text" maxlength="${SCENES.LIMITS.label}" autocomplete="off"></label>`
      + '<p class="vertexError" hidden></p><div class="modelPicker"></div>'
      + `<div class="buttons"><button type="button" class="primary" data-close>${escapeHtml(t('Done'))}</button></div>`;
    const input = panel.querySelector('input');
    input.value = node.label;
    const error = panel.querySelector('.vertexError');
    const commit = () => {
      const message = renameVertex(index, input.value);
      error.textContent = message;
      error.hidden = !message;
      if (message) input.value = state.graph.nodes[index].label;
      return !message;
    };
    input.addEventListener('keydown', event => {
      if (event.key === 'Enter') { if (commit()) closeVertexEditor(); }
      if (event.key === 'Escape') { input.value = node.label; closeVertexEditor(); }
      event.stopPropagation();
    });
    input.addEventListener('change', commit);
    panel.querySelector('[data-close]').addEventListener('click', () => { if (commit()) closeVertexEditor(); });
    panel.addEventListener('pointerdown', event => event.stopPropagation());

    fillModelPicker(panel.querySelector('.modelPicker'), index);
    $('canvasWrap').appendChild(panel);
    vertexEditor = { panel, index, input, node };

    const wrap = $('canvasWrap').getBoundingClientRect();
    const box = element.getBoundingClientRect();
    const width = panel.offsetWidth;
    const left = clamp(box.left + box.width / 2 - wrap.left - width / 2, 6, Math.max(6, wrap.width - width - 6));
    // Below the vertex if it fits, else above it, else as low as the canvas allows.
    const height = panel.offsetHeight;
    let top = box.bottom - wrap.top + 6;
    if (top + height > wrap.height - 6) {
      const above = box.top - wrap.top - height - 6;
      top = above >= 6 ? above : wrap.height - height - 6;
    }
    panel.style.left = left + 'px';
    panel.style.top = Math.max(6, top) + 'px';
    if (!phoneLayout.matches) input.focus();
  }

  function fillModelPicker(picker, index) {
    picker.textContent = '';
    const active = activeLook();
    if (!active) {
      picker.innerHTML = `<p class="hint">${t('Choose a look in the <b>Scene</b> card to give your vertices 3D models.')}</p>`;
      return;
    }
    const node = state.graph.nodes[index];
    const current = modelSpec(active.look, node, index, { source: state.source, target: state.target });
    const theme = state.scenario && SCENES.THEMES.find(t => t.id === state.scenario.theme);
    const all = Object.keys(SCENES.MODEL_NAMES).map(kind => ({ kind }));
    const mine = theme && theme.models ? theme.models : null;

    const grid = (specs, parent) => {
      const box = document.createElement('div');
      box.className = 'modelGrid';
      for (const spec of specs) {
        const button = document.createElement('button');
        button.type = 'button';
        button.className = 'modelChoice';
        button.title = modelName(spec);
        button.setAttribute('aria-label', modelName(spec));
        button.classList.toggle('active', !!current && JSON.stringify(current) === JSON.stringify(spec));
        button.appendChild(modelPreview(spec));
        const name = document.createElement('span');
        name.textContent = modelName(spec);
        button.appendChild(name);
        button.addEventListener('click', () => setVertexModel(index, spec));
        box.appendChild(button);
      }
      parent.appendChild(box);
    };

    const title = document.createElement('p');
    title.className = 'modelTitle';
    title.textContent = t('3D model');
    picker.appendChild(title);
    grid(mine || all, picker);
    if (mine) {
      const more = document.createElement('details');
      more.innerHTML = `<summary>${escapeHtml(t('All models'))}</summary>`;
      grid(all, more);
      picker.appendChild(more);
    }
    if (node.model) {
      const reset = document.createElement('button');
      reset.type = 'button';
      reset.className = 'linkButton';
      reset.textContent = t('Use the scene’s default');
      reset.addEventListener('click', () => setVertexModel(index, null));
      picker.appendChild(reset);
    }
  }

  function setVertexModel(index, spec) {
    if (state.demo) forkDemoLook();
    const node = state.graph.nodes[index];
    if (!node) return;
    if (spec) node.model = { ...spec };
    else delete node.model;
    state.ownScenario = true;
    state.edited = true;
    state.sampleId = null;
    renderAll();
    saveScenario();
    if (vertexEditor && vertexEditor.index === index) fillModelPicker(vertexEditor.panel.querySelector('.modelPicker'), index);
  }

  // ---- Wiring --------------------------------------------------------------------------------

  // The language switch (js/i18n.js) opens the other language on the same algorithm.
  window.STEPGRAPH_LANG_QUERY = () => (state.algo ? '?algo=' + encodeURIComponent(state.algo.id) : '');

  const TRACKS = { foundations: t('Foundations'), graphs: t('Graphs'), security: t('Security'), ai: t('AI') };
  const openTracks = new Set();

  function selectAlgorithm(id) {
    if (state.algo) leaveDemo();
    state.algo = state.catalog.find(a => a.id === id);
    state.options = defaultOptions(state.algo);
    if (!state.algo.usesGraph) {
      clearTrace();
      showError('');
      renderAll();
      return;
    }
    // Show the example that suits the algorithm, unless the user is working on a graph of their own.
    if (!state.edited) {
      loadSample(window.STEPGRAPH_DEFAULT_SAMPLE[id] || 'basic');
    } else {
      graphChanged(false);
    }
  }

  function bind() {
    $('algoList').addEventListener('click', event => {
      // A track the user opens stays open when another algorithm is chosen.
      const summary = event.target.closest('summary');
      if (summary) {
        const track = summary.parentElement;
        if (track.open) openTracks.delete(track.dataset.track); else openTracks.add(track.dataset.track);
      }
      const item = event.target.closest('[data-algo]');
      if (item && item.dataset.algo !== state.algo.id) selectAlgorithm(item.dataset.algo);
    });
    $('theme').addEventListener('click', () => {
      const theme = document.documentElement.dataset.theme === 'light' ? 'dark' : 'light';
      document.documentElement.dataset.theme = theme;
      try { localStorage.setItem('stepgraph-theme', theme); } catch (error) { /* private mode */ }
      drawRibbon();
    });
    $('sample').addEventListener('change', event => {
      const id = event.target.value;
      if (id === 'demo' && state.demo) startDemo(state.demo.algo, state.demo.use.id);
      else if (id === 'saved') {
        const saved = savedScenario();
        if (saved) applyScenario(saved);
        else renderControls();
      } else if (id) loadSample(id);
      else if (state.demo) {
        // "Custom graph": keep the demo's graph and its look, to edit freely as the user's own.
        // It replaces the saved scenario only once the user works on its look.
        forkDemoLook();
        state.ownScenario = false;
        state.edited = true;
        renderAll();
      }
    });
    $('directed').addEventListener('change', event => setDirected(event.target.checked));
    $('random').addEventListener('click', randomGraph);
    $('clear').addEventListener('click', () => {
      leaveDemo();
      dropProps();
      state.graph = { directed: state.graph.directed, nodes: [], edges: [] };
      state.source = state.target = -1;
      state.tool = 'node';
      graphChanged();
    });
    $('geometric').addEventListener('click', () => {
      const g = state.graph;
      for (const e of g.edges) e.w = lengthWeight(g.nodes[e.u], g.nodes[e.v]);
      graphChanged();
    });
    // Start or stop the demo's moving tokens and traveller as soon as the motion setting changes.
    reducedMotion.addEventListener('change', () => { if (state.core && !$('simulatorView').hidden) renderGraph(); });
    $('sceneTheme').addEventListener('change', event => setLook(event.target.value));
    $('sceneEdges').addEventListener('change', event => setConnections(event.target.value));
    bindPalette();
    $('sceneSave').addEventListener('click', downloadScenario);
    $('sceneOpen').addEventListener('click', () => $('sceneFile').click());
    $('sceneFile').addEventListener('change', event => {
      openScenarioFile(event.target.files[0]);
      event.target.value = '';
    });
    $('sceneShare').addEventListener('click', shareScenario);
    // "Report a bug" opens a GitHub issue form with the page and what was on screen filled in.
    $('reportBug').addEventListener('click', () => {
      const link = new URL($('reportBug').href);
      link.searchParams.set('page', location.origin + location.pathname);
      link.searchParams.set('algorithm', state.demo ? `${state.algo.name}: ${state.demo.use.title}` : state.algo.name);
      $('reportBug').href = link.toString();
    });
    $('run').addEventListener('click', () => {
      runSimulation();
      if (state.trace && phoneLayout.matches) scrollToStage();
    });

    const followHash = () => {
      if (location.hash.startsWith(SCENES.SHARE_PREFIX)) importShare();
      showView(location.hash === '#uses' ? 'uses' : 'simulator');
    };
    window.addEventListener('hashchange', followHash);
    window.addEventListener('popstate', followHash);
    $('usesTracks').addEventListener('click', event => {
      const button = event.target.closest('[data-uses-track]');
      if (!button) return;
      const key = button.dataset.usesTrack;
      state.usesAlgo = state.catalog.find(a => a.track === key && applications()[a.id]).id;
      renderUses();
      $('usesTracks').querySelector(`[data-uses-track="${key}"]`).focus(); // the buttons were redrawn
    });
    $('usesPicker').addEventListener('click', event => {
      const button = event.target.closest('[data-uses]');
      if (button) { state.usesAlgo = button.dataset.uses; renderUses(); }
    });
    $('usesGrid').addEventListener('click', event => {
      const button = event.target.closest('[data-demo]');
      if (button) startDemo(state.usesAlgo, button.dataset.demo);
    });
    $('demoReset').addEventListener('click', () => { if (state.demo) startDemo(state.demo.algo, state.demo.use.id); });
    $('demoBack').addEventListener('click', () => {
      if (state.demo) state.usesAlgo = state.demo.algo;
      if (location.hash === '#uses') showView('uses'); else location.hash = 'uses';
    });
    $('edit').addEventListener('click', () => { clearTrace(); renderAll(); });

    $('runFields').addEventListener('change', event => {
      const select = event.target;
      if (select.dataset.field) state[select.dataset.field] = Number(select.value);
      if (select.dataset.option) {
        const before = state.options[select.dataset.option];
        state.options[select.dataset.option] = select.value;
        // Switching mode swaps an untouched example text for that mode's example (a ciphertext to crack).
        if (select.dataset.option === 'mode') {
          for (const input of state.algo.inputs || []) {
            const example = mode => (input.byMode || {})[mode] || input.default;
            if (state.options[input.key] === example(before)) state.options[input.key] = example(select.value);
          }
        }
      }
      if (select.dataset.input) return; // typed text is handled on 'input'
      clearTrace();
      showError('');
      renderAll();
    });

    $('runFields').addEventListener('keydown', event => {
      if (event.key === 'Enter' && event.target.dataset.input) { event.preventDefault(); runSimulation(); }
    });
    // Typing in a text box updates the preview without rebuilding the controls (which would lose focus).
    $('runFields').addEventListener('input', event => {
      const box = event.target;
      if (!box.dataset.input) return;
      const limit = Number(box.dataset.max), chars = Array.from(box.value);
      const measure = value => box.dataset.unit === 'bytes' ? new TextEncoder().encode(value).length : Array.from(value).length;
      while (chars.length && measure(chars.join('')) > limit) chars.pop();
      if (box.value !== chars.join('')) box.value = chars.join('');
      state.options[box.dataset.input] = box.value;
      const counter = $('runFields').querySelector(`[data-count-for="${box.dataset.input}"]`);
      if (counter) counter.textContent = `${measure(box.value)} / ${limit} ${I18N.translate(box.dataset.unit)}`;
      if (state.trace) { clearTrace(); renderPlayer(); renderSide(); renderLegend(); }
      showError('');
      renderGraph();
    });

    for (const button of document.querySelectorAll('[data-tool]')) {
      button.addEventListener('click', () => {
        state.tool = button.dataset.tool;
        state.pendingFrom = null;
        renderControls();
        renderGraph();
      });
    }

    $('first').addEventListener('click', () => manualStep(0));
    $('prev').addEventListener('click', () => manualStep(state.step - 1));
    $('next').addEventListener('click', () => manualStep(state.step + 1));
    $('last').addEventListener('click', () => manualStep(Infinity));
    $('play').addEventListener('click', togglePlaying);
    $('stepBack').addEventListener('click', () => manualStep(state.step - 1));
    $('stepNext').addEventListener('click', () => (state.trace ? manualStep(state.step + 1) : runSimulation()));
    ribbon.addEventListener('pointerdown', event => {
      if (!state.trace) return;
      ribbon.setPointerCapture(event.pointerId);
      seekRibbon(event);
    });
    ribbon.addEventListener('pointermove', event => { if (ribbon.hasPointerCapture(event.pointerId)) seekRibbon(event); });
    ribbon.addEventListener('keydown', event => {
      if (event.key === 'Home') { manualStep(0); event.preventDefault(); }
      if (event.key === 'End') { manualStep(Infinity); event.preventDefault(); }
    });
    new ResizeObserver(() => drawRibbon()).observe(ribbon);
    $('speed').addEventListener('change', () => { if (state.timer) startPlaying(); });

    document.addEventListener('keydown', event => {
      if (!state.trace || !$('usesView').hidden || event.target.closest('input, select, textarea')) return;
      // A focused button already toggles itself on space; don't toggle playback a second time.
      if (event.key === ' ' && event.target.closest('button')) return;
      if (event.key === 'ArrowRight') { manualStep(state.step + 1); event.preventDefault(); }
      if (event.key === 'ArrowLeft') { manualStep(state.step - 1); event.preventDefault(); }
      if (event.key === ' ') { togglePlaying(); event.preventDefault(); }
    });
  }

  function fatal(html) {
    $('fatal').innerHTML = html;
    $('fatal').hidden = false;
    if (EMBED && parent !== window) parent.postMessage({ type: 'stepgraph-embed-failed' }, location.origin);
  }

  async function start() {
    if (window.STEPGRAPH_MISSING || typeof createStepgraph !== 'function') {
      fatal(t('<b>The C++ core has not been built yet.</b> Build it with Emscripten: <code>emcmake cmake -S . -B build/wasm</code> then <code>cmake --build build/wasm</code>. That creates <code>web/wasm/stepgraph.js</code>; reload this page afterwards.'));
      return;
    }
    try {
      state.core = await createStepgraph();
      state.catalog = I18N.localizeCatalog(JSON.parse(state.core.ccall('stepgraph_catalog', 'string', [], [])));
    } catch (error) {
      fatal(`<b>${escapeHtml(t('The C++ core failed to load.'))}</b> ` + escapeHtml(error && error.message ? error.message : error));
      return;
    }

    // Three tracks that open and close; the graph track has its categories as sub-headings.
    $('algoList').innerHTML = Object.entries(TRACKS).map(([track, name]) => {
      const algos = state.catalog.filter(a => a.track === track);
      const categories = [...new Set(algos.map(a => a.category))];
      return `<details class="algoTrack" data-track="${track}"><summary>${escapeHtml(name)} <span class="trackCount">${algos.length}</span></summary>`
        + categories.map(category => (categories.length > 1 ? `<p class="algoGroup">${escapeHtml(category)}</p>` : '')
          + algos.filter(a => a.category === category)
            .map(a => `<button type="button" class="algoItem" data-algo="${a.id}">${escapeHtml(a.name)}</button>`).join('')).join('')
        + '</details>';
    }).join('');
    $('sample').innerHTML = `<option value="">${escapeHtml(t('Custom graph'))}</option>`
      + window.STEPGRAPH_SAMPLES.map(s => `<option value="${s.id}">${escapeHtml(s.name)}</option>`).join('');

    $('sceneEdges').innerHTML = SCENES.CONNECTIONS.map(c => `<option value="${c.id}">${escapeHtml(c.name)}</option>`).join('');
    $('sceneTheme').innerHTML = SCENES.THEMES.map(t => `<option value="${t.id}">${escapeHtml(t.name)}</option>`).join('')
      + `<option value="custom">${escapeHtml(t('Custom'))}</option><option value="demo">${escapeHtml(t('From the demo'))}</option>`;

    bind();
    selectAlgorithm('bfs');
    if (EMBED) {
      showView('simulator');
      window.STEPGRAPH_EMBED = embedApi();
      if (parent !== window) parent.postMessage({ type: 'stepgraph-embed-ready' }, location.origin);
      return;
    }
    // A share link wins; otherwise bring back the scenario saved in this browser.
    if (location.hash.startsWith(SCENES.SHARE_PREFIX)) importShare();
    else if (savedScenario()) {
      // The simulator opens on a clean example; the saved scenario waits in the Example menu.
      setSceneStatus(t('Your saved scenario is in Example → My saved scenario.'));
      renderControls(); // adds that menu entry
    }
    // app.html?algo=bfs opens that algorithm; app.html?demo=astar.gps opens that real-world demo.
    const params = new URLSearchParams(location.search);
    const wanted = params.get('algo');
    if (wanted && wanted !== state.algo.id && state.catalog.some(a => a.id === wanted)) selectAlgorithm(wanted);
    if (wanted) history.replaceState(null, '', location.pathname + location.hash);
    const demo = (params.get('demo') || '').split('.');
    if (demo.length === 2 && applications()[demo[0]]) {
      startDemo(demo[0], demo[1]);
      history.replaceState(null, '', location.pathname);
    }
    showView(location.hash === '#uses' ? 'uses' : 'simulator');
  }

  // ---- Lesson embed --------------------------------------------------------------------------
  // The Learn pages show this page in an iframe and drive it through window.STEPGRAPH_EMBED:
  // load an example, play a range of its steps, and move the camera to the part that matters.

  function embedApi() {
    let token = 0;
    let camera = { x: 0, y: 0, w: WIDTH, h: HEIGHT };
    let cameraAnimation = 0;
    const setCamera = box => {
      camera = box;
      svg.setAttribute('viewBox', `${box.x} ${box.y} ${box.w} ${box.h}`);
    };
    const stop = () => { token++; stopPlaying(); };
    // The drawn vertex or cell i of the current picture (graph views keep vertices, strips and boards cells).
    const element = i => {
      const parts = [scene.nodes[i], scene.squares[i]].map(p => p && (p.g || p.head)).find(g => g && g.isConnected && svg.contains(g));
      return parts || null;
    };
    const nodes = () => (state.trace ? state.trace.views[state.trace.steps[state.step].view || 0].nodes : []);

    // The box, in canvas units, around the chosen vertices or strip columns.
    function focusBox(focus) {
      const picked = [];
      const all = nodes();
      // A strip row heading (column -1) has no cell of its own: it stands for the rows below it,
      // down to the next heading.
      const headingYs = all.filter(n => n.x < 0).map(n => n.y).sort((a, b) => a - b);
      const blocks = all.filter(n => n.x < 0 && (focus.labels || []).includes(n.label)).map(n => {
        const next = headingYs.find(y => y > n.y);
        return [n.y, next === undefined ? Infinity : next];
      });
      all.forEach((node, i) => {
        if ((focus.labels || []).includes(node.label) || (node.x >= 0 && (focus.cols || []).includes(node.x))) picked.push(i);
        else if (node.x >= 0 && blocks.some(([from, to]) => node.y >= from && node.y < to)) picked.push(i);
      });
      const inverse = svg.getScreenCTM().inverse();
      let box = null;
      for (const i of picked) {
        const el = element(i);
        if (!el) continue;
        const r = el.getBoundingClientRect();
        for (const [cx, cy] of [[r.left, r.top], [r.right, r.bottom]]) {
          const p = new DOMPoint(cx, cy).matrixTransform(inverse);
          box = box ? { x0: Math.min(box.x0, p.x), y0: Math.min(box.y0, p.y), x1: Math.max(box.x1, p.x), y1: Math.max(box.y1, p.y) }
            : { x0: p.x, y0: p.y, x1: p.x, y1: p.y };
        }
      }
      if (!box) return { x: 0, y: 0, w: WIDTH, h: HEIGHT };
      const pad = 60;
      let w = Math.max(box.x1 - box.x0 + pad * 2, WIDTH * 0.45);
      let h = Math.max(box.y1 - box.y0 + pad * 2, HEIGHT * 0.45);
      if (w / h > WIDTH / HEIGHT) h = w * HEIGHT / WIDTH; else w = h * WIDTH / HEIGHT;
      w = Math.min(w, WIDTH); h = Math.min(h, HEIGHT);
      const x = clamp((box.x0 + box.x1) / 2 - w / 2, 0, WIDTH - w);
      const y = clamp((box.y0 + box.y1) / 2 - h / 2, 0, HEIGHT - h);
      return { x, y, w, h };
    }

    function focus(spec = {}, animate = true) {
      cancelAnimationFrame(cameraAnimation);
      const from = camera;
      setCamera({ x: 0, y: 0, w: WIDTH, h: HEIGHT }); // measure in the whole canvas
      const target = (spec.labels && spec.labels.length) || (spec.cols && spec.cols.length) ? focusBox(spec) : { x: 0, y: 0, w: WIDTH, h: HEIGHT };
      if (!animate || reducedMotion.matches) { setCamera(target); return; }
      const start = performance.now(), time = 650;
      const ease = t => (t < 0.5 ? 2 * t * t : 1 - (-2 * t + 2) ** 2 / 2);
      const frame = now => {
        const t = ease(Math.min(1, (now - start) / time));
        setCamera({
          x: from.x + (target.x - from.x) * t, y: from.y + (target.y - from.y) * t,
          w: from.w + (target.w - from.w) * t, h: from.h + (target.h - from.h) * t,
        });
        if (t < 1) cameraAnimation = requestAnimationFrame(frame);
      };
      setCamera(from);
      cameraAnimation = requestAnimationFrame(frame);
    }
    return {
      // example: { demo: 'astar.gps' } or { algo, sample, source, target, options }.
      load(example) {
        stop();
        if (example.demo) {
          const [algoId, useId] = example.demo.split('.');
          startDemo(algoId, useId);
        } else {
          selectAlgorithm(example.algo);
          if (example.sample) loadSample(example.sample);
          if (example.source !== undefined) state.source = example.source;
          if (example.target !== undefined) state.target = example.target;
          Object.assign(state.options, example.options || {});
          runSimulation();
        }
        stopPlaying();
        if (!state.trace) return { error: $('error').textContent || 'The example did not run.' };
        goTo(0);
        setCamera({ x: 0, y: 0, w: WIDTH, h: HEIGHT });
        return { steps: state.trace.steps.length };
      },
      show(index) { stop(); goTo(index); },
      // Play steps from..to, one every `ms`; resolves when done, or false if stopped first.
      play(from, to, ms) {
        stop();
        const mine = token;
        if (reducedMotion.matches || from >= to) { goTo(to); return Promise.resolve(true); }
        goTo(from);
        return new Promise(resolve => {
          const tick = () => {
            if (mine !== token) { resolve(false); return; }
            if (state.step >= to) { resolve(true); return; }
            goTo(state.step + 1);
            setTimeout(tick, ms);
          };
          setTimeout(tick, ms);
        });
      },
      stop,
      focus,
      setTheme(theme) { document.documentElement.dataset.theme = theme; },
      steps: () => (state.trace ? state.trace.steps.length : 0),
    };
  }

  start();
})();
