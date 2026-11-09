# Resource Showcase — local browser preview

Added at the user's explicit request on 2026-11-05. This standalone local web prototype previews existing Live2D, Spine 2.1 and sprite-sheet assets. It does not change firmware or the shared native runtimes.

Run `python3 apps/resource-showcase/server.py` from any directory, then visit http://127.0.0.1:8766. Dependencies are retained in `.local/resource-showcase/vendor`; `python3 apps/resource-showcase/setup.py` restores them. No npm build is needed.

Assets are read through a restricted mapping to selected directories under this repository's `.local`. Original files are not rewritten. Download buttons produce local ZIPs containing the selected resource files, cached under `.local/resource-showcase/downloads`. The same selected resource ZIPs are included in the static export for direct downloads. Runtime and character licenses remain separate; vendor copyright/license headers are preserved. At the user’s explicit request, the latest static export is deployed to their Aliyun server at http://47.96.100.165/. Old files and active configuration were backed up before enabling the IP route. See VALIDATION.md for the exact state.

Live2D uses PixiJS 6.5.10, pixi-live2d-display 0.4.0 and the official Cubism Core. Spine uses the upstream 2.1-era JavaScript runtime at commit 194104f7425d809112da15ced506f8f863dc10b4, with a Pixi mesh adapter supporting region, mesh and weighted mesh attachments, animation state, draw order and slot tint/alpha. It is not a generic latest-Spine importer. The sprite adapter uses the existing animation manifest and source atlas (192×208 cells).

All GPU models share one WebGL renderer. Only the active card receives animation updates; inactive cards retain a rendered still in their own 2D canvas. Pointer leave, focus leave, filtering, offscreen and hidden-tab transitions stop playback. Clicking or tapping a character advances its action; the action wheel also supports arrows, keyboard, mouse wheel and touch swipe. Loading cards are serialized to avoid GPU work races and guarded against stale hover requests.

This is a browser/host preview, not evidence of board compatibility. Local validation results are recorded in VALIDATION.md. No core, platform or firmware build entry is changed.

`spine-compat.js` corrects the pinned upstream JS runtime's unbound `boneIndex` in FlipX/FlipY timeline application. It leaves the vendor file and original asset JSON untouched. This failure was reproduced with the real rikka_yurine wait animation before the fix.

`spine-data.js` normalizes missing animation times, repairs the old reader’s duration and sparse FFD data, and gives every slot its own deformation buffer. The upstream Slot prototype shared one buffer, which visibly corrupted Yurine’s hair and body. `players.js` fits current mesh vertices when switching actions so wide weapons stay in the preview. These are browser adapter changes, not modifications to imported source assets or vendor files.

The catalog contains nine resource bundles: Yachiyo, DS whale, ATRI, Beagle, Hiyori, Rikka Spine, original Yurine Spine, simple Rikka Spine and Haru. Beagle remains a single bundle. Yachiyo’s selected model dependencies were copied read-only from the user-designated RK3506 source into `.local/resource-showcase/imports`; the import manifest records original paths and hashes. Hiyori uses the existing retained RK3506 asset directory. ATRI has no separate motion files and exposes natural idle only.

The showcase also contains two browser-game cards: `game.html` (ATRI 接金币) and `jump.html` (六花跳一跳). They reuse the retained ATRI Live2D and simple Rikka Spine assets, while the game rules and scoring run entirely in the visitor’s browser. These pages are web previews only and do not change board firmware or claim hardware compatibility.

`python3 apps/resource-showcase/export_site.py` rebuilds `.local/resource-showcase/site` and `petanything-site.zip` from an explicit frontend/vendor/model allowlist. It never archives the repository or all of `.local`. Relative URLs support serving the export at a root or subdirectory. Exporting is local; this script does not deploy.

The multi-model Live2D catalog now reserves 64 MiB of Cubism Core memory once, after runtime readiness and before the first model is created. The default 16 MiB heap grew during loading and left the pinned framework’s earlier typed-array views stale, causing Yachiyo and DS to stop visibly animating despite advancing frame counters. This follows the upstream multi-model memory guidance: https://docs.live2d.com/4.2/en/cubism-sdk-manual/faq/ . Vendor code and resource files remain unchanged. Frontend module URLs carry `live2d-memory-1` so reloads fetch the repair.
