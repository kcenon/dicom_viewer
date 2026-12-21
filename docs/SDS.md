---
doc_id: "DCV-ARCH-007"
doc_title: "DICOM Viewer - Software Design Specification (SDS)"
doc_version: "0.3.0"
doc_date: "2026-12-21"
doc_status: "Accepted"
project: "dicom_viewer"
category: "ARCH"
---

# DICOM Viewer - Software Design Specification (SDS)

> **Language:** **English** | [한국어](SDS.kr.md)

> **Version**: 0.3.0
> **Created**: 2025-12-31
> **Last Updated**: 2026-12-21
> **Status**: Accepted
> **Author**: Development Team
> **Based on**: [SRS v0.3.0](SRS.md), [PRD v0.3.0](PRD.md)

---

## Document Information

### Revision History

| Version | Date | Author | Description |
|---------|------|--------|-------------|
| 0.1.0 | 2025-12-31 | Development Team | Initial SDS based on SRS 0.1.0 |
| 0.2.0 | 2025-12-31 | Development Team | Added segmentation and measurement module design |
| 0.3.0 | 2026-02-11 | Development Team | Replaced DCMTK with pacs_system for DICOM network operations; version sync with build system |
| 0.4.0 | 2026-02-11 | Development Team | Fixed SRS-FR traceability references; aligned with SRS v0.4.0 |
| 0.5.0 | 2026-02-11 | Development Team | Added SDS-MOD-007 Flow Analysis Module with 4D Flow MRI support |
| 0.6.0 | 2026-02-12 | Development Team | Added SDS-MOD-008 (Enhanced DICOM Module, 4 components), SDS-MOD-009 (Cardiac CT Analysis Module, 5 components); updated traceability matrices for SRS-FR-049~053 |
| 0.7.0 | 2026-02-20 | Development Team | Updated implementation statuses for MOD-007/008/009 to Implemented; added SDS-MOD-010 Export Service Module (8 components); expanded MOD-002 with advanced segmentation tools, MOD-003 with hemodynamic renderers, MOD-006 with 20 additional UI components; updated traceability matrices |
| 0.3.0 | 2026-12-21 | Development Team | Unified version with `CMakeLists.txt` (`0.3.0`); migrated all 13 architecture/module/sequence diagrams to declarative Light/Dark SVGs; modernized UI, C++23, `vtkFlyingEdges3D`, and REST/WebSocket v2 server-client specs |

### Referenced Documents

| Document ID | Title | Location |
|-------------|-------|----------|
| PRD-001 | Product Requirements Document | [PRD.md](PRD.md) |
| SRS-001 | Software Requirements Specification | [SRS.md](SRS.md) |
| REF-001 | ITK Overview | [reference/01-itk-overview.md](reference/01-itk-overview.md) |
| REF-002 | VTK Overview | [reference/02-vtk-overview.md](reference/02-vtk-overview.md) |
| REF-003 | ITK-VTK Integration | [reference/03-itk-vtk-integration.md](reference/03-itk-vtk-integration.md) |
| REF-004 | DICOM Pipeline | [reference/04-dicom-pipeline.md](reference/04-dicom-pipeline.md) |
| REF-005 | PACS Integration | [reference/05-pacs-integration.md](reference/05-pacs-integration.md) |
| REF-006 | GUI Framework Comparison (Archived) | [archive/06-gui-framework-comparison.md](archive/06-gui-framework-comparison.md) |
| REF-007 | Remote Visualization | [reference/07-remote-visualization.md](reference/07-remote-visualization.md) |

### Design Element ID Convention

- **SDS-ARCH-XXX**: Architectural Design
- **SDS-MOD-XXX**: Module Design
- **SDS-CLS-XXX**: Class Design
- **SDS-IF-XXX**: Interface Design
- **SDS-DATA-XXX**: Data Design
- **SDS-SEQ-XXX**: Sequence Design

---

## 1. Introduction

### 1.1 Purpose

This document is the Software Design Specification (SDS) for the DICOM Viewer software. It provides architecture, module, class, interface, and data design for implementing the software requirements defined in the SRS.

### 1.2 Scope

This document covers the following design aspects:
- System architecture design
- Detailed module design
- Class diagrams and relationships
- Interface definitions
- Data structures and flow
- Sequence diagrams
- Traceability matrix to PRD/SRS

### 1.3 Design Principles

| Principle | Description | Application |
|-----------|-------------|-------------|
| **Separation of Concerns** | Separate responsibilities | Layered architecture, MVC pattern |
| **Dependency Injection** | Inject dependencies | Service layer |
| **Interface Segregation** | Segregate interfaces | Small, focused interfaces |
| **Open/Closed** | Open for extension, closed for modification | Extensible plugin architecture |
| **Single Responsibility** | One responsibility per class | Clear role for each class |

---

## 2. Architectural Design

### SDS-ARCH-001: System Architecture Overview

**Traces to**: SRS System Overview, PRD Section 6

<picture>
  <source media="(prefers-color-scheme: dark)" srcset="assets/diagrams/sds-arch-001-system-overview-dark.svg">
  <img src="assets/diagrams/sds-arch-001-system-overview.svg" alt="SDS-ARCH-001 System Architecture Overview">
</picture>

---

### SDS-ARCH-002: Layer Responsibilities

**Traces to**: SRS-FR-001 through SRS-FR-048

| Layer | Responsibility | Key Technologies | Dependencies |
|-------|---------------|------------------|--------------|
| **Web Client (`client/`)** | Browser clinical UI, `<canvas>` WebSocket v2 decoding, Zustand stores | React 18.3.1, TypeScript 5.5.3, Vite 8.4.2 | Server API |
| **Server API (`server/`)** | Headless REST `/api/v1/*`, JWT/CSRF auth, WebSocket v2 streaming | Crow `v1.3.5`, standalone Asio `asio-1-30-2` | Service |
| **Service Layer** | 14 modular static libs: offscreen rendering, segmentation, flow, cardiac, PACS | VTK 9.3+ (`vtkFlyingEdges3D`), ITK 5.4+, OpenSSL 3.x | Core / Data |
| **Core / Data** | DICOM parsing, volume assembly, ITK/VTK conversion, `.flo` ZIP/NRRD serialization | `dicom_viewer_core`, `pacs_system`, GDCM, zlib | External Libs |
| **External Libs** | Foundation libraries and kcenon ecosystem | ITK, VTK, GDCM, FFTW3, OpenSSL, Crow, `pacs_system` | OS |

---

### SDS-ARCH-003: Module Dependency Graph

**Traces to**: PRD Section 6.2

<picture>
  <source media="(prefers-color-scheme: dark)" srcset="assets/diagrams/sds-arch-003-module-deps-dark.svg">
  <img src="assets/diagrams/sds-arch-003-module-deps.svg" alt="SDS-ARCH-003 Module Dependency Graph">
</picture>

---

### SDS-ARCH-004: Data Flow Architecture

**Traces to**: SRS-FR-001, SRS-FR-002, SRS-FR-005

<picture>
  <source media="(prefers-color-scheme: dark)" srcset="assets/diagrams/sds-arch-004-data-flow-dark.svg">
  <img src="assets/diagrams/sds-arch-004-data-flow.svg" alt="SDS-ARCH-004 Data Flow Architecture">
</picture>

---

### SDS-ARCH-005: Headless Server & Remote Visualization Architecture

**Traces to**: REF-007, PRD Section 6

**Purpose**: Default headless server-side offscreen VTK rendering + binary WebSocket v2 streaming architecture pairing `server/` with browser-based `client/`

> **Architecture Status**: Adopted as the primary architecture since PR #542. All VTK GPU/OSMesa rendering executes server-side; browser clients never require local VTK libraries or native desktop toolkits.

#### Architecture Model Summary

| Aspect | Headless Server-Client Architecture (Implemented Default) |
|--------|---------------------------------------------------------|
| **Rendering Location** | Server (`OffscreenRenderContext` via EGL / OSMesa / Cocoa GPU) |
| **Data Transfer** | Binary WebSocket v2 stream (16B header + JPEG/PNG/RGBA/delta tiles) |
| **Client Requirements** | Modern browser (`React 18.3.1` + HTML5 `<canvas>`) |
| **Security** | PHI remains server-side; httpOnly JWT cookie + `X-CSRF-Token` + optional Redis/PostgreSQL audit sink |
| **Scalability** | Stateful concurrent `RenderSessionManager` + `GpuMemoryBudgetManager` |

#### Remote Visualization System Diagram

```
┌─────────────────────────────────────────────────────────────────────────────┐
│                    Remote Visualization Architecture                         │
├─────────────────────────────────────────────────────────────────────────────┤
│                                                                               │
│   Client Side (Any Platform)          Server Side (VTK Backend)              │
│   ─────────────────────────           ────────────────────────               │
│                                                                               │
│   ┌───────────────────────┐           ┌─────────────────────────────────┐   │
│   │  📱 Mobile App         │           │        VTK Render Server        │   │
│   │  🌐 Web Browser        │           │                                 │   │
│   │  💻 Desktop Thin Client│   WS      │  ┌─────────────────────────┐   │   │
│   │  📺 Smart TV           │ ◄────────►│  │  vtkRenderWindow        │   │   │
│   └───────────────────────┘  Events    │  │  (Offscreen Rendering)  │   │   │
│            │                           │  └─────────────────────────┘   │   │
│            │                           │              │                 │   │
│            │       Image Stream        │              ▼                 │   │
│            │ ◄─────────────────────────│  ┌─────────────────────────┐   │   │
│            │     (JPEG/H.264)          │  │  Image Encoder          │   │   │
│            │                           │  │  (JPEG/WebP/H.264)      │   │   │
│            ▼                           │  └─────────────────────────┘   │   │
│   ┌───────────────────────┐           │              │                 │   │
│   │  Display Layer        │           │              ▼                 │   │
│   │  • <canvas>           │           │  ┌─────────────────────────┐   │   │
│   │  • <video>            │           │  │  ITK + pacs_system      │   │   │
│   │  • Native View        │           │  │  (Processing Layer)     │   │   │
│   └───────────────────────┘           │  └─────────────────────────┘   │   │
│                                        └─────────────────────────────────┘   │
│                                                                               │
└─────────────────────────────────────────────────────────────────────────────┘
```

#### Key Components

| Component | Responsibility | Technology |
|-----------|----------------|------------|
| **OffscreenRenderContext** | Headless VTK render window management (EGL / OSMesa / Cocoa) | VTK 9.3+, `render_service` |
| **WebSocketFrameStreamer** | Binary WebSocket v2 server and JSON input consumer | Crow `v1.3.5`, standalone Asio, `nlohmann::json` |
| **AdaptiveQualityController** | Dynamic resolution/JPEG quality scaling during interaction | `render_service` |
| **FrameEncoder / DirtyRegionTracker** | RGBA/JPEG/PNG encoding and bounding-box delta frame encoding | `render_service`, zlib / libjpeg |

#### Implementation Reference

For detailed implementation code, client examples (React, Flutter), and deployment configuration (Docker, Kubernetes), see the following documentation:

- **[REF-007: Remote Visualization Architecture](reference/07-remote-visualization.md)** - Complete architecture and implementation guide

---

## 3. Module Design

### SDS-MOD-001: Core Module (dicom_viewer_core)

**Traces to**: SRS-FR-001, SRS-FR-002, SRS-FR-003, SRS-FR-004

**Purpose**: Provide common data structures, utilities, and type definitions

**Components**:

| Component | Description | File Location |
|-----------|-------------|---------------|
| DicomLoader | DICOM file/series loading (GDCM) | `include/core/dicom_loader.hpp` |
| SeriesBuilder | Series assembly from slices | `include/core/series_builder.hpp` |
| ImageConverter | ITK-VTK image conversion | `include/core/image_converter.hpp` |
| HounsfieldConverter | HU value conversion | `include/core/hounsfield_converter.hpp` |
| TransferSyntaxDecoder | Transfer syntax support detection | `include/core/transfer_syntax_decoder.hpp` |
| AppLogLevel | Application log level controls (spdlog integration) | `include/core/app_log_level.hpp` |
| ProjectManager | `.flo` ZIP container + NRRD/state serialization | `include/core/project_manager.hpp` |
| DataSerializer / ZipArchive | NRRD image serialization & bounded ZIP I/O | `include/core/data_serializer.hpp`, `include/core/zip_archive.hpp` |

> **Implementation Mapping**: `ImageConverter` performs ITK-to-VTK conversion, DICOM metadata is extracted inline by `DicomLoader` and `EnhancedDicomParser`, and world/slice coordinate transforms are handled by `MPRCoordinateTransformer` (`coordinate_service`).

**Class Diagram**:

<picture>
  <source media="(prefers-color-scheme: dark)" srcset="assets/diagrams/sds-mod-001-core-classes-dark.svg">
  <img src="assets/diagrams/sds-mod-001-core-classes.svg" alt="SDS-MOD-001 Core Module Class Diagram">
</picture>

---

### SDS-MOD-002: Image Service Module

**Traces to**: SRS-FR-001 ~ SRS-FR-004, SRS-FR-016 ~ SRS-FR-025, SRS-FR-041, SRS-FR-042, SRS-FR-055

**Purpose**: Provide DICOM loading, preprocessing, segmentation (including advanced tools), and conversion functionality

