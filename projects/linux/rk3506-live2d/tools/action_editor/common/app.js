const FALLBACK_PARAMS = [
  { id: "ParamAngleX", name: "头 左右", min: -30, max: 30, def: 0, group: "头部" },
  { id: "ParamAngleY", name: "头 上下", min: -30, max: 30, def: 0, group: "头部" },
  { id: "ParamAngleZ", name: "头 倾斜", min: -30, max: 30, def: 0, group: "头部" },
  { id: "ParamBodyAngleX", name: "身体 左右", min: -10, max: 10, def: 0, group: "身体" },
  { id: "ParamBodyAngleY", name: "身体 前后", min: -10, max: 10, def: 0, group: "身体" },
  { id: "ParamBodyAngleZ", name: "身体 倾斜", min: -10, max: 10, def: 0, group: "身体" },
  { id: "ParamEyeLOpen", name: "左眼 开闭", min: 0, max: 1, def: 1, group: "面部" },
  { id: "ParamEyeROpen", name: "右眼 开闭", min: 0, max: 1, def: 1, group: "面部" },
  { id: "ParamEyeBallX", name: "眼球 左右", min: -1, max: 1, def: 0, group: "面部" },
  { id: "ParamEyeBallY", name: "眼球 上下", min: -1, max: 1, def: 0, group: "面部" },
  { id: "ParamBrowLY", name: "左眉 上下", min: -1, max: 1, def: 0, group: "面部" },
  { id: "ParamBrowRY", name: "右眉 上下", min: -1, max: 1, def: 0, group: "面部" },
  { id: "ParamBrowLAngle", name: "左眉 角度", min: -1, max: 1, def: 0, group: "面部" },
  { id: "ParamBrowRAngle", name: "右眉 角度", min: -1, max: 1, def: 0, group: "面部" },
  { id: "ParamMouthForm", name: "嘴 变形", min: -1, max: 1, def: 0, group: "嘴巴" },
  { id: "ParamMouthOpenY", name: "嘴 开合", min: 0, max: 1, def: 0, group: "嘴巴" },
  { id: "ParamCheek", name: "脸红", min: 0, max: 1, def: 0, group: "面部" },
  { id: "ParamBreath", name: "呼吸", min: 0, max: 1, def: 0, group: "身体" },
  { id: "Param12", name: "左手 抬起", min: 0, max: 30, def: 0, group: "手部" },
  { id: "Param13", name: "右手 抬起", min: 0, max: 30, def: 0, group: "手部" }
];

const state = {
  model: window.OPENLIVE2D_MODEL_CONFIG?.model || "ATRI",
  renderModel: window.OPENLIVE2D_MODEL_CONFIG?.renderModel || "ATRI_lvgl_1024",
  params: window.OPENLIVE2D_MODEL_CONFIG?.params || FALLBACK_PARAMS,
  values: Object.fromEntries((window.OPENLIVE2D_MODEL_CONFIG?.params || FALLBACK_PARAMS).map((p) => [p.id, p.def])),
  keys: [],
  playing: false,
  playStartedAt: 0,
  playOffset: 0
};

const el = {
  sliderBoard: document.getElementById("sliderBoard"),
  actionName: document.getElementById("actionName"),
  durationMs: document.getElementById("durationMs"),
  resolution: document.getElementById("distillResolution"),
  timeScrub: document.getElementById("timeScrub"),
  timeLabel: document.getElementById("timeLabel"),
  keyframeList: document.getElementById("keyframeList"),
  keyCount: document.getElementById("keyCount"),
  cdiFile: document.getElementById("cdiFile"),
  actionFile: document.getElementById("actionFile")
};

function clamp(value, min, max) {
  return Math.max(min, Math.min(max, value));
}

function stepFor(param) {
  const span = param.max - param.min;
  if (span <= 1) return 0.01;
  if (span <= 2) return 0.02;
  return 0.1;
}

function renderSliders() {
  el.sliderBoard.innerHTML = "";
  state.params.forEach((param) => {
    const value = state.values[param.id] ?? param.def;
    const tile = document.createElement("article");
    tile.className = "slider-tile";
    tile.innerHTML = `
      <div class="slider-head">
        <strong>${param.name}</strong>
        <code>${param.id}</code>
      </div>
      <div class="slider-row">
        <input type="range" min="${param.min}" max="${param.max}" step="${stepFor(param)}" value="${value}" data-param="${param.id}">
        <input type="number" min="${param.min}" max="${param.max}" step="${stepFor(param)}" value="${value}" data-number="${param.id}">
      </div>
      <div class="range-meta"><span>${param.min}</span><span>${param.group}</span><span>${param.max}</span></div>
    `;
    el.sliderBoard.appendChild(tile);
  });
}

