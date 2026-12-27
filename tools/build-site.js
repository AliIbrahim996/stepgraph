#!/usr/bin/env node
// Builds the files search and answer engines read, in English and in Arabic (under web/ar/):
//   - web/learn/ and web/learn/<algorithm>/: one static page per algorithm, readable without
//     JavaScript, with a direct answer, steps, pseudocode (from the C++ core), uses and a FAQ;
//   - the <!-- seo --> block in web/index.html and web/app.html: canonical URL, language links,
//     social cards, favicon and JSON-LD structured data; the <!-- faq --> block on the landing page;
//   - web/ar/index.html and web/ar/app.html: the hand-written English pages with their text
//     swapped for the Arabic in tools/ar/site.js, right to left;
//   - web/sitemap.xml, web/robots.txt and web/llms.txt.
// The site address lives in tools/site.json: change it there (for a custom domain) and rerun.
// The Arabic text lives in tools/ar/ (pages, Learn articles, lessons) and web/js/ar.js and
// web/js/ar-demos.js (the interface, the catalogue and the demos). A missing or unused Arabic
// entry, or English left on an Arabic page, stops the build.
//
//   node tools/build-site.js          write the files (needs the wasm build in web/wasm)
//   node tools/build-site.js --check  fail if any file is out of date (used by CI)
'use strict';

const fs = require('fs');
const path = require('path');

const root = path.join(__dirname, '..');
const web = path.join(root, 'web');
const site = JSON.parse(fs.readFileSync(path.join(__dirname, 'site.json'), 'utf8'));
const content = require('./learn-content.js');
const { course, lessons } = require('./lessons.js');
const AR = require('./ar/site.js');
const AR_CONTENT = require('./ar/learn.js');
const AR_LESSONS = require('./ar/lessons.js');
const check = process.argv.includes('--check');

global.window = global;
require(path.join(web, 'js/ar.js'));
require(path.join(web, 'js/ar-demos.js'));
require(path.join(web, 'js/i18n.js'));
require(path.join(web, 'js/request.js'));
require(path.join(web, 'js/samples.js'));
require(path.join(web, 'js/applications.js'));
const arabicText = en => window.STEPGRAPH_I18N.translate(en, 'ar');

// Formulas in the Arabic text (O(V + E), 7 + 3 = 10) are wrapped in Unicode isolates so the
// right-to-left layout keeps them left to right. The English half of each page pair stays as it is.
{
  const { isolate } = window.STEPGRAPH_I18N;
  const deep = v => (typeof v === 'string' ? isolate(v)
    : typeof v === 'function' ? (...args) => isolate(v(...args))
      : Array.isArray(v) ? v.map(deep)
        : v && typeof v === 'object' ? Object.fromEntries(Object.entries(v).map(([k, x]) => [k, deep(x)])) : v);
  for (const id of Object.keys(AR_CONTENT)) AR_CONTENT[id] = deep(AR_CONTENT[id]);
  for (const id of Object.keys(AR_LESSONS.lessons)) AR_LESSONS.lessons[id] = deep(AR_LESSONS.lessons[id]);
  AR.ui = deep(AR.ui);
  AR.site = deep(AR.site);
  // A page pair may be a bare attribute (aria-label="..."): isolate text only, never tags or
  // attributes, or an attribute's name would get the marks and stop working.
  const textOnly = html => html.replace(/<[^>]*>|[\w:-]+="[^"]*"|\s+|[^<"\s][^<"]*/g, part => (/^(<|[\w:-]+=")/.test(part) ? part : isolate(part)));
  for (const file of Object.keys(AR.pages)) AR.pages[file] = AR.pages[file].map(([en, ar]) => [en, textOnly(ar)]);
}

