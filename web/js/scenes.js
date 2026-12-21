// Custom real-world scenarios: the scene looks a user can give their own graph, and the file
// format that saves, loads and shares a scenario. No DOM here, so tests/demos.js can check it in
// Node. Everything read from a file or a share link is validated: it comes from someone else.
//
// A scene is { theme, fallback, edges, tokens, traveller, props, scale? }:
//   fallback    the model of a vertex that has none of its own ({ kind, ...options } or null)
//   edges       the edge style (road, pipe, corridor, lane, path, link)
//   tokens      what runs along edges with flow (max flow); traveller: what drives a found route
//   props       [{ kind, x, y, opts }] drawn behind the graph, in canvas coordinates
// A vertex's own model is stored on the vertex as `model`, so renaming or deleting keeps it right.
(function () {
  'use strict';

  const t = window.STEPGRAPH_I18N.t; // names and messages in the page language (js/i18n.js)
  const WIDTH = 900, HEIGHT = 520;
  const LIMITS = { nodes: 300, edges: 3000, props: 400, label: 24, weight: 1e9 };
  const FORMAT = 'stepgraph-scenario';
  const EDGE_STYLES = ['road', 'pipe', 'corridor', 'lane', 'path', 'link'];

  // Every vertex model, with the name the picker shows.
  const MODEL_NAMES = {
    tile: t('Floor tile'), crossing: t('Crossroads'), start: t('Start pad'), beacon: t('Beacon'), port: t('Container port'),
    warehouse: t('Warehouse'), junction: t('Junction'), person: t('Person'), pilot: t('Pilot'), desk: t('Desk'), pixel: t('Pixel'),
    floor: t('Floor'), stairs: t('Stairs'), exit: t('Exit'), flag: t('Assembly point'), project: t('Project'), server: t('Server'),
    licence: t('Licence'), gpu: t('GPU'), reservoir: t('Reservoir'), pump: t('Pump'), watertower: t('Water tower'), houses: t('Houses'),
    scoreboard: t('Scoreboard'), pennant: t('Team pennant'), plane: t('Plane'), home: t('Home'), office: t('Office tower'),
    building: t('Building'), park: t('Park'), pond: t('Pond'), barn: t('Farm'), city: t('City'), sign: t('Road sign'), door: t('Door'),
    chest: t('Treasure chest'), dock: t('Loading dock'), station: t('Packing station'), pickup: t('Pick-up'), dropoff: t('Drop-off'),
    car: t('Car'), truck: t('Truck'), robot: t('Robot'), forklift: t('Forklift'), hero: t('Hero'), walker: t('Walker'),
    trees: t('Trees'), wall: t('Wall'), block: t('City block'), cone: t('Roadworks'), shelf: t('Shelf'),
  };

  const PROPS = [
    { id: 'block', name: t('City block'), kind: 'block', opts: { h: 1.5, tree: true } },
    { id: 'tower', name: t('Tall block'), kind: 'block', opts: { h: 2.4, mat: 'glasstower' } },
    { id: 'trees', name: t('Trees'), kind: 'trees', opts: {} },
    { id: 'cone', name: t('Roadworks'), kind: 'cone', opts: {} },
    { id: 'wall', name: t('Wall'), kind: 'wall', opts: { w: 3.4, d: 3.2, h: 1.5 } },
    { id: 'longwall', name: t('Long wall'), kind: 'wall', opts: { w: 7.4, d: 1.2, h: 1.5 } },
    { id: 'shelf', name: t('Shelf'), kind: 'shelf', opts: { w: 4.6 } },
    { id: 'forklift', name: t('Forklift'), kind: 'forklift', opts: {} },
  ];

  const spec = (kind, opts = {}) => ({ kind, ...opts });

  // The designer's object palette. Every object dropped on the canvas becomes a vertex.
  const OBJECT_GROUPS = [
    { id: 'town', name: t('Town'), objects: [spec('home'), spec('houses'), spec('office'), spec('building'), spec('building', { h: 1.8, mat: 'glasstower' }),
      spec('city'), spec('park'), spec('pond'), spec('barn'), spec('junction'), spec('crossing'), spec('sign')] },
    { id: 'transport', name: t('Transport'), objects: [spec('port'), spec('warehouse'), spec('dock'), spec('station'), spec('pickup'), spec('dropoff'),
      spec('car', { paint: 'blue' }), spec('car', { paint: 'amber', taxi: true }), spec('truck'), spec('plane'), spec('forklift'), spec('robot')] },
    { id: 'utilities', name: t('Water & power'), objects: [spec('reservoir'), spec('pump'), spec('watertower'), spec('server'), spec('gpu'), spec('beacon')] },
    { id: 'indoors', name: t('Indoors'), objects: [spec('floor'), spec('stairs'), spec('door'), spec('door', { open: true }), spec('exit'), spec('flag'), spec('desk'), spec('shelf')] },
    { id: 'people', name: t('People & work'), objects: [spec('person', { shirt: 'red' }), spec('person', { shirt: 'blue' }), spec('person', { shirt: 'go' }), spec('pilot'),
      spec('walker'), spec('project', { accent: 'blue' }), spec('licence'), spec('scoreboard'), spec('pennant', { colour: 'red' })] },
    { id: 'games', name: t('Games'), objects: [spec('tile'), spec('start'), spec('chest'), spec('hero'), spec('pixel')] },
    { id: 'nature', name: t('Nature & obstacles'), objects: [spec('trees'), spec('wall'), spec('block'), spec('cone')] },
  ];

  // What the connections between objects look like, and what moves along them.
  const CONNECTIONS = [
    { id: 'road', name: t('Roads'), tokens: spec('truck'), traveller: spec('car', { paint: 'blue' }) },
    { id: 'pipe', name: t('Pipes'), tokens: spec('drop'), traveller: spec('drop') },
    { id: 'corridor', name: t('Corridors'), tokens: spec('runner'), traveller: spec('walker') },
    { id: 'lane', name: t('Aisles'), tokens: spec('robot'), traveller: spec('robot') },
    { id: 'path', name: t('Paths'), tokens: spec('coin'), traveller: spec('hero') },
    { id: 'link', name: t('Plain links'), tokens: spec('spark'), traveller: spec('walker') },
  ];
  const THEMES = [
    { id: 'plain', name: t('Plain prisms') },
    {
      id: 'city', name: t('City and roads'), edges: 'road', fallback: spec('junction'), tokens: spec('truck'), traveller: spec('car', { paint: 'blue' }),
      models: [spec('junction'), spec('crossing'), spec('home'), spec('houses'), spec('office'), spec('building'), spec('building', { h: 1.8, mat: 'glasstower' }),
        spec('park'), spec('pond'), spec('barn'), spec('city'), spec('port'), spec('warehouse'), spec('sign')],
      props: ['block', 'tower', 'trees', 'cone'],
    },
    {
      id: 'water', name: t('Water network'), edges: 'pipe', fallback: spec('pump'), tokens: spec('drop'), traveller: spec('drop'),
      models: [spec('reservoir'), spec('pump'), spec('watertower'), spec('houses'), spec('home'), spec('city'), spec('barn'), spec('beacon')],
      props: ['trees', 'block'],
    },
    {
      id: 'building', name: t('Building'), edges: 'corridor', fallback: spec('floor'), tokens: spec('runner'), traveller: spec('walker'),
      models: [spec('floor'), spec('stairs'), spec('door'), spec('door', { open: true }), spec('exit'), spec('flag'), spec('person'), spec('beacon')],
      props: ['wall', 'longwall'],
    },
    {
      id: 'warehouse', name: t('Warehouse'), edges: 'lane', fallback: spec('tile'), tokens: spec('robot'), traveller: spec('robot'),
      models: [spec('tile'), spec('dock'), spec('station'), spec('pickup'), spec('dropoff'), spec('warehouse')],
      props: ['shelf', 'forklift', 'wall'],
    },
    {
      id: 'game', name: t('Game map'), edges: 'path', fallback: spec('tile'), tokens: spec('coin'), traveller: spec('hero'),
      models: [spec('tile'), spec('start'), spec('chest'), spec('door'), spec('door', { open: true })],
      props: ['wall', 'longwall', 'trees'],
    },
    {
      id: 'people', name: t('People and tasks'), edges: 'link', fallback: spec('person'), tokens: spec('spark'), traveller: spec('walker'),
      models: [spec('person', { shirt: 'red' }), spec('person', { shirt: 'blue' }), spec('person', { shirt: 'go' }), spec('pilot'), spec('desk'), spec('plane'),
        spec('project', { accent: 'blue' }), spec('server'), spec('licence'), spec('gpu'), spec('scoreboard'), spec('pennant', { colour: 'red' }), spec('beacon')],
      props: ['trees'],
    },
  ];

  // A new scene with a theme's look and no props, or null for plain prisms.
  function themeScene(id) {
    const theme = THEMES.find(t => t.id === id);
    if (!theme || !theme.edges) return null;
    const copy = value => (value ? { ...value } : null);
    return { theme: id, fallback: copy(theme.fallback), edges: theme.edges, tokens: copy(theme.tokens), traveller: copy(theme.traveller), props: [] };
  }

  // A vertex label the core can read: one line (it reads "node x y label" up to the line end),
  // trimmed, at most LIMITS.label characters. Returns '' when nothing usable is left.
  function cleanLabel(text) {
    const clean = String(text == null ? '' : text).replace(/[\u0000-\u001f\u007f\u2028\u2029]+/g, ' ').replace(/\s+/g, ' ').trim();
    // Cut by code points, so an emoji is never split in half.
    return Array.from(clean).slice(0, LIMITS.label).join('').trim();
  }

  // Model options from untrusted input: sizes as small numbers, everything else as a boolean or a
  // plain word (a colour or material name), so nothing odd reaches a CSS value.
  const OPTION_KEYS = ['shirt', 'shade', 'accent', 'colour', 'h', 'w', 'd', 'mat', 'open', 'paint', 'taxi', 'tree'];
  const NUMERIC_OPTIONS = new Set(['shade', 'h', 'w', 'd']);
  function cleanOptions(raw) {
    const out = {};
    if (!raw || typeof raw !== 'object') return out;
    for (const key of OPTION_KEYS) {
      const value = raw[key];
      if (NUMERIC_OPTIONS.has(key)) {
        if (typeof value === 'number' && Number.isFinite(value)) out[key] = Math.min(10, Math.max(0, value));
      } else if (typeof value === 'boolean') out[key] = value;
      else if (typeof value === 'string' && /^[a-z0-9]{1,16}$/.test(value)) out[key] = value;
    }
    return out;
  }

  // { kind, ...options } with a known kind, or null.
  function cleanSpec(raw, has) {
    if (typeof raw === 'string') raw = { kind: raw };
    if (!raw || typeof raw !== 'object' || typeof raw.kind !== 'string' || !has(raw.kind)) return null;
    return { kind: raw.kind, ...cleanOptions(raw) };
  }

  const number = (value, low, high, fallback) => (typeof value === 'number' && Number.isFinite(value) ? Math.min(high, Math.max(low, value)) : fallback);

  // The file for a scenario. `graph` nodes are { label, x, y, model? }, edges { u, v, w }.
  function toFile({ graph, source, target, scene, algorithm }) {
    return {
      format: FORMAT,
      version: 1,
      algorithm: algorithm || undefined,
      directed: !!graph.directed,
      source,
      target,
      nodes: graph.nodes.map(n => (n.model ? { label: n.label, x: Math.round(n.x), y: Math.round(n.y), model: n.model } : { label: n.label, x: Math.round(n.x), y: Math.round(n.y) })),
      edges: graph.edges.map(e => [e.u, e.v, e.w]),
      scene: scene || null,
    };
  }

  // Read a scenario file (already parsed from JSON). `has(kind)` says whether a model exists.
  // Returns { graph, source, target, scene, algorithm } or throws an Error with a reason to show.
  function fromFile(data, has) {
    if (!data || typeof data !== 'object' || data.format !== FORMAT) throw new Error(t('This is not a Stepgraph scenario.'));
    if (!Array.isArray(data.nodes) || !Array.isArray(data.edges)) throw new Error(t('The scenario has no vertices or edges.'));
    if (data.nodes.length > LIMITS.nodes) throw new Error(t('The scenario has more than {n} vertices.', { n: LIMITS.nodes }));
    if (data.edges.length > LIMITS.edges) throw new Error(t('The scenario has more than {n} edges.', { n: LIMITS.edges }));

    const used = new Set();
    const nodes = data.nodes.map((raw, i) => {
      const r = raw && typeof raw === 'object' ? raw : {};
      const base = cleanLabel(r.label) || String(i + 1);
      let label = base;
      for (let k = 2; used.has(label); k++) label = Array.from(base).slice(0, LIMITS.label - 4).join('') + ' ' + k;
      used.add(label);
      const node = { label, x: Math.round(number(r.x, 0, WIDTH, WIDTH / 2)), y: Math.round(number(r.y, 0, HEIGHT, HEIGHT / 2)) };
      const model = r.model ? cleanSpec(r.model, has) : null;
      if (model) node.model = model;
      return node;
    });

    const n = nodes.length;
    const seen = new Set();
    const edges = [];
    for (const raw of data.edges) {
      if (!Array.isArray(raw)) continue;
      const [u, v, w] = raw;
      if (!Number.isInteger(u) || !Number.isInteger(v) || u < 0 || v < 0 || u >= n || v >= n || u === v) continue;
      const key = data.directed ? u + '>' + v : Math.min(u, v) + '-' + Math.max(u, v);
      if (seen.has(key)) continue;
      seen.add(key);
      edges.push({ u, v, w: number(w, -LIMITS.weight, LIMITS.weight, 1) });
    }

    const endpoint = value => (Number.isInteger(value) && value >= -1 && value < n ? value : -1);
    let scene = null;
    if (data.scene && typeof data.scene === 'object') {
      const s = data.scene;
      const props = Array.isArray(s.props) ? s.props.slice(0, LIMITS.props) : [];
      scene = {
        theme: THEMES.some(t => t.id === s.theme) ? s.theme : 'custom',
        fallback: s.fallback ? cleanSpec(s.fallback, has) : null,
        edges: EDGE_STYLES.includes(s.edges) ? s.edges : 'link',
        tokens: s.tokens ? cleanSpec(s.tokens, has) : null,
        traveller: s.traveller ? cleanSpec(s.traveller, has) : null,
        props: props.map(p => {
          const kind = p && typeof p === 'object' && typeof p.kind === 'string' && has(p.kind) ? p.kind : null;
          return kind && { kind, x: Math.round(number(p.x, 0, WIDTH, 0)), y: Math.round(number(p.y, 0, HEIGHT, 0)), opts: cleanOptions(p.opts) };
        }).filter(Boolean),
      };
      // Canvas units per unit of weight for the A* heuristic, kept from a demo with its own scale.
      const scale = number(s.scale, 1, 10000, 0);
      if (scale) scene.scale = scale;
    }
    return {
      graph: { directed: !!data.directed, nodes, edges },
      source: endpoint(data.source),
      target: endpoint(data.target),
      scene,
      algorithm: typeof data.algorithm === 'string' && /^[a-z0-9_-]{1,32}$/.test(data.algorithm) ? data.algorithm : null,
    };
  }

  // Share links carry the scenario after "#scenario=", as base64url of its JSON. The part after
  // "#" is not sent to the server.
  const SHARE_PREFIX = '#scenario=';
  function encodeShare(file) {
    const bytes = new TextEncoder().encode(JSON.stringify(file));
    let binary = '';
    for (let i = 0; i < bytes.length; i += 0x8000) binary += String.fromCharCode(...bytes.subarray(i, i + 0x8000));
    return btoa(binary).replace(/\+/g, '-').replace(/\//g, '_').replace(/=+$/, '');
  }
  function decodeShare(text) {
    if (typeof text !== 'string' || text.length > 2000000) throw new Error(t('The share link is too long.'));
    try {
      const binary = atob(text.replace(/-/g, '+').replace(/_/g, '/'));
      const bytes = Uint8Array.from(binary, c => c.charCodeAt(0));
      return JSON.parse(new TextDecoder().decode(bytes));
    } catch (error) {
      throw new Error(t('The share link is damaged or incomplete.'));
    }
  }

  window.STEPGRAPH_SCENES = {
    THEMES, PROPS, MODEL_NAMES, EDGE_STYLES, OBJECT_GROUPS, CONNECTIONS, LIMITS, SHARE_PREFIX,
    themeScene, cleanLabel, cleanSpec, toFile, fromFile, encodeShare, decodeShare,
  };
})();
