import fs from 'node:fs';
import vm from 'node:vm';
import assert from 'node:assert/strict';
import {prepareSpineData,repairSpineData,createSpineSkeleton} from './spine-data.js';
vm.runInThisContext(fs.readFileSync('.local/resource-showcase/vendor/spine21.js','utf8'));
vm.runInThisContext(fs.readFileSync('apps/resource-showcase/spine-compat.js','utf8'));
const fixtures=[['assets/spine/rikka/rikka.json','assets/spine/rikka/rikka.atlas'],['assets/spine/rikka_yurine/rikka_yurine.json','assets/spine/rikka_yurine/rikka_yurine.atlas'],['.local/resource-showcase/generated/yurine-original.json','assets/spine/gfl-yurine/yurine.atlas']];
let checked=0;
for (const [file,atlasFile] of fixtures) {
 const data=JSON.parse(fs.readFileSync(file));prepareSpineData(data);
 const atlas=new spine.Atlas(fs.readFileSync(atlasFile,'utf8'),{load(page){page.width=1024;page.height=1024;},unload(){}});
 const parsed=new spine.SkeletonJson(new spine.AtlasAttachmentLoader(atlas)).readSkeletonData(data);repairSpineData(parsed,data);
 const skeleton=createSpineSkeleton(parsed);
 const second=createSpineSkeleton(parsed);
 assert.equal(new Set([...skeleton.slots,...second.slots].map(s=>s.attachmentVertices)).size,skeleton.slots.length*2);
 const state=new spine.AnimationState(new spine.AnimationStateData(parsed));
 for (const anim of parsed.animations) {
  assert(Number.isFinite(anim.duration),anim.name+' duration');
  skeleton.setToSetupPose();state.setAnimationByName(0,anim.name,true);
  for(let i=0;i<62;i++) {
   state.update(Math.max(anim.duration,1)/30);state.apply(skeleton);skeleton.updateWorldTransform();
   for(const b of skeleton.bones) assert([b.worldX,b.worldY,b.m00,b.m01,b.m10,b.m11].every(Number.isFinite),file+' '+anim.name+' bone '+b.data.name);
   for(const slot of skeleton.slots) assert(slot.attachmentVertices.every(Number.isFinite),file+' '+anim.name+' FFD');
  }
  checked++;
 }
}
console.log(`PASS: ${checked} Spine animations, consecutive switches and two loops each; finite transforms/FFD.`);
