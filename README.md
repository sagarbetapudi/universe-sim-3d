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
- **B** spawn a body: click to place it, drag to aim the velocity, release to
  create · **1**–**5** pick the preset (asteroid, moon, planet, gas giant, star)
  · **right-click** cancels
- **Space** pause · **R** reset · **←/→** warp rate · bottom slider = warp (−10 to +10 yr/s, log)

## Physics

- **Mutual N-body gravity**: every body pulls on every other one, including the
  Sun, so the system stays centred on its own barycentre and the planets
  perturb each other. Plummer softening keeps the acceleration finite when two
  bodies pass through each other.
- **Inelastic collisions**: overlapping bodies merge, conserving mass, linear
  momentum and combined volume. The impact energy becomes heat.
- **Keplerian orbits**: closed and hyperbolic trajectories are both supported,
  so a body aimed faster than escape velocity still shows the path it will take.

## Layout

```
src/
  core/       constants.h, types.h (shared with 2d)
  sim3d/      3D physics: mutual N-body integrator with softening, collisions
              and merging, inclined initial states, 3D Kepler (Ω, i, ω
              rotation), closed and hyperbolic orbit sampling
  sim/kepler.c + bodies_data.h   shared eccentric-anomaly solver + catalogue
  render3d/   Camera3D wrapper (follow state machine), textured sphere
              renderer, 3D orbit trails, projected labels, spawner tool
  assets/     texture/font loading
  main3d.c    entry point
  raylib.h, raymath.h   vendored headers
tests/        test_physics3d.c — 32 self-checks
assets/       planet textures, fonts, UI icons
lib/          libraylib.so.6.2
```

World scale is 1e-9 (metres → scene units) so raylib's float Vector3 stays
precise; `camera3d_to_raylib` / `camera3d_from_raylib` convert.
# universe-sim-3d
