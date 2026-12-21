// The lesson player at the top of a Learn page: a step card with pills and Back / Next, a
// "Course" drawer with progress, and an animated scene. The scene is the simulator itself
// (app.html?embed=lesson) in an iframe, driven through its window.STEPGRAPH_EMBED.
'use strict';

(function () {
  const dataEl = document.getElementById('lessonData');
  if (!dataEl) return;
  const lesson = JSON.parse(dataEl.textContent);
  const $ = id => document.getElementById(id);
  const root = $('lesson');
  const steps = [...root.querySelectorAll('.lessonStep')];
  const pills = [...root.querySelectorAll('.lessonPill')];
  const total = lesson.steps.length;
  const { t, tn, rtl } = window.STEPGRAPH_I18N; // the page language (js/i18n.js)
  const STORE = 'stepgraph.lessons.v1';
  const reducedMotion = window.matchMedia('(prefers-reduced-motion: reduce)');
  const STEP_MS = 420;
  let current = 1;
  let embed = null;

  // ---- Progress (this browser only) -------------------------------------------------------------

  function readProgress() {
    try { return JSON.parse(localStorage.getItem(STORE)) || {}; } catch (error) { return {}; }
  }
  function writeProgress(progress) {
    try { localStorage.setItem(STORE, JSON.stringify(progress)); } catch (error) { /* private mode */ }
  }
  function markSeen(step) {
    const progress = readProgress();
    if ((progress[lesson.id] || 0) < step) {
      progress[lesson.id] = step;
      writeProgress(progress);
    }
    renderCourse();
  }

  function renderCourse() {
    const progress = readProgress();
    let seen = 0, all = 0;
    for (const link of document.querySelectorAll('#course a[data-lesson]')) {
      const id = link.dataset.lesson, count = Number(link.dataset.steps);
      if (!id) continue;
      const done = Math.min(progress[id] || 0, count);
      seen += done;
      all += count;
      link.classList.toggle('done', done >= count);
      const counter = link.querySelector('.courseCount');
      counter.textContent = done >= count ? t('✓ done') : done ? `\u2066${done} / ${count}\u2069` : tn(count, '{n} step', '{n} steps');
    }
    $('courseCount').textContent = tn(all, '{seen} / {n} step', '{seen} / {n} steps', { seen });
    $('courseBar').style.width = all ? `${(100 * seen) / all}%` : '0';
    const best = progress[lesson.id] || 0;
    pills.forEach((pill, i) => pill.classList.toggle('seen', i + 1 <= best && i + 1 !== current));
  }

  // ---- Steps -------------------------------------------------------------------------------------

  function stepFromHash() {
    const match = /^#step-(\d+)$/.exec(location.hash);
    const step = match ? Number(match[1]) : 1;
    return Math.min(Math.max(step, 1), total);
  }

  function show(step, { play = true } = {}) {
    current = step;
    steps.forEach((el, i) => { el.hidden = i + 1 !== step; });
    pills.forEach((pill, i) => {
      if (i + 1 === step) pill.setAttribute('aria-current', 'step');
      else pill.removeAttribute('aria-current');
    });
    // Keep the active pill in view inside its row, without scrolling the page.
    const active = pills[step - 1], row = active && active.closest('.lessonPills');
    // Right to left, scrollLeft runs from -(scrollWidth - clientWidth) to 0.
    const centre = active && active.parentElement.offsetLeft - (row ? row.clientWidth - active.offsetWidth : 0) / 2;
    if (row) row.scrollTo({ left: rtl ? centre - (row.scrollWidth - row.clientWidth) : centre, behavior: reducedMotion.matches ? 'auto' : 'smooth' });
    $('lessonBack').disabled = step === 1;
    const next = $('lessonNext');
    if (step < total) {
      next.textContent = t('Next →');
      next.removeAttribute('title');
      next.removeAttribute('aria-label');
      next.hidden = false;
    } else if (lesson.next) {
      next.textContent = t('Next lesson →');
      next.title = t('Next lesson: {title}', { title: lesson.next.title });
      next.setAttribute('aria-label', next.title);
      next.hidden = false;
    } else {
      next.hidden = true;
    }
    markSeen(step);
    if (play) playScene();
  }

  // Changing the step goes through the URL hash, so a step can be shared and Back works.
  function go(step) {
    if (step === current) { playScene(); return; }
    location.hash = `step-${step}`;
  }

  window.addEventListener('hashchange', () => { if (/^#step-\d+$/.test(location.hash)) show(stepFromHash()); });

  $('lessonBack').addEventListener('click', () => { if (current > 1) go(current - 1); });
  $('lessonNext').addEventListener('click', () => {
    if (current < total) go(current + 1);
    else if (lesson.next) location.href = lesson.next.href;
  });
  pills.forEach(pill => pill.addEventListener('click', () => go(Number(pill.dataset.step))));
  root.addEventListener('keydown', event => {
    if (event.target.closest('input, textarea, select') || event.altKey || event.ctrlKey || event.metaKey) return;
    // Forward is to the right in English and to the left in Arabic.
    const forward = rtl ? 'ArrowLeft' : 'ArrowRight', backward = rtl ? 'ArrowRight' : 'ArrowLeft';
    if (event.key === forward && current < total) { event.preventDefault(); go(current + 1); }
    if (event.key === backward && current > 1) { event.preventDefault(); go(current - 1); }
  });

  // ---- Scene -------------------------------------------------------------------------------------

  function playScene() {
    if (!embed) return;
    const step = lesson.steps[current - 1];
    // Show the first step of the range before aiming the camera: it may be a different view.
    embed.show(step.from);
    embed.focus(step.focus, !reducedMotion.matches);
    // Long ranges (SHA-256's message schedule) play faster, so a step never takes much over 8 s.
    embed.play(step.from, step.to, Math.max(120, Math.min(STEP_MS, 8000 / Math.max(1, step.to - step.from))));
  }

  $('lessonReplay').addEventListener('click', playScene);

  const frame = $('lessonScene');
  window.addEventListener('message', event => {
    if (event.origin !== location.origin || event.source !== frame.contentWindow || !event.data) return;
    if (event.data.type === 'stepgraph-embed-ready') {
      const api = frame.contentWindow.STEPGRAPH_EMBED;
      const loaded = api && api.load(lesson.example);
      if (!loaded || loaded.error) return; // the fallback text stays
      embed = api;
      embed.setTheme(document.documentElement.dataset.theme);
      root.classList.add('sceneReady');
      $('lessonFallback').hidden = true;
      $('lessonReplay').hidden = false;
      playScene();
    }
  });
  frame.src = frame.dataset.src;

  // The page's theme button also restyles the scene.
  new MutationObserver(() => { if (embed) embed.setTheme(document.documentElement.dataset.theme); })
    .observe(document.documentElement, { attributes: true, attributeFilter: ['data-theme'] });

  // ---- Course drawer -----------------------------------------------------------------------------

  const drawer = $('course'), shade = $('courseShade'), opener = $('courseOpen');
  function openCourse() {
    drawer.hidden = false;
    shade.hidden = false;
    opener.setAttribute('aria-expanded', 'true');
    requestAnimationFrame(() => drawer.classList.add('open'));
    (drawer.querySelector('a[aria-current]') || $('courseClose')).focus();
  }
  function closeCourse() {
    drawer.classList.remove('open');
    opener.setAttribute('aria-expanded', 'false');
    shade.hidden = true;
    const hide = () => { if (!drawer.classList.contains('open')) drawer.hidden = true; };
    if (reducedMotion.matches) hide(); else setTimeout(hide, 250);
    opener.focus();
  }
  opener.addEventListener('click', () => (drawer.hidden ? openCourse() : closeCourse()));
  $('courseClose').addEventListener('click', closeCourse);
  shade.addEventListener('click', closeCourse);
  drawer.addEventListener('keydown', event => {
    if (event.key === 'Escape') { event.preventDefault(); closeCourse(); return; }
    if (event.key !== 'Tab') return;
    const items = [...drawer.querySelectorAll('a, button')].filter(el => !el.disabled);
    const first = items[0], last = items[items.length - 1];
    if (event.shiftKey && document.activeElement === first) { event.preventDefault(); last.focus(); }
    else if (!event.shiftKey && document.activeElement === last) { event.preventDefault(); first.focus(); }
  });
  $('courseReset').addEventListener('click', () => {
    try { localStorage.removeItem(STORE); } catch (error) { /* private mode */ }
    markSeen(current);
  });

  // ---- Start -------------------------------------------------------------------------------------

  if (/^#step-\d+$/.test(location.hash)) history.replaceState(null, '', `#step-${stepFromHash()}`);
  show(stepFromHash(), { play: false });
})();
