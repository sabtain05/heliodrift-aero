# Changelog

All notable changes to HELIODRIFT are documented in this file.

## [2.0.0] - 2026-12-22

### Added
- **JF-17 Thunder Aircraft:** Replaced the placeholder geometry with a multi-part procedural 3D JF-17 Thunder (stepped delta wings, DSI side intakes, dorsal spine, radome nose, bubble canopy, wingtip missile rails, and pulsing afterburner plume), with optional `assets/models/jf17.glb` loading support.
- **Open-World Himalayan Environment:** Added endless snow-capped Himalayan mountain ranges, volumetric-style atmospheric clouds, and three switchable high-altitude sky backdrops (`B` key: golden sunset, Himalayan peaks, and sunlit clouds).
- **Aviation Speedometer HUD:** Added a bottom-right military-style digital HUD displaying real-time airspeed in `KM/H`, altitude in meters, and an afterburner (`A/B`) indicator.
- **Jet Engine & Wind Audio:** Implemented continuous procedural jet turbine and wind audio with speed-based pitch and volume modulation, smooth fade-out on crash, browser audio-unlock handling, and optional `.ogg` file support.
- **Cinematic Chase Camera:** Added a smooth third-person chase camera with banking roll, pitch lead, dynamic speed-based FOV, and crash camera shake.
- **Start Screen & Controls:** Added the JF-17 Thunder banner card (`jf17_card.jpg`), pause/resume support (`P` / `Esc`), afterburner (`Shift`) and airbrake (`Ctrl`) controls, and mobile touch steering.

### Changed
- **Open-World Flight Physics:** Transitioned from tunnel-constrained movement to free 3D open-world endless flight with smooth banking, pitching, and natural aviation obstacles (mountain spires and tethered radar beacons).
- **Atmospheric Shader (`solar_aero.fs`):** Updated forward lighting for golden sunset tinting, rim highlights, and distance-based horizon fog.
- **WebAssembly & Asset Pipeline:** Converted sky backdrop textures to `.png` for Raylib WebGL compatibility, guarded JS/WASM bridges with `__EMSCRIPTEN__`, and added HiDPI canvas scaling (`devicePixelRatio` capped at 2x).

### Removed
- Removed the circular tunnel geometry, walls, and tunnel-based camera/movement systems.
- Removed the blue block placeholder aircraft.
- Completely removed the score counter, multipliers, and all score-related UI and calculations.

## [1.0.0] - 2026-12-05

### Added
- Procedural 3D 360-degree rotating sky-highway and hover-craft built in C and raylib.
- Solar Aero daylight theme with custom GLSL directional lighting, rim lighting, atmospheric sky fog, and lightweight bloom post-processing.
- Near-miss detection system with 2x to 8x score multiplier stacking, sunburst-gold screen flash, micro-screen-shake, and pitch-scaled procedural audio.
- 0.2-second instant restart loop with 3D geometric crash shard shattering.
- Persistent Ghost Racer and high score saving via browser localStorage.
- Frosted-glass HTML HUD using Outfit, Inter, and Roboto Mono fonts with desktop keyboard and mobile touch controls.
- Emscripten WebAssembly PowerShell build pipeline and Vercel static deployment configuration.
