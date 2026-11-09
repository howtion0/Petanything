import {createPlayer} from './players.js?v=live2d-memory-1';

const gameCanvas = document.querySelector('#game-canvas');
const ctx = gameCanvas.getContext('2d');
const stage = document.querySelector('.stage-wrap');
const petCanvas = document.querySelector('#pet-canvas');
const startButton = document.querySelector('#start-button');
const restartButton = document.querySelector('#restart-button');
const readyCard = document.querySelector('#ready-card');
const scoreNode = document.querySelector('#score');
const missedNode = document.querySelector('#missed');
const statusNode = document.querySelector('#status');

const WIDTH = gameCanvas.width;
const HEIGHT = gameCanvas.height;
const atri = {id:'atri',kind:'Live2D',mount:'atri',model:'ATRI_lvgl_1024.model3.json',actions:[],defaultAction:'natural'};
let pet = null;
let running = false;
let raf = 0;
let last = 0;
let score = 0;
let missed = 0;
let playerX = WIDTH / 2;
let targetX = playerX;
let spawnClock = 0;
let elapsed = 0;
let coins = [];
let happyUntil = 0;

function resizeCanvas() {
  const ratio = Math.min(window.devicePixelRatio || 1, 2);
  gameCanvas.width = WIDTH * ratio;
  gameCanvas.height = HEIGHT * ratio;
  gameCanvas.style.width = '100%';
  gameCanvas.style.height = '100%';
  ctx.setTransform(ratio, 0, 0, ratio, 0, 0);
}

function updateHud() {
  scoreNode.textContent = String(score);
  missedNode.textContent = `${missed} / 3`;
}

function setTargetFromPointer(event) {
  const rect = stage.getBoundingClientRect();
  targetX = Math.max(80, Math.min(WIDTH - 80, ((event.clientX - rect.left) / rect.width) * WIDTH));
}

function drawBackground() {
  ctx.clearRect(0, 0, WIDTH, HEIGHT);
  const gradient = ctx.createLinearGradient(0, 0, 0, HEIGHT);
  gradient.addColorStop(0, '#dce9db');
  gradient.addColorStop(.72, '#edf0e4');
  gradient.addColorStop(1, '#d9e2d3');
  ctx.fillStyle = gradient;
  ctx.fillRect(0, 0, WIDTH, HEIGHT);
  ctx.fillStyle = '#ffffff44';
  for (let i = 0; i < 18; i += 1) {
    const x = (i * 137 + 70) % WIDTH;
    const y = 50 + ((i * 83) % 340);
    ctx.beginPath(); ctx.arc(x, y, i % 3 ? 2 : 3, 0, Math.PI * 2); ctx.fill();
  }
  ctx.fillStyle = '#667b5a18';
  ctx.fillRect(0, HEIGHT - 84, WIDTH, 84);
}

function drawCoin(coin) {
  ctx.save();
  ctx.translate(coin.x, coin.y);
  ctx.rotate(coin.spin);
  ctx.shadowColor = '#b9872b55';
  ctx.shadowBlur = 10;
  ctx.fillStyle = '#f1c968';
  ctx.beginPath(); ctx.arc(0, 0, 16, 0, Math.PI * 2); ctx.fill();
  ctx.shadowBlur = 0;
  ctx.strokeStyle = '#fff3bd'; ctx.lineWidth = 2; ctx.stroke();
  ctx.fillStyle = '#fff2b1';
  ctx.beginPath();
  for (let i = 0; i < 10; i += 1) {
    const radius = i % 2 ? 5 : 11;
    const angle = -Math.PI / 2 + i * Math.PI / 5;
    const x = Math.cos(angle) * radius; const y = Math.sin(angle) * radius;
    i === 0 ? ctx.moveTo(x, y) : ctx.lineTo(x, y);
  }
  ctx.closePath(); ctx.fill();
  ctx.restore();
}

