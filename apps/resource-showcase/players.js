import {prepareSpineData, repairSpineData, createSpineSkeleton} from './spine-data.js';
/* Browser adapters for the existing assets. No animation ticker runs here. */
const WIDTH = 640, HEIGHT = 580;
let sharedRenderer, live2dReady;
function prepareLive2D() {
  // Core's default 16 MiB heap grows while loading this multi-model catalog.
  // The pinned framework retains typed-array views into the old heap, freezing
  // earlier models. Reserve the catalog budget before creating the first model.
  return live2dReady ||= PIXI.live2d.cubism4Ready().then(() => {
    Live2DCubismCore.Memory.initializeAmountOfMemory(64 * 1024 * 1024);
  });
}
function renderer() {
  if (!sharedRenderer) {
    PIXI.utils.skipHello();
    sharedRenderer = new PIXI.Renderer({width: WIDTH, height: HEIGHT, backgroundAlpha: 0, antialias: true, preserveDrawingBuffer: true});
    PIXI.Ticker.shared.stop();
    PIXI.Ticker.system.stop();
  }
  return sharedRenderer;
}
const images = new Map();
function image(url) {
  if (!images.has(url)) images.set(url, new Promise((resolve, reject) => {
    const img = new Image(); img.onload = () => resolve(img);
    img.onerror = () => reject(new Error('图片加载失败：' + url)); img.src = url;
  }));
  return images.get(url);
}
async function json(url) {const r = await fetch(url); if (!r.ok) throw new Error('资源请求失败 ' + r.status); return r.json();}
const baseFor = r => './assets/' + (r.mount || r.id) + '/';

class GPUPlayer {
  constructor(canvas) {this.canvas = canvas; this.ctx = canvas.getContext('2d'); this.stage = new PIXI.Container();}
  draw() {
    const gpu = renderer(); gpu.render(this.stage);
    this.ctx.clearRect(0, 0, WIDTH, HEIGHT); this.ctx.drawImage(gpu.view, 0, 0);

  }
  dispose() {this.stage.destroy({children: true});}
}

class LivePlayer extends GPUPlayer {
  async load(resource) {
    renderer();
    await prepareLive2D();
    const modelUrl = baseFor(resource) + resource.model;
    const modelSource = await json(modelUrl);
    modelSource.url = modelUrl;
    this.actions = resource.actions.filter(a => a.id !== 'natural');
    modelSource.FileReferences.Motions = this.actions.length ? {Showcase: this.actions.map(a => ({File:a.id, FadeInTime:.2, FadeOutTime:.2}))} : {};
    this.model = await PIXI.live2d.Live2DModel.from(modelSource, {
      autoUpdate: false, autoInteract: false, motionPreload: 'ALL',
    });
    this.stage.addChild(this.model);
    const scale = Math.min(WIDTH * .82 / this.model.width, HEIGHT * .88 / this.model.height);
    this.model.scale.set(scale);
    this.model.position.set((WIDTH - this.model.width) / 2, (HEIGHT - this.model.height) / 2 + 10);
    await this.setAction(resource.defaultAction);
    this.model.update(16); this.draw();
    return this;
  }
  async setAction(id) {
    this.selected = this.actions.findIndex(a => a.id === id);
    if (this.selected >= 0) {
      this.model.internalModel.motionManager.stopAllMotions();
      await this.model.motion('Showcase', this.selected, 3);
    }
  }
  advance(ms, pointer) {
    if (this.selected >= 0 && this.model.internalModel.motionManager.isFinished() && !this.starting) {
      this.starting = true;
      this.model.motion('Showcase', this.selected, 3).finally(() => {this.starting = false;});
    }
    if (pointer) this.model.focus(pointer.x * WIDTH, pointer.y * HEIGHT);
    this.model.update(ms); this.draw();
  }
}

