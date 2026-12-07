# HELIODRIFT

A 60 FPS 3D gravity-shift sky runner compiled from C and raylib to WebAssembly via Emscripten.

## Features

- **Solar Aero Visuals:** Procedural flat-shaded 3D geometry with custom GLSL daylight lighting, horizon fog, and lightweight solar bloom.
- **360° Wall-Riding:** Steer freely around the entire floating sky-highway while the world and camera roll seamlessly with your hover-craft.
- **Near-Miss Multiplier Loop:** Graze coral-red barriers to stack 2x, 4x, and 8x score multipliers with audio-visual feedback.
- **0.2-Second Instant Restart:** Zero loading screens between runs.
- **Ghost Racer:** Automatically records and replays your personal best run from `localStorage`.
- **Zero External Assets:** All 3D geometry, shaders, and sound effects are generated in code.

## Controls

| Action | Desktop | Mobile |
| :--- | :--- | :--- |
| Steer Left / Right (360°) | `A` / `D` or `Left` / `Right` | Hold Left / Right Half of Screen |
| Start / Instant Restart | `Space` / `Enter` / `R` | Tap Button |

## Build for Web (Emscripten)

1. Ensure `emcc` (Emscripten SDK) is active in your shell and `libraylib.a` (compiled for Web) is available.
2. Run the build script:

```powershell
.\build.ps1 -RaylibWebDir "C:\raylib\src"

```

3. Preview locally:

```powershell
npx serve dist

```

## Deploy to Vercel

```powershell
vercel --prod

```

## License

MIT

---

<strong>A Sabtain Ali production</strong>
