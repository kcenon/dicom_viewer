# dicom_viewer

## Overview

C++23 headless medical image rendering server and React web viewer (`0.3.0`, untagged) in the
[kcenon](https://github.com/kcenon) ecosystem (`BSD-3-Clause` license). It pairs an offscreen VTK/ITK
rendering backend (`server/`, Crow `v1.3.5` REST + WebSocket v2 over standalone Asio `asio-1-30-2`)
with a browser-based React `18.3.1` / TypeScript `5.5.3` / Vite `8.4.2` frontend (`client/`).

Qt6 desktop UI (`include/ui/`, `src/ui/`, `QSettings`, `QVTKOpenGLNativeWidget`) was permanently
removed in favor of this headless server + web client architecture.

## Architecture

```
include/core/                  (9 headers: DicomLoader, SeriesBuilder, TransferSyntaxDecoder,
                                ImageConverter, HounsfieldConverter, ProjectManager,
                                DataSerializer, ZipArchive, detail/parallel_for.hpp)
include/services/              (15 flat headers: pacs_config_manager.hpp, audit_service.hpp,
                                dicom_*_scu/scp, volume_renderer.hpp, surface_renderer.hpp,
                                mpr_renderer.hpp, transfer_function_manager.hpp, ...)
include/services/<module>/     (auth, cardiac, config, coordinate, enhanced_dicom, export,
                                flow, measurement, preprocessing, render, segmentation, store)
src/core/ + src/services/      (14 CMake static libraries: dicom_viewer_core + 13 *_service)
server/                        (dicom_viewer executable: main.cpp + 12 server/src/api/*.cpp)
client/                        (React 18.3.1 + TypeScript 5.5.3 + Vite 8.4.2 SPA)
```

Key implementation invariants:
- **CMake Targets**: `dicom_viewer` executable links `render_service` (19 `.cpp`), `config_service` (1 `.cpp`), `store_service` (3 `.cpp`), `pacs_service` (9 `.cpp`); transitive/sibling static libraries are `dicom_viewer_core` (8 `.cpp`), `auth_service` (4 `.cpp`), `coordinate_service` (1 `.cpp`), `measurement_service` (5 `.cpp`), `preprocessing_service` (5 `.cpp`), `segmentation_service` (19 `.cpp`), `export_service` (8 `.cpp`), `flow_service` (10 `.cpp`), `enhanced_dicom_service` (5 `.cpp`), and `cardiac_service` (5 `.cpp`).
- **Offscreen Streaming**: `RenderSessionManager`, `OffscreenRenderContext`, `RenderSession`, `FrameEncoder` (ARM64 NEON RGBA->RGB + JPEG/PNG), `WebSocketFrameStreamer` (v2 binary frames), `InputEventDispatcher`, `AdaptiveQualityController`, `DirtyRegionTracker`, `SessionTokenValidator` (RS256/JWKS), and `GpuMemoryBudgetManager` (NVML).
- **Isosurface Extraction**: Structured `vtkImageData` isosurfaces use **`vtkFlyingEdges3D`** with `dims >= 2` guards across `surface_renderer.cpp`, `mesh_exporter.cpp`, and `volume_calculator.cpp` (zero `vtkMarchingCubes`).
- **PACS Persistence & Error Handling**: `PacsConfigManager` persists server entries using `nlohmann::json` (no `QSettings`). Service/core loaders return `std::expected<T, E>` (C++23).
- **Zero-Copy & Parallelism**: `ImageConverter::itkToVtk` shares ITK pixel buffers via `SetArray(..., save=1)` with `vtkCallbackCommand` lifetime pinning; `HounsfieldConverter` uses 16-bit LUTs + `include/core/detail/parallel_for.hpp` (`parallelForChunks`).

## Build & Test

```bash
# Bootstrap system deps + kcenon ecosystem + pacs_system
./setup.sh

# Configure, build, and run tests
./build.sh --test

# Manual CMake build (requires sibling ../pacs_system/build)
cmake -B build -DCMAKE_BUILD_TYPE=Release -DBUILD_TESTS=ON
cmake --build build --parallel
ctest --test-dir build --output-on-failure

# Web client (Node.js 20+)
cd client && npm install && npm run typecheck && npm run build

# Documentation & diagram checks
python3 -m unittest discover -s scripts/tests -p 'test_readme_lint.py'
python3 scripts/readme_lint.py README.md README.kr.md
```

## Ecosystem Position

**Tier 6** -- Medical Applications & Bridges (`BSD-3-Clause` license).

| Dependency | Requirement | Purpose |
|---|---|---|
| `pacs_system` | Required (Tier 5) | DICOM DIMSE (`C-ECHO/FIND/MOVE/STORE`), DICOMweb, codecs, ATNA audit |
| `common_system`, `container_system`, `thread_system`, `logger_system`, `network_system` | Transitive (via `pacs_system`) | Core interfaces, containers, thread pools, logging, Zero-Asio networking |
| `monitoring_system`, `database_system` | Optional (via `pacs_system`) | Telemetry metrics and database abstraction |
| `ITK 5.4+`, `VTK 9.3+`, `GDCM`, `FFTW3`, `ZLIB` | Required | Medical image I/O, segmentation, registration, offscreen rendering |
| `Crow v1.3.5` + `asio-1-30-2` | Fetched / `pacs_system` build | Headless REST API and WebSocket v2 streaming |
| `OpenSSL 3.x` (`3.4.1`), `jwt-cpp`, `spdlog`, `fmt`, `nlohmann_json` | Required | Cryptography, JWT/JWKS auth, structured logging, JSON persistence |
| `libcurl`, `hiredis`, `libpq`, `libldap` | Optional | Remote OIDC JWKS fetch, Redis session store, PostgreSQL audit sink, LDAP |

## Known Constraints

- **C++23 required**: `CMakeLists.txt` enforces `CMAKE_CXX_STANDARD 23` for `std::expected` (AppleClang 15+, GCC 13+, MSVC 2022+).
- **Plaintext Crow default**: `CROW_ENABLE_SSL=OFF` by default; terminate TLS via reverse proxy (e.g., `server/nginx/nginx.conf` in `docker-compose.yml`).
- **No `include/services/audit/` directory**: Audit headers live at `include/services/audit_service.hpp` and `include/services/store/postgres_audit_sink.hpp`.
- **README & Doc Audit invariants**: Keep `README.md` / `README.kr.md` <= 300 lines, pass `scripts/readme_lint.py` and `doc_audit`, and regenerate/lint SVGs via `common_system/tools/diagram-gen/cli.py`.

## Documentation & Branching Conventions

- **Diagrams**: Active Markdown docs use declarative Light/Dark SVG pairs under `docs/assets/diagrams/`. Do not embed Mermaid blocks in active docs.
- **Branching**: Feature PRs squash-merge into `develop`; `develop` promotes to `main` via merge commit (`gh pr merge --merge`). Never direct-push to `main` or `develop`.
- **Local macOS verification**: Ready same-repository PRs into `develop` and `develop -> main` promotions verify `scripts/ci/macos-arm64.yml` locally via `kcenon-ci run --repo dicom_viewer --pr <number> --merge-sha <sha> --publish` and `.github/workflows/local-macos.yml`. Hosted macOS is reserved for `v*` release tags.
