import {createPlayer} from './players.js?v=live2d-memory-1';
import {actionWheel} from './wheel.js';

const grid = document.querySelector('#cards');
const activity = document.querySelector('#activity');
const cards = []; let active = null, requested = null, raf = 0, last = 0, kind = '全部';
let loadQueue = Promise.resolve();
const make = (tag, cls, text) => {const node = document.createElement(tag); if (cls) node.className = cls; if (text) node.textContent = text; return node;};
const size = bytes => bytes ? (bytes / 1024 / 1024).toFixed(1) + ' MB' : '';

function stop() {
  requested = null;
  if (raf) cancelAnimationFrame(raf);
  raf = 0; last = 0;
  if (active) {active.element.dataset.playing = 'false'; active.surface.setAttribute('aria-pressed', 'false'); active.status.textContent = '移入播放';}
  active = null; activity.textContent = '静态浏览 · 0 个正在播放';
}

function fail(card, error) {
  if (active === card || requested === card) stop();
  card.element.dataset.state = 'error'; card.status.textContent = '加载失败 · 点击重试';
  card.message.textContent = '未能加载预览，请点击画面重试。'; card.message.hidden = false;
  card.message.title = String(error.message || error);
  console.error(card.resource.id, error);
}

function tick(now) {
  raf = 0;
  if (!active || document.hidden) {stop(); return;}
  const ms = last ? Math.min(now - last, 80) : 16;
  // Limit active previews to ~30 FPS. Paused cards have no update loop.
  if (ms >= 30 || !last) {
    try {active.player.advance(ms, active.pointer); active.element.dataset.frames = String(++active.frames);}
    catch (error) {fail(active, error); return;}
    last = now;
  }
  raf = requestAnimationFrame(tick);
}

async function ensure(card) {
  if (card.game) return null;
  if (card.player) return card.player;
  if (card.loading) return card.loading;
  card.element.dataset.state = 'loading'; card.status.textContent = '准备预览…';
  const job = loadQueue.then(async () => {
    card.player = await createPlayer(card.resource, card.canvas);
    card.element.dataset.state = 'ready'; card.message.hidden = true;
    card.status.textContent = '移入播放'; return card.player;
  });
  loadQueue = job.catch(() => {});
  card.loading = job;
  try {return await job;} catch (error) {fail(card, error); throw error;} finally {card.loading = null;}
}

async function start(card) {
  if (card.game) return;
  if (active === card) return;
  stop(); requested = card;
  try {await ensure(card);} catch {return;}
  if (requested !== card || card.element.hidden || document.hidden) return;
  active = card; card.element.dataset.playing = 'true';
  card.surface.setAttribute('aria-pressed', 'true'); card.status.textContent = '正在播放';
  activity.textContent = '正在播放：' + card.resource.name;
  raf = requestAnimationFrame(tick);
}