class SpinePlayer extends GPUPlayer {
  async load(resource) {
    renderer();
    const base = baseFor(resource);
    const [data, atlasText] = await Promise.all([json(resource.model.startsWith('/') ? '.' + resource.model : base + resource.model), fetch(base + resource.atlas).then(r => {if (!r.ok) throw new Error('图集加载失败'); return r.text();})]);
    // All selected atlases are the original 2.1 format. Load page sizes before parsing UVs.
    const pageNames = atlasText.split(/\r?\n\s*\r?\n/).map(block => block.trim().split(/\r?\n/)[0]).filter(Boolean);
    const pageImages = new Map(await Promise.all(pageNames.map(async name => [name, await image(base + name)])));
    const atlas = new spine.Atlas(atlasText, {load(page, name) {
      const img = pageImages.get(name); if (!img) throw new Error('未找到 Spine 图集页：' + name);
      page.width = img.width; page.height = img.height; page.rendererObject = PIXI.Texture.from(img);
    }, unload() {}});
    // The old JS reader compares the JSON additive flag to the string "true".
    for (const slot of data.slots || []) if (slot.additive === true) slot.additive = 'true';
    const reader = new spine.SkeletonJson(new spine.AtlasAttachmentLoader(atlas));
    prepareSpineData(data);
    const skeletonData = reader.readSkeletonData(data);
    repairSpineData(skeletonData, data);
    for (let i = 0; i < data.bones.length; i++) {
      skeletonData.bones[i].flipX = !!data.bones[i].flipX;
      skeletonData.bones[i].flipY = !!data.bones[i].flipY;
    }
    this.skeleton = createSpineSkeleton(skeletonData);
    this.animation = new spine.AnimationState(new spine.AnimationStateData(skeletonData));
    this.animation.setAnimationByName(0, resource.animation, true);
    this.animation.apply(this.skeleton); this.skeleton.updateWorldTransform();
    this.meshes = new Map(); this.group = new PIXI.Container(); this.stage.addChild(this.group);
    this.sync();
    this.fit();
    this.draw(); return this;
  }
  fit() {
    // Read the updated vertex arrays directly; Pixi's cached bounds can lag a frame.
    let minX=Infinity,minY=Infinity,maxX=-Infinity,maxY=-Infinity;
    for (const mesh of this.group.children) {
      if (mesh.alpha <= 0) continue;
      for (let i=0;i<mesh.vertices.length;i+=2) {
        minX=Math.min(minX,mesh.vertices[i]);maxX=Math.max(maxX,mesh.vertices[i]);
        minY=Math.min(minY,mesh.vertices[i+1]);maxY=Math.max(maxY,mesh.vertices[i+1]);
      }
    }
    if (!(maxX>minX && maxY>minY)) throw new Error('骨架没有可见附件');
    const scale=Math.min(WIDTH*.78/(maxX-minX),HEIGHT*.78/(maxY-minY));
    this.group.scale.set(scale,-scale);
    this.group.position.set(WIDTH/2-(minX+maxX)/2*scale,HEIGHT/2+(minY+maxY)/2*scale+12);
  }
  setAction(id) {
    this.skeleton.setToSetupPose();
    this.animation.setAnimationByName(0,id,true);
    this.animation.apply(this.skeleton); this.skeleton.updateWorldTransform(); this.sync(); this.fit(); this.draw();
  }
  sync() {
    this.group.removeChildren();
    for (const slot of this.skeleton.drawOrder) {
      const a = slot.attachment;
      if (!a || a.type === spine.AttachmentType.boundingbox) continue;
      let mesh = this.meshes.get(a);
      if (!mesh) {
        const indices = a.type === spine.AttachmentType.region ? [0, 1, 2, 2, 3, 0] : a.triangles;
        mesh = new PIXI.SimpleMesh(a.rendererObject.page.rendererObject, new Float32Array(a.uvs.length), new Float32Array(a.uvs), new Uint16Array(indices), PIXI.DRAW_MODES.TRIANGLES);
        this.meshes.set(a, mesh);
      }
      if (a.type === spine.AttachmentType.region) a.computeVertices(0, 0, slot.bone, mesh.vertices);
      else a.computeWorldVertices(0, 0, slot, mesh.vertices);
      mesh.alpha = slot.a * a.a * this.skeleton.a;
      mesh.tint = PIXI.utils.rgb2hex([slot.r * a.r, slot.g * a.g, slot.b * a.b]);
      mesh.blendMode = slot.data.additiveBlending ? PIXI.BLEND_MODES.ADD : PIXI.BLEND_MODES.NORMAL;
      this.group.addChild(mesh);
    }
  }
  advance(ms) {
    this.animation.update(ms / 1000); this.animation.apply(this.skeleton);
    this.skeleton.updateWorldTransform(); this.sync(); this.draw();
  }
  dispose() {for (const mesh of this.meshes.values()) mesh.destroy(); this.meshes.clear(); this.stage.destroy({children: true});}
}

class FramesPlayer {
  constructor(canvas) {this.canvas = canvas; this.ctx = canvas.getContext('2d'); this.elapsed = 0;}
  async load(resource) {
    const base = baseFor(resource);
    [this.sheet, this.manifest] = await Promise.all([image(base + resource.sheet), json(base + resource.manifest)]);
    this.setAction(resource.state);
    return this;
  }
  setAction(id) {
    this.state = this.manifest.states.find(s => s.id === id);
    if (!this.state) throw new Error('找不到帧动画动作');
    this.duration = this.state.durationsMs.reduce((a, b) => a + b, 0);
    this.elapsed = 0; this.draw(0);
  }
  draw(frame) {
    const {cellWidth: w, cellHeight: h} = this.manifest.atlas;
    const scale = Math.min(WIDTH * .7 / w, HEIGHT * .78 / h);
    this.ctx.clearRect(0, 0, WIDTH, HEIGHT);
    this.ctx.drawImage(this.sheet, frame * w, this.state.row * h, w, h, (WIDTH - w * scale) / 2, (HEIGHT - h * scale) / 2 + 10, w * scale, h * scale);
  }
  advance(ms) {
    this.elapsed = (this.elapsed + ms) % this.duration;
    let t = this.elapsed, frame = 0;
    while (frame < this.state.frameCount - 1 && t >= this.state.durationsMs[frame]) t -= this.state.durationsMs[frame++];
    this.draw(frame);
  }
  dispose() {}
}

export async function createPlayer(resource, canvas) {
  canvas.width = WIDTH; canvas.height = HEIGHT;
  const Player = resource.kind === 'Live2D' ? LivePlayer : resource.kind === 'Spine' ? SpinePlayer : FramesPlayer;
  const player = new Player(canvas);
  try {return await player.load(resource);} catch (error) {try {player.dispose();} catch {} throw error;}
}
