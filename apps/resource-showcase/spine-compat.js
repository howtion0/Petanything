/* Compatibility fix for the pinned Spine 2.1 JS runtime.
 * Its FlipX/FlipY timeline uses an unbound `boneIndex`; use the timeline instance.
 * Kept separate so the upstream runtime and its license remain byte-for-byte intact.
 */
(() => {
  for (const [Timeline, axis] of [[spine.FlipXTimeline, 'flipX'], [spine.FlipYTimeline, 'flipY']]) {
    Timeline.prototype.apply = function (skeleton, lastTime, time) {
      const frames = this.frames;
      if (time < frames[0]) {
        if (lastTime > time) this.apply(skeleton, lastTime, Number.MAX_VALUE);
        return;
      }
      if (lastTime > time) lastTime = -1;
      const index = (time >= frames[frames.length - 2] ? frames.length : spine.Animation.binarySearch(frames, time, 2)) - 2;
      if (frames[index] >= lastTime) skeleton.bones[this.boneIndex][axis] = frames[index + 1] !== 0;
    };
  }
})();