function build(resource) {
  const element = make('article', 'card'); element.dataset.id = resource.id; element.dataset.state = 'idle'; element.dataset.playing = 'false'; element.dataset.frames = '0';
  const surface = make('button', 'surface ' + resource.tone); surface.type = 'button';
  surface.setAttribute('aria-label', '预览 ' + resource.name); surface.setAttribute('aria-pressed', 'false');
  const label = make('span', 'format-tag', resource.kind);
  const canvas = make('canvas'); canvas.setAttribute('aria-hidden', 'true');
  const message = make('span', 'loading-message', '正在准备静态画面…');
  const status = make('span', 'play-state', '准备预览…');
  surface.append(label, canvas, message, status);
  const body = make('div', 'card-body'); const title = make('div', 'title-line');
  title.append(make('h2', '', resource.name), make('span', 'resource-size', size(resource.bytes)));
  body.append(title, make('p', 'description', resource.subtitle));
  const meta = make('p', 'format', resource.format); body.append(meta);
  const bottom = make('div', 'card-bottom'); bottom.append(make('span', 'motion', resource.motion));
  const download = make('a', resource.game ? 'game-link' : 'download', resource.game ? '开始游戏 ↗' : '下载资源 ↗'); download.href = resource.game ? './' + resource.game : './download/' + resource.bundle + '.zip'; if (!resource.game) download.download = ''; bottom.append(download); body.append(bottom);
  element.append(surface, body); grid.append(element);
  const card = {resource, element, surface, canvas, message, status, game: Boolean(resource.game), player: null, loading: null, frames: 0, pointer: {x: .5, y: .5}};
  if (card.game) {
    element.dataset.state = 'ready';
    surface.classList.add('game-launch');
    canvas.hidden = true; message.hidden = true; status.textContent = '点击进入';
    const cover = make('div', 'game-cover');
    cover.append(make('span', 'game-icon', resource.icon || '✦'), make('strong', '', '浏览器小游戏'));
    surface.insertBefore(cover, status);
    surface.addEventListener('click', () => {window.location.href = resource.game;});
    surface.addEventListener('keydown', event => {if (event.key === 'Enter' || event.key === ' ') {event.preventDefault(); window.location.href = resource.game;}});
    return card;
  }
  let actionRevision = 0;
  const wheel = actionWheel(resource, async id => {
    const revision = ++actionRevision;
    card.element.dataset.action = id;
    try {
      const playback = start(card);
      await ensure(card);
      if (revision !== actionRevision) return;
      await card.player.setAction(id);
      card.element.dataset.state = 'ready'; card.message.hidden = true;
      await playback;
    } catch (error) {fail(card,error);}
  });
  body.insertBefore(wheel.element,bottom);
  card.element.dataset.action = resource.defaultAction;
  element.addEventListener('pointerenter', e => {if (e.pointerType !== 'touch') start(card);});
  element.addEventListener('pointerleave', () => {if (active === card || requested === card) stop();});
  surface.addEventListener('pointermove', e => {const rect = surface.getBoundingClientRect(); card.pointer = {x: (e.clientX - rect.left) / rect.width, y: (e.clientY - rect.top) / rect.height};});
  surface.addEventListener('click', () => {
    wheel.next();
  });
  surface.addEventListener('focus', () => {if (surface.matches(':focus-visible')) start(card);});
  element.addEventListener('focusout', e => {if (!element.contains(e.relatedTarget) && (active === card || requested === card)) stop();});
  return card;
}

const observer = new IntersectionObserver(entries => {
  for (const entry of entries) {
    const card = cards.find(x => x.element === entry.target);
    if (entry.isIntersecting && !card.game) ensure(card).catch(() => {});
    else if (active === card || requested === card) stop();
  }
}, {threshold: .08});

function filter() {
  stop(); const query = document.querySelector('input[type=search]').value.trim().toLowerCase();
  let visible = 0;
  for (const card of cards) {
    const r = card.resource; const matches = (kind === '全部' || r.kind === kind) && (r.name + r.kind + r.subtitle).toLowerCase().includes(query);
    card.element.hidden = !matches; if (matches) visible++;
  }
  document.querySelector('#count').textContent = visible + ' 个橱窗项目';
  document.querySelector('#empty').hidden = visible !== 0;
}
document.querySelectorAll('[data-kind]').forEach(button => button.addEventListener('click', () => {
  kind = button.dataset.kind;
  document.querySelectorAll('[data-kind]').forEach(b => {b.classList.toggle('active', b === button); b.setAttribute('aria-pressed', String(b === button));}); filter();
}));
document.querySelector('input[type=search]').addEventListener('input', filter);
document.addEventListener('visibilitychange', () => {if (document.hidden) stop();});
window.addEventListener('blur', stop);
window.addEventListener('pagehide', () => {stop(); observer.disconnect(); cards.forEach(c => c.player?.dispose());});

try {
  const response = await fetch('./api/resources'); if (!response.ok) throw new Error('资源目录请求失败');
  const resources = await response.json();
  document.querySelector('[data-kind="全部"] span').textContent = String(resources.length).padStart(2, '0');
  const gameCount = resources.filter(r => r.game).length;
  document.querySelector('footer span:last-child').textContent = (resources.length - gameCount) + ' 份资源包 · ' + gameCount + ' 个小游戏';
  resources.forEach(r => cards.push(build(r))); cards.forEach(c => observer.observe(c.element)); filter();
} catch (error) {document.querySelector('#count').textContent = '暂时无法读取资源目录，请刷新重试。'; console.error(error);}
