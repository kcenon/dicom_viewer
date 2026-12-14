# DICOM Viewer

**Status: active** | **Source version:** 0.3.0 (no tagged release published yet)

> **High-Performance Medical Image Viewer** - Headless C++23 CT/MRI 3D Rendering Server & React Web Client

[![CI](https://github.com/kcenon/dicom_viewer/actions/workflows/ci.yml/badge.svg)](https://github.com/kcenon/dicom_viewer/actions/workflows/ci.yml)
[![Pages](https://github.com/kcenon/dicom_viewer/actions/workflows/pages.yml/badge.svg)](https://github.com/kcenon/dicom_viewer/actions/workflows/pages.yml)
[![Version](https://img.shields.io/badge/version-0.3.0--pre-orange)](CMakeLists.txt)
[![C++](https://img.shields.io/badge/C++-23-blue.svg)](https://isocpp.org)
[![License](https://img.shields.io/badge/license-BSD--3--Clause-green.svg)](LICENSE)

> **Language:** **English** | [한국어](README.kr.md)

## Overview

**DICOM Viewer** is a medical image viewer for radiologists and medical imaging researchers supporting 3D volume rendering, Multi-Planar Reconstruction (MPR), segmentation, 4D Flow MRI, cardiac CT/MRI, and DR/CR 2D viewing. It pairs a headless C++23 rendering server (`server/`, Crow REST + WebSocket) with a browser-based React 18 / TypeScript web client (`client/`).

```
┌─────────────────────────────────────────────────────────────────────────┐
│  Web Client Layer (React 18 + TypeScript + Vite 8)                      │
│  • Browser UI: PatientBrowser, Viewport, MeasurementPanel, ReportPanel  │
├─────────────────────────────────────────────────────────────────────────┤
│  Server API Layer (Crow REST + WebSocket)                               │
│  • REST: auth, study, render, segmentation, measurement, export         │
│  • WebSocket v2: multiplexed viewport frame streaming (authenticated)   │
│  • JWT auth (httpOnly cookie + CSRF, OIDC RS256/JWKS), RBAC, HIPAA      │
├─────────────────────────────────────────────────────────────────────────┤
│  Service Layer (ITK / VTK / pacs_system)                                │
│  • Render (Volume/Surface/MPR/Oblique), Segmentation, Measurement       │
│  • Preprocessing, PACS (C-ECHO/C-FIND/C-MOVE/C-STORE), Export           │
│  • 4D Flow MRI, Enhanced DICOM IOD, Cardiac CT/Cine MRI, Coordinate     │
│  • Auth, HIPAA Audit (PostgreSQL), Session Store (Redis/In-Memory)      │
├─────────────────────────────────────────────────────────────────────────┤
│  Core / Data Layer                                                      │
│  • DicomLoader, SeriesBuilder, TransferSyntaxDecoder, ProjectManager    │
│  • HounsfieldConverter, ImageConverter (ITK↔VTK), DataSerializer        │
└─────────────────────────────────────────────────────────────────────────┘
```

## Key Features

- **CT/MRI 3D Visualization**: Offscreen GPU-accelerated ray-casting volume rendering (with CPU fallback), Marching Cubes surface rendering (STL/OBJ/PLY), synchronized Axial/Coronal/Sagittal + Oblique MPR, volume clipping, and transfer-function presets.
- **Segmentation & Preprocessing**: Otsu, Region Growing, Confidence Connected, Level Set, Watershed, manual brush/polygon/LiveWire tools, morphological post-processing, Gaussian, anisotropic diffusion, and N4 bias correction.
- **Measurement & Analysis**: 2-point distance, angle, Cobb angle, ROI area/statistics/histograms, segmented volume, surface area, sphericity, and center of mass.
- **4D Flow MRI & Cardiac Analysis**: Vendor-specific (Siemens/Philips/GE) 4D Flow parsing with VENC scaling, phase/eddy-current correction, streamlines/pathlines, WSS/OSI/TKE hemodynamics, ECG-gated phases, coronary CTA CPR/stenosis, Agatston calcium scoring, and cine MRI.
- **Enhanced DICOM & DR/CR 2D Viewing**: Multi-frame Enhanced CT/MR IOD parsing with per-frame functional groups, plus Window/Level, zoom/pan/rotate/flip, and grid comparison for DR/CR.
- **PACS Integration**: C-ECHO, C-FIND, C-MOVE, and C-STORE SCP via [pacs_system](https://github.com/kcenon/pacs_system).
- **Export & Project Files**: NRRD/DICOM export, STL/OBJ/PLY meshes, JSON/CSV/DICOM SR measurements, AVI/MP4/MOV video, MATLAB `.mat`/EnSight Gold, PDF/HTML reports, and hardened ZIP-based `.flo` project files.

## Technology Stack & Supported Environments

| Component | Technology | Version / Notes |
|-----------|------------|-----------------|
| **Backend** | C++23 + CMake | AppleClang 15+, GCC 13+, MSVC 2022+; CMake 3.20+ |
| **Server API** | Crow + standalone Asio | Fetched via CMake `FetchContent` (REST + WebSocket) |
| **Web Client** | React + TypeScript + Vite | React 18, TypeScript 5.5, Vite 8.4 (`client/`) |
| **Imaging & Rendering** | ITK 5.4+, VTK 9.3+, GDCM | Offscreen GPU/CPU rendering & DICOM I/O |
| **DICOM Network** | [pacs_system](https://github.com/kcenon/pacs_system) | kcenon ecosystem (Tier 5) |
| **Security & Storage** | OpenSSL 3.x, ZLIB, jwt-cpp | Optional: libcurl (JWKS), hiredis (Redis), libpq (PostgreSQL) |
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

Custom `pacs_system` location:

```bash
cmake -B build \
  -DPACS_SYSTEM_ROOT=/path/to/pacs_system \
  -DPACS_SYSTEM_BUILD_DIR=/path/to/pacs_system/build
cmake --build build --parallel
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

# Production / dual-deployment configuration file (overrides CLI flags)
./build/bin/dicom_viewer --config /etc/dicom_viewer/deployment.yaml
```

> **Security / TLS Default Notice:** `CMakeLists.txt` builds Crow with `CROW_ENABLE_SSL=OFF` by default, so the C++ server serves plaintext HTTP and WebSocket on its bind port. In production or any non-loopback deployment, bind the server to an internal network and terminate TLS in front of it (for example via `server/nginx/nginx.conf` in `docker-compose.yml`).

### Web Client (`/client`)

Requires Node.js 20+ and npm:

```bash
cd client
npm install
npm run dev        # Start Vite dev server (proxies API/WS to the C++ backend)
npm run typecheck  # TypeScript type checking
npm run build      # Production bundle (dist/)
```

### Full-Stack Docker Deployment

`docker-compose.yml` packages the GPU-enabled C++ rendering server, React SPA client, nginx TLS reverse proxy, Redis 7 session store, and PostgreSQL 16 HIPAA audit sink:

```bash
cp .env.example .env
# Place TLS certificates (cert.pem, key.pem) in ./certs/
docker compose up --build -d
```

## Ecosystem Integration

DICOM Viewer sits at **Tier 6** of the 14-repository [kcenon](https://github.com/kcenon) ecosystem. It requires `pacs_system` and its transitive Core stack (`common_system`, `container_system`, `thread_system`, `logger_system`, `network_system`), optionally integrates `monitoring_system` and `database_system` via `pacs_system`, and connects to `pacs_system` and `dcmtk-docker` as DICOM PACS peers.

See [docs/ECOSYSTEM.md](docs/ECOSYSTEM.md) for the dependency matrix and [kcenon Ecosystem Overview](https://github.com/kcenon/common_system/blob/main/docs/ECOSYSTEM_OVERVIEW.md) for the full 14-repository catalog.

## Project Structure

```
dicom_viewer/
├── setup.sh / setup.ps1            # Environment bootstrap scripts
├── build.sh / build.ps1            # Build and test scripts
├── docker-compose.yml              # Full stack (server + client + nginx + Redis + PostgreSQL)
├── config/                         # deployment.yaml configuration templates
├── include/
│   ├── core/                       # DICOM loading, series builder, HU & ITK↔VTK conversion
│   └── services/                   # Render, segmentation, measurement, PACS, flow, cardiac, auth, audit, store
├── src/
│   ├── core/                       # Core implementation
│   └── services/                   # Service layer implementation
├── server/                         # Headless C++ REST/WebSocket server (main.cpp, Dockerfile, nginx/)
├── client/                         # React 18 + TypeScript + Vite 8 web frontend
├── tests/                          # Unit, integration, and concurrency test suites
├── fuzz/                           # libFuzzer harnesses (ZIP / NRRD parsers)
├── benchmarks/                     # Performance benchmarks
├── docs/                           # PRD, SRS, SDS, ARCHITECTURE, checklists, reference, ECOSYSTEM
└── LICENSE                         # BSD 3-Clause License
```

## Documentation

| Document | Description |
|----------|-------------|
| [Architecture](docs/ARCHITECTURE.md) | System architecture, module graph, and dependencies |
| [PRD](docs/PRD.md) | Product Requirements Document |
| [SRS](docs/SRS.md) | Software Requirements Specification |
| [SDS](docs/SDS.md) | Software Design Specification |
| [SaMD Checklists](docs/checklists/README.md) | IEC 62304 / ISO 14971 / cybersecurity / MFDS readiness checklists |
| [Ecosystem Integration](docs/ECOSYSTEM.md) | Position in the 14-repository kcenon ecosystem |
| [Reference](docs/reference/README.md) | Technical reference (ITK, VTK, pacs_system, remote visualization) |
| [Changelog](CHANGELOG.md) | Unreleased changes and security hardening history |

## Roadmap

| Version | Goal | Key Features | Status |
|---------|------|--------------|--------|
| v0.3 (MVP) | CT/MRI Viewer | DICOM loading, Volume/Surface rendering, MPR, Presets | Complete |
| v0.4 | Core Features | PACS integration, Measurement, Segmentation, Preprocessing | Complete |
| v0.5 | Enhancement | DR/CR viewing, Advanced segmentation, Report generation | Complete |
| v0.6 | 4D Flow MRI | Flow parsing, Velocity field, Streamlines, Hemodynamics | Complete |
| v0.7 | Cardiac & Server/Web | Enhanced DICOM, Cardiac CT/Cine MRI, Headless Server + React Client | Complete |
| v1.0 | Official Release | Stabilization, Performance optimization, Certification docs | Next target |

## Related Projects

- [pacs_system](https://github.com/kcenon/pacs_system) - DICOM Processing and PACS Services (kcenon ecosystem)
- [dcmtk-docker](https://github.com/kcenon/dcmtk-docker) - Dockerized DCMTK PACS integration test peer (kcenon ecosystem)
- [kcenon Ecosystem Overview](https://github.com/kcenon/common_system/blob/main/docs/ECOSYSTEM_OVERVIEW.md) - 14-repository kcenon C++20 ecosystem hub
- [3D Slicer](https://www.slicer.org/) | [MITK](https://www.mitk.org/)

## License

BSD 3-Clause License - see [LICENSE](LICENSE) for details.
