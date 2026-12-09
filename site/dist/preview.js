(() => {
  const motionPreference = window.matchMedia('(prefers-reduced-motion: reduce)');
  const globalButton = document.getElementById('motion-toggle');
  const projectionField = document.getElementById('projection-field');
  let paused = motionPreference.matches;
  let modalOpen = false;
  const frames = [...document.querySelectorAll('[data-motion]')].map(element => {
    const image = element.querySelector('[data-gif]');
    const button = element.querySelector('.gif-toggle');
    const state = { element, image, button, visible: false, paused: false, playing: false };
    button.hidden = false;
    button.addEventListener('click', () => {
      // An explicit Play gesture can start one preview when all were paused.
      if (paused) {
        frames.forEach(frame => { frame.paused = true; });
        paused = false;
        state.paused = false;
      } else state.paused = !state.paused;
      renderMotion();
    });
    return state;
  });
  function renderMotion() {
    for (const state of frames) {
      const requested = !paused && !state.paused;
      const play = requested && state.visible && !document.hidden && !modalOpen;
      if (play !== state.playing) {
        state.image.src = play ? state.image.dataset.gif : state.image.dataset.still;
        state.playing = play;
      }
      state.button.textContent = requested ? 'Pause GIF' : 'Play GIF';
      state.button.setAttribute('aria-label', `${requested ? 'Pause' : 'Play'} ${state.image.alt.split(':')[0]} GIF preview`);
      state.button.setAttribute('aria-pressed', String(requested));
    }
    // The same control owns the projection field and the GIFs. Pausing every
    // individual GIF must not make the button claim the background is paused.
    const anyRequested = !paused;
    if (projectionField) projectionField.dataset.running = String(anyRequested && !document.hidden && !modalOpen);
    globalButton.textContent = anyRequested ? 'Pause motion' : 'Play motion';
    globalButton.setAttribute('aria-pressed', String(anyRequested));
    globalButton.setAttribute('aria-label', anyRequested ? 'Pause background animation and all GIF previews' : 'Play background animation and all GIF previews');
  }
  globalButton.hidden = false;
  globalButton.addEventListener('click', () => {
    paused = !paused;
    if (!paused) frames.forEach(state => { state.paused = false; });
    renderMotion();
  });
  motionPreference.addEventListener('change', event => { paused = event.matches; renderMotion(); });
  document.addEventListener('visibilitychange', renderMotion);
  if ('IntersectionObserver' in window) {
    const observer = new IntersectionObserver(entries => {
      for (const entry of entries) {
        const state = frames.find(frame => frame.element === entry.target);
        if (state) state.visible = entry.isIntersecting;
      }
      renderMotion();
    }, { threshold: 0.08 });
    frames.forEach(state => observer.observe(state.element));
  } else frames.forEach(state => { state.visible = true; });
  renderMotion();
  // Load full films only on request. Blob URLs support seeking on hosts without byte ranges.
  const sources = new Map();
  for (const watchLink of document.querySelectorAll('.watch-preview[data-player]')) {
    const preview = document.getElementById(watchLink.dataset.player);
    if (!preview || typeof preview.showModal !== 'function') continue;
    const video = preview.querySelector('video');
    watchLink.setAttribute('aria-haspopup', 'dialog');
    watchLink.setAttribute('aria-controls', preview.id);
    watchLink.addEventListener('click', async event => {
      if (event.ctrlKey || event.metaKey || event.shiftKey || event.altKey || event.button !== 0) return;
      event.preventDefault();
      preview.showModal();
      modalOpen = true;
      renderMotion();
      if (!sources.has(watchLink.href)) {
        sources.set(watchLink.href, fetch(watchLink.href).then(response => {
          if (!response.ok) throw new Error('Video unavailable');
          return response.blob();
        }).then(blob => URL.createObjectURL(blob)).catch(() => {
          sources.delete(watchLink.href);
          return watchLink.href;
        }));
      }
      const source = await sources.get(watchLink.href);
      if (!preview.open) return;
      if (video.getAttribute('src') !== source) video.src = source;
      video.play().catch(() => {}); // Native controls remain available.
    });
    preview.addEventListener('close', () => { video.pause(); modalOpen = false; renderMotion(); });
  }
})();
