# Solar Explorer 3D

Self-contained 3D build. Nothing outside this folder is needed.

## Run

```sh
make run      # builds bin/solar-explorer-3d and runs it
make test     # 3D physics self-checks (no display needed)
```

## Controls

- **Mouse wheel** dolly zoom · **WASD** fly the camera · **right-drag** orbit · **middle-drag** pan
- **Click a planet** ray-pick + animated follow · **X** release · **ESC** quit
- **MENU button** (top-left) toggles the grid and orbit trails · **G** grid · **M** menu
- **Space** pause · **R** reset · **←/→** warp rate · bottom slider = warp (−10 to +10 yr/s, log)

## Layout

```
src/
  core/       constants.h, types.h (shared with 2d)
  sim3d/      3D physics: z-gravity integrator, inclined initial states,
              3D Kepler (Ω, i, ω rotation), capped orbit sampling
  sim/kepler.c + bodies_data.h   shared eccentric-anomaly solver + catalogue
  render3d/   Camera3D wrapper (follow state machine), textured sphere
              renderer, 3D orbit trails, projected labels
  assets/     texture/font loading
  main3d.c    entry point
  raylib.h, raymath.h   vendored headers
tests/        test_physics3d.c — 15 self-checks (incl. inclination)
assets/       planet textures, fonts, UI icons
lib/          libraylib.so.6.2
```

World scale is 1e-9 (metres → scene units) so raylib's float Vector3 stays
precise; `camera3d_to_raylib` / `camera3d_from_raylib` convert.
# universe-sim-3d