function spawnCoin() {
  coins.push({x: 70 + Math.random() * (WIDTH - 140), y: -25, speed: 145 + Math.random() * 75, spin: Math.random() * Math.PI, drift: (Math.random() - .5) * 18});
}

function resetGame() {
  score = 0; missed = 0; elapsed = 0; spawnClock = 0; coins = []; playerX = WIDTH / 2; targetX = playerX; happyUntil = 0;
  updateHud();
  drawBackground();
  statusNode.textContent = '准备开始';
}

function finish() {
  running = false;
  statusNode.textContent = `游戏结束 · 你接到了 ${score / 10} 颗星星`;
  readyCard.hidden = false;
  document.querySelector('#start-button').textContent = '再玩一次';
}

function tick(now) {
  raf = requestAnimationFrame(tick);
  const dt = last ? Math.min((now - last) / 1000, .05) : .016;
  last = now;
  if (pet) pet.advance(dt * 1000, {x: targetX / WIDTH, y: .7});
  if (!running) return;
  elapsed += dt; spawnClock += dt;
  if (spawnClock > Math.max(.38, .78 - elapsed * .006)) {spawnClock = 0; spawnCoin();}
  playerX += (targetX - playerX) * Math.min(1, dt * 10);
  for (const coin of coins) {coin.y += coin.speed * dt; coin.x += coin.drift * dt; coin.spin += dt * 2.4;}
  const catcher = {left: playerX - 85, right: playerX + 85, y: HEIGHT - 135};
  const remaining = [];
  for (const coin of coins) {
    if (coin.y > catcher.y - 12 && coin.y < catcher.y + 48 && coin.x > catcher.left && coin.x < catcher.right) {
      score += 10; happyUntil = now + 500; updateHud();
      continue;
    }
    if (coin.y > HEIGHT + 30) {missed += 1; updateHud(); if (missed >= 3) {finish(); break;} continue;}
    remaining.push(coin);
  }
  coins = remaining;
  drawBackground(); coins.forEach(drawCoin);
  ctx.save(); ctx.strokeStyle = happyUntil > now ? '#fff4bd' : '#ffffff88'; ctx.lineWidth = 3; ctx.beginPath(); ctx.arc(playerX, HEIGHT - 112, 72 + (happyUntil > now ? 6 : 0), 0, Math.PI * 2); ctx.stroke(); ctx.restore();
  if (happyUntil > now) petCanvas.classList.add('happy'); else petCanvas.classList.remove('happy');
}

function start() {
  resetGame(); running = true; readyCard.hidden = true; statusNode.textContent = '接住星星！'; last = performance.now(); cancelAnimationFrame(raf); raf = requestAnimationFrame(tick);
}

stage.addEventListener('pointermove', setTargetFromPointer);
window.addEventListener('keydown', event => {
  if (event.key === 'ArrowLeft' || event.key.toLowerCase() === 'a') {targetX -= 70; event.preventDefault();}
  if (event.key === 'ArrowRight' || event.key.toLowerCase() === 'd') {targetX += 70; event.preventDefault();}
  targetX = Math.max(80, Math.min(WIDTH - 80, targetX));
  if (event.key === ' ' && !running && pet) {start(); event.preventDefault();}
});
startButton.addEventListener('click', start);
restartButton.addEventListener('click', start);
window.addEventListener('resize', resizeCanvas);

resizeCanvas(); resetGame();
statusNode.textContent = '正在加载 ATRI…';
createPlayer(atri, petCanvas).then(player => {
  pet = player;
  startButton.disabled = false;
  startButton.textContent = '开始游戏';
  statusNode.textContent = 'ATRI 已准备好';
  last = performance.now();
  cancelAnimationFrame(raf);
  raf = requestAnimationFrame(tick);
}).catch(error => {
  statusNode.textContent = 'ATRI 加载失败';
  startButton.textContent = '刷新重试';
  startButton.disabled = false;
  startButton.onclick = () => window.location.reload();
  console.error(error);
});
