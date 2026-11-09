# Resource showcase validation — 2026-11-05

Scope: local browser preview and host tests. No firmware, cross-compilation, board tests or device flashing.

- Final browser click downloaded `yurine-original-preview-resources.zip`; all three entries passed ZIP integrity validation.
- Final static export contains 185 files and passed ZIP integrity validation; exported app/player/Spine adapter bytes match the latest source. SHA-256: `8016e794fba2a85dcb87165b06e544c69d7fe289bb532243ce5940f6ff526378`.
- Nine catalog entries and their ZIP downloads validated; ZIP contents are selected model resources. Hiyori contains 18 files, Yachiyo 13 selected dependencies. Beagle is one resource bundle.
- Restricted asset/download mappings rejected out-of-scope and traversal requests.
- `node apps/resource-showcase/test-spine.mjs`: 32 actions across the three Spine bundles pass finite-duration, bone transform and deformation-array checks through repeated animation loops. The test uses the real adapter helpers and verifies distinct deformation buffers across slots and skeleton instances.
- Browser action switching checked for all eight actions on each Yurine/Rikka reskin, all ten Hiyori actions and all three Yachiyo actions, with no captured console errors.
- After the final independent-buffer and mesh-fit changes, reloaded the local page and checked original Yurine victoryloop. Hair/body render correctly; the complete gun fits the card. No browser console errors. Screenshot retained at `.local/resource-showcase/yurine-preview-fixed.png`.
- Playback stops when cards become inactive; the user-facing page remains available at http://127.0.0.1:8766/. Mobile-device and cross-browser coverage is not claimed.

## Browser games — local validation 2026-11-05

- Added two catalog cards under the `小游戏` filter: ATRI 接金币 and 六花跳一跳. Cards navigate to standalone game pages instead of producing resource ZIPs. 六花跳一跳 now uses the richer `yurine/rikka_yurine` reskin (百合铃骨架改版, 8 actions), not the old simple cutout.
- `node --check` passes for `app.js`, `game.js` and `jump.js`; `python3 -m py_compile` passes for `server.py` and `export_site.py`.
- Local server returned HTTP 200 for both game pages and `/api/resources` returned 11 entries (nine resource bundles plus two games). A headless browser smoke check loaded the ATRI game and its model assets; software WebGL rendered ATRI and the page’s mouse-follow loop is active before the game starts.
- The games are client-side demos. Score/best state is local browser state; no server-side ranking or account system is implemented. Jump starts from the button, keyboard, or a click/tap in the game area; the loop is canceled on game over.

## Previous deployment state — completed 2026-11-05 (Asia/Taipei)

The two-game update was deployed on 2026-11-05 at 22:14 Asia/Taipei through the authenticated Aliyun Workbench browser terminal as admin with sudo. Ten frontend/catalog files from the current local export were transferred as a compressed payload, hash-checked, and published with per-file atomic replacements. Previous files and a manifest are backed up at `/var/backups/petanything/games-20261105T141403411418Z`. Caddy configuration and model/download assets were unchanged. All ten public files returned HTTP 200 and matched local export bytes; the public catalog now contains nine resource bundles and two games. Independent public browser smoke checks loaded both characters and clicked Start: ATRI entered play, and Rikka entered play with an advancing score. These are deployment smoke checks, not a complete gameplay acceptance test. The full local archive SHA-256 is `a24d047d4dd9c09b8ec191a9832ff202714d4a847a163b23a3ba74981ed00921`.

The previous 185-file export (SHA-256 recorded below) was uploaded via authenticated Aliyun Workbench, checked against its hash and extracted to `/var/www/zhi-forge/petanything` on 47.96.100.165.

- Public URL: http://47.96.100.165/ . Caddy HTTP host route serves the static site; downloads set Content-Disposition attachment.
- Previous site, the original on-disk Caddyfile, and active Caddy JSON backed up at `/var/backups/petanything/20261104T191618Z` (UTC timestamp).
- New Caddy configuration validated; its adapted existing HTTPS route was compared to the previous active route (ignoring only the generated config hide path) before applying. Caddy reload succeeded and service is active. Configuration is now persisted in `/etc/caddy/Caddyfile`.
- Public catalog returned HTTP 200 with nine resources; served Spine adapter bytes match latest local source.
- All nine complete download ZIPs fetched through public IP, matched local export bytes, and passed ZIP integrity checks. A range download returned HTTP 206 and the requested Content-Range.
- Public browser checked Yachiyo action switching and corrected Yurine victoryloop without console errors. Screenshot: `.local/resource-showcase/public-site-20261105.png`.
- Existing HTTPS site checked with host resolution forced to this server: HTTP 200, 684-byte page. No DNS changes.

The ZHI Forge source-backup side task was canceled by the user; no source backup was claimed or created. Domain purchase/registration, ICP filing and HTTPS for a new custom domain have not been performed. Domain checks are separate from deployment.

## Live2D multi-model freeze repair — 2026-11-05

Reproduced actual frozen drawing, not only playback status: Yachiyo’s animation time advanced from 5894 to 11660 ms and model parameters changed, but the rendered pixel checksum stayed at -134272786. This occurred after other models loaded.

Reserved 64 MiB before the first Live2D model allocation using the Core’s exposed memory API. With all nine cards ready, Yachiyo’s rendered checksum changed from 408397166 to 368452536 and DS from -1122965692 to -858512174. Temporary parameter/pixel diagnostics were removed before publishing. JS syntax checks passed.

Published the three modified frontend files through authenticated Workbench; old files are backed up at `/var/backups/petanything/live2d-memory-20261104T192545Z`. Public file bytes match local source. All nine cards were loaded in the public browser, then Yachiyo and DS were revisited. Screenshots show changing model pixels within both canvas areas, with no console errors. Proof frames are retained under `.local/resource-showcase/{yachiyo,ds}-online-{a,b}.png`.

The current full local export SHA-256 is `5a9ee15f7b28850388db276d55c9b2155c065a6354ad788c8bbe7b7910d96879` (supersedes the pre-fix archive hash above). No model ZIP content or server configuration changed in this repair.

## Custom domain preparation — 2026-11-05 03:35 (Asia/Taipei)

At the user's explicit request, added enabled A records for `@` and `www` under `petanything.net` in Aliyun DNS, both pointing to `47.96.100.165`, default line, TTL 10 minutes. The console visibly confirms both records. Proof: `.local/resource-showcase/domain-dns-20261105.png`.

Added the two HTTP hostnames to the existing PetAnything Caddy route, preserving the IP route and the separate zhiforge.org configuration. Previous Caddyfile and active JSON are backed up at `/var/backups/petanything/domain-20261104T193543Z`. Caddy validation/reload succeeded and service remains active. All three Host headers return HTTP 200 for the same 7980-byte catalog via the public IP; local server checks also passed. This host-routing test is not proof of public DNS propagation.

Public DNS-over-HTTPS lookup returned NXDOMAIN for both names. Domain registration console still reports not real-name verified, and the DNS console reports missing queried NS. Records are saved, but public domain access is not yet verified. User must complete domain-holder verification; mainland site launch also requires ICP filing. No identity documents were submitted, no filing was performed, and HTTPS for these names has not been enabled. Existing IP website remains available. No DNS settings for zhiforge.org were changed.