function setParam(id, value) {
  const param = state.params.find((p) => p.id === id);
  if (!param) return;
  const next = clamp(Number(value), param.min, param.max);
  state.values[id] = next;
  document.querySelectorAll(`[data-param="${id}"]`).forEach((input) => { input.value = next; });
  document.querySelectorAll(`[data-number="${id}"]`).forEach((input) => { input.value = Number(next.toFixed(3)); });
  updatePreview();
}

function updatePreview() {
  const v = state.values;
  const headX = v.ParamAngleX || 0;
  const headY = v.ParamAngleY || 0;
  const headZ = v.ParamAngleZ || 0;
  const bodyX = v.ParamBodyAngleX || 0;
  const bodyY = v.ParamBodyAngleY || 0;
  const bodyZ = v.ParamBodyAngleZ || 0;
  const leftHand = v.Param12 || 0;
  const rightHand = v.Param13 || 0;
  const leftArmRot =
    (v.Param_Angle_Rotation_1_hand_left_1 || 0) +
    (v.Param_Angle_Rotation_2_hand_left_1 || 0) * 0.45 +
    (v.Param10 || 0) * 0.35;
  const rightArmRot =
    (v.Param_Angle_Rotation_1_hand_right || 0) +
    (v.Param_Angle_Rotation_2_hand_right || 0) * 0.45 -
    (v.Param11 || 0) * 0.35;
  const mouth = v.ParamMouthOpenY || 0;
  const cheek = v.ParamCheek || 0;
  const leftEye = v.ParamEyeLOpen ?? 1;
  const rightEye = v.ParamEyeROpen ?? 1;
  const browL = v.ParamBrowLY || 0;
  const browR = v.ParamBrowRY || 0;

  document.getElementById("avatarHead").style.transform =
    `translate(${headX * 0.45}px, ${-headY * 0.28}px) rotate(${headZ}deg)`;
  document.getElementById("avatarBody").style.transform =
    `translate(${bodyX * 1.1}px, ${-bodyY * 0.5}px) rotate(${bodyZ}deg)`;
  document.getElementById("leftArm").style.transform =
    `rotate(${-12 - leftHand * 4.2 + leftArmRot}deg) translateY(${-leftHand * 0.9}px)`;
  document.getElementById("rightArm").style.transform =
    `rotate(${12 + rightHand * 4.2 + rightArmRot}deg) translateY(${-rightHand * 0.9}px)`;
  document.getElementById("mouth").style.height = `${8 + mouth * 24}px`;
  document.getElementById("mouth").style.borderRadius = mouth > 0.45 ? "8px" : "0 0 8px 8px";
  document.getElementById("leftEye").style.transform = `scaleY(${Math.max(0.08, leftEye)})`;
  document.getElementById("rightEye").style.transform = `scaleY(${Math.max(0.08, rightEye)})`;
  document.getElementById("leftBrow").style.transform = `translateY(${-browL * 10}px) rotate(${(v.ParamBrowLAngle || 0) * 18}deg)`;
  document.getElementById("rightBrow").style.transform = `translateY(${-browR * 10}px) rotate(${(v.ParamBrowRAngle || 0) * -18}deg)`;
  document.getElementById("leftCheek").style.opacity = cheek;
  document.getElementById("rightCheek").style.opacity = cheek;
}

function currentTime() {
  return Number(el.timeScrub.value);
}

function setTime(ms) {
  const duration = Number(el.durationMs.value);
  const value = clamp(ms, 0, duration);
  el.timeScrub.max = duration;
  el.timeScrub.value = value;
  el.timeLabel.textContent = `${Math.round(value)}ms`;
}

function recordKeyframe() {
  const time = currentTime();
  Object.entries(state.values).forEach(([id, value]) => {
    const param = state.params.find((p) => p.id === id);
    if (!param || Math.abs(value - param.def) < 0.0001) return;
    const existing = state.keys.find((key) => key.id === id && key.time === time);
    if (existing) existing.value = value;
    else state.keys.push({ id, time, value });
  });
  state.keys.sort((a, b) => a.time - b.time || a.id.localeCompare(b.id));
  renderKeys();
}

