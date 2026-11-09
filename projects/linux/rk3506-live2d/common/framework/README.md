# framework

The framework layer owns Live2D runtime behavior above Core.

It should eventually contain:

- `model3.json` loading
- `.moc3` lifecycle management through Core
- texture metadata
- motion and expression updates
- physics and pose updates
- hit areas and user data
- drawable submission to renderers

This layer should be configurable so small targets can disable features.

