# Requirements Specification – Highway Perception Viewer

| | |
|---|---|
| Document version | 1.0 |
| Status | Baseline for implementation v1.0 |
| Purpose | Visualize what the radar and camera of a (partially) automated vehicle perceive on the highway |

## 1 Purpose and Scope

The tool simulates a highway section with traffic, models the sensors of an ego vehicle (front and rear radar, front camera), fuses their measurements and **visualizes the difference between reality (ground truth) and perception**.

It is intended for training, for discussing sensor limitations (field of view, occlusion, blind spot, noise) and as a framework into which real sensor data or better models can be plugged in later.

**Out of scope (v1.0):** real-time operation in a vehicle, physics-based radar/camera ray tracing, curves and slopes, lidar, driving functions (ACC/LKA), real image processing.

## 2 Stakeholders

| Role | Interest |
|---|---|
| Perception engineer | Understand sensor effects and fusion, vary parameters |
| Systems / safety engineer | Document coverage, gaps and error rates |
| Teacher / student | Clear illustration of "What does the car see?" |
| DevOps engineer | Reproducible build, automated quality checks |

## 3 Definitions

| Term | Meaning |
|---|---|
| Ego vehicle | The vehicle carrying the sensors |
| Ground truth (GT) | The actual state of the world, known from the simulation |
| Detection | Raw measurement of one sensor in one cycle |
| Track | Object estimated over time by the fusion |
| Relative lane | Lane relative to the ego vehicle: right+1, right, ego, left, left+1 |
| Line type | Solid or dashed (German highway: 6 m dash / 12 m gap) |
| Shall | Marks a mandatory requirement |

## 4 Functional Requirements

Verification methods: **T** = Test (automated), **D** = Demonstration, **I** = Inspection, **A** = Analysis.

### 4.1 Scenario (SC)

| ID | Requirement | Verification |
|---|---|---|
| REQ-F-SC-01 | The tool shall read scenarios from a human-readable text file describing road, ego vehicle, other vehicles and sensors. | T |
| REQ-F-SC-02 | The road shall support 1–6 lanes with configurable lane width and a line type per lane marking. | T |
| REQ-F-SC-03 | The tool shall support the vehicle classes car, truck and motorcycle with start position, speed and class-typical dimensions. | T |
| REQ-F-SC-04 | A vehicle shall be able to perform a smooth lane change starting at a configurable time (cut-in, cut-out). | T |
| REQ-F-SC-05 | Invalid scenarios shall be rejected with an understandable error message including the line number (unknown keys, invalid values, lane out of range). | T |
| REQ-F-SC-06 | Without a scenario file, a built-in default scenario shall be used. | T |

### 4.2 Sensors (SEN)

| ID | Requirement | Verification |
|---|---|---|
| REQ-F-SEN-01 | The **radar** shall provide range, azimuth, range rate and RCS per object with configurable noise. The reflection point shall be the closest point of the vehicle contour. | T |
| REQ-F-SEN-02 | The radar field of view shall consist of a long-range beam (e.g. 200 m, ±10°) and a short-range beam (e.g. 70 m, ±45°). A rear radar shall be configurable. | T |
| REQ-F-SEN-03 | The radar shall produce false alarms (stationary reflections). The detection probability shall decrease with range. | T |
| REQ-F-SEN-04 | Occlusion: objects behind closer vehicles shall not be detected by the camera and only with low probability by the radar (multipath propagation). | T |
| REQ-F-SEN-05 | The **camera** shall provide objects with position, width, class and confidence. The range error shall grow with distance (mono camera). | T |
| REQ-F-SEN-06 | The camera shall detect up to four lane boundaries (right+1, right, left, left+1) with lateral offset, view range and **line type solid/dashed** including a confidence value. | T |
| REQ-F-SEN-07 | Areas next to the ego vehicle without sensor coverage (blind spot) shall result from the sensor configuration and shall be visible in the output. | T, D |

### 4.3 Fusion and Interpretation (FUS)