function renderKeys() {
  el.keyframeList.innerHTML = "";
  el.keyCount.textContent = `${state.keys.length} keys`;
  state.keys.forEach((key, index) => {
    const param = state.params.find((p) => p.id === key.id);
    const row = document.createElement("div");
    row.className = "key-item";
    row.innerHTML = `
      <strong>${key.time}ms</strong>
      <small>${param?.name || key.id} / ${key.id} = ${Number(key.value.toFixed(3))}</small>
      <button type="button" data-delete-key="${index}">删</button>
    `;
    el.keyframeList.appendChild(row);
  });
}

function valueAt(paramId, time) {
  const param = state.params.find((p) => p.id === paramId);
  const keys = state.keys.filter((key) => key.id === paramId).sort((a, b) => a.time - b.time);
  if (!param || keys.length === 0) return state.values[paramId] ?? param.def;
  if (time <= keys[0].time) return keys[0].value;
  if (time >= keys[keys.length - 1].time) return keys[keys.length - 1].value;
  for (let i = 0; i < keys.length - 1; i++) {
    const a = keys[i];
    const b = keys[i + 1];
    if (time >= a.time && time <= b.time) {
      const t = (time - a.time) / (b.time - a.time);
      const eased = t * t * (3 - 2 * t);
      return a.value + (b.value - a.value) * eased;
    }
  }
  return param.def;
}

function applyTimeline(time) {
  state.params.forEach((param) => setParam(param.id, valueAt(param.id, time)));
}

function tick(now) {
  if (!state.playing) return;
  const duration = Number(el.durationMs.value);
  const elapsed = (now - state.playStartedAt + state.playOffset) % Math.max(duration, 1);
  setTime(elapsed);
  applyTimeline(elapsed);
  requestAnimationFrame(tick);
}

function actionDocument() {
  const tracks = [];
  const byId = new Map();
  state.keys.forEach((key) => {
    if (!byId.has(key.id)) byId.set(key.id, []);
    byId.get(key.id).push([key.time, Number(key.value.toFixed(4))]);
  });
  byId.forEach((keys, id) => tracks.push({ id, keys: keys.sort((a, b) => a[0] - b[0]) }));
  return {
    format: "openlive2d.action.v1",
    name: el.actionName.value.trim() || "unnamed_action",
    duration_ms: Number(el.durationMs.value),
    distill_resolution: Number(el.resolution.value),
    interpolation: "smoothstep",
    tracks
  };
}

function downloadJson(filename, data) {
  const blob = new Blob([JSON.stringify(data, null, 2)], { type: "application/json" });
  const url = URL.createObjectURL(blob);
  const a = document.createElement("a");
  a.href = url;
  a.download = filename;
  a.click();
  URL.revokeObjectURL(url);
}

function saveAction() {
  const name = (el.actionName.value.trim() || "action").replace(/[^a-zA-Z0-9_-]+/g, "_");
  downloadJson(`${name}.openlive2d_action.json`, actionDocument());
}

function saveModelPack() {
  const name = (el.actionName.value.trim() || "model_pack").replace(/[^a-zA-Z0-9_-]+/g, "_");
  downloadJson(`${name}.openlive2d_model_pack.json`, {
    format: "openlive2d.model_pack.v1",
    model: state.model,
    distill_resolution: Number(el.resolution.value),
    actions: [actionDocument()],
    generated_by: "tools/action_editor"
  });
}

