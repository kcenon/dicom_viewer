# DICOM Viewer

**Status: active** | **Source version:** 2.0.0-beta.1 (no tagged release published yet)

> Headless C++23 CT/MRI 3D Rendering Server & React Web Client ([BSD-3-Clause](LICENSE))

[![CI](https://github.com/kcenon/dicom_viewer/actions/workflows/ci.yml/badge.svg)](https://github.com/kcenon/dicom_viewer/actions/workflows/ci.yml)
[![Pages](https://github.com/kcenon/dicom_viewer/actions/workflows/pages.yml/badge.svg)](https://github.com/kcenon/dicom_viewer/actions/workflows/pages.yml)

> **Language:** **English** | [한국어](README.kr.md)

## Overview

**DICOM Viewer** is a medical image viewer for radiologists and medical imaging researchers supporting 3D volume rendering, Multi-Planar Reconstruction (MPR), segmentation, 4D Flow MRI, cardiac CT/MRI, and 2D viewing. It pairs a headless C++23 rendering server (`server/`, Crow `v1.3.5` REST + WebSocket v2 over standalone Asio `asio-1-30-2`) with a browser-based React `18.3.1` / TypeScript `5.9.3` / Vite `8.4.2` web client (`client/`).

<picture>
  <source media="(prefers-color-scheme: dark)" srcset="docs/assets/diagrams/architecture-layers-dark.svg">
  <img src="docs/assets/diagrams/architecture-layers.svg" alt="dicom_viewer four-layer server-client architecture">
</picture>

## Key Features

- **CT/MRI 3D Visualization**: Offscreen GPU-accelerated ray-casting volume rendering (with CPU fallback), `vtkFlyingEdges3D` surface rendering (STL/OBJ/PLY), synchronized Axial/Coronal/Sagittal + Oblique MPR, volume clipping, and transfer-function presets.
- **Segmentation & Preprocessing**: Otsu, Region Growing, Confidence Connected, Level Set, Watershed, manual brush/polygon/LiveWire tools, morphological post-processing, Gaussian, anisotropic diffusion, and N4 bias correction.
- **Measurement & Analysis**: 2-point distance, angle, Cobb angle, ROI area/statistics/histograms, segmented volume, surface area, sphericity, and center of mass.
- **4D Flow MRI & Cardiac Analysis**: Vendor-specific (Siemens/Philips/GE) 4D Flow parsing with VENC scaling, phase/eddy-current correction, streamlines/pathlines, WSS/OSI/TKE hemodynamics, ECG-gated phases, coronary CTA CPR/stenosis, Agatston calcium scoring, and cine MRI.
- **Enhanced DICOM & 2D Viewing**: Multi-frame Enhanced CT/MR IOD parsing with per-frame functional groups, plus Window/Level, zoom/pan/rotate/flip, and grid comparison.
- **PACS Integration**: C-ECHO, C-FIND, C-MOVE, and C-STORE SCP via [pacs_system](https://github.com/kcenon/pacs_system), with JSON configuration persistence (`nlohmann::json`).
- **Export & Project Files**: NRRD/DICOM export, STL/OBJ/PLY meshes, JSON/CSV/DICOM SR measurements, AVI/MP4/MOV video, MATLAB `.mat`/EnSight Gold, PDF/HTML reports, and ZIP-based `.flo` project files.

## Technology Stack & Supported Environments

| Component | Technology | Version / Notes |
|-----------|------------|-----------------|
| **Backend** | C++23 + CMake | AppleClang 15+, GCC 13+, MSVC 2022+; CMake 3.20+ |
| **Server API** | Crow + standalone Asio | Crow `v1.3.5` + `asio-1-30-2` (REST + WebSocket v2) |
| **Web Client** | React + TypeScript + Vite | React `18.3.1`, TypeScript `5.9.3`, Vite `8.4.2` (`client/`) |
| **Imaging & Rendering** | ITK 5.4+, VTK 9.3+, GDCM | Offscreen GPU/CPU rendering & DICOM I/O |
| **DICOM Network** | [pacs_system](https://github.com/kcenon/pacs_system) | kcenon ecosystem (Tier 5) |
| **Security & Storage** | OpenSSL 3.x (`3.4.1`), ZLIB, jwt-cpp | Optional: libcurl (JWKS), hiredis (Redis), libpq (PostgreSQL), libldap |
| **Supported OS** | macOS 14.0+ (Sonoma), Ubuntu 20.04+, Windows 10+ (64-bit) | `CMAKE_OSX_DEPLOYMENT_TARGET=14.0` on macOS |

**Supported DICOM Transfer Syntaxes:** Implicit/Explicit VR Little Endian, JPEG Baseline, JPEG Lossless, JPEG 2000, JPEG-LS, and RLE Lossless.

## Getting Started

### Quick Start (C++ Rendering Server)

```bash
git clone https://github.com/kcenon/dicom_viewer.git
cd dicom_viewer
./setup.sh        # Install system deps + clone ecosystem + build pacs_system
./build.sh --test # Configure, build, and run tests
```

#### Manual Dependency Setup

```bash
# macOS (Homebrew)
brew install vtk itk gdcm fftw spdlog fmt nlohmann-json openssl@3 googletest expat

# Ubuntu / Debian
sudo apt-get install -y libvtk9-dev libinsighttoolkit5-dev libgdcm-dev \
  libfftw3-dev libspdlog-dev libfmt-dev nlohmann-json3-dev \
  libssl-dev zlib1g-dev libgtest-dev libexpat1-dev
```

Clone the kcenon ecosystem dependencies as sibling directories (`common_system`, `container_system`, `thread_system`, `logger_system`, `network_system`, `pacs_system`), build `pacs_system`, then build `dicom_viewer`:

```bash
cmake -S ../pacs_system -B ../pacs_system/build -DCMAKE_BUILD_TYPE=Release \
  -DPACS_BUILD_TESTS=OFF -DPACS_BUILD_EXAMPLES=OFF \
  -DPACS_BUILD_BENCHMARKS=OFF -DPACS_BUILD_SAMPLES=OFF \
  -DPACS_WARNINGS_AS_ERRORS=OFF
cmake --build ../pacs_system/build --config Release --parallel

./build.sh --test
```

| Script / Option | Purpose |
|-----------------|---------|
| `./setup.sh` | One-command setup (system deps + ecosystem clone + `pacs_system` build) |
| `./build.sh` / `--debug` / `--clean` / `--test` | Build (and optionally test) `dicom_viewer` |
| `-DBUILD_TESTS=ON\|OFF` | Build unit and integration tests (default: `ON`) |

### Running the Headless Server

```bash
# Direct CLI flags
./build/bin/dicom_viewer --port 8080 --ws-port 8081

# Dual-deployment configuration file (overrides CLI flags)
./build/bin/dicom_viewer --config /etc/dicom_viewer/deployment.yaml
```

> **Security / TLS Default Notice:** `CMakeLists.txt` builds Crow with `CROW_ENABLE_SSL=OFF` by default, so the C++ server serves plaintext HTTP and WebSocket on its bind port. In non-loopback deployments, bind the server to an internal network and terminate TLS in front of it (for example via `server/nginx/nginx.conf` in `docker-compose.yml`).

### Web Client (`/client`)

Use npm and a Node.js version supported by the locked Vite release (`^20.19.0 || >=22.12.0`).

```bash
cd client
npm ci --ignore-scripts
npm run dev        # Start Vite dev server (proxies API/WS to the C++ backend)
npm run typecheck  # Check the app and Vite configuration
npm run build      # Production bundle (dist/)
```

### Docker Compose Stack

`docker-compose.yml` packages the GPU-enabled C++ rendering server, React SPA client, nginx TLS reverse proxy, Redis 7 session store, and PostgreSQL 16 audit trail sink:

```bash
cp .env.example .env
# Place TLS certificates (cert.pem, key.pem) in ./certs/
docker compose up --build -d
```

## Ecosystem Integration

DICOM Viewer sits at **Tier 6** of the 14-repository [kcenon](https://github.com/kcenon) ecosystem. It requires `pacs_system` and its transitive Core stack (`common_system`, `container_system`, `thread_system`, `logger_system`, `network_system`), optionally integrates `monitoring_system` and `database_system` via `pacs_system`, and connects to `pacs_system` and `dcmtk-docker` as DICOM PACS peers.

<picture>
  <source media="(prefers-color-scheme: dark)" srcset="docs/assets/diagrams/ecosystem-self-dark.svg">
  <img src="docs/assets/diagrams/ecosystem-self.svg" alt="kcenon ecosystem topology highlighting dicom_viewer">
</picture>

See [docs/ECOSYSTEM.md](docs/ECOSYSTEM.md) for the dependency matrix and [kcenon Ecosystem Overview](https://github.com/kcenon/common_system/blob/main/docs/ECOSYSTEM_OVERVIEW.md) for the full 14-repository catalog.

## Performance & Benchmarks

Measured `macos-15` Release CI A/B benchmark medians (`performance_benchmark_test`, `rendering_benchmark_test`), full CTest pass matrices, and sanitizer harness verification runs are recorded in [docs/BENCHMARKS.md](docs/BENCHMARKS.md), [docs/performance/BASELINE.md](docs/performance/BASELINE.md), and [benchmarks/README.md](benchmarks/README.md).

## Project Structure

```
dicom_viewer/
├── setup.sh / setup.ps1            # Environment bootstrap scripts
├── build.sh / build.ps1            # Build and test scripts
├── docker-compose.yml              # Container stack (server + client + nginx + Redis + PostgreSQL)
├── config/                         # deployment.yaml configuration templates
├── include/
│   ├── core/                       # DICOM loading, series builder, HU & ITK↔VTK conversion
│   └── services/                   # Render, seg, meas, PACS, flow, cardiac, auth, store, config
├── src/                            # Core + 13 static service libraries (14 static libs total)
├── server/                         # Headless C++ REST/WebSocket server (main.cpp + 12 api/*.cpp)
├── client/                         # React 18.3.1 + TypeScript 5.9.3 + Vite 8.4.2 web frontend
├── tests/ / fuzz/ / benchmarks/    # Unit, integration, libFuzzer, and benchmark suites
├── docs/                           # Architecture, PRD, SRS, SDS, checklists, reference, SSOT index
└── LICENSE                         # BSD 3-Clause License
```

## Documentation

| Document | Description |
|----------|-------------|
| [Documentation Registry](docs/README.md) | SSOT document index and metadata catalog (`DCV-*`) |
| [Architecture](docs/ARCHITECTURE.md) | System architecture, CMake targets, data pipelines, and React hierarchy |
| [Benchmarks](docs/BENCHMARKS.md) / [Baseline](docs/performance/BASELINE.md) | CI A/B benchmark summaries and optimization baseline |
| [PRD](docs/PRD.md) / [SRS](docs/SRS.md) / [SDS](docs/SDS.md) | Product, software requirements, and design specifications |
| [SaMD Checklists](docs/checklists/README.md) | IEC 62304 / ISO 14971 / cybersecurity / MFDS readiness checklists |
| [Ecosystem Integration](docs/ECOSYSTEM.md) | Position in the 14-repository kcenon ecosystem |
| [Reference](docs/reference/README.md) | Technical reference (ITK, VTK, pacs_system, remote visualization) |
| [Changelog](CHANGELOG.md) | Unreleased changes and security hardening history |

## Related Projects

- [pacs_system](https://github.com/kcenon/pacs_system) - DICOM Processing and PACS Services (kcenon ecosystem)
- [dcmtk-docker](https://github.com/kcenon/dcmtk-docker) - Dockerized DCMTK PACS integration test peer (kcenon ecosystem)
- [kcenon Ecosystem Overview](https://github.com/kcenon/common_system/blob/main/docs/ECOSYSTEM_OVERVIEW.md) - 14-repository kcenon ecosystem hub
- [3D Slicer](https://www.slicer.org/) | [MITK](https://www.mitk.org/)

## License

BSD 3-Clause License - see [LICENSE](LICENSE) for details.
