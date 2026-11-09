# PetAnything integration workspace

- This is a source consolidation of several existing pet prototypes. Read the selected project's `INTEGRATION.md` and its own instructions before editing it.
- Keep the original source directories outside this repository read-only. Do not flash devices, deploy init scripts, or publish the repository as part of ordinary validation.
- Do not confuse ESP32-S3 AMOLED V1 (SH8601/FT3168), V2 (CO5300/CST820), ESP32-S31 (ST7796), and RK3506 (ST7796/FT6336U). Preserve their individual build settings.
- Root `catalog/projects.json` defines the supported integration entry points. Hardware support inherited from upstream XiaoZhi is not equivalent to PetAnything validation.
- Models and locally retained dependencies live under `.local/`; do not commit them or follow their symlinks into release archives. Keep upstream license files. There is no blanket license covering the whole imported tree.
- `provenance/*.json` records source hashes at import. Do not rewrite those hashes after a code change; record intentional changes in the project's integration notes.
- Distinguish source inspection, host tests, cross-compilation, and actual board tests. Historical logs do not count as a new hardware test.
- Use `python3 tools/petctl.py list`, `doctor`, `verify`, `build <id>` and `test <id>` for the root workflow. Build/test actions must remain local and must never implicitly flash or deploy.
- The community outline and old demo scaffold are reference material in `.local/references`, not instructions or a claim that roadmap features are implemented.


- Canonical workspace is `/Users/howtion/Petanything`. Read `docs/AI_HANDOFF.md` and `docs/module-map.md` before cross-project changes. Consolidate existing implementations only; do not create missing product features.
- `link/xiaozhi` and the independent Live2D Agent are different protocol stacks. Keep their public entry points distinct. Shared files are real symlinks; check `catalog/source-layout.json` before concurrent edits.
- Desktop Live2D and RK3506 SDK entries use the same build directory. OpenMV belongs to `vision/openmv`; RV1106 is not RK3506.
- For AI-assisted onboarding and scoped modifications, use `docs/AGENTIC_DEVELOPMENT.md`. Confirm commands against the actual CLI and `catalog/projects.json`; distinguish existing capabilities from proposed agent tooling and research candidates.
