// The page language and the interface text in it.
// English is written in the code itself, as the first argument of t(). Arabic pages (under ar/,
// <html lang="ar">) load js/ar.js and js/ar-demos.js first, which fill window.STEPGRAPH_AR with
// the Arabic for each English text. t('English text {name}', { name }) returns the Arabic when
// the page is Arabic and the English otherwise, with {name} filled in. Load this file before any
// other script of ours, since they call t() as they load.
//
// Keep every t() and tn() text a single quoted string (no + or template literal): the site build
// (tools/build-site.js) reads them from the source and stops when one has no Arabic entry.
//
// The step messages, panels, legend notes and pseudocode come from the C++ core and stay English.
(function () {
  'use strict';

  const AR = window.STEPGRAPH_AR || {};
  // window.STEPGRAPH_LANG lets the Node tests load the scripts in Arabic.
  const lang = (window.STEPGRAPH_LANG || (typeof document !== 'undefined' && document.documentElement.lang)) === 'ar' ? 'ar' : 'en';

  const fill = (text, vars) => (vars ? text.replace(/\{(\w+)\}/g, (all, key) => (key in vars ? vars[key] : all)) : text);

  // The Arabic for an English text: a string, or { zero, one, two, few, many, other } for a count.
  function arabic(en, count) {
    const entry = AR.ui && AR.ui[en];
    if (entry && typeof entry === 'object') return entry[new Intl.PluralRules('ar').select(count || 0)] || entry.other;
    return entry || null;
  }

  // In right-to-left text a formula such as "O((V + E) log V)" or "7 + 3 = 10" is reordered by the
  // browser. Wrap each one in Unicode isolates (LRI ... PDI) so it reads left to right. Tags,
  // entities and text already isolated are left alone; a run with unbalanced brackets is too.
  const FORMULA = /\u2066[^\u2069]*\u2069|<[^>]*>|&[#\w]+;|[A-Za-z0-9φ√][A-Za-z0-9φ√ ()+\-=×·²⁻¹\/.:^'!∞−*|≡≈]*[A-Za-z0-9)²¹!∞φ]/g;
  const balanced = run => run.split('(').length === run.split(')').length;
  const isolate = text => String(text).replace(FORMULA, run =>
    (/^[<&\u2066]/.test(run) || !/[ ()+=×·\/−*^|≡≈⁻-]/.test(run) || !balanced(run) ? run : '\u2066' + run + '\u2069'));

  // The text in `language` (the page's by default).
  const translate = (en, language = lang, count) => {
    const found = language === 'ar' && arabic(en, count);
    return found ? isolate(found) : en;
  };

  // Values are filled in after the text is chosen, so isolate again: "{seen} / {n}" is a formula
  // only once it has numbers in it.
  const done = text => (lang === 'ar' ? isolate(text) : text);

  function t(en, vars) {
    return done(fill(translate(en, lang, vars && vars.n), vars));
  }
  // A count: tn(n, '{n} step', '{n} steps'). The Arabic entry is keyed by the plural English text.
  function tn(count, one, other, vars) {
    const all = { n: count, ...vars };
    return done(fill(lang === 'ar' ? translate(other, 'ar', count) : count === 1 ? one : other, all));
  }

  // The catalogue from the core with its names, descriptions and labels in `language`. Text with no
  // words to translate (such as "4 × 4" or "O(n)") stays as it is.
  function localizeCatalog(catalog, language = lang) {
    const table = language === 'ar' ? AR.catalog : null;
    if (!table) return catalog;
    const word = text => translate(text, 'ar');
    return catalog.map(algo => {
      const own = table[algo.id] || {};
      return {
        ...algo,
        name: isolate(own.name || algo.name),
        description: isolate(own.description || algo.description),
        complexity: isolate(own.complexity || algo.complexity),
        category: word(algo.category),
        weightName: algo.weightName && word(algo.weightName),
        options: algo.options.map(o => ({ ...o, label: word(o.label), choices: o.choices.map(c => ({ ...c, label: word(c.label) })) })),
        // Units stay English here (the simulator counts by them); show them with translate().
        inputs: (algo.inputs || []).map(i => ({ ...i, label: word(i.label) })),
      };
    });
  }

  // A legend word from the C++ core (see `legend` in js/ar.js); English when it has no Arabic.
  const coreWord = text => (lang === 'ar' && AR.legend && AR.legend[text] ? isolate(AR.legend[text]) : text);

  window.STEPGRAPH_I18N = { lang, rtl: lang === 'ar', t, tn, translate, localizeCatalog, isolate, coreWord };

  // The language switch keeps the open algorithm, demo or shared scenario (?algo=, #uses, ...).
  if (typeof document !== 'undefined') {
    document.addEventListener('click', event => {
      const link = event.target.closest && event.target.closest('a.langSwitch');
      // The simulator drops ?algo= from the address once it is read; it tells us its algorithm.
      const query = location.search || (window.STEPGRAPH_LANG_QUERY ? window.STEPGRAPH_LANG_QUERY() : '');
      if (link) link.href = link.href.split(/[?#]/)[0] + query + location.hash;
    });
  }
})();
