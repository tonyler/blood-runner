# Blood Runner

A small playable 3D city-block traversal demo written in the [Blood](https://blood-lang.org/) programming language.

- **Live WebAssembly Demo (GitHub Pages):** https://tonyler.github.io/blood-runner/
- **100% Blood core:** game loop, 3D math, city-block AABB world (4 tall skyscrapers + 4 houses), Sonic-style speedster physics, wall-running up buildings, jump-from-anywhere, mid-air boost, upward launch momentum carryover, and Z-buffered 3D software rasterizer.
- **Targets:** Native Linux X11 (`dlopen("libX11.so.6")` thin C bridge) and WebAssembly (`wasm32-unknown-unknown`) on HTML `<canvas>`.

## Controls
- `W`/`A`/`S`/`D` or Arrow keys: Move & steer
- `Space`: Jump (ground, wall-jump, or mid-air)
- `Shift` / `E`: Speed boost / wall-climb boost / mid-air boost
- `R`: Reset (web) / `Esc` or `Q`: Quit (native)

## Build & Run Locally
```bash
blood check
blood test
blood run -- --verify        # headless traversal tour + 3 rendered PPM frames
blood build --release -o blood_runner_bin
./blood_runner_bin           # native X11 window
```