**Components**:

> **Implementation Note**: The original design specified a unified `ImageService` facade with `IImageService` interface.
> The current implementation uses **direct component access** — each component is a standalone class without a facade orchestrator.

| Component | Description | Traces to |
|-----------|-------------|-----------|
| GaussianSmoother | Gaussian smoothing filter | SRS-FR-016 |
| AnisotropicDiffusionFilter | Edge-preserving noise reduction | SRS-FR-017 |
| N4BiasCorrector | MRI bias field correction | SRS-FR-018 |
| IsotropicResampler | Isotropic voxel resampling | SRS-FR-019 |
| HistogramEqualizer | Histogram equalization | SRS-FR-041 |
| ThresholdSegmenter | Otsu/manual threshold segmentation | SRS-FR-020 |
| RegionGrowingSegmenter | Seed-based region growing | SRS-FR-021 |
| LevelSetSegmenter | Geodesic active contour | SRS-FR-022 |
| WatershedSegmenter | Watershed transform | SRS-FR-042 |
| ManualSegmentationController | Brush, eraser, fill, smart scissors | SRS-FR-023 |
| MorphologicalProcessor | Erosion, dilation, opening, closing | SRS-FR-025 |
| LabelManager | Multi-label management and merging | SRS-FR-024 |
| CenterlineTracer | Vessel centerline extraction between seed points | SRS-FR-055 |
| LevelTracingTool | Edge-following contour at intensity boundary | SRS-FR-055 |
| HollowTool | Hollow shell creation with configurable wall thickness | SRS-FR-055 |
| MaskSmoother | Binary mask smoothing via morphological operations | SRS-FR-055 |
| SliceInterpolator | Morphological interpolation between annotated slices | SRS-FR-055 |
| MaskBooleanOperations | Union, intersection, difference, XOR on masks | SRS-FR-055 |
| SegmentationCommand | Command pattern for undo/redo segmentation actions | SRS-FR-055 |
| SnapshotCommand | Snapshot-based undo stack for segmentation state | SRS-FR-055 |
| PhaseTracker | Phase-aware segmentation tracking | SRS-FR-055 |
| BrushStrokeCommand / LabelMapOverlay | Incremental brush undo & slice label compositing | SRS-FR-055 |
| MprSegmentationRenderer | MPR slice segmentation overlay blending | SRS-FR-055 |

**Class Diagram**:

<picture>
  <source media="(prefers-color-scheme: dark)" srcset="assets/diagrams/sds-mod-002-image-processing-dark.svg">
  <img src="assets/diagrams/sds-mod-002-image-processing.svg" alt="SDS-MOD-002 Image Service Module Class Diagram">
</picture>

---

### SDS-MOD-003: Render Service Module

**Traces to**: SRS-FR-005 ~ SRS-FR-015

**Purpose**: Provide volume rendering, surface rendering, MPR, and 2D view functionality

**Components**:

| Component | Description | Traces to |
|-----------|-------------|-----------|
| VolumeRenderer | GPU volume ray casting (with CPU fallback) | SRS-FR-005, SRS-FR-006 |
| SurfaceRenderer | `vtkFlyingEdges3D` isosurface extraction | SRS-FR-012 ~ SRS-FR-015 |
| MPRRenderer | Multiplanar reconstruction (axial/coronal/sagittal) | SRS-FR-008 ~ SRS-FR-011 |
| ObliqueResliceRenderer | Arbitrary angle oblique reslicing | SRS-FR-011 |
| TransferFunctionManager | Transfer function preset management | SRS-FR-006 |
| OffscreenRenderContext | Headless OpenGL/EGL/OSMesa VTK render context | SRS-IF-005 |
| RenderSession / RenderSessionManager | Stateful per-session pipeline & lifecycle management | SRS-FR-039 |
| FrameEncoder / WebSocketFrameStreamer | Binary v2 frame encoding & Crow WS streaming | SRS-IF-004 |
| InputEventDispatcher / AdaptiveQualityController | Input routing & interactive adaptive frame quality | SRS-NFR-002 |
| DirtyRegionTracker / SessionTokenValidator / GpuMemoryBudgetManager | Dirty tile delta encoding, token validation & VRAM quotas | SRS-NFR-004 |
| HemodynamicOverlayRenderer | WSS/pressure overlay on volume rendering | SRS-FR-047 |
| StreamlineOverlayRenderer | Streamline tubes in volume viewer | SRS-FR-046 |
| HemodynamicSurfaceManager | Vessel surface hemodynamic mapping | SRS-FR-047 |
| AscViewController | Axial/Sagittal/Coronal viewport synchronization | SRS-FR-008 |

> **Implementation Note**: The class diagram below shows an `IRenderService` interface from the original design.
> This interface is **not implemented** — components are accessed directly. See SDS-IF-001 for details.

**Class Diagram**:

```
┌─────────────────────────────────────────────────────────────────────────────┐
│                     Render Service Module Class Diagram                      │
├─────────────────────────────────────────────────────────────────────────────┤
│                                                                               │
│   ┌─────────────────────────────────────────────────────────────────────┐   │
│   │                       IRenderService <<interface>>                   │   │
│   ├─────────────────────────────────────────────────────────────────────┤   │
│   │ + setImageData(data : vtkImageData)                                 │   │
│   │ + renderVolume(preset : TransferFunctionPreset)                     │   │
│   │ + renderSurface(threshold : double)                                 │   │
│   │ + renderMPR(orientation : MPROrientation)                           │   │
│   │ + render2D(slice : int)                                             │   │
│   └─────────────────────────────────────────────────────────────────────┘   │
│                                      △                                       │
│                                      │                                       │
│   ┌─────────────────────────────────────────────────────────────────────┐   │
│   │                          RenderService                               │   │
│   ├─────────────────────────────────────────────────────────────────────┤   │
│   │ - m_volumeRenderer : unique_ptr<VolumeRenderer>                     │   │
│   │ - m_surfaceRenderer : unique_ptr<SurfaceRenderer>                   │   │
│   │ - m_mprRenderer : unique_ptr<MPRRenderer>                           │   │
│   │ - m_sliceViewer : unique_ptr<SliceViewer>                           │   │
│   │ - m_tfManager : unique_ptr<TransferFunctionManager>                 │   │
│   ├─────────────────────────────────────────────────────────────────────┤   │
│   │ + setImageData(data)                                                │   │
│   │ + setMaskData(mask)                                                 │   │
│   │ + setRenderWindow(window)                                           │   │
│   │ + renderVolume(preset)                                              │   │
│   │ + renderSurface(threshold, color, opacity)                          │   │
│   │ + renderMultiSurface(surfaces)                                      │   │
│   │ + renderMPR(orientation, slice)                                     │   │
│   │ + setWindowLevel(window, level)                                     │   │
│   │ + setClippingBox(bounds)                                            │   │
│   └─────────────────────────────────────────────────────────────────────┘   │
│                                      │                                       │
│         ┌────────────────────────────┼────────────────────────────┐         │
│         │                            │                            │         │
│         ↓                            ↓                            ↓         │
│   ┌───────────────┐       ┌────────────────────┐      ┌─────────────────┐  │
│   │VolumeRenderer │       │  SurfaceRenderer   │      │   MPRRenderer   │  │
│   ├───────────────┤       ├────────────────────┤      ├─────────────────┤  │
│   │- m_mapper     │       │- m_flyingEdges     │      │- m_reslice[3]   │  │
│   │- m_volume     │       │- m_smoother        │      │- m_viewer[3]    │  │
│   │- m_property   │       │- m_decimator       │      │- m_crosshair    │  │
│   │- m_colorTF    │       │- m_actors[]        │      ├─────────────────┤  │
│   │- m_opacityTF  │       ├────────────────────┤      │+ setSlice()     │  │
│   ├───────────────┤       │+ extract(thresh)   │      │+ setOrientation │  │
│   │+ render()     │       │+ smooth(iter)      │      │+ syncCrosshair()│  │
│   │+ setPreset()  │       │+ decimate(ratio)   │      │+ setWindowLevel │  │
│   │+ setClipBox() │       │+ setColor(color)   │      │+ getThickSlab() │  │
│   │+ setMIP()     │       │+ exportSTL(path)   │      └─────────────────┘  │
│   └───────────────┘       │+ exportPLY(path)   │                           │
│                           └────────────────────┘                           │
│                                                                               │
│   ┌───────────────────────────────────────────────────────────────────┐     │
│   │              TransferFunctionManager                               │     │
│   ├───────────────────────────────────────────────────────────────────┤     │
│   │ - m_presets : map<string, TransferFunctionPreset>                 │     │
│   │ - m_currentPreset : string                                        │     │
│   ├───────────────────────────────────────────────────────────────────┤     │
│   │ + loadPresets()                                                   │     │
│   │ + getPreset(name) : TransferFunctionPreset                        │     │
│   │ + saveCustomPreset(name, preset)                                  │     │
│   │ + applyPreset(name, volumeProperty)                               │     │
│   │ + getPresetNames() : vector<string>                               │     │
│   └───────────────────────────────────────────────────────────────────┘     │
│                                                                               │
└─────────────────────────────────────────────────────────────────────────────┘
```

---

### SDS-MOD-004: Measurement Service Module

**Traces to**: SRS-FR-026 ~ SRS-FR-031

**Purpose**: Distance, angle, area, volume measurement and ROI management

**Components**:

| Component | Description | Traces to |
|-----------|-------------|-----------|
| LinearMeasurementTool | Distance, angle, Cobb angle measurement | SRS-FR-026 |
| AreaMeasurementTool | Ellipse, rectangle, polygon, freehand ROI | SRS-FR-027 |
| VolumeCalculator | 3D volume calculation from segmented regions | SRS-FR-029 |
| ROIStatistics | Mean, StdDev, Min/Max, histogram for ROI | SRS-FR-028 |
| ShapeAnalyzer | Sphericity, elongation, principal axes | SRS-FR-030 |
| MPRCoordinateTransformer | World/screen/image coordinate conversion | SRS-FR-008 |

> **Implementation Note**: The class diagram below shows an `IMeasurementService` interface from the original design.
> This interface is **not implemented** — components are accessed directly. See SDS-IF-001 for details.

**Class Diagram**:

```
┌─────────────────────────────────────────────────────────────────────────────┐
│                   Measurement Service Module Class Diagram                   │
├─────────────────────────────────────────────────────────────────────────────┤
│                                                                               │
│   ┌─────────────────────────────────────────────────────────────────────┐   │
│   │                   IMeasurementService <<interface>>                  │   │
│   ├─────────────────────────────────────────────────────────────────────┤   │
│   │ + measureDistance(p1, p2) : double                                  │   │
│   │ + measureAngle(p1, p2, p3) : double                                 │   │
│   │ + measureArea(roi) : double                                         │   │
│   │ + measureVolume(mask) : double                                      │   │
│   │ + calculateStatistics(image, mask) : Statistics                     │   │
│   └─────────────────────────────────────────────────────────────────────┘   │
│                                      △                                       │
│                                      │                                       │
│   ┌─────────────────────────────────────────────────────────────────────┐   │
│   │                       MeasurementService                             │   │
│   ├─────────────────────────────────────────────────────────────────────┤   │
│   │ - m_linearMeasure : unique_ptr<LinearMeasurement>                   │   │
│   │ - m_areaMeasure : unique_ptr<AreaMeasurement>                       │   │
│   │ - m_volumeMeasure : unique_ptr<VolumeMeasurement>                   │   │
│   │ - m_statsCalc : unique_ptr<StatisticsCalculator>                    │   │
│   │ - m_roiManager : unique_ptr<ROIManager>                             │   │
│   ├─────────────────────────────────────────────────────────────────────┤   │
│   │ + measureDistance(p1, p2) : MeasureResult                           │   │
│   │ + measureAngle(p1, p2, p3) : MeasureResult                          │   │
│   │ + measureCobbAngle(lines) : MeasureResult                           │   │
│   │ + createEllipseROI(center, axes) : ROI                              │   │
│   │ + createPolygonROI(points) : ROI                                    │   │
│   │ + createFreehandROI(points) : ROI                                   │   │
│   │ + calculateROIArea(roi) : double                                    │   │
│   │ + calculateROIPerimeter(roi) : double                               │   │
│   │ + calculateMaskVolume(mask) : VolumeResult                          │   │
│   │ + calculateMaskSurfaceArea(mask) : double                           │   │
│   │ + calculateROIStatistics(image, roi) : Statistics                   │   │
│   │ + calculateHistogram(image, roi) : Histogram                        │   │
│   │ + generateReport() : AnalysisReport                                 │   │
│   └─────────────────────────────────────────────────────────────────────┘   │
│                                                                               │
│   ┌─────────────────────┐    ┌─────────────────────┐                        │
│   │  LinearMeasurement  │    │   AreaMeasurement   │                        │
│   ├─────────────────────┤    ├─────────────────────┤                        │
│   │ + distance(p1, p2)  │    │ + ellipseArea()     │                        │
│   │ + angle(p1, p2, p3) │    │ + polygonArea()     │                        │
│   │ + cobbAngle()       │    │ + freehandArea()    │                        │
│   │ + multiDistance()   │    │ + perimeter()       │                        │
│   └─────────────────────┘    └─────────────────────┘                        │
│                                                                               │
│   ┌─────────────────────┐    ┌─────────────────────┐                        │
│   │  VolumeMeasurement  │    │StatisticsCalculator │                        │
│   ├─────────────────────┤    ├─────────────────────┤                        │
│   │ + voxelCount()      │    │ + mean()            │                        │
│   │ + volumeMm3()       │    │ + stdDev()          │                        │
│   │ + volumeCm3()       │    │ + min() / max()     │                        │
│   │ + surfaceArea()     │    │ + median()          │                        │
│   │ + boundingBox()     │    │ + histogram()       │                        │
│   │ + centroid()        │    │ + percentiles()     │                        │
│   │ + sphericity()      │    └─────────────────────┘                        │
│   │ + elongation()      │                                                    │
│   └─────────────────────┘                                                    │
│                                                                               │
│   ┌─────────────────────────────────────────────────────────────────────┐   │
│   │                          ROIManager                                  │   │
│   ├─────────────────────────────────────────────────────────────────────┤   │
│   │ - m_rois : vector<unique_ptr<ROI>>                                  │   │
│   │ - m_selectedIndex : int                                             │   │
│   ├─────────────────────────────────────────────────────────────────────┤   │
│   │ + addROI(roi) : int                                                 │   │
│   │ + removeROI(index)                                                  │   │
│   │ + getROI(index) : ROI&                                              │   │
│   │ + selectROI(index)                                                  │   │
│   │ + setROIName(index, name)                                           │   │
│   │ + setROIColor(index, color)                                         │   │
│   │ + setROIVisible(index, visible)                                     │   │
│   │ + copyROI(srcIndex, destSlice)                                      │   │
│   │ + saveROIs(path)                                                    │   │
│   │ + loadROIs(path)                                                    │   │
│   │ + getAllROIs() : vector<ROI>                                        │   │
│   └─────────────────────────────────────────────────────────────────────┘   │
│                                                                               │
└─────────────────────────────────────────────────────────────────────────────┘
```