| ID | Requirement | Verification |
|---|---|---|
| REQ-F-FUS-01 | Radar and camera measurements of the same object shall be fused into one track (longitudinal position dominated by radar, lateral position weighted). | T |
| REQ-F-FUS-02 | Tracks shall be confirmed after 3 hits and predicted for up to 6 cycles without measurements before deletion. | T |
| REQ-F-FUS-03 | The relative velocity of each track shall be estimated. | T |
| REQ-F-FUS-04 | Each track shall be assigned a relative lane based on the lane boundaries detected by the camera (fallback: nominal lane width). | T |

### 4.4 Visualization and Export (VIS)

| ID | Requirement | Verification |
|---|---|---|
| REQ-F-VIS-01 | The tool shall generate an interactive viewer (single file, works offline) showing a bird's-eye view with road, markings, fields of view, ground truth, radar, camera and fusion data. Layers shall be switchable; play, pause, timeline and speed control shall be available. | T, D |
| REQ-F-VIS-02 | The viewer shall show a textual situation summary per time step: nearest object ahead/behind per lane, line types between the lanes, list of tracked objects. | D |
| REQ-F-VIS-03 | The tool shall generate static bird's-eye images at configurable points in time. | T |
| REQ-F-VIS-04 | The tool shall generate plots: longitudinal and lateral position of a focus vehicle (ground truth / radar / camera / fusion), number of objects over time, line-type feature over time. | T |
| REQ-F-VIS-05 | Raw data and tracks shall be exported as CSV, the complete recording as JSON. | T |
| REQ-F-VIS-06 | The tool shall generate a metrics report referencing the quality targets NF-ACC. | T |

## 5 Non-Functional Requirements

### 5.1 Perception Quality Targets (apply to all shipped scenarios)

| ID | Metric | Target |
|---|---|---|
| NF-ACC-01 | Detection rate of confirmed tracks for **non-occluded** objects within the field of view | ≥ 90 % |
| NF-ACC-02 | Share of ghost tracks among all confirmed tracks | ≤ 5 % |
| NF-ACC-03 | Position RMSE (track vs. closest point of the ground-truth contour) | longitudinal ≤ 1.0 m, lateral ≤ 0.5 m |
| NF-ACC-04 | Correct relative lane assignment | ≥ 95 % |
| NF-ACC-05 | Correct line type | ≥ 95 % |

Verification: automated acceptance test per scenario; the tool returns a non-zero exit code if a target is missed.

### 5.2 Further Requirements

| ID | Requirement | Verification |
|---|---|---|
| NF-REP-01 | **Reproducibility:** identical input and identical random seed shall produce bit-identical output. | T |
| NF-REP-02 | Build and execution shall be possible in a container with a fixed toolchain. | D |
| NF-MNT-01 | The implementation shall use C++20 without runtime dependencies other than the standard library. | I |
| NF-MNT-02 | Every change shall pass an automated pipeline: formatting, static analysis, build with two compilers, unit and acceptance tests, sanitizers, line coverage ≥ 80 %. | I |
| NF-MNT-03 | The software shall be split into modules with clear interfaces (scenario, world, sensors, fusion, output); sensor models shall be replaceable. | I |
| NF-PERF-01 | A 20 s scenario at 20 Hz shall be processed in less than 1 s on a standard laptop. | T |
| NF-USE-01 | User interface and messages shall be in English; the viewer shall be readable in light and dark mode. | D |
| NF-SEC-01 | Data embedded in the HTML viewer shall be escaped against script injection; the container shall run without root privileges. | T, I |

## 6 Assumptions

- Straight highway; the ego vehicle drives in the center of its lane without yaw motion.
- Other vehicles drive at constant speed; lane changes follow a smooth (smoothstep) profile.
- Sensors are time-synchronized (20 Hz) and extrinsically calibrated.

## 7 Traceability

Each requirement ID is referenced in the test that verifies it. The mapping requirement → test is completed in this document once the tests exist (implementation steps 4–9).