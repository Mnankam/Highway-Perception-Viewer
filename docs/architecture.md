# Architecture – Highway Perception Viewer

| | |
|---|---|
| Document version | 1.0 |
| Related document | [Requirements](requirements.md) |

## 1 Overview

The system is a pipeline of five stages. Each stage is a separate module with a narrow interface, so that e.g. the camera model can be replaced by real image processing, or the simulation by recorded sensor data, without touching the other modules (NF-MNT-03).

```mermaid
flowchart LR
    INI[/"Scenario file (.ini)"/] --> SC[Scenario<br/>parser + validation]
    SC --> W[World<br/>ground truth]
    W --> SEN[SensorSuite<br/>front/rear radar, camera]
    SEN -->|SensorFrame| FUS[Tracker<br/>association, fusion, lane assignment]
    W -->|ground truth| SIM[Simulation<br/>recording + metrics]
    SEN --> SIM
    FUS -->|tracks| SIM
    SIM -->|Recording| OUT[Output]
    OUT --> V[/viewer.html/]
    OUT --> P[/plots/*.svg/]
    OUT --> S[/scenes/*.svg/]
    OUT --> D[/recording.json, csv/]
    OUT --> R[/report.md/]
```

## 2 Modules

| Module | Files | Responsibility | Main interface | Requirements |
|---|---|---|---|---|
| Types | `types.hpp/.cpp` | Common data types (Vec2, VehicleState, detections, Track), enums | – | – |
| Scenario | `scenario.hpp/.cpp` | Parse scenario file, convert units (km/h → m/s, ° → rad), validate | `parseScenario`, `loadScenario`, `validate` | SC-01…06 |
| World | `world.hpp/.cpp` | Ground truth at any time `t` (stateless, no integration error) | `World::setTime`, `vehicles()`, `toEgo()` | SC-03, SC-04 |
| Geometry | `geometry.hpp/.cpp` | Ego ↔ sensor transforms, angular extents, occluded fraction | `visibleFraction`, `angularExtent` | SEN-04 |
| Sensors | `sensors.hpp/.cpp` | Radar and camera models, deterministic random generator per sensor | `SensorSuite::measure(World) → SensorFrame` | SEN-01…07 |
| Fusion | `tracker.hpp/.cpp` | Unify measurements, association, alpha-beta filter, track life cycle, lane assignment | `Tracker::update(SensorFrame, dt)` | FUS-01…04 |
| Simulation | `simulation.hpp/.cpp` | Time loop, recording, evaluation against ground truth | `runSimulation(Scenario) → Recording` | NF-ACC-01…05 |
| Output | `output.hpp/.cpp`, `viewer/viewer_template.html` | JSON, CSV, SVG scenes, SVG plots, HTML viewer | `toJson`, `renderViewerHtml`, `standardPlots` | VIS-01…06 |
| App | `app/main.cpp` | Command line, file output, quality gate `--check` | – | NF-ACC |

### Dependency rule

Dependencies only point "downwards":

```
App → Output → Simulation → { Tracker, Sensors → World → Scenario } → Types
```

The **Tracker knows neither the World nor the Scenario**, only `SensorFrame`. It could therefore be used unchanged with recorded real sensor data.

```mermaid
classDiagram
    direction LR
    class World { +setTime(t) +ego() +vehicles() +toEgo(p) }
    class SensorSuite { +measure(World) SensorFrame }
    class RadarSensor { +measure(World) +inFov(r, az) }
    class CameraSensor { +detectObjects(World) +detectLaneLines(World) }
    class Tracker { +update(SensorFrame, dt) +confirmedTracks() +egoLane() }
    class SensorFrame { t; radar[]; cameraObjects[]; laneLines[] }
    SensorSuite *-- RadarSensor
    SensorSuite *-- CameraSensor
    SensorSuite ..> World
    SensorSuite --> SensorFrame
    Tracker ..> SensorFrame
```

## 3 Processing Cycle (20 Hz)

```mermaid
sequenceDiagram
    participant Sim as Simulation
    participant W as World
    participant S as SensorSuite
    participant T as Tracker
    Sim->>W: setTime(k·dt)
    Sim->>S: measure(world)
    S->>S: Radar: FoV, occlusion, Pd, noise, clutter
    S->>S: Camera: objects + lines (sampling, paint ratio → type)
    S-->>Sim: SensorFrame
    Sim->>T: update(frame, dt)
    T->>T: Estimate ego lane from lines
    T->>T: Predict → gate → greedy association
    T->>T: Update (inverse variance per axis) → confirm/delete → new tracks
    T->>T: Assign lane per track
    T-->>Sim: tracks
    Sim->>Sim: Compare with ground truth → metrics
```

## 4 Coordinate Systems

