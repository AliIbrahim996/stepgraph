// Small 3D models for the real-world demos: a port, a warehouse, people, pipes, planes, a car…
// Drawn in SVG in a three-quarter view (like the vertex prisms): x = X − 0.4·Y, y = 0.55·Y − Z, so
// the top, front and right side of a block are visible and footprints line up with map grids.
// Colours come only from CSS variables (--mat-*), so both themes work; "state" paints with the
// vertex's state colour (--c), which keeps the algorithm readable on every model.
//
// window.STEPGRAPH_MODELS:
//   has(kind)                      is there a model of this kind
//   draw(group, kind, u, opts)     draw it into an SVG group, `u` screen pixels per model unit;
//                                  returns { height } in model units (for placing labels above)
//   ACTORS                         kinds that move (tokens and travellers), drawn facing right
(function () {
  'use strict';

  const NS = 'http://www.w3.org/2000/svg';
  const SHEAR = -0.4, SQUASH = 0.55;
  const BASE = 0.22; // height of the plate every vertex model stands on

  const colour = mat => (/^(#|rgb|var)/.test(mat) ? mat : mat === 'state' ? 'var(--c)' : `var(--mat-${mat})`);

  function builder(group, u) {
    const P = (X, Y, Z) => [(X + SHEAR * Y) * u, (SQUASH * Y - Z) * u];
    const pts = list => list.map(([X, Y, Z]) => P(X, Y, Z).map(v => v.toFixed(1)).join(',')).join(' ');
    const add = (tag, attrs, mat, shade) => {
      const el = document.createElementNS(NS, tag);
      for (const [key, value] of Object.entries(attrs)) el.setAttribute(key, value);
      el.setAttribute('class', 'mf ' + shade);
      el.style.setProperty('--m', colour(mat));
      group.appendChild(el);
      return el;
    };
    const ellipse = (X, Y, Z, r) => {
      const [cx, cy] = P(X, Y, Z);
      return { cx, cy, rx: r * u * 1.06, ry: r * u * SQUASH };
    };
    const b = {
      u, P,
      poly(corners, mat, shade = 'mt') { return add('polygon', { points: pts(corners) }, mat, shade); },
      box(x, y, z, w, d, h, mat, top = mat) {
        const x0 = x - w / 2, x1 = x + w / 2, y0 = y - d / 2, y1 = y + d / 2, z1 = z + h;
        b.poly([[x1, y0, z], [x1, y1, z], [x1, y1, z1], [x1, y0, z1]], mat, 'mr');
        b.poly([[x0, y1, z], [x1, y1, z], [x1, y1, z1], [x0, y1, z1]], mat, 'ml');
        b.poly([[x0, y0, z1], [x1, y0, z1], [x1, y1, z1], [x0, y1, z1]], top, 'mt');
      },
      // A flat panel on a front face (constant Y) or a right face (constant X): windows, doors, screens.
      front(x0, x1, z0, z1, y, mat) { return b.poly([[x0, y, z0], [x1, y, z0], [x1, y, z1], [x0, y, z1]], mat, 'mp'); },
      side(y0, y1, z0, z1, x, mat) { return b.poly([[x, y0, z0], [x, y1, z0], [x, y1, z1], [x, y0, z1]], mat, 'mp'); },
      cyl(x, y, z, r, h, mat, top = mat) {
        const lo = ellipse(x, y, z, r), hi = ellipse(x, y, z + h, r);
        add('path', {
          d: `M${hi.cx - hi.rx},${hi.cy} L${lo.cx - lo.rx},${lo.cy} A${lo.rx},${lo.ry} 0 0 0 ${lo.cx + lo.rx},${lo.cy} L${hi.cx + hi.rx},${hi.cy} Z`,
        }, mat, 'ml');
        add('ellipse', hi, top, 'mt');
      },
      cone(x, y, z, r, h, mat) {
        const lo = ellipse(x, y, z, r);
        const [ax, ay] = P(x, y, z + h);
        add('path', { d: `M${lo.cx - lo.rx},${lo.cy} A${lo.rx},${lo.ry} 0 0 0 ${lo.cx + lo.rx},${lo.cy} L${ax},${ay} Z` }, mat, 'ml');
      },
      ball(x, y, z, r, mat) {
        const [cx, cy] = P(x, y, z);
        add('circle', { cx, cy, r: r * u }, mat, 'mt');
        add('circle', { cx: cx - r * u * 0.3, cy: cy - r * u * 0.35, r: r * u * 0.35 }, '#fff', 'shine');
      },
      // A gable roof over a block, ridge running left to right.
      roof(x, y, z, w, d, rh, mat) {
        const x0 = x - w / 2, x1 = x + w / 2, y0 = y - d / 2, y1 = y + d / 2;
        b.poly([[x0, y0, z], [x1, y0, z], [x1, y, z + rh], [x0, y, z + rh]], mat, 'ml');
        b.poly([[x1, y0, z], [x1, y1, z], [x1, y, z + rh]], mat, 'mr');
        b.poly([[x0, y1, z], [x1, y1, z], [x1, y, z + rh], [x0, y, z + rh]], mat, 'mt');
      },
    };
    return b;
  }

  // ---- Parts used by several models

  const plate = b => b.box(0, 0, 0, 2.0, 2.0, BASE, 'state');
  const Z = BASE;

  function person(b, x, y, z, shirt, extra) {
    b.cyl(x, y, z, 0.3, 0.68, shirt);
    b.ball(x, y, z + 0.92, 0.25, 'skin');
    if (extra === 'cap') b.cyl(x, y, z + 1.08, 0.24, 0.1, 'navy');
    if (extra === 'hair') b.cyl(x, y, z + 1.06, 0.2, 0.08, 'wood');
    return z + 1.2;
  }
  function house(b, x, y, z, s, wall = 'wall', roofMat = 'roof') {
    b.box(x, y, z, 1.1 * s, 0.9 * s, 0.6 * s, wall);
    b.front(x - 0.12 * s, x + 0.12 * s, z, z + 0.36 * s, y + 0.45 * s, 'dark');
    b.roof(x, y, z + 0.6 * s, 1.24 * s, 1.0 * s, 0.42 * s, roofMat);
    return z + 1.02 * s;
  }
  function tower(b, x, y, z, w, h, mat = 'wall2') {
    b.box(x, y, z, w, w, h, mat);
    for (let k = 0.25; k < h - 0.2; k += 0.32) {
      b.front(x - w * 0.36, x + w * 0.36, z + k, z + k + 0.14, y + w / 2, 'glass');
      b.side(y - w * 0.36, y + w * 0.36, z + k, z + k + 0.14, x + w / 2, 'glass');
    }
    return z + h;
  }
  function tree(b, x, y, z, s = 1) {
    b.cyl(x, y, z, 0.09 * s, 0.4 * s, 'wood');
    b.ball(x, y, z + 0.62 * s, 0.34 * s, 'leaf');
    b.ball(x + 0.18 * s, y + 0.12 * s, z + 0.48 * s, 0.24 * s, 'leaf');
    return z + 0.96 * s;
  }

  // ---- Vertex models. Each draws on the state-coloured plate and returns its height.

  const MODELS = {
    tile(b) { plate(b); return Z; },
    crossing(b) {
      plate(b);
      b.box(0, 0, Z, 2.0, 0.7, 0.01, 'road');
      b.box(0, 0, Z, 0.7, 2.0, 0.01, 'road');
      return Z;
    },
    start(b) {
      plate(b);
      b.cyl(0, 0, Z, 0.7, 0.04, 'state', 'paper');
      b.cyl(0, 0, Z + 0.04, 0.5, 0.02, 'state');
      return Z + 0.1;
    },
    beacon(b) {
      plate(b);
      b.cyl(0, 0, Z, 0.62, 0.22, 'metal');
      b.cyl(0, 0, Z + 0.22, 0.3, 0.75, 'state', 'paper');
      b.ball(0, 0, Z + 1.15, 0.24, 'state');
      return Z + 1.4;
    },
    port(b) {
      plate(b);
      b.cyl(-0.75, -0.7, Z, 0.08, 1.7, 'metal');
      b.box(-0.2, -0.7, Z + 1.7, 1.5, 0.16, 0.14, 'amber');
      b.box(0.35, -0.7, Z + 1.2, 0.04, 0.04, 0.5, 'dark');
      b.box(-0.45, 0.3, Z, 0.85, 0.7, 0.45, 'c1');
      b.box(0.5, 0.3, Z, 0.85, 0.7, 0.45, 'c2');
      b.box(0, 0.3, Z + 0.45, 0.85, 0.7, 0.45, 'c3');
      return Z + 1.9;
    },
    warehouse(b) {
      plate(b);
      b.box(0, 0, Z, 1.8, 1.3, 0.7, 'wall');
      b.front(-0.3, 0.3, Z, Z + 0.48, 0.65, 'dark');
      b.front(-0.75, -0.45, Z + 0.35, Z + 0.55, 0.65, 'glass');
      b.front(0.45, 0.75, Z + 0.35, Z + 0.55, 0.65, 'glass');
      b.roof(0, 0, Z + 0.7, 1.94, 1.42, 0.45, 'roof2');
      return Z + 1.2;
    },
    junction(b) {
      MODELS.crossing(b);
      b.cyl(0.62, -0.62, Z, 0.07, 1.25, 'metal');
      b.box(0.62, -0.62, Z + 1.25, 0.3, 0.26, 0.62, 'dark');
      b.ball(0.58, -0.47, Z + 1.75, 0.08, 'red');
      b.ball(0.58, -0.47, Z + 1.56, 0.08, 'amber');
      b.ball(0.58, -0.47, Z + 1.37, 0.08, 'green');
      return Z + 1.9;
    },
    person(b, o) { plate(b); return person(b, 0, 0, Z, o.shirt || 'blue', 'hair'); },
    pilot(b) {
      plate(b);
      b.box(0.55, -0.45, Z, 0.5, 0.35, 0.4, 'dark');
      return person(b, -0.15, 0.1, Z, 'navy', 'cap');
    },
    desk(b) {
      plate(b);
      b.box(-0.62, 0.1, Z, 0.1, 0.8, 0.5, 'dark');
      b.box(0.62, 0.1, Z, 0.1, 0.8, 0.5, 'dark');
      b.box(0, 0.1, Z + 0.5, 1.5, 0.9, 0.1, 'wood');
      b.box(0, -0.15, Z + 0.6, 0.1, 0.1, 0.14, 'dark');
      b.box(0, -0.15, Z + 0.74, 0.9, 0.08, 0.52, 'dark');
      b.front(-0.38, 0.38, Z + 0.8, Z + 1.2, -0.11, 'glass');
      b.box(0.35, 0.3, Z + 0.6, 0.35, 0.25, 0.03, 'paper');
      return Z + 1.3;
    },
    pixel(b, o) {
      const grey = Math.round(255 * (1 - (Number(o.shade) || 0) / 10));
      plate(b);
      b.box(0, 0, Z, 1.8, 1.8, 0.35, `rgb(${grey},${grey},${grey})`);
      return Z + 0.4;
    },
    floor(b) {
      plate(b);
      b.box(0, 0, Z, 1.9, 1.4, 0.95, 'wall');
      for (let k = 0; k < 3; k++) b.front(-0.78 + k * 0.58, -0.4 + k * 0.58, Z + 0.32, Z + 0.68, 0.7, 'glass');
      b.side(-0.45, 0.4, Z + 0.32, Z + 0.68, 0.95, 'glass');
      b.box(0, 0, Z + 0.95, 2.0, 1.5, 0.08, 'wall2');
      return Z + 1.05;
    },
    stairs(b) {
      plate(b);
      for (let k = 3; k >= 0; k--) b.box(0.6 - k * 0.4, 0, Z, 0.4, 1.4, 0.25 * (k + 1), 'stone', 'wall');
      return Z + 1.05;
    },
    exit(b) {
      plate(b);
      b.box(0, -0.35, Z, 1.7, 0.45, 1.15, 'wall');
      b.front(-0.3, 0.3, Z, Z + 0.8, -0.12, 'green');
      b.front(-0.28, 0.28, Z + 0.9, Z + 1.06, -0.12, 'go');
      return Z + 1.2;
    },
    flag(b) {
      plate(b);
      b.cyl(-0.3, 0, Z, 0.06, 1.65, 'metal');
      b.poly([[-0.3, 0, Z + 1.65], [0.65, 0, Z + 1.42], [-0.3, 0, Z + 1.18]], 'go', 'mt');
      person(b, 0.45, 0.55, Z, 'amber');
      return Z + 1.7;
    },
    project(b, o) {
      plate(b);
      b.box(-0.15, -0.1, Z, 1.15, 0.14, 1.35, 'paper');
      b.front(-0.6, 0.3, Z + 1.05, Z + 1.22, -0.03, o.accent || 'blue');
      for (let k = 0; k < 3; k++) b.front(-0.6, 0.15 - k * 0.15, Z + 0.35 + k * 0.2, Z + 0.43 + k * 0.2, -0.03, 'ink');
      b.cyl(0.6, 0.55, Z, 0.3, 0.12, 'gold');
      b.cyl(0.6, 0.55, Z + 0.12, 0.3, 0.12, 'gold');
      return Z + 1.4;
    },
    server(b) {
      plate(b);
      b.box(0, 0, Z, 0.95, 0.85, 1.55, 'dark');
      for (let k = 0; k < 4; k++) {
        b.front(-0.38, 0.38, Z + 0.25 + k * 0.32, Z + 0.33 + k * 0.32, 0.425, 'metal');
        b.front(0.22, 0.32, Z + 0.25 + k * 0.32, Z + 0.33 + k * 0.32, 0.43, 'go');
      }
      return Z + 1.6;
    },
    licence(b) {
      plate(b);
      b.box(0, 0, Z, 1.3, 0.12, 0.9, 'paper');
      for (let k = 0; k < 2; k++) b.front(-0.5, 0.1, Z + 0.45 + k * 0.2, Z + 0.52 + k * 0.2, 0.06, 'ink');
      b.ball(0.35, 0.08, Z + 0.3, 0.15, 'gold');
      return Z + 0.95;
    },
    gpu(b) {
      plate(b);
      b.box(0, 0, Z, 1.7, 1.5, 0.12, 'board');
      b.box(0, 0, Z + 0.12, 0.85, 0.75, 0.22, 'dark');
      b.cyl(0, 0, Z + 0.34, 0.28, 0.06, 'metal');
      for (let k = -1; k <= 1; k++) b.box(k * 0.5, 0.75, Z, 0.18, 0.08, 0.16, 'gold');
      return Z + 0.45;
    },
    reservoir(b) {
      plate(b);
      b.cyl(0, 0, Z, 0.95, 0.6, 'stone');
      b.cyl(0, 0, Z + 0.6, 0.78, 0.01, 'water');
      return Z + 0.65;
    },
    pump(b) {
      plate(b);
      b.box(-0.3, -0.1, Z, 1.0, 1.0, 0.75, 'wall');
      b.front(-0.55, -0.25, Z, Z + 0.45, 0.4, 'dark');
      b.roof(-0.3, -0.1, Z + 0.75, 1.1, 1.1, 0.3, 'roof2');
      b.cyl(0.6, 0.3, Z, 0.3, 0.85, 'pipe');
      b.box(0.3, 0.3, Z + 0.45, 0.6, 0.14, 0.14, 'pipe');
      return Z + 1.1;
    },
    watertower(b) {
      plate(b);
      for (const [x, y] of [[-0.45, -0.45], [0.45, -0.45], [-0.45, 0.45], [0.45, 0.45]]) b.box(x, y, Z, 0.09, 0.09, 0.9, 'metal');
      b.cyl(0, 0, Z + 0.9, 0.72, 0.6, 'tank');
      b.cone(0, 0, Z + 1.5, 0.78, 0.35, 'roof2');
      return Z + 1.9;
    },
    houses(b) {
      plate(b);
      house(b, -0.45, -0.45, Z, 0.75, 'wall', 'roof');
      house(b, 0.5, -0.25, Z, 0.7, 'wall2', 'roof2');
      house(b, -0.1, 0.5, Z, 0.8, 'wall', 'roof');
      return Z + 0.85;
    },
    scoreboard(b) {
      plate(b);
      b.box(-0.55, -0.1, Z, 0.1, 0.1, 0.5, 'metal');
      b.box(0.55, -0.1, Z, 0.1, 0.1, 0.5, 'metal');
      b.box(0, -0.1, Z + 0.5, 1.6, 0.2, 0.85, 'dark');
      b.front(-0.7, -0.06, Z + 0.62, Z + 1.25, 0, 'red');
      b.front(0.06, 0.7, Z + 0.62, Z + 1.25, 0, 'blue');
      return Z + 1.4;
    },
    pennant(b, o) {
      plate(b);
      b.cyl(-0.4, 0.1, Z, 0.06, 1.6, 'metal');
      b.poly([[-0.4, 0.1, Z + 1.6], [0.7, 0.1, Z + 1.35], [-0.4, 0.1, Z + 1.05]], o.colour || 'red', 'mt');
      b.ball(0.45, 0.6, Z + 0.25, 0.25, 'paper');
      return Z + 1.65;
    },
    plane(b) {
      plate(b);
      b.box(0.1, -0.55, Z + 0.45, 0.55, 0.85, 0.07, 'paper', 'wall');
      b.box(-0.8, 0, Z + 0.55, 0.32, 0.08, 0.5, 'state');
      b.box(0, 0, Z + 0.35, 1.9, 0.36, 0.34, 'paper', 'wall');
      b.front(0.72, 0.88, Z + 0.47, Z + 0.62, 0.18, 'glass');
      b.box(0.1, 0.55, Z + 0.45, 0.55, 0.85, 0.07, 'paper', 'wall');
      b.box(-0.1, 0.4, Z, 0.06, 0.06, 0.4, 'dark');
      return Z + 1.1;
    },
    home(b) { plate(b); return house(b, 0, 0, Z, 1.3, 'wall', 'roof'); },
    office(b) { plate(b); return tower(b, 0, 0, Z, 1.15, 2.1, 'glasstower'); },
    building(b, o) { plate(b); return tower(b, 0, 0, Z, o.w || 1.2, o.h || 1.2, o.mat || 'wall2'); },
    park(b) { plate(b); tree(b, -0.4, -0.3, Z, 1); tree(b, 0.45, 0.35, Z, 0.8); return Z + 1; },
    pond(b) {
      plate(b);
      b.cyl(0, 0, Z, 0.85, 0.06, 'stone');
      b.cyl(0, 0, Z + 0.06, 0.72, 0.01, 'water');
      tree(b, 0.75, -0.6, Z, 0.7);
      return Z + 0.7;
    },
    barn(b) {
      plate(b);
      b.box(0, 0, Z, 1.6, 1.2, 0.75, 'roof');
      b.front(-0.3, 0.3, Z, Z + 0.55, 0.6, 'wood');
      b.roof(0, 0, Z + 0.75, 1.72, 1.32, 0.5, 'dark');
      b.cyl(1.0, -0.5, Z, 0.25, 1.2, 'metal');
      return Z + 1.3;
    },
    city(b) {
      plate(b);
      tower(b, -0.5, -0.45, Z, 0.7, 2.0, 'glasstower');
      tower(b, 0.45, -0.3, Z, 0.6, 1.4, 'wall2');
      tower(b, -0.05, 0.45, Z, 0.65, 1.0, 'wall');
      return Z + 2.0;
    },
    sign(b) {
      plate(b);
      b.box(-0.55, 0, Z, 0.08, 0.08, 1.0, 'metal');
      b.box(0.55, 0, Z, 0.08, 0.08, 1.0, 'metal');
      b.box(0, 0, Z + 0.95, 1.5, 0.08, 0.55, 'sign');
      b.front(-0.6, 0.6, Z + 1.18, Z + 1.24, 0.05, 'paper');
      return Z + 1.5;
    },
    door(b, o) {
      plate(b);
      b.box(-0.6, 0, Z, 0.3, 0.3, 1.2, 'stone', 'wall');
      b.box(0.6, 0, Z, 0.3, 0.3, 1.2, 'stone', 'wall');
      b.box(0, 0, Z + 1.2, 1.5, 0.32, 0.22, 'stone', 'wall');
      b.front(-0.45, 0.45, Z, Z + 1.2, 0.0, o.open ? 'go' : 'dark');
      return Z + 1.45;
    },
    chest(b) {
      plate(b);
      b.box(0, 0, Z, 1.1, 0.8, 0.5, 'wood');
      b.box(0, 0, Z + 0.5, 1.12, 0.82, 0.22, 'gold');
      b.front(-0.08, 0.08, Z + 0.3, Z + 0.55, 0.41, 'dark');
      return Z + 0.8;
    },
    dock(b) {
      plate(b);
      b.box(0, 0, Z, 1.6, 1.6, 0.05, 'amber');
      b.box(0, 0, Z + 0.05, 1.3, 1.3, 0.02, 'state');
      return Z + 0.1;
    },
    station(b) {
      plate(b);
      b.box(0, 0, Z, 1.6, 0.9, 0.6, 'metal', 'wood');
      b.box(-0.35, 0, Z + 0.6, 0.5, 0.5, 0.4, 'cardboard');
      b.box(0.35, 0, Z + 0.6, 0.45, 0.45, 0.3, 'cardboard');
      return Z + 1.05;
    },
    pickup(b) {
      MODELS.crossing(b);
      return person(b, -0.55, 0.55, Z, 'amber', 'hair');
    },
    dropoff(b) {
      MODELS.crossing(b);
      b.cyl(0.6, -0.6, Z, 0.06, 1.5, 'metal');
      b.poly([[0.6, -0.6, Z + 1.5], [1.35, -0.6, Z + 1.3], [0.6, -0.6, Z + 1.1]], 'go', 'mt');
      return Z + 1.55;
    },

    // ---- Scenery: no plate, sized to fill a map cell.
    wall(b, o) { b.box(0, 0, 0, o.w || 3.4, o.d || 3.4, o.h || 1.6, 'stone', 'wall'); return 1.6; },
    shelf(b, o) {
      const w = o.w || 3.6;
      b.box(0, 0, 0, w, 1.3, 2.0, 'shelf', 'metal');
      for (let k = 0; k < 3; k++) {
        for (let i = 0; i < 4; i++) b.front(-w / 2 + 0.2 + i * (w - 0.3) / 4, -w / 2 + (i + 1) * (w - 0.3) / 4, 0.25 + k * 0.6, 0.6 + k * 0.6, 0.65, i % 2 ? 'cardboard' : 'c2');
      }
      return 2.0;
    },
    block(b, o) {
      const h = o.h || 1.5;
      b.box(0, 0, 0, o.w || 3.6, o.d || 2.4, 0.08, 'pavement');
      tower(b, -0.9, -0.3, 0.08, 1.4, h, o.mat || 'wall2');
      tower(b, 0.9, 0.2, 0.08, 1.2, h * 0.6, 'wall');
      if (o.tree) tree(b, 0.2, 0.85, 0.08, 0.8);
      return h;
    },
    cone(b) {
      b.box(0, 0, 0, 1.2, 0.5, 0.06, 'amber');
      for (const x of [-0.35, 0.35]) {
        b.cone(x, 0, 0.06, 0.2, 0.7, 'orange');
        b.cyl(x, 0, 0.3, 0.12, 0.1, 'paper');
      }
      return 0.8;
    },
    trees(b) {
      tree(b, -0.7, -0.4, 0, 1.3);
      tree(b, 0.6, -0.2, 0, 1.0);
      tree(b, -0.1, 0.6, 0, 1.15);
      return 1.3;
    },
    forklift(b) {
      b.box(0, 0, 0.12, 1.1, 0.7, 0.45, 'amber');
      b.box(-0.2, 0, 0.57, 0.5, 0.6, 0.5, 'glass', 'dark');
      b.box(0.7, 0, 0, 0.08, 0.6, 1.2, 'dark');
      b.box(0.95, 0, 0.1, 0.5, 0.5, 0.05, 'metal');
      return 1.2;
    },

    // ---- Actors: drawn facing right (+X) on no plate.
    truck(b) {
      b.box(-0.35, 0, 0.18, 1.3, 0.7, 0.7, 'c1', 'paper');
      b.box(0.62, 0, 0.18, 0.5, 0.66, 0.55, 'blue');
      b.side(-0.2, 0.2, 0.45, 0.68, 0.87, 'glass');
      for (const x of [-0.6, 0.6]) b.cyl(x, 0.36, 0, 0.16, 0.02, 'dark');
      return 1;
    },
    car(b, o) {
      b.box(0, 0, 0.12, 1.5, 0.75, 0.38, o.paint || 'red');
      b.box(-0.1, 0, 0.5, 0.85, 0.66, 0.32, 'glass', o.paint || 'red');
      if (o.taxi) b.box(-0.1, 0, 0.82, 0.3, 0.16, 0.1, 'paper');
      for (const x of [-0.45, 0.45]) b.cyl(x, 0.38, 0, 0.15, 0.02, 'dark');
      return 1;
    },
    robot(b) {
      b.cyl(0, 0, 0, 0.55, 0.12, 'dark');
      b.box(0, 0, 0.12, 0.9, 0.8, 0.5, 'robot');
      b.box(0, 0, 0.62, 0.5, 0.45, 0.32, 'metal');
      b.side(-0.12, 0.12, 0.72, 0.85, 0.25, 'go');
      return 1;
    },
    hero(b) { person(b, 0, 0, 0, 'red', 'hair'); b.box(0.32, 0.05, 0.25, 0.06, 0.06, 0.7, 'metal'); return 1.2; },
    walker(b) { return person(b, 0, 0, 0, 'go', 'hair'); },
    runner(b) { return person(b, 0, 0, 0, 'amber'); },
    drop(b) { b.cone(0, 0, 0.62, 0.34, 0.55, 'water'); b.ball(0, 0, 0.42, 0.34, 'water'); return 1.1; },
    coin(b) { b.cyl(0, 0, 0.15, 0.3, 0.1, 'gold'); return 0.3; },
    spark(b) { b.ball(0, 0, 0.3, 0.24, 'state'); return 0.5; },
  };

  const ACTORS = new Set(['truck', 'car', 'robot', 'hero', 'walker', 'runner', 'drop', 'coin', 'spark']);

  // Scenery and moving actors have no plate of their own. Used as a vertex they stand on the
  // state-coloured plate, shrunk where their footprint is wider than it.
  const ON_PLATE = { wall: 0.55, shelf: 0.5, block: 0.55, cone: 1, trees: 0.8, forklift: 1, truck: 1.1, car: 1.1, robot: 1.2, hero: 1.2, walker: 1.2 };

  window.STEPGRAPH_MODELS = {
    ACTORS,
    BASE,
    has: kind => Object.prototype.hasOwnProperty.call(MODELS, kind),
    draw(group, kind, u, opts = {}) {
      const height = MODELS[kind](builder(group, u), opts);
      return { height };
    },
    // Draw `kind` as a vertex: like draw, but anything without a plate gets one.
    drawVertex(group, kind, u, opts = {}) {
      const scale = ON_PLATE[kind];
      if (!scale) return this.draw(group, kind, u, opts);
      plate(builder(group, u));
      const top = group.ownerDocument.createElementNS(NS, 'g');
      top.setAttribute('transform', `translate(0,${(-BASE * u).toFixed(1)}) scale(${scale})`);
      group.appendChild(top);
      const height = MODELS[kind](builder(top, u), opts);
      return { height: BASE + height * scale };
    },
  };
})();
