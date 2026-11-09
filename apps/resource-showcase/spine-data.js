// Normalize 2.1 JSON defaults and repair duration/FFD gaps in the pinned JS reader.
// Original assets and the vendored runtime stay untouched.
export function prepareSpineData(data) {
  function defaults(value) {
    if (Array.isArray(value)) {
      for (const item of value) if (item && typeof item === 'object' && !Array.isArray(item)) {
        if (!Object.hasOwn(item,'time')) item.time = 0;
        defaults(item);
      }
    } else if (value && typeof value === 'object') Object.values(value).forEach(defaults);
  }
  Object.values(data.animations).forEach(defaults);
}
export function repairSpineData(parsed, source) {
  function duration(value) {
    if (!value || typeof value !== 'object') return 0;
    return Math.max(Number.isFinite(value.time) ? value.time : 0, ...Object.values(value).map(duration));
  }
  for (const animation of parsed.animations) {
    const raw = source.animations[animation.name];
    animation.duration = duration(raw);
    for (const timeline of animation.timelines) {
      if (!(timeline instanceof spine.FfdTimeline)) continue;
      const slotName = parsed.slots[timeline.slotIndex].name;
      const attachment = timeline.attachment;
      let keys;
      for (const skin of Object.values(raw.ffd || {})) {
        if (skin[slotName]?.[attachment.name]) {keys = skin[slotName][attachment.name]; break;}
      }
      if (!keys) throw new Error('FFD keyframes missing: ' + attachment.name);
      const isMesh = attachment.type === spine.AttachmentType.mesh;
      const count = isMesh ? attachment.vertices.length : attachment.weights.length / 3 * 2;
      timeline.frameVertices = keys.map(key => {
        const vertices = isMesh ? Array.from(attachment.vertices) : Array(count).fill(0);
        for (let i=0;i<(key.vertices?.length || 0);i++) vertices[i+(key.offset || 0)] += key.vertices[i];
        return vertices;
      });
    }
  }
}

export function createSpineSkeleton(parsed) {
  const skeleton = new spine.Skeleton(parsed);
  // The pinned 2.1 runtime defines attachmentVertices on Slot.prototype.
  // Sharing that array deforms unrelated meshes and even other character cards.
  for (const slot of skeleton.slots) slot.attachmentVertices = [];
  return skeleton;
}