function applyPreset(name) {
  const duration = Number(el.durationMs.value);
  state.keys = [];
  state.params.forEach((param) => { state.values[param.id] = param.def; });
  if (name === "resetPose") {
    renderSliders();
    updatePreview();
    renderKeys();
    return;
  }
  const add = (id, points) => points.forEach(([ratio, value]) => {
    state.keys.push({ id, time: Math.round(duration * ratio), value });
  });
  if (name === "leftHalfRightFullNod") {
    add("Param12", [[0, 0], [.25, 15], [.8, 15], [1, 0]]);
    add("Param13", [[0, 0], [.2, 30], [.82, 30], [1, 0]]);
    add("ParamBodyAngleZ", [[0, 0], [.3, -8], [.82, -8], [1, 0]]);
    add("ParamAngleY", [[0, 0], [.28, -18], [.5, 4], [.72, -14], [1, 0]]);
  } else if (name === "bothHandsHappy") {
    add("Param12", [[0, 0], [.22, 30], [.82, 30], [1, 0]]);
    add("Param13", [[0, 0], [.22, 30], [.82, 30], [1, 0]]);
    add("ParamMouthOpenY", [[0, 0], [.25, .65], [.82, .45], [1, 0]]);
    add("ParamBrowLY", [[0, 0], [.25, .6], [.82, .6], [1, 0]]);
    add("ParamBrowRY", [[0, 0], [.25, .6], [.82, .6], [1, 0]]);
  } else if (name === "openArms") {
    add("Param12", [[0, 0], [.25, 16], [.82, 16], [1, 0]]);
    add("Param13", [[0, 0], [.25, 16], [.82, 16], [1, 0]]);
    add("Param_Angle_Rotation_1_hand_left_1", [[0, 0], [.25, 35], [.82, 35], [1, 0]]);
    add("Param_Angle_Rotation_2_hand_left_1", [[0, 0], [.25, 18], [.82, 18], [1, 0]]);
    add("Param_Angle_Rotation_1_hand_right", [[0, 0], [.25, -35], [.82, -35], [1, 0]]);
    add("Param_Angle_Rotation_2_hand_right", [[0, 0], [.25, -18], [.82, -18], [1, 0]]);
    add("ParamMouthOpenY", [[0, 0], [.25, .35], [.82, .35], [1, 0]]);
  } else if (name === "talkShy") {
    add("ParamMouthOpenY", [[0, 0], [.15, .75], [.3, .15], [.45, .65], [.6, .12], [.8, .45], [1, 0]]);
    add("ParamCheek", [[0, 0], [.2, .9], [.8, .9], [1, 0]]);
    add("ParamAngleZ", [[0, 0], [.25, -8], [.8, -8], [1, 0]]);
  }
  renderKeys();
  applyTimeline(currentTime());
}

function parseCdiNames(data) {
  const names = new Map();
  function walk(node) {
    if (Array.isArray(node)) node.forEach(walk);
    else if (node && typeof node === "object") {
      if (node.Id && node.Name) names.set(node.Id, node.Name);
      Object.values(node).forEach(walk);
    }
  }
  walk(data);
  state.params = state.params.map((param) => ({ ...param, name: names.get(param.id) || param.name }));
  renderSliders();
}

function loadAction(data) {
  if (!data || !Array.isArray(data.tracks)) return;
  el.actionName.value = data.name || "loaded_action";
  el.durationMs.value = data.duration_ms || 1600;
  if (data.distill_resolution) el.resolution.value = String(data.distill_resolution);
  state.keys = [];
  data.tracks.forEach((track) => {
    (track.keys || []).forEach(([time, value]) => state.keys.push({ id: track.id, time, value }));
  });
  state.keys.sort((a, b) => a.time - b.time || a.id.localeCompare(b.id));
  renderKeys();
  setTime(0);
  applyTimeline(0);
}

el.sliderBoard.addEventListener("input", (event) => {
  const id = event.target.dataset.param || event.target.dataset.number;
  if (id) setParam(id, event.target.value);
});

el.keyframeList.addEventListener("click", (event) => {
  const index = event.target.dataset.deleteKey;
  if (index === undefined) return;
  state.keys.splice(Number(index), 1);
  renderKeys();
});

document.getElementById("playBtn").addEventListener("click", () => {
  state.playing = true;
  state.playStartedAt = performance.now();
  state.playOffset = currentTime();
  requestAnimationFrame(tick);
});
document.getElementById("stopBtn").addEventListener("click", () => { state.playing = false; });
document.getElementById("keyBtn").addEventListener("click", recordKeyframe);
document.getElementById("saveBtn").addEventListener("click", saveAction);
document.getElementById("saveAsModelBtn").addEventListener("click", saveModelPack);
document.getElementById("loadCdiBtn").addEventListener("click", () => el.cdiFile.click());
document.getElementById("loadActionBtn").addEventListener("click", () => el.actionFile.click());

el.timeScrub.addEventListener("input", () => {
  state.playing = false;
  setTime(Number(el.timeScrub.value));
  applyTimeline(currentTime());
});
el.durationMs.addEventListener("input", () => setTime(currentTime()));
document.querySelector(".quick-composer").addEventListener("click", (event) => {
  const preset = event.target.dataset.preset;
  if (preset) applyPreset(preset);
});
el.cdiFile.addEventListener("change", async () => {
  const file = el.cdiFile.files[0];
  if (!file) return;
  parseCdiNames(JSON.parse(await file.text()));
});
el.actionFile.addEventListener("change", async () => {
  const file = el.actionFile.files[0];
  if (!file) return;
  loadAction(JSON.parse(await file.text()));
});

renderSliders();
setTime(0);
updatePreview();
applyPreset("leftHalfRightFullNod");