---

### SDS-MOD-005: Network Service Module

**Traces to**: SRS-FR-034 ~ SRS-FR-038

**Purpose**: PACS integration (C-FIND, C-MOVE, C-STORE, C-ECHO)

**Components**:

| Component | Description | Traces to |
|-----------|-------------|-----------|
| DicomFindSCU | C-FIND query (Patient/Study/Series/Image level) | SRS-FR-035 |
| DicomMoveSCU | C-MOVE retrieval with pending status handling | SRS-FR-036 |
| DicomStoreSCP | C-STORE SCP receive server | SRS-FR-037 |
| DicomEchoSCU | C-ECHO connectivity verification | SRS-FR-034 |
| PacsConfigManager | JSON PACS server profile persistence (`nlohmann::json`) | SRS-FR-038 |
| DicomwebService | WADO-RS, STOW-RS, QIDO-RS HTTP/DICOMweb gateway | SRS-FR-035 |
| QueryCacheManager | PACS C-FIND query response caching | SRS-FR-035 |
| StorageCommitmentService | N-ACTION / N-EVENT-REPORT storage commitment | SRS-FR-037 |
| AuditService | HIPAA/ATNA audit event recording (`include/services/audit_service.hpp`) | SRS-NFR-013 |

> **Note**: All PACS components use the `pacs_system` library (pacs::services, pacs::network, pacs::core).
> The original design specified `QueryClient`, `RetrieveClient`, etc. — these were renamed during the
> DCMTK → pacs_system migration (#110-#117) to follow DICOM service class naming conventions.

**Class Diagram**:

```
┌─────────────────────────────────────────────────────────────────────────────┐
│                    Network Service Module Class Diagram                      │
├─────────────────────────────────────────────────────────────────────────────┤
│                                                                               │
│   ┌─────────────────────────────────────────────────────────────────────┐   │
│   │                    INetworkService <<interface>>                     │   │
│   ├─────────────────────────────────────────────────────────────────────┤   │
│   │ + echo(server) : bool                                               │   │
│   │ + find(server, query) : vector<DicomDataset>                        │   │
│   │ + move(server, query, destAE) : bool                                │   │
│   │ + startStorageSCP(config) : bool                                    │   │
│   │ + stopStorageSCP()                                                  │   │
│   └─────────────────────────────────────────────────────────────────────┘   │
│                                      △                                       │
│                                      │                                       │
│   ┌─────────────────────────────────────────────────────────────────────┐   │
│   │                         NetworkService                               │   │
│   ├─────────────────────────────────────────────────────────────────────┤   │
│   │ - m_echoClient : unique_ptr<EchoClient>                             │   │
│   │ - m_queryClient : unique_ptr<QueryClient>                           │   │
│   │ - m_retrieveClient : unique_ptr<RetrieveClient>                     │   │
│   │ - m_storageServer : unique_ptr<StorageServer>                       │   │
│   │ - m_configManager : unique_ptr<PACSConfigManager>                   │   │
│   ├─────────────────────────────────────────────────────────────────────┤   │
│   │ + verifyConnection(server) : bool                                   │   │
│   │ + queryPatients(server, criteria) : vector<PatientInfo>             │   │
│   │ + queryStudies(server, patientId) : vector<StudyInfo>               │   │
│   │ + querySeries(server, studyUid) : vector<SeriesInfo>                │   │
│   │ + retrieveStudy(server, studyUid, destDir) : bool                   │   │
│   │ + retrieveSeries(server, seriesUid, destDir) : bool                 │   │
│   │ + startReceiver(port, storageDir) : bool                            │   │
│   │ + stopReceiver()                                                    │   │
│   │ + getServerList() : vector<PACSServerConfig>                        │   │
│   │ + addServer(config)                                                 │   │
│   │ + removeServer(name)                                                │   │
│   └─────────────────────────────────────────────────────────────────────┘   │
│                                                                               │
│   ┌─────────────────────┐  ┌─────────────────────┐  ┌─────────────────────┐│
│   │    QueryClient      │  │   RetrieveClient    │  │   StorageServer     ││
│   ├─────────────────────┤  ├─────────────────────┤  ├─────────────────────┤│
│   │ + findPatient()     │  │ + moveStudy()       │  │ + start()           ││
│   │ + findStudy()       │  │ + moveSeries()      │  │ + stop()            ││
│   │ + findSeries()      │  │ + moveImage()       │  │ + onImageReceived() ││
│   │ + findImage()       │  │ + setDestAE()       │  │ + setStoragePath()  ││
│   └─────────────────────┘  └─────────────────────┘  └─────────────────────┘│
│                                                                               │
│   ┌─────────────────────────────────────────────────────────────────────┐   │
│   │                       PACSServerConfig                               │   │
│   ├─────────────────────────────────────────────────────────────────────┤   │
│   │ + name : string                                                     │   │
│   │ + aeTitle : string                                                  │   │
│   │ + host : string                                                     │   │
│   │ + port : uint16_t                                                   │   │
│   │ + useTLS : bool                                                     │   │
│   │ + timeout : int                                                     │   │
│   └─────────────────────────────────────────────────────────────────────┘   │
│                                                                               │
└─────────────────────────────────────────────────────────────────────────────┘
```

---

### SDS-MOD-006: Web Client & Server API Module

**Traces to**: SRS-FR-039, SRS-FR-040, SRS-FR-056

**Purpose**: Deliver clinical imaging workspaces through a headless C++23 Crow HTTP/WebSocket server (`server/`) paired with a browser-based React 18 / TypeScript web client (`client/`).

**Client Components (`client/src/components/`)**:

| Group | Components | Role |
|-------|------------|------|
| **auth/** | `AuthProvider`, `LoginPage`, `SessionTimeoutModal` | Cookie/JWT session auth, idle timeout warning |
| **layout/** | `AppLayout`, `TopBar`, `SidePanel`, `StatusBar` | Responsive workspace frame & telemetry |
| **viewport/** | `ViewportGrid`, `RemoteViewport`, `MeasurementOverlay` | 1x1 / 2x2 offscreen `<canvas>` streams & SVG annotations |
| **panels/** | `PatientBrowser`, `SeriesList`, `SegmentationPanel`, `MeasurementPanel`, `OverlayControlPanel`, `FlowToolPanel`, `ReportPanel` | Interactive study, segmentation, ROI, 4D Flow, and report controls |
| **dialogs/** | `PacsConfigDialog`, `SettingsDialog` | PACS profile configuration & client settings |

**State Management & API Layer (`client/src/`)**:
- **Zustand Stores (`stores/`)**: `authStore`, `flowStore`, `measurementStore`, `pacsStore`, `segmentationStore`, `sessionStore`, `studyStore`, `uiStore`, `viewportStore`
- **Network Transport (`api/`)**: `httpClient` (httpOnly cookie + `X-CSRF-Token` REST client), `endpoints`, `wsManager` (binary WebSocket v2 parser & auto-reconnect)
- **Server Routes (`server/src/api/`)**: `api_server` + 11 domain route modules (`auth`, `cardiac`, `export`, `flow`, `health`, `measurement`, `pacs`, `render`, `segmentation`, `session`, `study`) supported by `auth_service`, `store_service`, and `config_service`.

<picture>
  <source media="(prefers-color-scheme: dark)" srcset="assets/diagrams/react-client-hierarchy-dark.svg">
  <img src="assets/diagrams/react-client-hierarchy.svg" alt="SDS-MOD-006 React Web Client Component Hierarchy">
</picture>

---

### SDS-MOD-007: Flow Analysis Module

**Traces to**: SRS-FR-043 ~ SRS-FR-048

**Purpose**: Provide 4D Flow MRI DICOM parsing, velocity field assembly, phase correction, flow visualization, hemodynamic quantification, and temporal navigation

**Components**:

> **Implementation Note**: This module is implemented as a service library (`flow_service`) with dependencies on `dicom_viewer_core` (for DICOM loading), `preprocessing_service`, and `render_service` (for VTK integration). All components were implemented in Phase 4 (Flow Analysis).

| Component | Description | Traces to | Status |
|-----------|-------------|-----------|--------|
| FlowDicomParser | Vendor-specific 4D Flow DICOM parsing (Siemens, Philips, GE) | SRS-FR-043 | ✅ Implemented |
| VelocityFieldAssembler | Vector field construction from velocity-encoded components with VENC scaling | SRS-FR-044 | ✅ Implemented |
| PhaseCorrector | Velocity aliasing unwrap, eddy current correction, Maxwell term correction | SRS-FR-045 | ✅ Implemented |
| FlowVisualizer | Streamline, pathline, and vector glyph rendering via VTK | SRS-FR-046 | ✅ Implemented |
| FlowQuantifier | Flow rate, time-velocity curves, pressure gradient calculations | SRS-FR-047 | ✅ Implemented |
| VesselAnalyzer | WSS, OSI, TKE, vorticity, and helicity analysis | SRS-FR-047 | ✅ Implemented |
| TemporalNavigator | Cardiac phase navigation, cine playback, sliding window cache | SRS-FR-048 | ✅ Implemented |

**Class Diagram**:

<picture>
  <source media="(prefers-color-scheme: dark)" srcset="assets/diagrams/sds-mod-007-flow-analysis-dark.svg">
  <img src="assets/diagrams/sds-mod-007-flow-analysis.svg" alt="SDS-MOD-007 Flow Analysis Module Class Diagram">
</picture>

**Key Design Decisions**:

| Decision | Choice | Rationale |
|----------|--------|-----------|
| ITK Vector Type | `itk::VectorImage<float, 3>` | Interleaved storage, memory-efficient for 3-component velocity |
| Vendor Abstraction | Strategy Pattern (IVendorFlowParser) | Extensible for new vendors without modifying parser core |
| Memory Management | Sliding Window Cache (±2 phases) | Balances memory usage (~250 MB) with navigation responsiveness |
| VTK Integration | Direct pipeline (StreamTracer→TubeFilter→Mapper) | Standard VTK pipeline for maintainability and performance |
| Phase Correction Order | Aliasing → Eddy Current → Maxwell | Each stage depends on the previous correction being applied |

---

### SDS-MOD-008: Enhanced DICOM Module

**Traces to**: SRS-FR-049

**Purpose**: Parse Enhanced (multi-frame) DICOM IODs and extract frames with per-frame metadata, enabling compatibility with modern CT/MR scanners.

**Components**:

| Component | Description | Traces to | Status |
|-----------|-------------|-----------|--------|
| EnhancedDicomParser | Detect and parse Enhanced CT/MR IODs | SRS-FR-049 | ✅ Implemented |
| FrameExtractor | Extract individual frames from multi-frame pixel data | SRS-FR-049 | ✅ Implemented |
| FunctionalGroupParser | Parse Shared/PerFrame FunctionalGroupsSequence | SRS-FR-049 | ✅ Implemented |
| DimensionIndexSorter | Sort frames by DimensionIndexSequence | SRS-FR-049 | ✅ Implemented |
| SeriesClassifier | Classify Enhanced series by type | SRS-FR-049 | ✅ Implemented |

**Class Diagram**:

```
┌─────────────────────────────────────────────────────────────────────────────┐
│                    SDS-MOD-008: Enhanced DICOM Module                         │
├─────────────────────────────────────────────────────────────────────────────┤
│                                                                               │
│   ┌───────────────────────────────────────────────────────────────────┐     │
│   │                    EnhancedDicomParser                              │     │
│   │  • detectEnhancedIOD(sopClassUID) → bool                          │     │
│   │  • parseMultiFrame(path) → Result<EnhancedSeriesInfo>             │     │
│   │  • assembleVolume(frames) → itk::Image<short,3>                   │     │
│   └───────────────────────────┬─────────────────────────────────────┘      │
│                               ↓                                              │
│   ┌──────────────────────────────────────────────────────────────────┐      │
│   │                    FunctionalGroupParser                           │      │
│   │  ┌────────────────────────┐  ┌─────────────────────────────────┐│      │
│   │  │ SharedFunctionalGroup  │  │ PerFrameFunctionalGroup         ││      │
│   │  │ (5200,9229)            │  │ (5200,9230)                     ││      │
│   │  │ • PixelValueTransform  │  │ • PlanePositionSequence         ││      │
│   │  │ • FrameContentSequence │  │ • PlaneOrientationSequence      ││      │
│   │  │ • PixelMeasures        │  │ • FrameContentSequence          ││      │
│   │  └────────────────────────┘  └─────────────────────────────────┘│      │
│   └──────────────────────────────────────────────────────────────────┘      │
│                               ↓                                              │
│   ┌──────────────────────────────────────────────────────────────────┐      │
│   │                    DimensionIndexSorter                            │      │
│   │  • parseDimensionIndex(0020,9222) → DimensionOrganization        │      │
│   │  • sortFrames(frames, dimIndex) → vector<FrameInfo>              │      │
│   │  • groupByDimension(frames, dimId) → map<int, vector<FrameInfo>> │      │
│   └──────────────────────────────────────────────────────────────────┘      │
│                                                                               │
└─────────────────────────────────────────────────────────────────────────────┘
```

**Key Data Structures**:

```cpp
struct EnhancedFrameInfo {
    int frameIndex;
    std::array<double, 3> imagePosition;
    std::array<double, 6> imageOrientation;
    double sliceThickness;
    double rescaleSlope;
    double rescaleIntercept;
    std::optional<double> triggerTime;
    std::optional<int> temporalPositionIndex;
    std::map<uint32_t, int> dimensionIndices;  // dimension pointer → index value
};

struct EnhancedSeriesInfo {
    std::string sopClassUID;
    int numberOfFrames;
    int rows, columns;
    int bitsAllocated, bitsStored;
    std::vector<EnhancedFrameInfo> frames;
    // Shared metadata (common to all frames)
    double pixelSpacingX, pixelSpacingY;
};
```

**Key Design Decisions**:

| Decision | Choice | Rationale |
|----------|--------|-----------|
| IOD Detection | SOP Class UID lookup | Deterministic, no ambiguity |
| Frame Memory | On-demand extraction | Large multi-frame files may exceed memory if all loaded at once |
| Classic Fallback | Auto-routing by SOP Class | Seamless backward compatibility with existing loader |
| Pixel Data | Offset table + frame-by-frame | Required for encapsulated transfer syntaxes |

---

### SDS-MOD-009: Cardiac CT Analysis Module

**Traces to**: SRS-FR-050 ~ SRS-FR-053

**Purpose**: Provide ECG-gated cardiac CT phase separation, coronary CTA analysis, calcium scoring, and cine MRI temporal display.

**Components**:

| Component | Description | Traces to | Status |
|-----------|-------------|-----------|--------|
| CardiacPhaseDetector | Detect and separate ECG-gated cardiac phases | SRS-FR-050 | ✅ Implemented |
| CoronaryCenterlineExtractor | Extract coronary artery centerlines (Frangi vesselness + minimal path) | SRS-FR-051 | ✅ Implemented |
| CurvedPlanarReformatter | Generate CPR views along extracted centerlines | SRS-FR-051 | ✅ Implemented |
| CalciumScorer | Compute Agatston, volume, and mass calcium scores | SRS-FR-052 | ✅ Implemented |
| CineOrganizer | Detect and organize multi-phase cine MRI series | SRS-FR-053 | ✅ Implemented |

**Class Diagram**:

```
┌─────────────────────────────────────────────────────────────────────────────┐
│                SDS-MOD-009: Cardiac CT Analysis Module                        │
├─────────────────────────────────────────────────────────────────────────────┤
│                                                                               │
│   ┌────────────────────────┐   ┌────────────────────────────────────────┐  │
│   │ CardiacPhaseDetector   │   │ CoronaryCenterlineExtractor            │  │
│   │                        │   │                                        │  │
│   │ • detectECGGating()    │   │ • computeVesselness(image)             │  │
│   │ • separatePhases()     │   │ • extractCenterline(seed, vesselness)  │  │
│   │ • selectBestPhase()    │   │ • smoothCenterline(path)               │  │
│   │ • getPhaseInfo()       │   │ • measureStenosis(centerline, image)   │  │
│   └───────────┬────────────┘   └──────────────────┬─────────────────────┘  │
│               ↓                                    ↓                        │
│   ┌────────────────────────┐   ┌────────────────────────────────────────┐  │
│   │ CalciumScorer          │   │ CurvedPlanarReformatter                │  │
│   │                        │   │                                        │  │
│   │ • computeAgatston()    │   │ • generateStraightenedCPR()            │  │
│   │ • computeVolumeScore() │   │ • generateCrossSectionalCPR()          │  │
│   │ • classifyRisk()       │   │ • computeStretchedCPR()                │  │
│   │ • assignToArteries()   │   │                                        │  │
│   └────────────────────────┘   └────────────────────────────────────────┘  │
│                                                                               │
│   ┌──────────────────────────────────────────────────────────────────────┐  │
│   │                       CineOrganizer                                    │  │
│   │  • detectCineSeries(dicomFiles) → CineSeriesInfo                      │  │
│   │  • organizePhases(series) → vector<PhaseVolume>                       │  │
│   │  • detectOrientation(series) → "SA"|"2CH"|"3CH"|"4CH"                │  │
│   │  NOTE: Uses TemporalNavigator from SDS-MOD-007 for playback          │  │
│   └──────────────────────────────────────────────────────────────────────┘  │
│                                                                               │
└─────────────────────────────────────────────────────────────────────────────┘
```

**Key Data Structures**:

```cpp
struct CardiacPhaseInfo {
    int phaseIndex;
    double triggerTime;        // ms from R-wave
    double nominalPercentage;  // % of R-R interval
    std::string phaseLabel;    // "75% diastole", "40% systole"
};

struct CalciumScoreResult {
    double totalAgatston;
    double volumeScore;        // mm³
    double massScore;          // mg
    std::map<std::string, double> perArteryScores;  // "LAD" → score
    std::string riskCategory;  // "None", "Minimal", "Mild", "Moderate", "Severe"
};

struct CenterlinePoint {
    std::array<double, 3> position;
    double radius;             // estimated vessel radius
    std::array<double, 3> tangent;
};

struct CineSeriesInfo {
    int phaseCount;
    int sliceCount;
    double temporalResolution;
    std::string orientation;   // "SA", "2CH", "3CH", "4CH"
    std::vector<double> triggerTimes;
};
```

**Key Design Decisions**:

| Decision | Choice | Rationale |
|----------|--------|-----------|
| Vesselness Filter | Frangi (Hessian-based) | Well-validated for coronary artery detection in literature |
| Centerline Tracking | Minimal path (fast marching) | Robust to noise, produces globally optimal path |
| Phase Separation | Trigger Time grouping | Standard ECG-gated CT acquisition metadata |
| TemporalNavigator Reuse | Composition (not inheritance) | Cardiac CT phases share same navigation pattern as 4D Flow |
| Calcium Threshold | Fixed 130 HU (Agatston standard) | Clinical standard, non-configurable for reproducibility |

---

### SDS-MOD-010: Export Service Module

**Traces to**: SRS-FR-054

**Purpose**: Provide multi-format data export including medical reports, 3D meshes, measurement data, DICOM Structured Reports, CFD interoperability, research data formats, and video generation.

**Components**:

| Component | Description | Traces to | Status |
|-----------|-------------|-----------|--------|
| ReportGenerator | PDF/HTML medical imaging reports with customizable templates | SRS-FR-054.8 | ✅ Implemented |
| DataExporter | NRRD/DICOM volumetric data export with metadata preservation | SRS-FR-054.1 | ✅ Implemented |
| MeasurementSerializer | JSON/CSV measurement serialization with schema validation | SRS-FR-054.3 | ✅ Implemented |
| MeshExporter | STL (binary/ASCII), OBJ (with materials), PLY mesh export | SRS-FR-054.2 | ✅ Implemented |
| DicomSRWriter | DICOM Structured Report generation (SR IOD compliant) | SRS-FR-054.4 | ✅ Implemented |
| EnsightExporter | CFD Ensight Gold format export for external analysis tools | SRS-FR-054.5 | ✅ Implemented |
| MatlabExporter | MATLAB .mat v5 format export for research data | SRS-FR-054.6 | ✅ Implemented |
| VideoExporter | AVI/MP4/MOV video generation from temporal sequences | SRS-FR-054.7 | ✅ Implemented |

**Class Diagram**:

```
┌─────────────────────────────────────────────────────────────────────────────┐
│                   SDS-MOD-010: Export Service Module                         │
├─────────────────────────────────────────────────────────────────────────────┤
│                                                                               │
│   ┌──────────────────────────┐   ┌──────────────────────────────────────┐  │
│   │ ReportGenerator          │   │ DataExporter                         │  │
│   │                          │   │                                      │  │
│   │ • generatePDF(data)      │   │ • exportNRRD(image, path)            │  │
│   │ • generateHTML(data)     │   │ • exportDICOM(image, metadata, path) │  │
│   │ • loadTemplate(name)     │   │ • exportWithMetadata(image, meta)    │  │
│   │ • embedImages(images)    │   │                                      │  │
│   └──────────────────────────┘   └──────────────────────────────────────┘  │
│                                                                               │
│   ┌──────────────────────────┐   ┌──────────────────────────────────────┐  │
│   │ MeasurementSerializer    │   │ MeshExporter                         │  │
│   │                          │   │                                      │  │
│   │ • toJSON(measurements)   │   │ • exportSTL(mesh, path, binary)      │  │
│   │ • toCSV(measurements)    │   │ • exportOBJ(mesh, materials, path)   │  │
│   │ • fromJSON(json)         │   │ • exportPLY(mesh, path)              │  │
│   │ • validateSchema(json)   │   │ • setCoordinateTransform(matrix)     │  │
│   └──────────────────────────┘   └──────────────────────────────────────┘  │
│                                                                               │
│   ┌──────────────────────────┐   ┌──────────────────────────────────────┐  │
│   │ DicomSRWriter            │   │ EnsightExporter                      │  │
│   │                          │   │                                      │  │
│   │ • createSR(measurements) │   │ • exportCase(velocity, mesh, path)   │  │
│   │ • addCodedTerm(code)     │   │ • writeGeometry(mesh)                │  │
│   │ • addMeasurement(data)   │   │ • writeVariable(field, name)         │  │
│   │ • writeDICOM(path)       │   │ • writeTimesteps(times)              │  │
│   └──────────────────────────┘   └──────────────────────────────────────┘  │
│                                                                               │
│   ┌──────────────────────────┐   ┌──────────────────────────────────────┐  │
│   │ MatlabExporter           │   │ VideoExporter                        │  │
│   │                          │   │                                      │  │
│   │ • exportMat(data, path)  │   │ • setFormat(AVI/MP4/MOV)             │  │
│   │ • addMatrix(name, data)  │   │ • setFPS(fps)                        │  │
│   │ • addStruct(name, fields)│   │ • setCodec(codec)                    │  │
│   │ • addCellArray(name, arr)│   │ • addFrame(image)                    │  │
│   └──────────────────────────┘   │ • addOverlay(overlay)                │  │
│                                   │ • finalize(path)                     │  │
│                                   └──────────────────────────────────────┘  │
│                                                                               │
└─────────────────────────────────────────────────────────────────────────────┘
```

**Key Data Structures**:

```cpp
struct ExportConfig {
    std::string outputPath;
    std::string format;        // "nrrd", "dicom", "stl", "obj", "ply", "json", "csv"
    bool preserveMetadata;
    std::optional<std::array<std::array<double, 4>, 4>> coordinateTransform;
};

struct ReportConfig {
    std::string templateName;  // "standard", "cardiac", "flow"
    std::string outputFormat;  // "pdf", "html"
    bool embedImages;
    std::vector<std::string> sections;  // sections to include
};

struct VideoConfig {
    std::string format;        // "avi", "mp4", "mov"
    int fps;                   // 1-60
    std::string codec;         // "h264", "mjpeg", "raw"
    int width, height;
    bool includeOverlays;
};
```

**Key Design Decisions**:

| Decision | Choice | Rationale |
|----------|--------|-----------|
| Export Architecture | Strategy pattern per format | Each format has unique requirements; isolates format-specific logic |
| DICOM SR | IOD-compliant generation | Ensures interoperability with clinical systems |
| STL Binary/ASCII | User-selectable mode | Binary for efficiency, ASCII for debugging and compatibility |
| Video Encoding | FFmpeg-based pipeline | Industry standard, wide codec support, cross-platform |
| MATLAB Format | .mat v5 specification | Broad MATLAB/Octave compatibility |

---

## 4. Data Design

### SDS-DATA-001: Image Data Structures

**Traces to**: SRS-DR-001 ~ SRS-DR-005

```cpp
// Core Image Types (include/core/image_converter.hpp)
namespace dicom_viewer {

// ITK Image Types
using PixelType = int16_t;          // CT: signed short (-32768 ~ 32767)
using MaskPixelType = uint8_t;      // Segmentation mask
using FloatPixelType = float;       // Processing

constexpr unsigned int Dimension = 3;

using ImageType = itk::Image<PixelType, Dimension>;
using MaskImageType = itk::Image<MaskPixelType, Dimension>;
using FloatImageType = itk::Image<FloatPixelType, Dimension>;
using RGBImageType = itk::Image<itk::RGBPixel<uint8_t>, Dimension>;

// Smart Pointer Types
using ImagePointer = ImageType::Pointer;
using MaskPointer = MaskImageType::Pointer;
using FloatImagePointer = FloatImageType::Pointer;

// VTK Types
using VTKImagePointer = vtkSmartPointer<vtkImageData>;
using VTKPolyDataPointer = vtkSmartPointer<vtkPolyData>;

} // namespace dicom_viewer
```

---

### SDS-DATA-002: Metadata Structures

**Traces to**: SRS-DR-006 ~ SRS-DR-010

```cpp
// Metadata Structures (include/core/dicom_loader.hpp)
namespace dicom_viewer {

struct PatientInfo {
    std::string patientId;          // (0010,0020)
    std::string patientName;        // (0010,0010)
    std::string birthDate;          // (0010,0030)
    std::string sex;                // (0010,0040)
};

struct StudyInfo {
    std::string studyInstanceUid;   // (0020,000D)
    std::string studyDate;          // (0008,0020)
    std::string studyTime;          // (0008,0030)
    std::string studyDescription;   // (0008,1030)
    std::string accessionNumber;    // (0008,0050)
    std::string referringPhysician; // (0008,0090)
};

struct SeriesInfo {
    std::string seriesInstanceUid;  // (0020,000E)
    std::string modality;           // (0008,0060)
    std::string seriesDescription;  // (0008,103E)
    int seriesNumber;               // (0020,0011)
    int numberOfImages;
    std::array<double, 3> imagePosition;    // (0020,0032)
    std::array<double, 6> imageOrientation; // (0020,0037)
};

struct ImageInfo {
    std::string sopInstanceUid;     // (0008,0018)
    int instanceNumber;             // (0020,0013)
    uint16_t rows;                  // (0028,0010)
    uint16_t columns;               // (0028,0011)
    uint16_t bitsAllocated;         // (0028,0100)
    uint16_t bitsStored;            // (0028,0101)
    uint16_t pixelRepresentation;   // (0028,0103)
    std::array<double, 2> pixelSpacing;  // (0028,0030)
    double sliceThickness;          // (0018,0050)
    double sliceLocation;           // (0020,1041)
    double rescaleSlope;            // (0028,1053)
    double rescaleIntercept;        // (0028,1052)
    double windowCenter;            // (0028,1050)
    double windowWidth;             // (0028,1051)
};

} // namespace dicom_viewer
```

---

### SDS-DATA-003: Segmentation Data Structures

**Traces to**: SRS-DR-011 ~ SRS-DR-015

```cpp
// Segmentation Structures (include/services/segmentation/segmentation_label.hpp)
namespace dicom_viewer {

// Label Information
struct LabelInfo {
    uint8_t labelValue;
    std::string name;
    LabelColor color;  // normalized RGBA [0.0, 1.0]
    bool visible;
    double opacity;
};

// Segmentation Parameters
struct ThresholdParams {
    double lowerThreshold;
    double upperThreshold;
};

struct RegionGrowParams {
    std::array<int, 3> seedIndex;
    double lowerThreshold;
    double upperThreshold;
    int replaceValue;
};

struct ConfidenceConnectedParams {
    std::array<int, 3> seedIndex;
    double multiplier;          // Standard deviation multiplier
    int numberOfIterations;
    int initialNeighborhoodRadius;
};

struct LevelSetParams {
    double propagationScaling;
    double curvatureScaling;
    double advectionScaling;
    int numberOfIterations;
    double maxRMSError;
};

struct MorphologyParams {
    enum class Operation { Dilate, Erode, Open, Close, FillHoles };
    Operation operation;
    int radius;
};

// Manual Segmentation Tools (SRS-FR-023)
enum class SegmentationTool {
    None, Brush, Eraser, Fill, Freehand, Polygon, SmartScissors
};
enum class BrushShape { Circle, Square };

struct BrushParameters {
    int size = 5;                // 1-50 pixels
    BrushShape shape = BrushShape::Circle;
};

struct FillParameters {
    bool use8Connectivity = false;
    double tolerance = 0.0;
};

struct SmartScissorsParameters {
    double gradientWeight = 0.43;      // Weight for gradient magnitude
    double directionWeight = 0.43;     // Weight for gradient direction
    double laplacianWeight = 0.14;     // Weight for Laplacian zero-crossing
    double gaussianSigma = 1.5;        // Smoothing sigma (1.0-5.0)
    bool enableSmoothing = true;
    double closeThreshold = 10.0;      // Auto-close distance
    bool fillInterior = true;
};

// Segmentation Result
struct SegmentationResult {
    MaskPointer mask;
    std::vector<LabelInfo> labels;
    std::string algorithmUsed;
    std::chrono::milliseconds processingTime;
};

} // namespace dicom_viewer
```

---

### SDS-DATA-004: Measurement Data Structures

**Traces to**: SRS-DR-016 ~ SRS-DR-020

```cpp
// Measurement Structures (include/services/measurement/measurement_types.hpp)
namespace dicom_viewer {

// Point Types
using Point2D = std::array<double, 2>;
using Point3D = std::array<double, 3>;

// ROI Types
enum class ROIType { Ellipse, Rectangle, Polygon, Freehand };

struct ROI {
    int id;
    std::string name;
    ROIType type;
    std::vector<Point2D> points;    // Polygon/Freehand
    Point2D center;                 // Ellipse/Rectangle
    Point2D axes;                   // Ellipse (semi-axes) / Rectangle (half-size)
    int sliceIndex;
    LabelColor color;  // normalized RGBA [0.0, 1.0]
    bool visible;
};

// Measurement Types
enum class MeasurementType { Distance, Angle, CobbAngle, Area, Volume };

struct MeasurementResult {
    int id;
    MeasurementType type;
    double value;
    std::string unit;               // mm, mm², cm³, degrees
    std::vector<Point3D> points;    // Points used for measurement
    int sliceIndex;                 // For 2D measurements
    LabelColor color;  // normalized RGBA [0.0, 1.0]
    bool visible;
};

// Statistics
struct Statistics {
    double mean;
    double stdDev;
    double min;
    double max;
    double median;
    int64_t voxelCount;
    double volumeMm3;
    double volumeCm3;
    std::vector<std::pair<double, int64_t>> histogram; // (bin_center, count)
};

// Analysis Report
struct AnalysisReport {
    PatientInfo patient;
    StudyInfo study;
    SeriesInfo series;
    std::vector<SegmentationResult> segmentations;
    std::vector<MeasurementResult> measurements;
    std::vector<Statistics> statistics;
    std::vector<std::string> screenshotPaths;
    std::chrono::system_clock::time_point timestamp;
};

} // namespace dicom_viewer
```

---

### SDS-DATA-005: Transfer Function Data Structures

**Traces to**: SRS-DR-021 ~ SRS-DR-025

{% raw %}
```cpp
// Transfer Function Structures (include/services/transfer_function_manager.hpp)
namespace dicom_viewer {

struct ColorPoint {
    double value;
    double r, g, b;
};

struct OpacityPoint {
    double value;
    double opacity;
};

struct TransferFunctionPreset {
    std::string name;
    std::string category;           // CT, MRI, Custom
    double windowWidth;
    double windowCenter;
    std::vector<ColorPoint> colorPoints;
    std::vector<OpacityPoint> opacityPoints;
    std::vector<OpacityPoint> gradientOpacityPoints;
    bool enableShading;
    double ambient;
    double diffuse;
    double specular;
    double specularPower;
};

// Built-in Presets
const std::vector<TransferFunctionPreset> CT_PRESETS = {
    {"CT Bone", "CT", 2000, 400,
     {{-1000, 0, 0, 0}, {200, 0.8, 0.6, 0.4}, {400, 1, 1, 0.9}, {2000, 1, 1, 1}},
     {{-1000, 0}, {150, 0}, {200, 0.2}, {400, 0.8}, {2000, 1}},
     {}, true, 0.2, 0.8, 0.2, 10},

    {"CT Soft Tissue", "CT", 400, 40,
     {{-160, 0, 0, 0}, {-50, 0.6, 0.3, 0.2}, {40, 0.9, 0.7, 0.5}, {150, 1, 0.9, 0.8}},
     {{-160, 0}, {-50, 0.1}, {40, 0.6}, {150, 0.8}},
     {}, true, 0.3, 0.7, 0.2, 10},

    {"CT Lung", "CT", 1500, -600,
     {{-1000, 0, 0, 0}, {-950, 0.2, 0.2, 0.3}, {-600, 0.5, 0.5, 0.5}, {-400, 0.8, 0.8, 0.8}},
     {{-1000, 0}, {-950, 0.1}, {-600, 0.4}, {-400, 0.6}},
     {}, true, 0.3, 0.6, 0.1, 5},

    {"CT Angio", "CT", 400, 200,
     {{100, 0.8, 0.1, 0.1}, {200, 1, 0.2, 0.2}, {400, 1, 0.5, 0.5}},
     {{100, 0}, {150, 0.3}, {200, 0.7}, {400, 0.9}},
     {}, true, 0.2, 0.8, 0.3, 15}
};

} // namespace dicom_viewer
```
{% endraw %}

---

### SDS-DATA-006: Flow Data Structures

**Traces to**: SRS-FR-043 ~ SRS-FR-048

```cpp
namespace dicom_viewer {

// --- Vendor identification ---

enum class FlowVendorType {
    Unknown,
    Siemens,    // Enhanced MR IOD, (0051,1014)
    Philips,    // Classic MR, (2005,1071) scale slope
    GE          // Classic MR, (0019,10cc)
};

// --- Velocity component classification ---

enum class VelocityComponent {
    Magnitude,  // Magnitude image (no velocity encoding)
    Vx,         // Velocity encoding in X (R/L)
    Vy,         // Velocity encoding in Y (A/P)
    Vz          // Velocity encoding in Z (S/I)
};

// --- Flow DICOM parsing result ---

struct FlowSeriesInfo {
    FlowVendorType vendor;
    int phaseCount;                     // Number of cardiac phases
    float temporalResolution;           // ms between phases
    std::array<float, 3> venc;          // VENC per axis (cm/s)
    bool isSignedPhase;                 // Signed vs unsigned encoding

    // Frame sorting matrix: [phaseIndex][component] → DICOM file path
    std::vector<std::map<VelocityComponent, std::vector<std::string>>> frameMatrix;

    // Metadata
    std::string patientId;
    std::string studyDate;
    std::string seriesDescription;
};

// --- Assembled velocity phase ---

struct VelocityPhase {
    using VectorImageType = itk::VectorImage<float, 3>;     // 3-component (Vx, Vy, Vz)
    using ScalarImageType = itk::Image<float, 3>;

    VectorImageType::Pointer velocityField;    // Corrected velocity (cm/s)
    ScalarImageType::Pointer magnitudeImage;   // Magnitude for masking
    int phaseIndex;                            // Cardiac phase index [0, N-1]
    float triggerTime;                         // ms from R-wave
};

// --- Phase correction configuration ---

struct PhaseCorrectionConfig {
    bool enableAliasingUnwrap = true;
    float unwrapThreshold = 0.8f;       // × VENC

    bool enableEddyCurrentCorrection = true;
    int eddyPolynomialOrder = 2;        // 2nd-order default

    bool enableMaxwellCorrection = false; // Only when gradient info available
};

// --- Flow visualization ---

enum class FlowVisualizationType {
    Streamlines,
    Pathlines,
    VectorGlyphs
};

enum class ColorMappingMode {
    VelocityMagnitude,    // [0, VENC], Rainbow/Jet
    VelocityComponent,    // [-VENC, VENC], Diverging (blue-white-red)
    FlowDirection,        // RGB encoding
    TriggerTime           // [0, RR_interval], Sequential (viridis)
};

struct FlowVisualizationParams {
    FlowVisualizationType type = FlowVisualizationType::Streamlines;
    ColorMappingMode colorMode = ColorMappingMode::VelocityMagnitude;

    // Streamline parameters
    float maxPropagation = 200.0f;      // mm
    float terminalSpeed = 0.1f;         // cm/s
    float tubeRadius = 0.5f;            // mm
    int tubeSides = 8;

    // Glyph parameters
    int skipFactor = 4;                 // Subsample grid for glyphs

    // Seed geometry
    // Defined by: center point + normal (plane), or 3 points, or volume bounds
};

// --- Flow quantification results ---

struct FlowMeasurement {
    float flowRate;                     // mL/s (instantaneous)
    float meanVelocity;                 // cm/s (through-plane mean)
    float maxVelocity;                  // cm/s (through-plane max)
    float area;                         // cm² (vessel cross-section area)
    int phaseIndex;
    float triggerTime;                  // ms
};

struct TimeVelocityCurve {
    std::vector<FlowMeasurement> measurements;  // One per cardiac phase
    float strokeVolume;                 // mL (integral of positive flow)
    float regurgitantVolume;            // mL (integral of negative flow)
    float regurgitantFraction;          // % (regurgitant / stroke × 100)
    float peakVelocity;                 // cm/s
    float meanFlowRate;                 // mL/s
};

// --- Hemodynamic analysis results ---

struct WSSResult {
    using ImageType = itk::Image<float, 3>;
    ImageType::Pointer tawssMap;        // Time-Averaged WSS (Pa)
    ImageType::Pointer osiMap;          // Oscillatory Shear Index [0, 0.5]
    float meanTAWSS;                    // Pa (spatial average)
    float maxTAWSS;                     // Pa
    float meanOSI;
};

struct HemodynamicResults {
    float tke;                          // J/m³ (spatially averaged TKE)
    float pressureGradient;             // mmHg (simplified Bernoulli: 4×V²max)

    using VectorImageType = itk::VectorImage<float, 3>;
    VectorImageType::Pointer vorticityField;     // 1/s
    VectorImageType::Pointer helicityField;      // m/s²
};

// --- Temporal navigation ---

struct PlaybackState {
    int currentPhase = 0;
    int totalPhases = 0;
    bool isPlaying = false;
    float frameRate = 15.0f;            // fps
    float speedMultiplier = 1.0f;       // 0.5x, 1x, 2x, 4x
};

struct CacheStatus {
    std::set<int> cachedPhases;         // Phase indices currently in memory
    size_t memoryUsed = 0;              // bytes
    size_t memoryBudget = 0;            // bytes
    int windowCenter = 0;               // Current center of sliding window
    int windowSize = 5;                 // Total phases in window (±2)
};

} // namespace dicom_viewer
```

---

## 5. Interface Design

### SDS-IF-001: Service Facade Interfaces — Future Design Reference

**Traces to**: SRS-IF-001 ~ SRS-IF-010

> **NOT IMPLEMENTED — DESIGN REFERENCE ONLY**
>
> The interface classes below (`IImageService`, `IRenderService`, `IMeasurementService`,
> `INetworkService`) are **not implemented** in the current codebase. They represent the
> original facade pattern design and are retained as a reference for potential future
> refactoring toward dependency injection.
>
> **Current Architecture**: The codebase uses **direct component access** — UI and service
> code instantiate individual component classes directly without a facade layer.
> See `include/services/` for actual component headers.

**Design Interface → Actual Component Mapping**:

| Design Interface | Actual Components (Direct Access) |
|-----------------|-----------------------------------|
| `IImageService` | `DicomLoader`, `SeriesBuilder`, `GaussianSmoother`, `AnisotropicDiffusionFilter`, `N4BiasCorrector`, `IsotropicResampler`, `ThresholdSegmenter`, `RegionGrowingSegmenter`, `LevelSetSegmenter`, `WatershedSegmenter`, `MorphologicalProcessor` |
| `IRenderService` | `VolumeRenderer`, `SurfaceRenderer`, `MPRRenderer`, `ObliqueResliceRenderer`, `TransferFunctionManager` |
| `IMeasurementService` | `LinearMeasurementTool`, `AreaMeasurementTool`, `VolumeCalculator`, `ROIStatistics`, `ShapeAnalyzer`, `ReportGenerator` |
| `INetworkService` | `DicomEchoScu`, `DicomFindScu`, `DicomMoveScu`, `DicomStoreScp`, `PacsConfigManager` |

<details>
<summary><strong>Future Design Reference — Interface Definitions (click to expand)</strong></summary>

```cpp
// Service Interfaces — FUTURE DESIGN REFERENCE (not implemented)
// The current codebase does NOT use these interfaces.
// See the mapping table above for actual component classes.
namespace dicom_viewer {

// Image Service Interface
class IImageService {
public:
    virtual ~IImageService() = default;

    // Loading
    virtual Result<ImageData> loadSeries(const std::filesystem::path& directory) = 0;
    virtual Result<ImageData> loadFile(const std::filesystem::path& file) = 0;

    // Preprocessing
    virtual ImagePointer applyGaussianSmoothing(ImagePointer input, double sigma) = 0;
    virtual ImagePointer applyAnisotropicDiffusion(ImagePointer input,
        int iterations, double conductance) = 0;
    virtual ImagePointer applyN4BiasCorrection(ImagePointer input, MaskPointer mask) = 0;
    virtual ImagePointer resampleIsotropic(ImagePointer input, double spacing) = 0;

    // Segmentation
    virtual MaskPointer segmentThreshold(ImagePointer input,
        const ThresholdParams& params) = 0;
    virtual MaskPointer segmentOtsu(ImagePointer input, int numThresholds) = 0;
    virtual MaskPointer segmentRegionGrow(ImagePointer input,
        const RegionGrowParams& params) = 0;
    virtual MaskPointer segmentConfidenceConnected(ImagePointer input,
        const ConfidenceConnectedParams& params) = 0;
    virtual MaskPointer segmentLevelSet(ImagePointer input,
        MaskPointer initialMask, const LevelSetParams& params) = 0;

    // Morphology
    virtual MaskPointer applyMorphology(MaskPointer input,
        const MorphologyParams& params) = 0;
    virtual MaskPointer fillHoles(MaskPointer input) = 0;
    virtual MaskPointer removeSmallIslands(MaskPointer input, int minSize) = 0;
    virtual MaskPointer keepLargestComponent(MaskPointer input) = 0;
};

// Render Service Interface
class IRenderService {
public:
    virtual ~IRenderService() = default;

    virtual void setImageData(VTKImagePointer data) = 0;
    virtual void setMaskData(VTKImagePointer mask) = 0;
    virtual void setRenderWindow(vtkRenderWindow* window) = 0;

    // Volume Rendering
    virtual void renderVolume() = 0;
    virtual void setVolumePreset(const TransferFunctionPreset& preset) = 0;
    virtual void setClippingBox(const std::array<double, 6>& bounds) = 0;
    virtual void enableMIP(bool enable) = 0;

    // Surface Rendering
    virtual void renderSurface(double threshold, const std::array<double, 4>& rgbaColor, double opacity) = 0;
    virtual void renderMultiSurface(const std::vector<SurfaceParams>& surfaces) = 0;
    virtual void exportSurface(const std::filesystem::path& path, SurfaceFormat format) = 0;

    // MPR
    virtual void renderMPR(MPROrientation orientation, int slice) = 0;
    virtual void setWindowLevel(double window, double level) = 0;
    virtual void enableCrosshairSync(bool enable) = 0;
    virtual void setThickSlab(SlabMode mode, double thickness) = 0;

    // 2D View
    virtual void render2D(int slice) = 0;
};

// Measurement Service Interface
class IMeasurementService {
public:
    virtual ~IMeasurementService() = default;

    // Linear Measurements
    virtual MeasurementResult measureDistance(const Point3D& p1, const Point3D& p2) = 0;
    virtual MeasurementResult measureAngle(const Point3D& p1, const Point3D& p2,
        const Point3D& p3) = 0;
    virtual MeasurementResult measureCobbAngle(const std::vector<Point3D>& points) = 0;

    // Area Measurements
    // Server and client instantiate concrete services directly; legacy facade sketch omitted.
    virtual ROI createPolygonROI(const std::vector<Point2D>& points, int slice) = 0;
    virtual ROI createFreehandROI(const std::vector<Point2D>& points, int slice) = 0;
    virtual double calculateROIArea(const ROI& roi) = 0;
    virtual double calculateROIPerimeter(const ROI& roi) = 0;

    // Volume Measurements
    virtual double calculateMaskVolume(MaskPointer mask, uint8_t label) = 0;
    virtual double calculateMaskSurfaceArea(MaskPointer mask, uint8_t label) = 0;

    // Statistics
    virtual Statistics calculateStatistics(ImagePointer image, MaskPointer mask,
        uint8_t label) = 0;
    virtual Statistics calculateROIStatistics(ImagePointer image, const ROI& roi) = 0;

    // ROI Management
    virtual int addROI(const ROI& roi) = 0;
    virtual void removeROI(int id) = 0;
    virtual void updateROI(int id, const ROI& roi) = 0;
    virtual std::vector<ROI> getAllROIs() = 0;
    virtual void saveROIs(const std::filesystem::path& path) = 0;
    virtual void loadROIs(const std::filesystem::path& path) = 0;

    // Report
    virtual AnalysisReport generateReport() = 0;
    virtual void exportReportPDF(const std::filesystem::path& path) = 0;
    virtual void exportReportCSV(const std::filesystem::path& path) = 0;
};

// Network Service Interface
class INetworkService {
public:
    virtual ~INetworkService() = default;

    virtual bool verifyConnection(const PACSServerConfig& server) = 0;
    virtual std::vector<PatientInfo> queryPatients(const PACSServerConfig& server,
        const QueryCriteria& criteria) = 0;
    virtual std::vector<StudyInfo> queryStudies(const PACSServerConfig& server,
        const std::string& patientId) = 0;
    virtual std::vector<SeriesInfo> querySeries(const PACSServerConfig& server,
        const std::string& studyUid) = 0;
    virtual bool retrieveStudy(const PACSServerConfig& server,
        const std::string& studyUid, const std::filesystem::path& destDir) = 0;
    virtual bool startStorageSCP(uint16_t port,
        const std::filesystem::path& storageDir) = 0;
    virtual void stopStorageSCP() = 0;

    // Configuration
    virtual std::vector<PACSServerConfig> getServerList() = 0;
    virtual void addServer(const PACSServerConfig& config) = 0;
    virtual void removeServer(const std::string& name) = 0;
};

} // namespace dicom_viewer
```

</details>

---

### SDS-IF-002: Server REST API & Binary WebSocket v2 Interfaces

**Traces to**: SRS-IF-004, SRS-FR-039, SRS-FR-040

**Architecture**: `ApiServer` (`server/src/api/api_server.hpp`) exposes versioned JSON endpoints under `/api/v1/*` protected by `JwtMiddleware`, `RbacChecker`, and CSRF headers (`X-CSRF-Token`), while `WebSocketFrameStreamer` (`include/services/render/websocket_frame_streamer.hpp`) streams offscreen rendered frames over binary WebSocket connections.

#### Server REST Endpoints (`server/src/api/*_routes.cpp`)

| Prefix | Module | Key Operations |
|--------|--------|----------------|
| `/api/v1/health` | `health_routes` | Server readiness, `version` (`0.3.0`), `activeSessions` |
| `/api/v1/auth` | `auth_routes` | Login, LDAP/OIDC token exchange, refresh, logout |
| `/api/v1/sessions` | `session_routes` | Create/configure/destroy stateful `RenderSession` |
| `/api/v1/studies` | `study_routes` | Scan/upload DICOM studies and query series metadata |
| `/api/v1/pacs` | `pacs_routes` | C-ECHO, C-FIND, C-MOVE, SCP status, JSON server profiles |
| `/api/v1/render` | `render_routes` | Volume presets, MPR slice/W-L, oblique planes, surfaces |
| `/api/v1/segmentation` | `segmentation_routes` | Auto/manual segmentation, masks, labels, undo/redo |
| `/api/v1/measurements` | `measurement_routes` | Distance, angle, ROI stats, volume, shape metrics |
| `/api/v1/flow` | `flow_routes` | 4D Flow velocity assembly, VENC unwrap, WSS/OSI/TKE |
| `/api/v1/cardiac` | `cardiac_routes` | Cardiac phase separation, coronary CPR, Agatston scoring |
| `/api/v1/export` | `export_routes` | NRRD, STL/OBJ/PLY, DICOM SR, EnSight, `.mat`, video, PDF/HTML |

#### Binary WebSocket v2 Frame Header (`FRAME_HEADER_SIZE = 16`, `client/src/types/websocket.ts`)

```
Offset  Size  Field         Values / Description
0       1B    version       0x02 (WebSocket Binary Protocol v2)
1       1B    frame_type    0=RGBA, 1=JPEG, 2=PNG (client) / Full=0, Delta=1 (encoder)
2       2B    channel_id    0=Volume3D, 1=AxialMPR, 2=SagittalMPR, 3=CoronalMPR
4       4B    width         Frame width in pixels (uint32)
8       4B    height        Frame height in pixels (uint32)
12      4B    data_length   Encoded payload byte length (uint32)
16+     M B   imageData     Encoded frame or dirty-region bytes
```

#### Client-to-Server Input Events (JSON Text Frame)

```json
{"type":"mousemove","channelId":0,"x":512,"y":384,"button":1,"modifiers":{"ctrl":false,"shift":false,"alt":false,"meta":false}}
```

---

## 6. Sequence Diagrams

### SDS-SEQ-001: DICOM Series Loading Sequence

**Traces to**: SRS-FR-001, SRS-FR-002, SRS-FR-003, SRS-FR-004

<picture>
  <source media="(prefers-color-scheme: dark)" srcset="assets/diagrams/sds-seq-001-dicom-loading-dark.svg">
  <img src="assets/diagrams/sds-seq-001-dicom-loading.svg" alt="SDS-SEQ-001 DICOM Series Loading Sequence">
</picture>

---

### SDS-SEQ-002: Segmentation Workflow Sequence

**Traces to**: SRS-FR-020 ~ SRS-FR-025, SRS-FR-042

<picture>
  <source media="(prefers-color-scheme: dark)" srcset="assets/diagrams/sds-seq-002-segmentation-workflow-dark.svg">
  <img src="assets/diagrams/sds-seq-002-segmentation-workflow.svg" alt="SDS-SEQ-002 Segmentation Workflow Sequence">
</picture>

---

### SDS-SEQ-003: Measurement and Statistics Sequence

**Traces to**: SRS-FR-026 ~ SRS-FR-031

<picture>
  <source media="(prefers-color-scheme: dark)" srcset="assets/diagrams/sds-seq-003-measurement-stats-dark.svg">
  <img src="assets/diagrams/sds-seq-003-measurement-stats.svg" alt="SDS-SEQ-003 Measurement and Statistics Sequence">
</picture>

---

### SDS-SEQ-004: Volume Rendering Sequence

**Traces to**: SRS-FR-005, SRS-FR-006

<picture>
  <source media="(prefers-color-scheme: dark)" srcset="assets/diagrams/sds-seq-004-volume-rendering-dark.svg">
  <img src="assets/diagrams/sds-seq-004-volume-rendering.svg" alt="SDS-SEQ-004 Volume Rendering Sequence">
</picture>

---

### SDS-SEQ-005: 4D Flow DICOM Load and Assembly Sequence

**Traces to**: SRS-FR-043, SRS-FR-044, SRS-FR-045

<picture>
  <source media="(prefers-color-scheme: dark)" srcset="assets/diagrams/sds-seq-005-flow-load-assembly-dark.svg">
  <img src="assets/diagrams/sds-seq-005-flow-load-assembly.svg" alt="SDS-SEQ-005 4D Flow DICOM Load and Assembly Sequence">
</picture>

---

### SDS-SEQ-006: Flow Visualization Pipeline Sequence

**Traces to**: SRS-FR-046, SRS-FR-048

<picture>
  <source media="(prefers-color-scheme: dark)" srcset="assets/diagrams/sds-seq-006-flow-visualization-dark.svg">
  <img src="assets/diagrams/sds-seq-006-flow-visualization.svg" alt="SDS-SEQ-006 Flow Visualization Pipeline Sequence">
</picture>

---

### SDS-SEQ-007: Flow Quantification Sequence

**Traces to**: SRS-FR-047, SRS-FR-048

<picture>
  <source media="(prefers-color-scheme: dark)" srcset="assets/diagrams/sds-seq-007-flow-quantification-dark.svg">
  <img src="assets/diagrams/sds-seq-007-flow-quantification.svg" alt="SDS-SEQ-007 Flow Quantification Sequence">
</picture>

---

## 7. Traceability Matrix

### 7.1 PRD → SRS Traceability

| PRD Requirement | SRS Requirement(s) | Priority |
|-----------------|-------------------|----------|
| FR-001 (DICOM Loading) | SRS-FR-001, SRS-FR-002, SRS-FR-003, SRS-FR-004 | P0 |
| FR-002 (Volume Rendering) | SRS-FR-005, SRS-FR-006, SRS-FR-007 | P0 |
| FR-003 (MPR) | SRS-FR-008, SRS-FR-009, SRS-FR-010, SRS-FR-011 | P0 |
| FR-004 (Surface Rendering) | SRS-FR-012, SRS-FR-013, SRS-FR-014, SRS-FR-015 | P0 |
| FR-005 (Preprocessing) | SRS-FR-016~019, SRS-FR-041 | P1 |
| FR-006 (Segmentation) | SRS-FR-020~025, SRS-FR-042 | P1 |
| FR-007 (Measurement) | SRS-FR-026~030 | P1 |
| FR-008 (2D Viewing) | SRS-FR-033 | P2 |
| FR-010 (PACS) | SRS-FR-034~038 | P1 |
| FR-011 (UI) | SRS-FR-039, SRS-FR-040 | P1 |
| FR-012 (ROI Management) | SRS-FR-031 | P1 |
| FR-013 (Analysis Report) | SRS-FR-032 | P2 |
| FR-014 (4D Flow MRI) | SRS-FR-043~048 | P1 |
| FR-015 (Enhanced DICOM) | SRS-FR-049 | P0 |
| FR-016 (Cardiac CT) | SRS-FR-050~052 | P1 |
| FR-017 (Cine MRI) | SRS-FR-053 | P2 |
| FR-018 (Data Export) | SRS-FR-054 | P1 |

---

### 7.2 SRS → SDS Traceability

| SRS Requirement | SDS Design Element(s) | Module |
|-----------------|----------------------|--------|
| SRS-FR-001 | SDS-MOD-001 (DicomLoader) | Core Module |
| SRS-FR-002 | SDS-MOD-001 (SeriesBuilder), SDS-SEQ-001 | Core Module |
| SRS-FR-003 | SDS-MOD-001 (TransferSyntaxDecoder) | Image Service |
| SRS-FR-004 | SDS-MOD-001 (HounsfieldConverter) | Image Service |
| SRS-FR-005 | SDS-MOD-003 (VolumeRenderer), SDS-SEQ-004 | Render Service |
| SRS-FR-006 | SDS-MOD-003 (TransferFunctionManager) | Render Service |
| SRS-FR-007 | SDS-MOD-003 (VolumeRenderer) | Render Service |
| SRS-FR-008 | SDS-MOD-003 (MPRRenderer) | Render Service |
| SRS-FR-009 | SDS-MOD-003 (MPRRenderer) | Render Service |
| SRS-FR-010 | SDS-MOD-003 (MPRRenderer) | Render Service |
| SRS-FR-011 | SDS-MOD-003 (MPRRenderer) | Render Service |
| SRS-FR-012 | SDS-MOD-003 (SurfaceRenderer) | Render Service |
| SRS-FR-013 | SDS-MOD-003 (SurfaceRenderer) | Render Service |
| SRS-FR-014 | SDS-MOD-003 (SurfaceRenderer) | Render Service |
| SRS-FR-015 | SDS-MOD-003 (SurfaceRenderer) | Render Service |
| SRS-FR-016~019, SRS-FR-041 | SDS-MOD-002 (Preprocessor) | Image Service |
| SRS-FR-020~025, SRS-FR-042 | SDS-MOD-002 (Segmentor), SDS-SEQ-002 | Image Service |
| SRS-FR-026~030 | SDS-MOD-004, SDS-SEQ-003 | Measurement Service |
| SRS-FR-031 | SDS-MOD-004 (ROIManager) | Measurement Service |
| SRS-FR-032 | SDS-MOD-004 (ReportGenerator) | Measurement Service |
| SRS-FR-033 | SDS-MOD-003 (OffscreenRenderContext, MPRRenderer) | Render Service |
| SRS-FR-034~038 | SDS-MOD-005 | Network Service |
| SRS-FR-039, SRS-FR-040 | SDS-MOD-006 | Web Client & Server API |
| SRS-FR-043 | SDS-MOD-007 (FlowDicomParser), SDS-SEQ-005 | Flow Analysis |
| SRS-FR-044 | SDS-MOD-007 (VelocityFieldAssembler), SDS-SEQ-005 | Flow Analysis |
| SRS-FR-045 | SDS-MOD-007 (PhaseCorrector), SDS-SEQ-005 | Flow Analysis |
| SRS-FR-046 | SDS-MOD-007 (FlowVisualizer), SDS-SEQ-006 | Flow Analysis |
| SRS-FR-047 | SDS-MOD-007 (FlowQuantifier, VesselAnalyzer), SDS-SEQ-007 | Flow Analysis |
| SRS-FR-048 | SDS-MOD-007 (TemporalNavigator), SDS-DATA-006, SDS-SEQ-006, SDS-SEQ-007 | Flow Analysis |
| SRS-FR-049 | SDS-MOD-008 (EnhancedDicomParser, FrameExtractor, FunctionalGroupParser, DimensionIndexSorter, SeriesClassifier) | Enhanced DICOM |
| SRS-FR-050 | SDS-MOD-009 (CardiacPhaseDetector) | Cardiac CT |
| SRS-FR-051 | SDS-MOD-009 (CoronaryCenterlineExtractor, CurvedPlanarReformatter) | Cardiac CT |
| SRS-FR-052 | SDS-MOD-009 (CalciumScorer) | Cardiac CT |
| SRS-FR-053 | SDS-MOD-009 (CineOrganizer) + SDS-MOD-007 (TemporalNavigator) | Cardiac CT / Cine MRI |
| SRS-FR-054 | SDS-MOD-010 (ReportGenerator, DataExporter, MeasurementSerializer, MeshExporter, DicomSRWriter, EnsightExporter, MatlabExporter, VideoExporter) | Export Service |
| SRS-FR-055 | SDS-MOD-002 (CenterlineTracer, LevelTracingTool, HollowTool, MaskSmoother, SliceInterpolator, MaskBooleanOperations, SegmentationCommand, SnapshotCommand) | Image Service |
| SRS-FR-056 | SDS-MOD-001 (ProjectManager), SDS-MOD-006 | Core & Web Client |

---

### 7.3 Complete Traceability Matrix

| PRD ID | SRS ID | SDS ID | Module | Implementation Status |
|--------|--------|--------|--------|----------------------|
| FR-001.1 | SRS-FR-001 | SDS-MOD-002, SDS-CLS-002 | Core (DicomLoader) | ✅ Implemented |
| FR-001.2 | SRS-FR-002 | SDS-MOD-002, SDS-SEQ-001 | Core (SeriesBuilder) | ✅ Implemented |
| FR-001.3 | SRS-FR-003 | SDS-MOD-002 | Core (TransferSyntaxDecoder) | ✅ Implemented |
| FR-001.4 | SRS-FR-001 | SDS-MOD-001, SDS-DATA-002 | Core (DicomLoader) | ✅ Implemented |
| FR-001.5 | SRS-FR-004 | SDS-MOD-002 | Core (HounsfieldConverter) | ✅ Implemented |
| FR-002.1 | SRS-FR-005 | SDS-MOD-003, SDS-SEQ-004 | Render (VolumeRenderer) | ✅ Implemented |
| FR-002.2 | SRS-FR-006 | SDS-MOD-003, SDS-DATA-005 | Render (TransferFunctionManager) | ✅ Implemented |
| FR-002.3 | SRS-FR-006 | SDS-MOD-003, SDS-DATA-005 | Render (TransferFunctionManager) | ✅ Implemented |
| FR-002.4 | SRS-FR-006 | SDS-MOD-003, SDS-DATA-005 | Render (TransferFunctionManager) | ✅ Implemented |
| FR-002.5 | SRS-FR-006 | SDS-MOD-003 | Render (TransferFunctionManager) | ✅ Implemented |
| FR-002.6 | SRS-FR-007 | SDS-MOD-003 | Render (VolumeRenderer ClippingBox) | ✅ Implemented |
| FR-003.1 | SRS-FR-008 | SDS-MOD-003 | Render (MPRRenderer) | ✅ Implemented |
| FR-003.2 | SRS-FR-008 | SDS-MOD-003 | Render (MPRRenderer) | ✅ Implemented |
| FR-003.3 | SRS-FR-008 | SDS-MOD-003 | Render (MPRRenderer) | ✅ Implemented |
| FR-003.4 | SRS-FR-009 | SDS-MOD-003 | Render (MPRRenderer) | ✅ Implemented |
| FR-003.5 | SRS-FR-010 | SDS-MOD-003 | Render (MPRRenderer) | ✅ Implemented |
| FR-003.6 | SRS-FR-011 | SDS-MOD-003 | Render (ObliqueResliceRenderer) | ✅ Implemented |
| FR-004.1 | SRS-FR-012 | SDS-MOD-003 | Render (SurfaceRenderer) | ✅ Implemented |
| FR-004.2 | SRS-FR-012 | SDS-MOD-003 | Render (SurfaceRenderer) | ✅ Implemented |
| FR-004.3 | SRS-FR-013 | SDS-MOD-003 | Render (SurfaceRenderer) | ✅ Implemented |
| FR-004.4 | SRS-FR-014 | SDS-MOD-003 | Render (SurfaceRenderer) | ✅ Implemented |
| FR-004.5 | SRS-FR-015 | SDS-MOD-003 | Render (SurfaceRenderer) | ✅ Implemented |
| FR-005.1 | SRS-FR-016 | SDS-MOD-002 | Preprocessing (GaussianSmoother) | ✅ Implemented |
| FR-005.2 | SRS-FR-017 | SDS-MOD-002 | Preprocessing (AnisotropicDiffusionFilter) | ✅ Implemented |
| FR-005.3 | SRS-FR-041 | SDS-MOD-002 | Preprocessing (HistogramEqualizer) | ✅ Implemented |
| FR-005.4 | SRS-FR-018 | SDS-MOD-002 | Preprocessing (N4BiasCorrector) | ✅ Implemented |
| FR-005.5 | SRS-FR-019 | SDS-MOD-002 | Preprocessing (IsotropicResampler) | ✅ Implemented |
| FR-006.1~6 | SRS-FR-020~022, SRS-FR-042 | SDS-MOD-002, SDS-SEQ-002 | Segmentation (Threshold, RegionGrowing, LevelSet, Watershed) | ✅ Implemented |
| FR-006.7~12 | SRS-FR-023 | SDS-MOD-002 | Segmentation (ManualSegmentationController) | ✅ Implemented |
| FR-006.13~18 | SRS-FR-024 | SDS-MOD-002, SDS-DATA-003 | Segmentation (LabelManager) | ✅ Implemented |
| FR-006.19~25 | SRS-FR-025 | SDS-MOD-002 | Segmentation (MorphologicalProcessor) | ✅ Implemented |
| FR-007.1~5 | SRS-FR-026 | SDS-MOD-004, SDS-SEQ-003 | Measurement (LinearMeasurementTool) | ✅ Implemented |
| FR-007.6~10 | SRS-FR-027 | SDS-MOD-004, SDS-DATA-004 | Measurement (AreaMeasurementTool) | ✅ Implemented |
| FR-007.11~14 | SRS-FR-029 | SDS-MOD-004 | Measurement (VolumeCalculator) | ✅ Implemented |
| FR-007.15~20 | SRS-FR-028 | SDS-MOD-004 | Measurement (ROIStatistics) | ✅ Implemented |
| FR-007.21~25 | SRS-FR-030 | SDS-MOD-004 | Measurement (ShapeAnalyzer) | ✅ Implemented |
| FR-010.1~5 | SRS-FR-034~038 | SDS-MOD-005 | PACS (DicomFindSCU, DicomMoveSCU, DicomStoreSCP, DicomEchoSCU, PacsConfigManager) | ✅ Implemented |
| FR-011.1~6 | SRS-FR-039, SRS-FR-040 | SDS-MOD-006 | Web Client (`client/`) & Server API (`server/`) | ✅ Implemented |
| FR-012.1~8 | SRS-FR-031 | SDS-MOD-004 | Measurement (ROIManager) | ✅ Implemented |
| FR-013.1~6 | SRS-FR-032 | SDS-MOD-004 | Measurement (ReportGenerator) | ✅ Implemented |
| FR-014.1~2 | SRS-FR-043 | SDS-MOD-007, SDS-SEQ-005 | Flow (FlowDicomParser) | ✅ Implemented |
| FR-014.3 | SRS-FR-044 | SDS-MOD-007, SDS-SEQ-005 | Flow (VelocityFieldAssembler) | ✅ Implemented |
| FR-014.4 | SRS-FR-045 | SDS-MOD-007, SDS-SEQ-005 | Flow (PhaseCorrector) | ✅ Implemented |
| FR-014.5~8 | SRS-FR-046 | SDS-MOD-007, SDS-SEQ-006 | Flow (FlowVisualizer) | ✅ Implemented |
| FR-014.9~11 | SRS-FR-048 | SDS-MOD-007, SDS-DATA-006 | Flow (TemporalNavigator) | ✅ Implemented |
| FR-014.12~18 | SRS-FR-047 | SDS-MOD-007, SDS-SEQ-007 | Flow (FlowQuantifier) | ✅ Implemented |
| FR-014.19~21 | SRS-FR-047 | SDS-MOD-007, SDS-SEQ-007 | Flow (VesselAnalyzer, Export) | ✅ Implemented |
| FR-015.1~6 | SRS-FR-049 | SDS-MOD-008 | Enhanced DICOM (EnhancedDicomParser, FrameExtractor, FunctionalGroupParser, DimensionIndexSorter, SeriesClassifier) | ✅ Implemented |
| FR-016.1~4 | SRS-FR-050 | SDS-MOD-009 | Cardiac CT (CardiacPhaseDetector) | ✅ Implemented |
| FR-016.5~8 | SRS-FR-051 | SDS-MOD-009 | Cardiac CT (CoronaryCenterlineExtractor, CurvedPlanarReformatter) | ✅ Implemented |
| FR-016.9~12 | SRS-FR-052 | SDS-MOD-009 | Cardiac CT (CalciumScorer) | ✅ Implemented |
| FR-016.13~14 | SRS-FR-050 | SDS-MOD-009 | Cardiac CT (CardiacPhaseDetector - EF) | ✅ Implemented |
| FR-017.1~4 | SRS-FR-053 | SDS-MOD-009, SDS-MOD-007 | Cine MRI (CineOrganizer + TemporalNavigator) | ✅ Implemented |
| FR-018.1~2 | SRS-FR-054 | SDS-MOD-010 | Export (DataExporter, MeshExporter) | ✅ Implemented |
| FR-018.3 | SRS-FR-054 | SDS-MOD-010 | Export (MeasurementSerializer, DicomSRWriter) | ✅ Implemented |
| FR-018.4~5 | SRS-FR-054 | SDS-MOD-010 | Export (EnsightExporter, MatlabExporter) | ✅ Implemented |
| FR-018.6 | SRS-FR-054 | SDS-MOD-010 | Export (VideoExporter) | ✅ Implemented |
| FR-018.7 | SRS-FR-054 | SDS-MOD-010 | Export (ReportGenerator) | ✅ Implemented |

---

## 8. File Structure

### 8.1 Project Directory Layout

```
dicom_viewer/
├── CMakeLists.txt                      # Project v0.3.0, C++23, 14 static libraries
├── vcpkg.json                          # C++ dependencies (spdlog, fmt, nlohmann-json, jwt-cpp, curl, hiredis, libpq)
├── Doxyfile                            # API documentation config
├── docs/
│   ├── PRD.md / PRD.kr.md
│   ├── SRS.md / SRS.kr.md
│   ├── SDS.md / SDS.kr.md
│   ├── ARCHITECTURE.md / ARCHITECTURE.kr.md
│   ├── BENCHMARKS.md / BENCHMARKS.kr.md
│   ├── assets/diagrams/                # Declarative Light/Dark SVG pairs (18 pairs)
│   ├── archive/                        # Archived historical references
│   ├── checklists/                     # IEC 62304 / ISO 13485 / MFDS checklists
│   ├── performance/                    # BASELINE.md / BASELINE.kr.md
│   └── reference/                      # ITK, VTK, DICOM, PACS, Remote Visualization guides
├── include/
│   ├── core/                           # 11 core headers (dicom_loader, series_builder, image_converter,
│   │   ├── detail/parallel_for.hpp     #   hounsfield_converter, transfer_syntax_decoder, project_manager,
│   │   └── platform/macos_math_fix.hpp #   data_serializer, zip_archive, app_log_level)
│   └── services/                       # 15 flat service headers (audit_service, dicom_*, dicomweb_service,
│       │                               #   hemodynamic_surface_manager, mpr_renderer, pacs_config*, query_cache_manager,
│       │                               #   storage_commitment_service, surface_renderer, transfer_function_manager, volume_renderer)
│       ├── auth/                       # 5 auth headers (auth_provider*, ldap_*, oidc_*, rbac_middleware)
│       ├── cardiac/                    # 6 cardiac headers (calcium_scorer, cardiac_phase_detector, cine_organizer, coronary_centerline_extractor, curved_planar_reformatter)
│       ├── config/                     # deployment_config.hpp
│       ├── coordinate/                 # coordinate_types.hpp, mpr_coordinate_transformer.hpp
│       ├── enhanced_dicom/             # 5 enhanced DICOM headers
│       ├── export/                     # 9 export headers
│       ├── flow/                       # flow_dicom_parser, velocity_field_assembler, temporal_navigator (with PhaseCache), vendor_parsers/
│       ├── measurement/                # 6 measurement headers
│       ├── preprocessing/              # 5 preprocessing headers
│       ├── render/                     # 14 offscreen/streaming/overlay headers (RenderSessionManager, WebSocketFrameStreamer, FrameEncoder, ...)
│       ├── segmentation/               # 20 segmentation headers (brush_stroke_command, threshold/region/level_set/watershed, ...)
│       └── store/                      # session_store, redis_session_store, postgres_audit_sink
├── src/
│   ├── core/                           # 8 implementation files
│   └── services/                       # Modular static library implementations:
│                                       #   auth (4), cardiac (5), config (1), coordinate (1), enhanced_dicom (5),
│                                       #   export (8), flow (10), measurement (5), pacs (9, incl. audit_service.cpp),
│                                       #   preprocessing (5), render (19), segmentation (19), store (3)
├── server/                             # Headless C++23 Crow REST/WebSocket executable (`dicom_viewer`)
│   ├── CMakeLists.txt
│   ├── Dockerfile
│   ├── nginx/nginx.conf
│   └── src/
│       ├── main.cpp
│       └── api/                        # api_server + 11 *_routes.{hpp,cpp} + jwt_middleware + route_helpers
├── client/                             # React 18.3.1 + TypeScript 5.5.3 + Vite 8.4.2 web client
│   └── src/
│       ├── App.tsx, main.tsx
│       ├── api/                        # httpClient.ts, wsManager.ts, endpoints.ts
│       ├── components/                 # auth (3), dialogs (2), layout (4), panels (7), viewport (3)
│       ├── stores/                     # 9 Zustand stores
│       └── types/                      # api.ts, models.ts, websocket.ts
├── fuzz/                               # 3 libFuzzer targets (enhanced_dicom, nrrd, zip_archive)
└── tests/
    ├── unit/                           # 106 unit test source files
    ├── integration/                    # 7 integration test source files
    └── test_utils/                     # Phantoms and benchmark fixtures
```

---

## 9. Appendix

### A. Technology References

| Technology | Documentation | Usage in Project |
|------------|--------------|------------------|
| C++23 & CMake | [CMake Docs](https://cmake.org/) | Core libraries and headless `dicom_viewer` server |
| Crow + Asio | Crow `v1.3.5`, `asio-1-30-2` | HTTP REST `/api/v1/*` and WebSocket v2 streaming |
| React + TypeScript | React `18.3.1`, TypeScript `5.5.3`, Vite `8.4.2` | Browser web client (`client/`) |
| ITK 5.4+ | [ITK Guide](https://itk.org/ITKSoftwareGuide/html/) | Image Processing & Segmentation |
| VTK 9.3+ | [VTK Docs](https://vtk.org/documentation/) | Offscreen Visualization & `vtkFlyingEdges3D` |
| pacs_system | See [REF-005](reference/05-pacs-integration.md) | DICOM Network & Dataset Processing |
| OpenSSL 3.x | `3.4.1` vcpkg override | TLS, Cryptography & JWT/JWKS |

### B. Design Patterns Used

| Pattern | Usage |
|---------|-------|
| **Server-Client Decoupling** | Headless Crow C++23 Server (`server/`) + React 18 Web Client (`client/`) |
| **Pimpl** | ABI isolation of VTK/ITK/GDCM across service headers |
| **Factory** | `AuthProviderFactory` |
| **Strategy** | Vendor Flow Parsers (`IVendorFlowParser`), Multi-format Exporters |
| **Command** | `SegmentationCommand`, `BrushStrokeCommand`, `SnapshotCommand` |
| **Adapter** | `ImageConverter` (ITK ↔ VTK) |

### C. Coding Standards

- **C++23 Standard** (`std::expected` for explicit error handling)
- **TypeScript / React ESLint** rules for browser client (`client/`)
- **Google C++ / kcenon Conventions**:
  - Classes: PascalCase
  - Functions/Methods: camelCase
  - Variables: camelCase
  - Constants: UPPER_SNAKE_CASE
  - Member Variables: `impl_` / `camelCase_`

---

## Version History

| Version | Date | Author | Changes |
|---------|------|--------|---------|
| 0.1.0 | 2025-12-31 | Development Team | Initial SDS based on SRS 0.1.0 |
| 0.2.0 | 2025-12-31 | Development Team | Added segmentation and measurement module design |
| 0.3.0 | 2026-02-11 | Development Team | Replaced DCMTK with pacs_system for DICOM network operations; version sync with build system |
| 0.4.0 | 2026-02-11 | Development Team | Fixed SRS-FR traceability references; aligned with SRS v0.4.0 |
| 0.5.0 | 2026-02-11 | Development Team | Added SDS-MOD-007 Flow Analysis Module (7 components), SDS-DATA-006 flow data structures, SDS-SEQ-005~007 flow sequence diagrams; updated traceability matrices for SRS-FR-043~048 |
| 0.6.0 | 2026-02-12 | Development Team | Added SDS-MOD-008 (Enhanced DICOM Module), SDS-MOD-009 (Cardiac CT Analysis Module); updated traceability matrices for SRS-FR-049~053 |
| 0.7.0 | 2026-02-20 | Development Team | Updated implementation statuses for MOD-007/008/009; added SDS-MOD-010 Export Service Module; updated traceability matrices |
| 0.3.0 | 2026-12-21 | Development Team | Unified version with `CMakeLists.txt` (`0.3.0`); migrated all 13 architecture/module/sequence diagrams to declarative Light/Dark SVGs; modernized UI, C++23, `vtkFlyingEdges3D`, and REST/WebSocket v2 server-client specs |

> **Note**: v0.x.x versions are pre-release. Official release starts from v1.0.0.

---

*This document is subject to change based on detailed design reviews and implementation discoveries.*
