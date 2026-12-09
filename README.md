# Highway Perception Viewer
[![CI](https://github.com/Mnankam/Highway-Perception-Viewer/actions/workflows/ci.yml/badge.svg)](https://github.com/Mnankam/Highway-Perception-Viewer/actions/workflows/ci.yml)

A C++20 tool that visualizes what a (partially) automated vehicle perceives on the
highway using radar and camera: other vehicles in the ego lane and adjacent lanes,
and the type of lane markings (solid / dashed).

> Status: work in progress

## Planned documentation

- Requirements: `docs/requirements.md`
- Architecture: `docs/architecture.md` 

## Build

Requirements: CMake ≥ 3.20 and a C++20 compiler (GCC ≥ 11, Clang ≥ 14 or MSVC 2022).

```bash
cmake -S . -B build
cmake --build build
./build/hwp_sim --version
```

## License

MIT – see [LICENSE](LICENSE)
