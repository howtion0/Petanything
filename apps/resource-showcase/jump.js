import {createPlayer} from './players.js?v=live2d-memory-1';

const canvas = document.querySelector('#jump-canvas');
const ctx = canvas.getContext('2d');
const stage = document.querySelector('.jump-stage');
const petCanvas = document.querySelector('#pet-canvas');
const startButton = document.querySelector('#start-button');
const restartButton = document.querySelector('#restart-button');
const readyCard = document.querySelector('#ready-card');
const scoreNode = document.querySelector('#score');
const bestNode = document.querySelector('#best');
const statusNode = document.querySelector('#status');

const WIDTH = canvas.width, HEIGHT = canvas.height;
// Use the Yurine-based Rikka reskin with the richer original rig.
const rikka = {id:'yurine',kind:'Spine',mount:'yurine',model:'rikka_yurine.json',atlas:'rikka_yurine.atlas',animation:'wait',actions:[],defaultAction:'wait'};
let pet = null, ready = false, running = false, raf = 0, last = 0, score = 0, best = Number(localStorage.getItem('petanything-rikka-best') || 0);
let playerY = 0, velocity = 0, obstacles = [], spawnClock = 0, elapsed = 0;
const ground = HEIGHT - 105, playerX = 170, gravity = 1900, jumpVelocity = 690;
bestNode.textContent = String(best);

function resizeCanvas() { const ratio = Math.min(window.devicePixelRatio || 1, 2); canvas.width = WIDTH * ratio; canvas.height = HEIGHT * ratio; canvas.style.width = '100%'; canvas.style.height = '100%'; ctx.setTransform(ratio,0,0,ratio,0,0); }
function drawBackground() {
  ctx.clearRect(0,0,WIDTH,HEIGHT);
  const g = ctx.createLinearGradient(0,0,0,HEIGHT); g.addColorStop(0,'#f0e5e1'); g.addColorStop(1,'#f7efe9'); ctx.fillStyle = g; ctx.fillRect(0,0,WIDTH,HEIGHT);
  ctx.fillStyle = '#ffffff75'; for (let i=0;i<7;i++){ctx.beginPath();ctx.arc(95+i*156,80+(i%2)*32,18+(i%3)*7,0,Math.PI*2);ctx.arc(125+i*156,82+(i%2)*32,14+(i%2)*5,0,Math.PI*2);ctx.fill();}
  ctx.fillStyle = '#c89b8a33'; ctx.fillRect(0,ground+39,WIDTH,HEIGHT-ground-39);
  ctx.strokeStyle = '#9c806f66'; ctx.lineWidth = 2; ctx.beginPath(); ctx.moveTo(0,ground+40); ctx.lineTo(WIDTH,ground+40); ctx.stroke();
  ctx.strokeStyle = '#bd998b44'; ctx.lineWidth = 3; for (let x = -((elapsed*180)%70); x < WIDTH; x += 70) {ctx.beginPath();ctx.moveTo(x,ground+56);ctx.lineTo(x+34,ground+56);ctx.stroke();}
}
function drawObstacle(item) {
  ctx.save(); ctx.translate(item.x, ground + 33 - item.h); ctx.fillStyle = '#a87970'; ctx.strokeStyle = '#855e58'; ctx.lineWidth = 3;
  ctx.beginPath(); ctx.roundRect(0,0,item.w,item.h,7); ctx.fill(); ctx.stroke();
  ctx.fillStyle = '#f3d5c8'; ctx.fillRect(item.w*.25,item.h*.22,5,12); ctx.fillRect(item.w*.62,item.h*.42,5,12); ctx.restore();
}
function jump() { if (!running || playerY > 1) return; velocity = jumpVelocity; petCanvas.classList.add('jumping'); }
function reset() { score=0; playerY=0; velocity=0; obstacles=[]; spawnClock=0; elapsed=0; scoreNode.textContent='0'; statusNode.textContent='准备开始'; drawBackground(); petCanvas.style.transform='translateY(0)'; }
function finish() { running=false; cancelAnimationFrame(raf); raf=0; pet?.setAction('wait'); const n=Math.floor(score); if(n>best){best=n;bestNode.textContent=String(best);localStorage.setItem('petanything-rikka-best',String(best));} statusNode.textContent=`游戏结束 · 六花跑了 ${n} 分`; readyCard.hidden=false; startButton.textContent='再跑一次'; petCanvas.classList.remove('jumping'); }
function tick(now) {
  raf=requestAnimationFrame(tick); const dt=last?Math.min((now-last)/1000,.05):.016; last=now; if(!running)return;
  elapsed+=dt; score+=dt*10; scoreNode.textContent=String(Math.floor(score)); spawnClock+=dt;
  const interval=Math.max(.58,1.2-elapsed*.012); if(spawnClock>interval){spawnClock=0;const h=34+Math.random()*42;obstacles.push({x:WIDTH+30,w:25+Math.random()*22,h});}
  velocity-=gravity*dt; playerY=Math.max(0,playerY+velocity*dt); if(playerY===0){velocity=0;petCanvas.classList.remove('jumping');}
  for(const item of obstacles)item.x-=280*dt+Math.min(180,elapsed*3)*dt;
  const playerBox={left:playerX-34,right:playerX+38,top:ground-85-playerY,bottom:ground+33-playerY};
  obstacles=obstacles.filter(item=>item.x+item.w>-10);
  for(const item of obstacles){const box={left:item.x,right:item.x+item.w,top:ground+33-item.h,bottom:ground+33};if(playerBox.right>box.left+5&&playerBox.left<box.right-5&&playerBox.bottom>box.top+5&&playerBox.top<box.bottom){finish();break;}}
  drawBackground(); obstacles.forEach(drawObstacle); ctx.fillStyle='#7d655d';ctx.font='12px system-ui';ctx.fillText('RUN!',playerX-20,ground+77);
  petCanvas.style.transform=`translateY(${-playerY*.55}px)`; if(pet)pet.advance(dt*1000);
}
function start(){if(!ready)return;reset();pet.setAction('move');running=true;readyCard.hidden=true;statusNode.textContent='跑起来！';last=performance.now();cancelAnimationFrame(raf);raf=requestAnimationFrame(tick);}
stage.addEventListener('pointerdown',()=>{if(!running){if(ready)start();}else jump();}); window.addEventListener('keydown',e=>{if([' ','ArrowUp','w'].includes(e.key)){e.preventDefault();if(!running&&pet)start();else jump();}});startButton.addEventListener('click',start);restartButton.addEventListener('click',start);window.addEventListener('resize',resizeCanvas);
resizeCanvas();reset();
createPlayer(rikka,petCanvas).then(player=>{pet=player;ready=true;startButton.disabled=false;restartButton.disabled=false;startButton.textContent='开始游戏';statusNode.textContent='六花已准备好';}).catch(error=>{statusNode.textContent='六花加载失败';startButton.disabled=false;startButton.textContent='刷新重试';startButton.onclick=()=>window.location.reload();console.error(error);});