const esc = text => String(text).replace(/&/g, '&amp;').replace(/</g, '&lt;').replace(/>/g, '&gt;').replace(/"/g, '&quot;');
const url = rel => site.url + rel;
const jsonld = data => '<script type="application/ld+json">' + JSON.stringify(data, null, 1).replace(/</g, '\\u003c') + '</script>';
const ORG = { '@type': 'Organization', '@id': url('#org'), name: site.author, alternateName: site.handle };
const firstSentence = text => text.split('. ')[0].replace(/\.$/, '');

// ---- Languages

// The words the generated pages use. Arabic: tools/ar/site.js `ui`, with the same keys.
const UI_EN = {
  menu: 'Menu', home: 'Home', simulator: 'Simulator', learn: 'Learn', uses: 'Real-world uses', sections: 'Sections',
  homePage: 'Stepgraph home page', themeLabel: 'Switch between dark and light theme', themeTitle: 'Dark / light theme',
  by: 'by', reportBug: 'Report a bug', breadcrumb: 'Breadcrumb',
  steps: n => `${n} steps`, article: 'article', stepLabel: (i, label) => `Step ${i}: ${label}`,
  stepOf: (i, n) => `Step ${i} of ${n}`, tags: { Concept: 'Concept', Watch: 'Watch', Recap: 'Recap' },
  course: 'Course', lessonTitle: (name, n) => `Lesson: ${name} in ${n} steps`, openSimulator: 'Open in the simulator →',
  sceneTitle: name => `Animated scene of ${name} (the step text below describes it)`,
  sceneFallback: 'The animated scene needs JavaScript and WebAssembly. The steps below still tell the whole story.',
  replay: 'Replay', back: '← Back', next: 'Next →', lessonSteps: 'Lesson steps', closeCourse: 'Close the course',
  progress: 'Progress', resetProgress: 'Reset progress',
  run: name => `Run ${name} in the simulator →`, seeUses: 'See it solve real problems',
  complexity: 'Complexity', category: 'Category', inOneLine: 'In one line',
  whenTo: name => `When to use ${name}`, howWorks: name => `How ${name} works, step by step`,
  pseudocode: 'Pseudocode', pseudocodeNote: name => `This is the exact pseudocode the simulator highlights, line by line, while ${name} runs.`,
  demosIntro: 'Interactive demos in Stepgraph:', faq: 'Frequently asked questions', related: 'Related algorithms',
  learnTitle: 'Learn algorithms visually: BFS, Dijkstra, A*, AES, RSA, k-means, neural networks and more',
  learnDescription: n => `${n} algorithms explained with step-by-step visualizations, pseudocode, complexity, real-world uses and FAQs: BFS, DFS, cycle detection, Dijkstra, A*, greedy search, max flow, disjoint paths, N-queens, TSP, the Caesar and Vigenère ciphers, AES, RSA, Diffie-Hellman, digital signatures, password hashing, Merkle trees, k-means clustering, the perceptron, minimax, a tiny neural network, Q-learning, and decision trees.`,
  learnHeading: 'Every algorithm, explained step by step',
  tracks: {
    foundations: ['Foundations', 'Start here: algorithms, searching, data structures, sorting, graphs and trees, plus the basics of security and AI.'],
    graphs: ['Graphs', 'Searches, shortest paths, flow and puzzles.'],
    security: ['Security', 'Ciphers, keys, hashes and signatures.'],
    ai: ['AI', 'Planning ahead, finding groups and learning from examples.'],
  },
  learnLead: 'Each page answers what the algorithm does, when to use it and how it works step by step, with the pseudocode the simulator runs, its complexity, real-world uses and common questions.',
  runIt: 'Run it →', howItWorks: 'How it works',
  landingTitle: 'Stepgraph: watch algorithms think, step by step',
  simulatorTitle: 'Stepgraph simulator: graph, security and AI algorithms step by step',
  simulatorDescription: 'Draw a graph or a real-world scenario and run BFS, DFS, Dijkstra, A*, max flow, N-queens, the travelling salesman, AES, RSA, k-means or a tiny neural network step by step, with pseudocode and explanations.',
  ogAlt: `${site.name}: watch graph algorithms think, step by step`,
  learningType: 'Interactive visualization and explanation', level: 'Beginner to intermediate',
  appOs: 'Any (web browser)', appNeeds: 'Requires JavaScript and WebAssembly',
};
for (const key of Object.keys(UI_EN)) if (!(key in AR.ui)) throw new Error(`tools/ar/site.js: ui has no "${key}"`);
for (const key of Object.keys(AR.ui)) if (!(key in UI_EN)) throw new Error(`tools/ar/site.js: ui "${key}" is not used`);

const LANGS = {
  en: { code: 'en', dir: 'ltr', base: '', locale: 'en_GB', ui: UI_EN, site },
  ar: { code: 'ar', dir: 'rtl', base: 'ar/', locale: 'ar_AR', ui: AR.ui, site: { ...site, ...AR.site } },
};
const OTHER = { en: 'ar', ar: 'en' };
const SWITCH = { en: { label: 'English', title: 'Read this page in English' }, ar: { label: 'العربية', title: 'اقرأ هذه الصفحة بالعربية' } };

// A page at `rel` (inside a language's folder) in language `L`: its address, and the way back to
// its language's root (`up`, for page links) and to web/ (`assets`, for shared CSS, JS, images).
function where(L, rel) {
  const up = '../'.repeat((rel.match(/\//g) || []).length);
  return { rel, href: L.base + rel, root: up || './', up, assets: up + (L.base ? '../' : '') };
}

// The other language's copy of the same page, as a link from this one.
const otherHref = (L, w) => (L.base ? w.up + '../' : w.up + LANGS[OTHER[L.code]].base) + w.rel;

const faqLd = (faq, id) => ({
  '@type': 'FAQPage', '@id': id,
  mainEntity: faq.map(([q, a]) => ({ '@type': 'Question', name: q, acceptedAnswer: { '@type': 'Answer', text: a } })),
});

// Canonical URL, language links, social cards, favicon and structured data for one page.
function seoBlock(L, w, { title, description, graph }) {
  const self = url(w.href);
  return [
    '<!-- seo: generated by tools/build-site.js -->',
    `<link rel="canonical" href="${esc(self)}">`,
    `<link rel="alternate" hreflang="en" href="${esc(url(w.rel))}">`,
    `<link rel="alternate" hreflang="ar" href="${esc(url(LANGS.ar.base + w.rel))}">`,
    `<link rel="alternate" hreflang="x-default" href="${esc(url(w.rel))}">`,
    `<link rel="icon" href="${w.assets}favicon.svg" type="image/svg+xml">`,
    `<link rel="apple-touch-icon" href="${w.assets}apple-touch-icon.png">`,
    '<meta name="theme-color" content="#121317">',
    `<meta property="og:type" content="website">`,
    `<meta property="og:site_name" content="${esc(site.name)}">`,
    `<meta property="og:locale" content="${L.locale}">`,
    `<meta property="og:locale:alternate" content="${LANGS[OTHER[L.code]].locale}">`,
    `<meta property="og:title" content="${esc(title)}">`,
    `<meta property="og:description" content="${esc(description)}">`,
    `<meta property="og:url" content="${esc(self)}">`,
    `<meta property="og:image" content="${esc(url('og.png'))}">`,
    '<meta property="og:image:width" content="1200">',
    '<meta property="og:image:height" content="630">',
    `<meta property="og:image:alt" content="${esc(L.ui.ogAlt)}">`,
    '<meta name="twitter:card" content="summary_large_image">',
    `<meta name="twitter:title" content="${esc(title)}">`,
    `<meta name="twitter:description" content="${esc(description)}">`,
    `<meta name="twitter:image" content="${esc(url('og.png'))}">`,
    jsonld({ '@context': 'https://schema.org', '@graph': graph }),
    '<!-- /seo -->',
  ].map(line => '  ' + line).join('\n');
}

const replaceBlock = (html, start, end, block, file) => {
  const a = html.indexOf(start), b = html.indexOf(end);
  if (a < 0 || b < 0) throw new Error(`${file}: missing ${start} ... ${end}`);
  const lineStart = html.lastIndexOf('\n', a) + 1;
  return html.slice(0, lineStart) + block + html.slice(b + end.length);
};

const homeUrl = L => url(L.base);
const WEBSITE = L => ({ '@type': 'WebSite', '@id': homeUrl(L) + '#website', url: homeUrl(L), name: site.name, description: L.site.description, inLanguage: L.code, publisher: { '@id': url('#org') } });
const APP = L => ({
  '@type': 'WebApplication', '@id': homeUrl(L) + '#app', name: site.name, url: url(L.base + 'app.html'),
  applicationCategory: 'EducationalApplication', operatingSystem: L.ui.appOs, browserRequirements: L.ui.appNeeds,
  description: L.site.description, isAccessibleForFree: true, offers: { '@type': 'Offer', price: '0', priceCurrency: 'USD' },
  author: { '@id': url('#org') }, inLanguage: L.code,
});

// ---- The header and footer every generated page shares

function header(L, w, active) {
  const S = L.ui;
  const tab = (href, label, key) => `<a href="${href}" class="tab${active === key ? ' active' : ''}"${active === key ? ' aria-current="page"' : ''}>${label}</a>`;
  const other = SWITCH[OTHER[L.code]];
  return `  <header class="top">
    <a class="brand" href="${w.root}" aria-label="${esc(S.homePage)}" translate="no">
      <svg class="logo" viewBox="0 0 32 32" aria-hidden="true">
        <path class="logoPath" d="M24 7 C10 7 8 13 16 16 C24 19 22 25 8 25" />
        <circle class="logoNode" cx="24" cy="7" r="3.2" />
        <circle class="logoNode" cx="16" cy="16" r="3.2" />
        <circle class="logoEnd" cx="8" cy="25" r="4.4" />
      </svg>
      <span class="brandName"><span class="mark">Step</span>graph</span>
    </a>
    <nav class="tabs" id="siteNav" popover aria-label="${esc(S.sections)}">
      ${tab(w.root, S.home, 'home')}
      ${tab(w.up + 'app.html', S.simulator, 'app')}
      ${tab(w.up + 'learn/', S.learn, 'learn')}
      ${tab(w.up + 'app.html#uses', S.uses, 'uses')}
    </nav>
    <div class="topRight">
      <a class="langSwitch" href="${otherHref(L, w)}" hreflang="${OTHER[L.code]}" lang="${OTHER[L.code]}" title="${esc(other.title)}" translate="no">${other.label}</a>
      <button type="button" id="theme" class="iconButton" aria-label="${esc(S.themeLabel)}" title="${esc(S.themeTitle)}">
        <svg viewBox="0 0 24 24" aria-hidden="true"><path d="M12 3a9 9 0 1 0 9 9 7 7 0 0 1-9-9z" /></svg>
      </button>
    <button type="button" class="iconButton menuButton" popovertarget="siteNav" aria-label="${esc(S.menu)}">
        <svg viewBox="0 0 24 24" aria-hidden="true"><path d="M4 7h16v1.8H4zM4 11.1h16v1.8H4zM4 15.2h16V17H4z" /></svg>
      </button>
    </div>
  </header>`;
}

const THEME_SCRIPT = `<script>
    (function () {
      let theme = null;
      try { theme = localStorage.getItem('stepgraph-theme'); } catch (e) { /* storage blocked */ }
      if (theme !== 'dark' && theme !== 'light') theme = matchMedia('(prefers-color-scheme: light)').matches ? 'light' : 'dark';
      document.documentElement.dataset.theme = theme;
    })();
  </script>`;
const TOGGLE_SCRIPT = `<script>
    document.getElementById('theme').addEventListener('click', function () {
      var theme = document.documentElement.dataset.theme === 'light' ? 'dark' : 'light';
      document.documentElement.dataset.theme = theme;
      try { localStorage.setItem('stepgraph-theme', theme); } catch (e) { /* private mode */ }
    });
  </script>`;

const credit = L => `<span class="credit"><span translate="no">${esc(site.name)}</span> ${esc(L.ui.by)} <b translate="no">${esc(site.author)}</b> · <span translate="no">${esc(site.handle)}</span> · <a class="bugLink" href="${esc(site.issues)}" target="_blank" rel="noopener">${esc(L.ui.reportBug)}</a></span>`;

function page(L, w, { title, description, graph, body, active, extraHead = '' }) {
  return `<!doctype html>
<html lang="${L.code}"${L.dir === 'rtl' ? ' dir="rtl"' : ''} data-theme="dark">
<head>
  <meta charset="utf-8">
  <meta name="viewport" content="width=device-width, initial-scale=1">
  <title>${esc(title)}</title>
  <meta name="description" content="${esc(description)}">
  ${THEME_SCRIPT}
  <link rel="stylesheet" href="${w.assets}style.css">
  <link rel="stylesheet" href="${w.assets}landing.css">
${extraHead}${seoBlock(L, w, { title, description, graph })}
</head>
<body class="landing learn">
${header(L, w, active)}

  <main>
${body}
  </main>

  <footer class="foot landingFoot">
    ${credit(L)}
  </footer>
  ${TOGGLE_SCRIPT}
</body>
</html>
`;
}

const breadcrumbs = (L, items) => ({
  '@type': 'BreadcrumbList',
  itemListElement: items.map(([name, rel], i) => ({ '@type': 'ListItem', position: i + 1, name, item: url(L.base + rel) })),
});

// ---- Arabic text: every entry present, nothing left over

function checkArabic(catalog) {
  const fields = ['title', 'short', 'meta', 'answer', 'when', 'steps', 'uses', 'faq'];
  for (const a of catalog) {
    const ar = AR_CONTENT[a.id];
    if (!ar) throw new Error(`tools/ar/learn.js has no entry for "${a.id}"`);
    for (const f of fields) if (!ar[f] || (Array.isArray(ar[f]) && !ar[f].length)) throw new Error(`tools/ar/learn.js, ${a.id}: missing ${f}`);
  }
  for (const id of Object.keys(AR_CONTENT)) if (!catalog.some(a => a.id === id)) throw new Error(`tools/ar/learn.js has an entry for "${id}", which the core does not have`);
  for (const id of Object.keys(lessons)) {
    const ar = AR_LESSONS.lessons[id], en = lessons[id].steps;
    if (!ar) throw new Error(`tools/ar/lessons.js has no lesson for "${id}"`);
    if (ar.length !== en.length) throw new Error(`tools/ar/lessons.js, ${id}: ${ar.length} steps, but tools/lessons.js has ${en.length}`);
    ar.forEach((s, i) => { for (const f of ['label', 'title', 'text']) if (!s[f]) throw new Error(`tools/ar/lessons.js, ${id} step ${i + 1}: missing ${f}`); });
  }
  for (const id of Object.keys(AR_LESSONS.lessons)) if (!lessons[id]) throw new Error(`tools/ar/lessons.js has a lesson for "${id}", which tools/lessons.js does not have`);
  for (const c of course) if (!AR_LESSONS.chapters[c.chapter]) throw new Error(`tools/ar/lessons.js: no Arabic name for the chapter "${c.chapter}"`);
  // The catalogue: every name and label with words in it needs Arabic.
  const ar = window.STEPGRAPH_I18N.localizeCatalog(catalog, 'ar');
  const latin = text => /[A-Za-z]{2,}/.test(text) && !/[\u0600-\u06FF]/.test(text);
  ar.forEach((a, i) => {
    const en = catalog[i];
    const miss = (what, text) => { throw new Error(`web/js/ar.js, catalog ${a.id}: no Arabic for the ${what} "${text}"`); };
    if (a.name === en.name) miss('name', en.name);
    if (a.description === en.description) miss('description', en.description);
    if (latin(a.category)) miss('category', a.category);
    if (a.complexity === en.complexity && /[a-z]{3,}/.test(en.complexity)) miss('complexity', en.complexity);
    if (a.weightName && latin(a.weightName)) miss('weight name', a.weightName);
    a.options.forEach(o => { if (latin(o.label)) miss('option', o.label); o.choices.forEach(c => { if (latin(c.label)) miss('choice', c.label); }); });
    a.inputs.forEach(x => {
      if (latin(x.label)) miss('input', x.label);
      for (const unit of [x.unit, ...Object.values(x.unitByMode || {})]) if (unit && latin(arabicText(unit))) miss('unit', unit);
    });
  });
}

// Every t('...') and tn(n, '...', '...') text in web/js has Arabic in web/js/ar.js or ar-demos.js,
// and every Arabic entry belongs to one.
function checkInterfaceText() {
  const used = new Set();
  const dir = path.join(web, 'js');
  const literal = "'((?:[^'\\\\]|\\\\.)*)'";
  for (const name of fs.readdirSync(dir).filter(f => f.endsWith('.js') && !/^(ar|ar-demos|i18n)\.js$/.test(f))) {
    const source = fs.readFileSync(path.join(dir, name), 'utf8');
    const unquote = s => s.replace(/\\(.)/g, '$1');
    for (const m of source.matchAll(new RegExp(`\\bt\\(\\s*${literal}`, 'g'))) used.add(unquote(m[1]));
    for (const m of source.matchAll(new RegExp(`\\btn\\([^,]+,\\s*${literal}\\s*,\\s*${literal}`, 'g'))) used.add(unquote(m[2]));
    for (const m of source.matchAll(/\bt\(\s*[`"]/g)) throw new Error(`web/js/${name}: t() needs a single-quoted text, near "${source.slice(m.index, m.index + 60)}"`);
  }
  // Catalogue words from the core go through translate() too.
  const missing = [...used].filter(en => !(en in window.STEPGRAPH_AR.ui));
  if (missing.length) throw new Error(`web/js/ar.js or ar-demos.js: no Arabic for\n  ${missing.slice(0, 20).join('\n  ')}`);
  return used;
}

// The Learn content in a language: English fields (slug, related), with the Arabic text over them.
const words = (L, id) => (L.code === 'ar' ? { ...content[id], ...AR_CONTENT[id] } : content[id]);
const catalogIn = (L, catalog) => (L.code === 'ar'
  ? window.STEPGRAPH_I18N.localizeCatalog(catalog, 'ar').map((a, i) => ({ ...a, pseudocode: catalog[i].pseudocode, lesson: catalog[i].lesson }))
  : catalog);

// ---- Lessons (tools/lessons.js)

// The request text for a lesson's example, as the simulator would build it.
function lessonRequest(algo, example) {
  const R = window.STEPGRAPH_REQUEST;
  const options = Object.fromEntries([...algo.options.map(o => [o.key, o.choices[0].id]), ...(algo.inputs || []).map(i => [i.key, i.default])]);
  if (example.demo) {
    const [algoId, useId] = example.demo.split('.');
    const group = window.STEPGRAPH_APPLICATIONS[algoId];
    const use = group && group.uses.find(u => u.id === useId);
    if (!use || algoId !== algo.id) throw new Error(`lesson ${algo.id}: unknown demo "${example.demo}"`);
    return R.requestText({ algorithm: algo.id, graph: R.graphFromSample(use.graph), source: use.graph.source, target: use.graph.target, options: { ...options, ...(use.options || {}) }, usesGraph: true });
  }
  if (!algo.usesGraph) return R.requestText({ algorithm: algo.id, graph: { directed: false }, source: -1, target: -1, options: { ...options, ...(example.options || {}) }, usesGraph: false });
  const s = window.STEPGRAPH_SAMPLES.find(x => x.id === (example.sample || window.STEPGRAPH_DEFAULT_SAMPLE[algo.id] || 'basic'));
  if (!s) throw new Error(`lesson ${algo.id}: unknown sample "${example.sample}"`);
  return R.requestText({
    algorithm: algo.id, graph: R.graphFromSample(s),
    source: example.source !== undefined ? example.source : s.source, target: example.target !== undefined ? example.target : s.target,
    options: { ...options, ...(example.options || {}) }, usesGraph: true,
  });
}

// Runs a lesson's example and checks every step against the trace; returns the steps with
// numeric ranges. Any problem stops the build with a message naming the lesson and step.
function checkLesson(core, algo, lesson) {
  const at = i => `tools/lessons.js, ${algo.id} step ${i + 1}`;
  const trace = JSON.parse(core.ccall('stepgraph_run', 'string', ['string'], [lessonRequest(algo, lesson.example)]));
  if (trace.error) throw new Error(`tools/lessons.js, ${algo.id}: the example does not run: ${trace.error}`);
  const last = trace.steps.length - 1;
  const steps = lesson.steps;
  if (steps.length < 4 || steps.length > 8) throw new Error(`tools/lessons.js, ${algo.id}: use 4-8 steps, not ${steps.length}`);
  if (steps[0].tag !== 'Concept') throw new Error(`${at(0)}: the first step must be a Concept step`);
  if (steps[steps.length - 1].tag !== 'Recap') throw new Error(`${at(steps.length - 1)}: the last step must be a Recap step`);
  return steps.map((step, i) => {
    for (const key of ['label', 'title', 'text', 'tag']) if (!step[key]) throw new Error(`${at(i)}: missing ${key}`);
    if (!['Concept', 'Watch', 'Recap'].includes(step.tag)) throw new Error(`${at(i)}: tag must be Concept, Watch or Recap`);
    const from = step.from === 'end' ? last : step.from, to = step.to === 'end' ? last : step.to;
    if (!Number.isInteger(from) || !Number.isInteger(to) || from < 0 || to > last || from > to)
      throw new Error(`${at(i)}: range ${step.from}-${step.to} does not fit the trace (steps 0-${last})`);
    const view = trace.views[trace.steps[to].view || 0];
    const focus = step.focus || {};
    for (const label of focus.labels || [])
      if (!view.nodes.some(n => n.label === label)) throw new Error(`${at(i)}: focus vertex "${label}" is not in the scene`);
    const columns = Math.max(0, ...view.nodes.map(n => n.x + 1));
    for (const col of focus.cols || [])
      if (!Number.isInteger(col) || col < 0 || col >= columns) throw new Error(`${at(i)}: focus column ${col} is not in the scene (0-${columns - 1})`);
    return { label: step.label, title: step.title, text: step.text, tag: step.tag, from, to, focus };
  });
}

// The lesson player above the article. Every step's text is in the HTML (the inactive ones
// hidden), so readers without JavaScript and crawlers get the whole lesson.
function lessonBlock(L, w, algo, catalog) {
  const S = L.ui;
  const text = L.code === 'ar' ? AR_LESSONS.lessons[algo.id] : null;
  const steps = algo.lesson.map((s, i) => (text ? { ...s, ...text[i] } : s));
  const order = course.flatMap(c => c.ids).filter(id => catalog.some(a => a.id === id && a.lesson));
  const nextId = order[order.indexOf(algo.id) + 1];
  const data = {
    id: algo.id, example: lessons[algo.id].example, steps,
    next: nextId ? { href: `${w.up}learn/${content[nextId].slug}/`, title: words(L, nextId).short } : null,
  };
  const chapters = course.map((c, ci) => {
    const items = c.ids.map(id => catalog.find(a => a.id === id)).filter(Boolean).map(a => {
      const current = a.id === algo.id ? ' aria-current="page"' : '';
      const count = a.lesson ? S.steps(a.lesson.length) : S.article;
      return `<li><a href="${w.up}learn/${content[a.id].slug}/" data-lesson="${a.lesson ? a.id : ''}" data-steps="${a.lesson ? a.lesson.length : 0}"${current}><span class="courseName">${esc(words(L, a.id).short)}</span><span class="courseCount">${count}</span></a></li>`;
    }).join('');
    const chapter = L.code === 'ar' ? AR_LESSONS.chapters[c.chapter] : c.chapter;
    return items ? `<li class="courseChapter"><p class="courseChapterName"><span>${String(ci + 1).padStart(2, '0')}</span> ${esc(chapter)}</p><ol>${items}</ol></li>` : '';
  }).join('\n          ');
  const name = words(L, algo.id).short;
  const pills = steps.map((s, i) => `<li><button type="button" class="lessonPill" data-step="${i + 1}" aria-label="${esc(S.stepLabel(i + 1, s.label))}"${i === 0 ? ' aria-current="step"' : ''}><span class="pillNum" aria-hidden="true">${i + 1}</span><span class="pillLabel">${esc(s.label)}</span></button></li>`).join('');
  const cards = steps.map((s, i) => `<section class="lessonStep" data-step="${i + 1}"${i ? ' hidden' : ''}>
            <p class="lessonMeta"><span class="lessonCount">${S.stepOf(i + 1, steps.length)}</span> <span class="lessonTag tag${s.tag}">${esc(S.tags[s.tag])}</span></p>
            <h3>${esc(s.title)}</h3>
            <p>${esc(s.text)}</p>
          </section>`).join('\n          ');
  return `      <section class="lesson" id="lesson" aria-labelledby="lessonTitle">
        <div class="lessonBar">
          <button type="button" class="courseButton" id="courseOpen" aria-controls="course" aria-expanded="false"><svg viewBox="0 0 24 24" aria-hidden="true"><path d="M4 6h16M4 12h16M4 18h10" /></svg>${esc(S.course)}</button>
          <h2 id="lessonTitle">${esc(S.lessonTitle(name, steps.length))}</h2>
          <a class="lessonOpen" href="${w.up}app.html?algo=${algo.id}">${esc(S.openSimulator)}</a>
        </div>
        <div class="lessonStage">
          <iframe class="lessonScene" id="lessonScene" title="${esc(S.sceneTitle(name))}" data-src="${w.up}app.html?embed=lesson" tabindex="-1"></iframe>
          <p class="lessonFallback" id="lessonFallback">${esc(S.sceneFallback)}</p>
          <button type="button" class="lessonReplay" id="lessonReplay" hidden><svg viewBox="0 0 24 24" aria-hidden="true"><path d="M4 12a8 8 0 1 0 2.3-5.7M4 4v5h5" /></svg>${esc(S.replay)}</button>
        </div>
        <div class="lessonCard">
          <div class="lessonSteps" aria-live="polite">
          ${cards}
          </div>
          <div class="lessonNav">
            <button type="button" class="button" id="lessonBack" disabled>${esc(S.back)}</button>
            <ol class="lessonPills" aria-label="${esc(S.lessonSteps)}">${pills}</ol>
            <button type="button" class="button primary" id="lessonNext">${esc(S.next)}</button>
          </div>
        </div>
      </section>
      <div class="courseShade" id="courseShade" hidden></div>
      <aside class="course" id="course" aria-label="${esc(S.course)}" hidden>
        <div class="courseHead">
          <p class="courseTitle">${esc(S.course)}</p>
          <button type="button" class="iconButton" id="courseClose" aria-label="${esc(S.closeCourse)}">×</button>
        </div>
        <ol class="courseList">
          ${chapters}
        </ol>
        <div class="courseFoot">
          <p class="courseProgress"><span>${esc(S.progress)}</span> <span id="courseCount">0 / 0</span></p>
          <div class="courseBar"><span id="courseBar"></span></div>
          <button type="button" class="linkButton" id="courseReset">${esc(S.resetProgress)}</button>
        </div>
      </aside>
      <script type="application/json" id="lessonData">${JSON.stringify(data).replace(/</g, '\\u003c')}</script>
${L.code === 'ar' ? `      <script src="${w.assets}js/ar.js" defer></script>\n` : ''}      <script src="${w.assets}js/i18n.js" defer></script>
      <script src="${w.assets}js/lesson.js" defer></script>
`;
}

// ---- One page per algorithm

function algorithmPage(L, algo, catalog) {
  const S = L.ui, my = words(L, algo.id);
  const w = where(L, `learn/${my.slug}/`);
  const apps = window.STEPGRAPH_APPLICATIONS[algo.id];
  const say = L.code === 'ar' ? arabicText : text => text;
  const demos = apps ? apps.uses.map(u => `<li><a href="${w.up}app.html?demo=${algo.id}.${u.id}">${esc(say(u.title))}</a>: ${esc(say(u.summary))}</li>`).join('\n          ') : '';
  const related = my.related.map(id => catalog.find(a => a.id === id)).filter(Boolean)
    .map(a => `<li><a href="${w.up}learn/${content[a.id].slug}/">${esc(words(L, a.id).short)}</a></li>`).join('\n          ');
  const body = `    <nav class="crumbs" aria-label="${esc(S.breadcrumb)}"><a href="${w.root}">${esc(S.home)}</a> / <a href="${w.up}learn/">${esc(S.learn)}</a> / <span>${esc(my.short)}</span></nav>
    <article class="learnPage">
      <p class="eyebrow">${esc(algo.category)}</p>
      <h1>${esc(my.title)}</h1>
      <p class="answer">${esc(my.answer)}</p>
${algo.lesson ? lessonBlock(L, w, algo, catalog) : ''}      <div class="ctas">
        <a class="button primary" href="${w.up}app.html?algo=${algo.id}">${esc(S.run(my.short))}</a>
${apps ? `        <a class="button" href="${w.up}app.html#uses">${esc(S.seeUses)}</a>` : ''}
      </div>
      <dl class="facts">
        <div><dt>${esc(S.complexity)}</dt><dd>${esc(algo.complexity)}</dd></div>
        <div><dt>${esc(S.category)}</dt><dd>${esc(algo.category)}</dd></div>
        <div><dt>${esc(S.inOneLine)}</dt><dd>${esc(firstSentence(algo.description))}.</dd></div>
      </dl>

      <h2>${esc(my.whenTitle || S.whenTo(my.short))}</h2>
      <ul>
          ${my.when.map(x => `<li>${esc(x)}</li>`).join('\n          ')}
      </ul>

      <h2>${esc(my.howTitle || S.howWorks(my.short))}</h2>
      <ol>
          ${my.steps.map(x => `<li>${esc(x)}</li>`).join('\n          ')}
      </ol>

      <h2>${esc(S.pseudocode)}</h2>
      <p>${esc(S.pseudocodeNote(my.short))}</p>
      <pre class="code" dir="ltr" translate="no"><code>${esc(algo.pseudocode.join('\n'))}</code></pre>

      <h2>${esc(S.uses)}</h2>
      <ul>
          ${my.uses.map(x => `<li>${esc(x)}</li>`).join('\n          ')}
      </ul>
${apps ? `      <p>${esc(S.demosIntro)}</p>
      <ul>
          ${demos}
      </ul>` : ''}

      <h2>${esc(S.faq)}</h2>
      <div class="faq">
          ${my.faq.map(([q, a]) => `<h3>${esc(q)}</h3>\n          <p>${esc(a)}</p>`).join('\n          ')}
      </div>

      <h2>${esc(S.related)}</h2>
      <ul class="related">
          ${related}
      </ul>
    </article>`;
  const self = url(w.href);
  const graph = [
    WEBSITE(L), ORG,
    {
      '@type': 'LearningResource', '@id': self + '#resource', url: self, name: my.title, headline: my.title,
      description: my.meta, abstract: my.answer, teaches: my.short, about: { '@type': 'Thing', name: my.short },
      learningResourceType: S.learningType, educationalLevel: S.level,
      inLanguage: L.code, isAccessibleForFree: true, author: { '@id': url('#org') }, isPartOf: { '@id': homeUrl(L) + '#website' },
    },
    faqLd(my.faq, self + '#faq'),
    breadcrumbs(L, [[S.home, ''], [S.learn, 'learn/'], [my.short, w.rel]]),
  ];
  const extraHead = algo.lesson ? `  <link rel="stylesheet" href="${w.assets}lesson.css">\n` : '';
  return { file: w.href, html: page(L, w, { title: `${my.title} | ${site.name}`, description: my.meta, graph, body, active: 'learn', extraHead }) };
}

// The catalogue under its four tracks: a heading, one line about it, and a grid of cards.
function tracks(L, catalog, gridClass, card) {
  return ['foundations', 'graphs', 'security', 'ai'].map(track => {
    const [name, about] = L.ui.tracks[track];
    const algos = catalog.filter(a => a.track === track);
    if (!algos.length) throw new Error(`no algorithm in the track "${track}"`);
    // A card names its category only where the track has several ("Security" on every card says nothing).
    const mixed = new Set(algos.map(a => a.category)).size > 1;
    return `<div class="trackHead" id="${track}"><h3>${esc(name)} <span>${algos.length}</span></h3><p>${esc(about)}</p></div>
      <div class="${gridClass}">
      ${algos.map(a => card(a, mixed ? `<p class="algoCat">${esc(a.category)}</p>\n        ` : '')).join('\n      ')}
      </div>`;
  }).join('\n      ');
}

function learnIndex(L, catalog) {
  const S = L.ui;
  const w = where(L, 'learn/');
  const title = S.learnTitle;
  const description = S.learnDescription(catalog.filter(a => a.track !== 'foundations').length);
  const cards = tracks(L, catalog, 'algoGrid learnGrid', (a, category) => {
    const my = words(L, a.id);
    return `<a class="algoCard learnCard" href="${w.up}learn/${my.slug}/">
        ${category}<h3>${esc(my.short)}</h3>
        <p>${esc(firstSentence(my.answer))}.</p>
        <p class="algoCost">${esc(a.complexity)}</p>
      </a>`;
  });
  const body = `    <nav class="crumbs" aria-label="${esc(S.breadcrumb)}"><a href="${w.root}">${esc(S.home)}</a> / <span>${esc(S.learn)}</span></nav>
    <section class="learnHub">
      <p class="eyebrow">${esc(S.learn)}</p>
      <h1>${S.learnHeading}</h1>
      <p class="lead">${esc(S.learnLead)}</p>
      ${cards}
    </section>`;
  const self = url(w.href);
  const graph = [
    WEBSITE(L), ORG,
    {
      '@type': 'CollectionPage', '@id': self + '#page', url: self, name: title, description, inLanguage: L.code, isPartOf: { '@id': homeUrl(L) + '#website' },
      mainEntity: { '@type': 'ItemList', itemListElement: catalog.map((a, i) => ({ '@type': 'ListItem', position: i + 1, name: words(L, a.id).short, url: url(L.base + `learn/${content[a.id].slug}/`) })) },
    },
    breadcrumbs(L, [[S.home, ''], [S.learn, w.rel]]),
  ];
  return { file: w.href, html: page(L, w, { title: `${title} | ${site.name}`, description, graph, body, active: 'learn' }) };
}

// Every real-world demo, one algorithm after another in turn, so the strip mixes them.
function demoList(L) {
  const groups = Object.entries(window.STEPGRAPH_APPLICATIONS).map(([algo, g]) => g.uses.map(u => ({
    algo, id: u.id, title: L.code === 'ar' ? arabicText(u.title) : u.title,
  })));
  const out = [];
  for (let i = 0; groups.some(g => i < g.length); i++) for (const g of groups) if (i < g.length) out.push(g[i]);
  return out;
}

// ---- The landing page and the simulator: only their generated blocks change

function landing(L, html, catalog) {
  const S = L.ui, w = where(L, '');
  const graph = [WEBSITE(L), ORG, APP(L), faqLd(L.site.faq, homeUrl(L) + '#faq')];
  html = replaceBlock(html, '<!-- seo', '<!-- /seo -->', seoBlock(L, w, { title: S.landingTitle, description: L.site.description, graph }), 'index.html');
  const faq = [
    '<!-- faq: generated by tools/build-site.js from tools/site.json -->',
    '<div class="faq">',
    ...L.site.faq.map(([q, a]) => `  <h3>${esc(q)}</h3>\n        <p>${esc(a)}</p>`),
    '</div>',
    '<!-- /faq -->',
  ].map(line => '      ' + line).join('\n');
  html = replaceBlock(html, '<!-- faq', '<!-- /faq -->', faq, 'index.html');
  const cards = [
    '<!-- algos: generated by tools/build-site.js -->',
    tracks(L, catalog, 'algoGrid', (a, category) => `<article class="algoCard">
        ${category}<h3><a class="cardLink" href="app.html?algo=${a.id}">${esc(words(L, a.id).short)}</a></h3>
        <p>${esc(firstSentence(words(L, a.id).answer))}.</p>
        <p class="algoCost">${esc(a.complexity)}</p>
        <p class="cardLinks"><span class="cardRun">${esc(S.runIt)}</span> <a class="cardMore" href="learn/${content[a.id].slug}/">${esc(S.howItWorks)}</a></p>
      </article>`),
    '<!-- /algos -->',
  ].map(line => '      ' + line).join('\n');
  html = replaceBlock(html, '<!-- algos', '<!-- /algos -->', cards, 'index.html');
  const demos = [
    '<!-- demos: generated by tools/build-site.js -->',
    ...demoList(L).map(d => `<a class="demoChip" href="app.html?demo=${d.algo}.${d.id}">${esc(d.title)}</a>`),
    '<!-- /demos -->',
  ].map(line => '        ' + line).join('\n');
  return replaceBlock(html, '<!-- demos', '<!-- /demos -->', demos, 'index.html');
}

function simulator(L, html) {
  const S = L.ui;
  return replaceBlock(html, '<!-- seo', '<!-- /seo -->',
    seoBlock(L, where(L, 'app.html'), { title: S.simulatorTitle, description: S.simulatorDescription, graph: [WEBSITE(L), ORG, APP(L)] }), 'app.html');
}

// ---- Arabic copies of the hand-written pages

// Swaps each [English, Arabic] pair of tools/ar/site.js `pages[file]` into the English page. Every
// English fragment must be found, so a changed English page stops the build until its Arabic is
// updated too.
function arabicCopy(file, html) {
  const pairs = AR.pages[file];
  if (!pairs) throw new Error(`tools/ar/site.js: no pages["${file}"]`);
  html = html.replace(/\r\n/g, '\n');
  for (const [en, ar] of pairs) {
    if (!html.includes(en)) throw new Error(`tools/ar/site.js, ${file}: this English text is no longer on the page, update its Arabic:\n  ${en}`);
    html = html.split(en).join(ar);
  }
  html = html.replace('<html lang="en"', '<html lang="ar" dir="rtl"');
  // Shared files live one folder up.
  html = html.replace(/(src|href)="((?:style|landing|lesson)\.css|js\/|wasm\/|favicon|apple-touch)/g, '$1="../$2');
  // The Arabic interface text loads before the scripts that use it.
  if (!html.includes('<script src="../js/i18n.js')) throw new Error(`web/${file} must load js/i18n.js`);
  html = html.replace('<script src="../js/i18n.js', '<script src="../js/ar.js"></script>\n  <script src="../js/ar-demos.js"></script>\n  <script src="../js/i18n.js');
  return html;
}

// English left on an Arabic page: text and visible attributes with Latin words and no Arabic,
// outside scripts, styles, code, SVG and anything marked translate="no".
function untranslated(html) {
  let text = html.replace(/<!--[\s\S]*?-->/g, '').replace(/<(script|style|svg|code|pre|kbd)\b[\s\S]*?<\/\1>/g, '');
  for (let before = ''; before !== text;) {
    before = text;
    text = text.replace(/<([a-z]+)\b[^>]*translate="no"[^>]*>(?:(?!<\1\b)[\s\S])*?<\/\1>/g, '');
  }
  const bad = [];
  // Three Latin letters in a row are English, except the names of the algorithms themselves.
  const NAMES = /\b(?:SHA-256|HMAC|PBKDF2|AES|RSA|OAEP|DBSCAN|PSS|ECDSA|ipad|opad)\b/g;
  const latin = s => /[A-Za-z]{3,}/.test(s.replace(NAMES, '')) && !/[\u0600-\u06FF]/.test(s);
  for (const m of text.matchAll(/>([^<>]+)</g)) if (latin(m[1].trim())) bad.push(m[1].trim());
  for (const m of text.matchAll(/\s(?:aria-label|title|placeholder|alt)="([^"]*)"/g)) if (latin(m[1])) bad.push(m[1]);
  for (const m of text.matchAll(/<meta (?:name|property)="(?:description|og:title|og:description|twitter:title|twitter:description|og:image:alt)" content="([^"]*)"/g)) if (latin(m[1])) bad.push(m[1]);
  const title = /<title>([^<]*)<\/title>/.exec(text);
  if (title && latin(title[1])) bad.push(title[1]);
  return [...new Set(bad)];
}

// The legend words of the C++ core (nodeLegend / edgeLegend, ternaries included) need Arabic in
// `legend` of web/js/ar.js, and every entry there must still be in the core.
function checkLegend() {
  const words = new Set();
  const walk = dir => fs.readdirSync(dir, { withFileTypes: true }).forEach(e => {
    const full = path.join(dir, e.name);
    if (e.isDirectory()) walk(full);
    else if (e.name.endsWith('.cpp')) {
      for (const line of fs.readFileSync(full, 'utf8').split('\n')) {
        if (!/\b(node|edge)Legend\("/.test(line)) continue;
        // Skip the state name and strings compared against (request.method == "exact").
        [...line.matchAll(/"((?:[^"\\]|\\.)*)"/g)].slice(1)
          .filter(m => !/[=!]=\s*$/.test(line.slice(0, m.index)))
          .forEach(m => words.add(m[1]));
      }
    }
  });
  walk(path.join(root, 'core/src'));
  const table = window.STEPGRAPH_AR.legend || {};
  const missing = [...words].filter(w => !(w in table));
  if (missing.length) throw new Error(`web/js/ar.js legend: no Arabic for\n  ${missing.join('\n  ')}`);
  const unused = Object.keys(table).filter(w => !words.has(w));
  if (unused.length) throw new Error(`web/js/ar.js legend: no longer in the core\n  ${unused.join('\n  ')}`);
}

// An attribute whose name carries direction marks stops working.
function marksInTags(html) {
  return [...html.matchAll(/<[^>]*>/g)].map(m => m[0].replace(/"[^"]*"/g, '""')).filter(tag => /[\u2066\u2069]/.test(tag));
}

// ---- Sitemap, robots, llms.txt

function sitemap(rels) {
  const entry = rel => {
    const alt = ['en', 'ar', 'x-default'].map(h => `\n    <xhtml:link rel="alternate" hreflang="${h}" href="${esc(url((h === 'ar' ? LANGS.ar.base : '') + rel))}"/>`).join('') + '\n  ';
    return `  <url><loc>${esc(url(rel))}</loc>${alt}</url>\n  <url><loc>${esc(url(LANGS.ar.base + rel))}</loc>${alt}</url>`;
  };
  return '<?xml version="1.0" encoding="UTF-8"?>\n<urlset xmlns="http://www.sitemaps.org/schemas/sitemap/0.9" xmlns:xhtml="http://www.w3.org/1999/xhtml">\n'
    + rels.map(entry).join('\n') + '\n</urlset>\n';
}

function robots() {
  return `# Every crawler is welcome, search engines and AI answer engines alike.
User-agent: *
Allow: /

Sitemap: ${url('sitemap.xml')}
`;
}

function llms(catalog) {
  return `# ${site.name}

> ${site.description}

${site.name} is made by ${site.author} (${site.handle}). Every algorithm is implemented in C++17, compiled to WebAssembly, and recorded as a trace of steps that the page plays back with the matching pseudocode line and a plain-language explanation. Users can also build real-world scenarios from 3D objects (roads, warehouses, pipes, people) and run any graph algorithm on them. Every page is also in Arabic, under ${url(LANGS.ar.base)}.

## Learn: one page per algorithm

${catalog.map(a => `- [${content[a.id].short}](${url(`learn/${content[a.id].slug}/`)}): ${firstSentence(content[a.id].answer)}.`).join('\n')}

## Use it

- [Simulator](${url('app.html')}): draw a graph or a scenario and run any algorithm step by step.
- [Real-world uses](${url('app.html#uses')}): demos for maximum flow (logistics, matching, image segmentation, evacuation, project selection, water networks, sports elimination, crew scheduling) and A* (navigation, games, warehouse robots, mazes, taxis, misleading heuristics).

## Facts

- Free, no sign-up, nothing to install; runs in any modern browser.
- Algorithms: ${catalog.map(a => content[a.id].short).join(', ')}.

## بالعربية

> ${LANGS.ar.site.description}

- [${AR.ui.simulator}](${url(LANGS.ar.base + 'app.html')})
- [${AR.ui.learn}](${url(LANGS.ar.base + 'learn/')})
${catalog.map(a => `- [${AR_CONTENT[a.id].short}](${url(LANGS.ar.base + `learn/${content[a.id].slug}/`)}): ${firstSentence(AR_CONTENT[a.id].answer)}.`).join('\n')}
`;
}

// Local CSS and JS are linked with ?v=<content hash>. GitHub Pages lets browsers cache files for
// ten minutes, so without it a fresh page could run with yesterday's script.
const crypto = require('crypto');
const versionCache = new Map();
function assetVersion(file) {
  if (!versionCache.has(file)) versionCache.set(file, crypto.createHash('sha256').update(fs.readFileSync(path.join(web, file), 'utf8').replace(/\r\n/g, '\n')).digest('hex').slice(0, 10));
  return versionCache.get(file);
}
// The core is built in CI, and two builds of the same code need not be byte-identical, so its
// version is a hash of the C++ sources and build files rather than of the built file.
let coreVersion;
function coreSourcesVersion() {
  if (coreVersion) return coreVersion;
  const hash = crypto.createHash('sha256');
  const walk = dir => {
    for (const entry of fs.readdirSync(dir, { withFileTypes: true }).sort((a, b) => (a.name < b.name ? -1 : a.name > b.name ? 1 : 0))) {
      const full = path.join(dir, entry.name);
      if (entry.isDirectory()) walk(full);
      else if (/\.(cpp|h)$/.test(entry.name)) hash.update(path.relative(root, full).replace(/\\/g, '/') + '\n' + fs.readFileSync(full, 'utf8').replace(/\r\n/g, '\n'));
    }
  };
  walk(path.join(root, 'core'));
  walk(path.join(root, 'wasm'));
  hash.update(fs.readFileSync(path.join(root, 'CMakeLists.txt'), 'utf8').replace(/\r\n/g, '\n'));
  coreVersion = hash.digest('hex').slice(0, 10);
  return coreVersion;
}

function stampAssets(html) {
  html = html.replace(/src="((?:\.\.\/)*)wasm\/stepgraph\.js(?:\?v=[0-9a-f]+)?"/g, (all, up) => `src="${up}wasm/stepgraph.js?v=${coreSourcesVersion()}"`);
  return html.replace(/(src|href)="((?:\.\.\/)*)((?:style|landing|lesson)\.css|js\/[a-z0-9.-]+\.js)(?:\?v=[0-9a-f]+)?"/g,
    (all, attr, up, file) => `${attr}="${up}${file}?v=${assetVersion(file)}"`);
}

// ---- Run

require(path.join(web, 'wasm/stepgraph.js'))().then(core => {
  const cat = JSON.parse(core.ccall('stepgraph_catalog', 'string', [], []));
  const catalog = (cat.algorithms || cat).map(a => {
    if (!content[a.id]) throw new Error(`tools/learn-content.js has no entry for "${a.id}"`);
    let text;
    if (a.usesGraph) {
      const s = window.STEPGRAPH_SAMPLES.find(x => x.id === (window.STEPGRAPH_DEFAULT_SAMPLE[a.id] || 'basic'));
      text = window.STEPGRAPH_REQUEST.requestText({ algorithm: a.id, graph: window.STEPGRAPH_REQUEST.graphFromSample(s), source: s.source, target: s.target, usesGraph: true });
    } else {
      // Puzzles and ciphers: their options and text boxes at their initial values.
      const defaults = [...a.options.map(o => [o.key, o.choices[0].id]), ...(a.inputs || []).map(i => [i.key, i.default])];
      text = window.STEPGRAPH_REQUEST.requestText({ algorithm: a.id, graph: { directed: false }, source: -1, target: -1, options: Object.fromEntries(defaults), usesGraph: false });
    }
    const trace = JSON.parse(core.ccall('stepgraph_run', 'string', ['string'], [text]));
    if (trace.error || !trace.pseudocode) throw new Error(`${a.id}: no pseudocode (${trace.error || 'empty'})`);
    return { ...a, pseudocode: trace.pseudocode };
  });
  for (const id of Object.keys(lessons)) {
    const algo = catalog.find(a => a.id === id);
    if (!algo) throw new Error(`tools/lessons.js has a lesson for "${id}", which the core does not have`);
    algo.lesson = checkLesson(core, algo, lessons[id]);
  }
  checkArabic(catalog);
  const used = checkInterfaceText();
  for (const a of catalog) {
    for (const text of [a.category, a.weightName, ...a.options.flatMap(o => [o.label, ...o.choices.map(c => c.label)]),
      ...(a.inputs || []).flatMap(i => [i.label, i.unit, ...Object.values(i.unitByMode || {})])]) if (text) used.add(text);
  }
  checkLegend();
  const unused = Object.keys(window.STEPGRAPH_AR.ui).filter(en => !used.has(en));
  if (unused.length) throw new Error(`web/js/ar.js or ar-demos.js: these texts are no longer used anywhere, remove them:\n  ${unused.slice(0, 20).join('\n  ')}`);

  const files = new Map();
  const englishLanding = fs.readFileSync(path.join(web, 'index.html'), 'utf8');
  const englishApp = fs.readFileSync(path.join(web, 'app.html'), 'utf8');
  for (const L of Object.values(LANGS)) {
    const cats = catalogIn(L, catalog);
    for (const p of [learnIndex(L, cats), ...cats.map(a => algorithmPage(L, a, cats))]) files.set(path.join(web, p.file, 'index.html'), p.html);
    const source = (html, file) => (L.code === 'en' ? html : arabicCopy(file, html));
    files.set(path.join(web, L.base, 'index.html'), landing(L, source(englishLanding, 'index.html'), cats));
    files.set(path.join(web, L.base, 'app.html'), simulator(L, source(englishApp, 'app.html')));
  }
  const rels = ['', 'app.html', 'learn/', ...catalog.map(a => `learn/${content[a.id].slug}/`)];
  files.set(path.join(web, 'sitemap.xml'), sitemap(rels));
  files.set(path.join(web, 'robots.txt'), robots());
  files.set(path.join(web, 'llms.txt'), llms(catalog));

  for (const [file, text] of files) if (file.endsWith('.html')) files.set(file, stampAssets(text));

  // Every Arabic page must be all Arabic.
  let english = 0;
  for (const [file, text] of files) {
    if (!file.startsWith(path.join(web, 'ar') + path.sep)) continue;
    const broken = marksInTags(text);
    if (broken.length) throw new Error(`${path.relative(root, file)}: direction marks inside a tag:\n  ${broken.slice(0, 5).join('\n  ')}`);
    const left = untranslated(text);
    if (!left.length) continue;
    english++;
    console.error(`${path.relative(root, file)} still has English (add it to tools/ar/, or mark it translate="no"):\n  ${left.slice(0, 12).join('\n  ')}`);
  }
  if (english) process.exit(1);

  let stale = 0;
  // The direction marks around formulas are for display only: keep them out of the page head
  // (title, meta descriptions), structured data and llms.txt, which crawlers quote as plain text.
  const MARKS = /[\u2066\u2069]/g;
  const unmark = text => (file => file.endsWith('.txt') ? text.replace(MARKS, '')
    : text.replace(/<head>[\s\S]*?<\/head>|<script type="application\/ld\+json">[\s\S]*?<\/script>/g, part => part.replace(MARKS, '')));
  for (const [file, text] of files) {
    const normalized = unmark(text)(file).replace(/\r\n/g, '\n');
    const old = fs.existsSync(file) ? fs.readFileSync(file, 'utf8').replace(/\r\n/g, '\n') : null;
    if (old === normalized) continue;
    if (check) { console.error(`out of date: ${path.relative(root, file)}`); stale++; continue; }
    fs.mkdirSync(path.dirname(file), { recursive: true });
    fs.writeFileSync(file, normalized);
    console.log(`wrote ${path.relative(root, file)}`);
  }
  if (check && stale) { console.error('Run: node tools/build-site.js'); process.exit(1); }
  if (check) console.log(`${files.size} site files are up to date`);
});