| Frame | Origin | Axes |
|---|---|---|
| World W | Right road edge at start | x along the road, y to the left |
| Ego E | Vehicle center | x forward, y to the left (based on ISO 8855) |
| Sensor S | Mounting position | x along the sensor axis (rear radar: yaw 180°) |

Lanes are counted from right (0) to left. Relative lanes: −2 … +2.

## 5 Sensor Models

The models are **phenomenological**: they reproduce the observable effects (field of view, noise, occlusion, false alarms) without simulating the physics. This is sufficient for the purpose of the tool and keeps the code understandable.

**Radar.** Reflection point = closest contour point to the sensor. Detected if inside the long-range **or** short-range beam. Detection probability constant up to half the maximum range, then decreasing linearly. If occluded (< 30 % visible) only via multipath with p = 0.3. Noise on range, azimuth and range rate. False alarms are Poisson-distributed stationary targets (range rate = −v_ego · cos φ).

**Camera – objects.** Reference point = center of the visible rear/front face. Detection probability 0.97 → 0.80 over the range. Longitudinal error proportional to distance (a mono camera estimates distance via the ground plane), lateral error grows slowly. Small probability of misclassification.

**Camera – lines.** Each marking is sampled in 1 m steps from 5 m to the line range. Points hidden behind vehicles are occluded. The **paint ratio** (painted / observed samples) separates the types: dashed ≈ 6/18 = 0.33, solid ≈ 1 (minus worn paint). Threshold 0.75. Confidence = distance to the threshold × number of observations.

## 6 Fusion

- Measurements are converted into a common form (position + 1σ per axis). Radar: small σ_x, σ_y = r · σ_az. Camera: σ_x ∝ r, small σ_y.
- Gating with an elliptic gate (4 m longitudinal, 1.5 m lateral), global greedy assignment by distance; per track at most one radar and one camera measurement.
- Update with inverse-variance weighting per axis and an alpha-beta filter (α = 0.5, β = 0.15).
- Life cycle: tentative → confirmed after 3 hits → deleted after > 6 missed cycles (tentative: > 1).
- Lane assignment uses the ego-lane boundaries measured by the camera.

## 7 Architecture Decisions (ADR)

| # | Decision | Rationale | Alternative considered |
|---|---|---|---|
| ADR-1 | No runtime dependencies (no OpenCV/Qt/SDL) | Simple, reproducible build; small container image (NF-MNT-01, NF-REP-02) | Qt GUI: more powerful, but hard to build reproducibly and headless in CI |
| ADR-2 | Visualization as a **self-contained HTML file** (canvas) plus SVG | Runs offline in any browser, can be shared as CI artifact / GitHub Pages, no GUI library | ImGui/SFML: native, but not usable in a browser or CI |
| ADR-3 | Viewer template embedded into the binary by CMake | The executable is self-contained, no file lookup at runtime | Load template from disk at runtime |
| ADR-4 | World is a function of time (`setTime`) instead of being integrated step by step | Exact, reproducible ground truth; jump to any time | Euler integration |
| ADR-5 | One random generator per sensor with a derived seed | Adding a sensor does not change the noise sequence of the others (NF-REP-01) | One global random generator |
| ADR-6 | Alpha-beta filter instead of Kalman filter | Sufficient for the purpose, easy to understand; the interface allows replacing it later (EKF/IMM) | EKF with covariances |
| ADR-7 | INI format for scenarios | Parsable without a library, easy to edit by hand, typos can be detected | JSON / YAML (needs a library, e.g. yaml-cpp) |
| ADR-8 | GoogleTest for unit tests | De-facto standard in C++, CMake integration, good IDE support | Catch2, doctest |

## 8 Extension Points

- **Real data:** fill `SensorFrame` from a file (e.g. CSV, ROS bag export) and use `Tracker` and `Output` directly.
- **More sensors:** new class with `measure(World)`, added to `SensorSuite` (e.g. lidar, corner radars for the blind spot).
- **Curves:** extend `Road` with clothoids; camera lines already provide `c1` (heading), add `c2` (curvature).
- **Better tracker:** replace `Tracker` with an EKF/IMM; the metrics stay comparable.

## 9 Build and Delivery Pipeline

```mermaid
flowchart LR
    PR[Push / PR] --> L[lint<br/>clang-format, clang-tidy]
    L --> B[build-test<br/>GCC/Clang × Debug/Release]
    L --> A[sanitizers<br/>ASan + UBSan]
    L --> C[coverage<br/>≥ 80 %]
    B --> D[docker<br/>image + all scenarios with --check]
    A --> D
    D --> AR[/Artifacts: viewer, plots, reports/]
    D -->|main| GP[GitHub Pages]
    D -->|tag v*| GH[ghcr.io image]
```