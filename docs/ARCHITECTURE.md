---
doc_id: "DCV-ARCH-001"
doc_title: "dicom_viewer Architecture"
doc_version: "0.3.0"
doc_date: "2026-12-21"
doc_status: "Accepted"
project: "dicom_viewer"
category: "ARCH"
---

# dicom_viewer Architecture

> **Language:** **English** | [한국어](ARCHITECTURE.kr.md)

## Table of Contents

1. [Overview](#overview)
2. [System Structure](#system-structure)
3. [Core Components](#core-components)
4. [Service Layer](#service-layer)
5. [Web Client and Server API Layer](#web-client-and-server-api-layer)
6. [Data Flow](#data-flow)
7. [Design Principles](#design-principles)
8. [Dependencies](#dependencies)
9. [Performance Targets](#performance-targets)
10. [Test Infrastructure](#test-infrastructure)

---

## Overview

### Purpose

`dicom_viewer` is a high-performance medical image viewer for radiologists and researchers. It supports offscreen GPU/CPU 3D volume rendering, MPR (Multi-Planar Reconstruction), interactive and automated segmentation, 4D Flow MRI analysis, and cardiac CT/MRI workflows delivered from a headless C++23 rendering server (`server/`) to a browser-based React 18 / TypeScript web client (`client/`).

### Design Goals

- **Performance**: Offscreen GPU-accelerated volume rendering streamed over binary WebSocket v2 at interactive frame rates
- **Modularity**: 14 independent CMake static library targets with clear dependency boundaries
- **Extensibility**: Plugin-style vendor parsers (`IVendorFlowParser`) and multi-format export pipelines
- **Correctness**: DICOM standard compliance, explicit C++23 `std::expected` error handling, and accurate Hounsfield Unit calibration

---

## System Structure

### Four-Layer Server-Client Architecture

The system pairs a headless C++23 rendering server (`server/`, Crow `v1.3.5` REST + WebSocket v2 over standalone Asio `asio-1-30-2`) with a browser-based React `18.3.1` / TypeScript `5.5.3` / Vite `8.4.2` web client (`client/`).

<picture>
  <source media="(prefers-color-scheme: dark)" srcset="assets/diagrams/architecture-layers-dark.svg">
  <img src="assets/diagrams/architecture-layers.svg" alt="dicom_viewer four-layer server-client architecture">
</picture>

### Directory Layout

```
dicom_viewer/
├── include/
│   ├── core/                       # Core data structures, loaders, ZIP/NRRD serialization (11 headers)
│   │   ├── detail/parallel_for.hpp
│   │   ├── platform/macos_math_fix.hpp
│   │   └── *.hpp                   # dicom_loader, series_builder, image_converter, ...
│   └── services/                   # Flat service headers (15 headers: PACS, DICOMweb, audit_service, renderers)
│       ├── auth/                   # AuthProvider, LdapAuthProvider, OidcAuthProvider, RbacChecker
│       ├── cardiac/                # CalciumScorer, CardiacPhaseDetector, CineOrganizer, CPR, Centerline
│       ├── config/                 # DeploymentConfig YAML/env configuration
│       ├── coordinate/             # MPRCoordinateTransformer
│       ├── enhanced_dicom/         # EnhancedDicomParser, FunctionalGroupParser, FrameExtractor
│       ├── export/                 # Data/Mesh/EnSight/MATLAB/Video/SR exporters, ReportGenerator
│       ├── flow/                   # FlowDicomParser, VelocityFieldAssembler, VendorParsers, VesselAnalyzer
│       ├── measurement/            # Linear/Area/Volume/ROI/Shape measurement tools
│       ├── preprocessing/          # Gaussian, Anisotropic, N4Bias, Isotropic, HistogramEqualizer
│       ├── render/                 # OffscreenRenderContext, RenderSessionManager, FrameEncoder, WebSocketFrameStreamer (14 headers)
│       ├── segmentation/           # Threshold/Region/LevelSet/Watershed, Brush/Hollow/Morphological (20 headers)
│       └── store/                  # InMemorySessionStore, RedisSessionStore, PostgresAuditSink
├── src/                            # Service & core C++23 implementations
│   ├── core/                       # 8 implementation files
│   └── services/                   # auth (4), cardiac (5), config (1), coordinate (1), enhanced_dicom (5),
│                                   # export (8), flow (10), measurement (5), pacs (9, incl. audit_service.cpp),
│                                   # preprocessing (5), render (19), segmentation (19), store (3)
├── server/                         # Headless C++ REST/WebSocket rendering server executable (`dicom_viewer`)
│   ├── CMakeLists.txt
│   ├── Dockerfile
│   ├── nginx/
│   └── src/
│       ├── main.cpp
│       └── api/                    # api_server + 11 domain *_routes files (auth, cardiac, export, flow, health, measurement, pacs, render, segmentation, session, study)
├── client/                         # React 18.3.1 + TypeScript 5.5.3 + Vite 8.4.2 web client
│   └── src/
│       ├── api/                    # httpClient, wsManager (WebSocket v2), endpoints
│       ├── components/             # auth (3), dialogs (2), layout (4), panels (7), viewport (3)
│       ├── stores/                 # 9 Zustand stores
│       └── types/                  # api.ts, models.ts, websocket.ts
├── config/                         # deployment.yaml configuration templates
├── tests/
│   ├── unit/                       # 106 unit test source files
│   ├── integration/                # 7 integration test source files
│   └── test_utils/                 # Phantom and benchmark fixtures
├── fuzz/                           # 3 libFuzzer targets (ZIP, NRRD, Enhanced DICOM parsers)
├── docs/                           # Architecture, PRD, SRS, SDS, checklists, reference guides
└── benchmarks/                     # Performance benchmark harness & Baseline documentation
```

### CMake Target Dependency Architecture

<picture>
  <source media="(prefers-color-scheme: dark)" srcset="assets/diagrams/cmake-targets-dark.svg">
  <img src="assets/diagrams/cmake-targets.svg" alt="dicom_viewer CMake target dependency graph">
</picture>

---

## Core Components

### 1. DicomLoader & SeriesBuilder

**Role**: DICOM file parsing and 3D volume assembly

- `DicomLoader`: File and directory scanning with metadata and character-set extraction
- `SeriesBuilder`: Assembles ordered slices by position and orientation into `itk::Image<short, 3>` volumes and validates series consistency

### 2. ImageConverter

**Role**: Bridge between ITK and VTK image representations

- `itk::Image` to `vtkImageData` conversion (8-bit, 16-bit, float)
- Coordinate system alignment between ITK LPS and VTK RAS conventions

### 3. HounsfieldConverter

**Role**: CT pixel value to Hounsfield Unit mapping

- Applies DICOM Rescale Slope and Intercept
- Tissue classification (air, fat, water, soft tissue, bone) and inverse stored-value mapping

### 4. TransferSyntaxDecoder

**Role**: Compressed and uncompressed DICOM transfer syntax decoding

- Implicit/Explicit VR Little Endian, JPEG Baseline, JPEG Lossless (Processes 14, 18), JPEG 2000, HTJ2K, JPEG-LS, and RLE Lossless

### 5. ProjectManager & DataSerializer

**Role**: Project file persistence (`.flo` format) and ZIP/NRRD archive handling

- `ZipArchive`: Secure ZIP container serialization with path-traversal and size bounds
- Stores NRRD volume images, compressed segmentation label maps, measurements, and annotations

---

## Service Layer

Each service builds as an independent CMake static library (14 static libraries in total), enabling isolated unit testing and clear dependency boundaries.

### Render Service (`render_service` — 19 `.cpp` units)

| Component | Description |
|-----------|-------------|
| `VolumeRenderer` | Offscreen GPU ray casting with CPU fallback and transfer function presets |
| `SurfaceRenderer` | Isosurface extraction using `vtkFlyingEdges3D` (3D triangle mesh generation) |
| `MPRRenderer` | Synchronized Axial/Coronal/Sagittal slice views |
| `ObliqueResliceRenderer` | Arbitrary-angle oblique plane reslicing |
| `HemodynamicOverlayRenderer` | 4D Flow scalar/vector overlay on 3D volume and MPR planes |
| `HemodynamicSurfaceManager` | Surface overlay lifecycle for hemodynamic scalar mapping |
| `StreamlineOverlayRenderer` | Flow streamline and LIC overlay visualization |
| `TransferFunctionManager` | Color/opacity LUT preset management |
| `AscViewController` | Axial/Sagittal/Coronal viewport coordination |
| `OffscreenRenderContext` | Headless OpenGL/EGL/OSMesa offscreen VTK render window management |
| `RenderSession` | Per-session stateful rendering pipeline (volume + MPR + segmentation overlay) |
| `RenderSessionManager` | Concurrent session lifecycle, limits, and reaper management |
| `FrameEncoder` | JPEG/PNG/raw frame & dirty-tile delta encoder for streaming |
| `WebSocketFrameStreamer` | Binary WebSocket v2 frame publisher and input consumer |
| `InputEventDispatcher` | Routes pointer, wheel, and keyboard events from WebSocket to VTK interactors |
| `AdaptiveQualityController` | Dynamic resolution/JPEG quality scaling during camera interaction |
| `DirtyRegionTracker` | Bounding-box dirty tile detector for incremental bandwidth reduction |
| `SessionTokenValidator` | Session token cryptographic verification and binding |
| `GpuMemoryBudgetManager` | Tracks GPU VRAM allocations and enforces eviction policies |

### Segmentation Service (`segmentation_service` — 19 `.cpp` units)

| Component | Description |
|-----------|-------------|
| `ThresholdSegmenter` | Otsu automatic and manual threshold segmentation |
| `RegionGrowingSegmenter` | Confidence-connected and neighborhood region growing |
| `LevelSetSegmenter` | Geodesic active contour (GAC) and shape detection level sets |
| `WatershedSegmenter` | Morphological watershed segmentation |
| `ManualSegmentationController` | Brush, eraser, polygon fill, and freehand editing controller |
| `LabelManager` | Multi-label palette, naming, visibility, and opacity management |
| `LabelMapOverlay` | RGBA label-map compositing for 2D slices |
| `MprSegmentationRenderer` | MPR plane segmentation mask blending |
| `MorphologicalProcessor` | Binary/label opening, closing, erosion, dilation, island removal |
| `MaskBooleanOperations` | Union, intersection, and subtraction on label masks |
| `SliceInterpolator` | Morphological contour interpolation across skipped slices |
| `CenterlineTracer` | Vessel centerline tracing from binary masks |
| `LevelTracingTool` | Iso-intensity contour snapping tool |
| `HollowTool` | Hollow shell generation from solid masks |
| `MaskSmoother` | Gaussian label-map smoothing |
| `PhaseTracker` | Temporal mask propagation across cardiac phases |
| `SegmentationCommand` | Command-pattern undo/redo stack |
| `BrushStrokeCommand` / `SnapshotCommand` | Fine-grained brush undo and RLE-compressed full-mask snapshots |

### Measurement Service (`measurement_service` — 5 `.cpp` units)

| Component | Description |
|-----------|-------------|
| `LinearMeasurementTool` | Distance, polyline, and angle / Cobb angle measurements |
| `AreaMeasurementTool` | Circular, elliptical, polygon, and freehand ROI area |
| `VolumeCalculator` | Segmented region volume calculation (`mm3`, `cm3`, `mL`) via `vtkFlyingEdges3D` / voxel counting |
| `ROIStatistics` | Mean, StdDev, Min/Max, skewness, kurtosis, and HU histogram |
| `ShapeAnalyzer` | Surface area, sphericity, flatness, and center of mass |

### Preprocessing Service (`preprocessing_service` — 5 `.cpp` units)

| Component | Description |
|-----------|-------------|
| `GaussianSmoother` | 3D discrete Gaussian noise reduction |
| `AnisotropicDiffusionFilter` | Edge-preserving curvature anisotropic diffusion |
| `N4BiasCorrector` | MRI B1 bias field correction |
| `IsotropicResampler` | Windowed Sinc / B-spline / linear isotropic voxel resampling |
| `HistogramEqualizer` | Adaptive CLAHE / histogram contrast enhancement |

### PACS Service (`pacs_service` — 9 `.cpp` units)

| Component | Description |
|-----------|-------------|
| `DicomEchoScu` / `DicomFindScu` / `DicomMoveScu` | C-ECHO, C-FIND, and C-MOVE DIMSE operations via `pacs_system` |
| `DicomStoreScp` | C-STORE SCP receiver for incoming DICOM associations |
| `DicomwebService` | WADO-RS, STOW-RS, QIDO-RS HTTP/DICOMweb gateway |
| `PacsConfigManager` | Server configuration persistence in JSON via `nlohmann::json` |
| `QueryCacheManager` | Query result caching for repeated PACS lookups |
| `StorageCommitmentService` | N-ACTION / N-EVENT-REPORT storage commitment workflow |
| `AuditService` | HIPAA/ATNA audit event emitter (`include/services/audit_service.hpp`, `src/services/pacs/audit_service.cpp`) |

### Export, Flow, Enhanced DICOM, Cardiac, Auth, Store, Config, Coordinate Services

- **Export Service (`export_service` — 8 `.cpp`)**: `DataExporter` (NRRD), `MeshExporter` (STL via `vtkFlyingEdges3D`, OBJ, PLY), `ReportGenerator` (PDF/HTML), `MeasurementSerializer` (JSON/CSV), `DicomSRWriter`, `EnsightExporter`, `MatlabExporter`, `VideoExporter`.
- **Flow Service (`flow_service` — 10 `.cpp`)**: `FlowDicomParser`, `VelocityFieldAssembler`, `PhaseCorrector`, `TemporalNavigator` (`PhaseCache`), `FlowVisualizer`, `FlowQuantifier`, `VesselAnalyzer`, and Strategy-pattern vendor parsers (`SiemensFlowParser`, `PhilipsFlowParser`, `GEFlowParser`).
- **Enhanced DICOM Service (`enhanced_dicom_service` — 5 `.cpp`)**: `EnhancedDicomParser`, `FunctionalGroupParser`, `FrameExtractor`, `DimensionIndexSorter`, `SeriesClassifier`.
- **Cardiac Service (`cardiac_service` — 5 `.cpp`)**: `CardiacPhaseDetector`, `CalciumScorer`, `CoronaryCenterlineExtractor`, `CurvedPlanarReformatter`, `CineOrganizer`.
- **Coordinate Service (`coordinate_service` — 1 `.cpp`)**: `MPRCoordinateTransformer` (3-plane crosshair synchronization and world/voxel conversions).
- **Auth (`auth_service` — 4 `.cpp`), Store (`store_service` — 3 `.cpp`), Config (`config_service` — 1 `.cpp`)**: `AuthProviderFactory`, `LdapAuthProvider`, `OidcAuthProvider` (RS256 JWKS), `RbacChecker`, `InMemorySessionStore`, `RedisSessionStore`, `PostgresAuditSink`, `DeploymentConfig`.

---

## Web Client and Server API Layer

### Headless Server REST & WebSocket API (`server/`)

`server/src/main.cpp` launches `ApiServer` using Crow `v1.3.5` and standalone Asio `asio-1-30-2`, wiring 11 domain route modules:

- `/api/v1/health` (`health_routes`): Liveness, readiness, and version reporting (`0.3.0`)
- `/api/v1/auth` (`auth_routes`): Cookie/JWT + CSRF authentication, LDAP/OIDC login, token refresh
- `/api/v1/sessions` (`session_routes`): Render session creation, capability negotiation, teardown
- `/api/v1/studies` (`study_routes`): Local directory / uploaded DICOM study scanning and series inspection
- `/api/v1/pacs` (`pacs_routes`): C-ECHO, C-FIND, C-MOVE, SCP status, and server profile configuration
- `/api/v1/render` (`render_routes`): Volume rendering presets, MPR slicing, oblique reslice, transfer functions
- `/api/v1/segmentation` (`segmentation_routes`): Auto/manual segmentation, label editing, morphological ops, undo/redo
- `/api/v1/measurements` (`measurement_routes`): Distance, angle, ROI area, stats, volume, shape analysis
- `/api/v1/flow` (`flow_routes`): 4D Flow assembly, VENC unwrap, streamline params, WSS/OSI/TKE quantification
- `/api/v1/cardiac` (`cardiac_routes`): Coronary centerline/CPR, calcium score, cine phases
- `/api/v1/export` (`export_routes`): Mesh (STL/OBJ/PLY), NRRD, EnSight, MATLAB, DICOM SR, CSV/JSON, PDF/HTML, video downloads
- `ws://<host>:<ws-port>/ws/render/<sessionId>`: WebSocket v2 multiplexed binary frames (16-byte big-endian frame header + JPEG/PNG/delta tiles) and JSON input/control messages

### Browser Web Client Hierarchy (`client/`)

React `18.3.1` + TypeScript `5.5.3` + Vite `8.4.2` connects to `server/` via `httpClient` (httpOnly cookie + CSRF token injection), TanStack Query (`@tanstack/react-query ^5.56.2`), and `wsManager` (binary WebSocket v2 decoder), managing UI state across 9 Zustand (`^4.5.4`) stores (`authStore`, `flowStore`, `measurementStore`, `pacsStore`, `segmentationStore`, `sessionStore`, `studyStore`, `uiStore`, `viewportStore`).

<picture>
  <source media="(prefers-color-scheme: dark)" srcset="assets/diagrams/react-client-hierarchy-dark.svg">
  <img src="assets/diagrams/react-client-hierarchy.svg" alt="dicom_viewer React web client component hierarchy">
</picture>

---

## Data Flow

### Imaging, 4D Flow, Cardiac & Export Pipelines

<picture>
  <source media="(prefers-color-scheme: dark)" srcset="assets/diagrams/data-flow-pipelines-dark.svg">
  <img src="assets/diagrams/data-flow-pipelines.svg" alt="dicom_viewer data flow pipelines">
</picture>

1. **DICOM Ingestion & Assembly**: `DicomLoader` scans series and delegates multi-frame IODs to `EnhancedDicomParser` (`FrameExtractor`, `DimensionIndexSorter`); `SeriesBuilder` constructs an `itk::Image<short, 3>`.
2. **Preprocessing & Conversion**: Optional ITK filters (`GaussianSmoother`, `AnisotropicDiffusionFilter`, `N4BiasCorrector`, `IsotropicResampler`, `HistogramEqualizer`) feed `ImageConverter` to produce `vtkImageData`.
3. **Offscreen Rendering & Streaming**: `RenderSession` updates `VolumeRenderer`, `MPRRenderer`, `SurfaceRenderer` (`vtkFlyingEdges3D`), and `LabelMapOverlay` in `OffscreenRenderContext`. `DirtyRegionTracker` and `FrameEncoder` package encoded frames for `WebSocketFrameStreamer` -> browser `<canvas>` in `RemoteViewport`.
4. **4D Flow & Cardiac Pipelines**: Vendor flow parsers (`SiemensFlowParser`, `PhilipsFlowParser`, `GEFlowParser`) extract VENC and phase images -> `PhaseCorrector` -> `VelocityFieldAssembler` -> `FlowVisualizer` / `FlowQuantifier` / `VesselAnalyzer`; cardiac CT/MR routes through `CardiacPhaseDetector`, `CalciumScorer`, `CoronaryCenterlineExtractor`, and `CurvedPlanarReformatter`.
5. **Export Pipeline**: Volumes, surfaces (`vtkFlyingEdges3D`), statistics, and hemodynamic tensors export to NRRD, STL, OBJ, PLY, PDF/HTML, JSON/CSV, DICOM SR, EnSight Gold, MATLAB `.mat`, or OGG video.

---

## Design Principles

1. **Pimpl (Pointer to Implementation)**: All major service classes isolate VTK/ITK/GDCM headers behind opaque `struct Impl` pointers for fast incremental builds and binary ABI stability.
2. **C++23 `std::expected` Error Handling**: Service operations return `std::expected<T, std::string>` (or domain error structs) rather than throwing exceptions across module boundaries.
3. **Strategy Pattern**: Vendor-specific 4D Flow DICOM parsers implement `IVendorFlowParser` for extensible manufacturer support.
4. **Command Pattern**: `SegmentationCommand`, `BrushStrokeCommand`, and `SnapshotCommand` provide RLE-compressed undo/redo history.
5. **Service Layer Isolation**: Every domain builds into its own CMake static library (`render_service`, `segmentation_service`, etc.) linked cleanly by `dicom_viewer` and test executables.

---

## Dependencies

### External Libraries

| Library | Version | Purpose |
|---------|---------|---------|
| Crow + standalone Asio | `v1.3.5` / `asio-1-30-2` | Headless HTTP REST + WebSocket v2 server (`CROW_ENABLE_SSL=OFF`; TLS via reverse proxy) |
| React + TypeScript + Vite | `18.3.1` / `5.5.3` / `8.4.2` | Browser web client under `client/` |
| VTK | `9.3+` | Offscreen 3D volume rendering, `vtkFlyingEdges3D` surface extraction, MPR |
| ITK | `5.4+` | Medical image processing, segmentation, registration, and DICOM I/O |
| GDCM | System / vcpkg | Low-level DICOM tag parsing and Enhanced DICOM |
| FFTW3 | System / vcpkg | Accelerated FFT operations for image filtering and N4 support |
| OpenSSL | `3.x` (`3.4.1` override) | Cryptographic operations, TLS support, and JWT/JWKS verification |
| jwt-cpp | System / vcpkg | JWT access/refresh token signing and OIDC RS256 verification |
| libcurl / libldap | Optional | HTTPS JWKS fetch (`OidcAuthProvider`) and LDAP bind (`LdapAuthProvider`) |
| hiredis / libpq | Optional | Redis session persistence (`RedisSessionStore`) and PostgreSQL audit sink (`PostgresAuditSink`) |
| spdlog / fmt / nlohmann_json / zlib | System / vcpkg | Structured logging, formatting, JSON persistence, and `.flo` ZIP compression |
| Google Test / Benchmark | System / vcpkg | Unit, integration, and benchmark suites |

### kcenon Ecosystem Integration

`dicom_viewer` sits at Tier 5 of the kcenon ecosystem, building on [pacs_system](https://github.com/kcenon/pacs_system) and foundational runtime libraries (`common_system`, `thread_system`, `logger_system`, `container_system`, `network_system`).

<picture>
  <source media="(prefers-color-scheme: dark)" srcset="assets/diagrams/ecosystem-self-dark.svg">
  <img src="assets/diagrams/ecosystem-self.svg" alt="kcenon ecosystem dependency topology for dicom_viewer">
</picture>

---

## Performance Targets

See [Performance Baseline](performance/BASELINE.md) and [Benchmarks](BENCHMARKS.md) for measured data.

| Metric | Target | Condition |
|--------|--------|-----------|
| CT Series Loading | <= 3 sec | `512 x 512 x 300` volume |
| Volume Rendering | >= 30 FPS | Interactive rotation/zoom via offscreen WebSocket v2 |
| MPR Slice Switch | <= 100 ms | Interactive slice navigation |
| Memory Usage | <= 2 GB | Single 1 GB volume loaded |
| Server Startup | <= 5 sec | Headless server cold start |

---

## Test Infrastructure

| Category | Scope | Examples |
|----------|-------|----------|
| Unit Tests | `106` test source files (`tests/unit/`) | Render session, WebSocket streamer, segmentation, PACS, flow, cardiac, enhanced DICOM |
| Integration Tests | `7` test source files (`tests/integration/`) | Flow pipeline, cardiac pipeline, series loading, slice ordering, Redis, PostgreSQL, WebSocket multiplex |
| Fuzz Targets | `3` libFuzzer harnesses (`fuzz/`) | ZIP archive, NRRD serializer, Enhanced DICOM parser |
| Benchmarks | `benchmarks/` | Series loading, rendering throughput, and WS frame latency benchmarks |
