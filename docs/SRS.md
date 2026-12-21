---
doc_id: "DCV-ARCH-005"
doc_title: "DICOM Viewer - Software Requirements Specification (SRS)"
doc_version: "0.3.0"
doc_date: "2026-12-21"
doc_status: "Accepted"
project: "dicom_viewer"
category: "ARCH"
---

# DICOM Viewer - Software Requirements Specification (SRS)

> **Language:** **English** | [한국어](SRS.kr.md)

> **Version**: 0.3.0
> **Created**: 2025-12-31
> **Last Updated**: 2026-12-21
> **Status**: Accepted
> **Author**: Development Team
> **Based on**: [PRD v0.3.0](PRD.md)

---

## Document Information

### Revision History

| Version | Date | Author | Description |
|---------|------|--------|-------------|
| 0.1.0 | 2025-12-31 | Development Team | Initial SRS based on PRD 0.1.0 |
| 0.2.0 | 2025-12-31 | Development Team | Added segmentation and measurement requirements (FR-006, FR-007 expansion) |
| 0.3.0 | 2026-02-11 | Development Team | Replaced DCMTK with pacs_system for DICOM network operations; version sync with build system |
| 0.4.0 | 2026-02-11 | Development Team | Added SRS-FR-041, SRS-FR-042; fixed PRD traceability gaps |
| 0.5.0 | 2026-02-11 | Development Team | Added SRS-FR-043~048 (4D Flow MRI), SRS-NFR-021~026; updated traceability |
| 0.6.0 | 2026-02-12 | Development Team | Added SRS-FR-049~053 (Enhanced DICOM, Cardiac CT, Cine MRI); added SRS-NFR-027~030 |
| 0.7.0 | 2026-02-20 | Development Team | Added SRS-FR-054 (Data Export Service), SRS-FR-055 (Advanced Segmentation Tools), SRS-FR-056 (Project Management); updated traceability matrices |
| 0.3.0 | 2026-12-21 | Development Team | Re-aligned document version with `CMakeLists.txt` (`0.3.0`); migrated legacy desktop/C++20 specs to Headless Crow C++23 + React 18 Web Client + `vtkFlyingEdges3D` + `nlohmann::json` |

### Referenced Documents

| Document ID | Title | Location |
|-------------|-------|----------|
| PRD-001 | Product Requirements Document | [PRD.md](PRD.md) |
| REF-001 | ITK Overview | [reference/01-itk-overview.md](reference/01-itk-overview.md) |
| REF-002 | VTK Overview | [reference/02-vtk-overview.md](reference/02-vtk-overview.md) |
| REF-003 | ITK-VTK Integration | [reference/03-itk-vtk-integration.md](reference/03-itk-vtk-integration.md) |
| REF-004 | DICOM Pipeline | [reference/04-dicom-pipeline.md](reference/04-dicom-pipeline.md) |
| REF-005 | PACS Integration | [reference/05-pacs-integration.md](reference/05-pacs-integration.md) |
| REF-006 | GUI Framework Comparison (Archived) | [archive/06-gui-framework-comparison.md](archive/06-gui-framework-comparison.md) |
| REF-007 | Remote Visualization | [reference/07-remote-visualization.md](reference/07-remote-visualization.md) |

### Requirement ID Convention

- **SRS-FR-XXX**: Functional Requirements
- **SRS-NFR-XXX**: Non-Functional Requirements
- **SRS-IF-XXX**: Interface Requirements
- **SRS-DR-XXX**: Data Requirements
- **SRS-CR-XXX**: Constraint Requirements

---

## 1. Introduction

### 1.1 Purpose

This document is the detailed Software Requirements Specification (SRS) for the DICOM Viewer software. It transforms product requirements defined in the PRD into technical software requirements and provides detailed specifications necessary for implementation.

### 1.2 Scope

DICOM Viewer is a client-server medical imaging platform (headless C++23 rendering server + React 18 / TypeScript web client) for CT, MRI, and DR/CR workflows that provides:
- CT/MRI 3D volume rendering and MPR views
- Region segmentation and measurement
- 4D Flow MRI velocity field visualization and hemodynamic quantification
- DR/CR 2D viewing
- PACS integration

### 1.3 Definitions, Acronyms, and Abbreviations

| Term | Definition |
|------|------------|
| **DICOM** | Digital Imaging and Communications in Medicine - Medical imaging standard |
| **HU** | Hounsfield Unit - CT image density measurement unit |
| **MPR** | Multi-Planar Reconstruction |
| **PACS** | Picture Archiving and Communication System |
| **ROI** | Region of Interest |
| **VR** | Volume Rendering |
| **LPS** | Left-Posterior-Superior coordinate system |
| **Transfer Syntax** | DICOM data encoding method |
| **SCP** | Service Class Provider - DICOM service provider |
| **SCU** | Service Class User - DICOM service user |
| **VENC** | Velocity Encoding - Maximum measurable velocity in phase-contrast MRI (cm/s) |
| **WSS** | Wall Shear Stress - Frictional force of blood on vessel wall (Pa) |
| **OSI** | Oscillatory Shear Index - Measure of flow reversal (dimensionless, 0-0.5) |
| **TKE** | Turbulent Kinetic Energy - Energy associated with velocity fluctuations (J/m³) |
| **4D Flow** | Time-resolved 3D phase-contrast MRI capturing velocity-encoded blood flow |
| **Enhanced IOD** | Multi-frame DICOM Information Object Definition storing multiple frames in a single file |
| **CPR** | Curved Planar Reformation - reslicing along a curved centerline |
| **Agatston Score** | Standardized calcium scoring method using ≥130 HU threshold with area-weighted density |
| **ECG Gating** | Cardiac phase synchronization using electrocardiogram trigger timing |
| **Cine MRI** | Multi-phase cardiac MRI acquired across cardiac cycle for motion assessment |

### 1.4 System Overview

```
┌─────────────────────────────────────────────────────────────────────────┐
│                    DICOM Viewer System Architecture                       │
├─────────────────────────────────────────────────────────────────────────┤
│                                                                         │
│   ┌─────────────────────────────────────────────────────────────────┐  │
│   │                 Web Client Layer (`client/`)                     │  │
│   │    React 18.3.1 + TypeScript 5.5.3 + Vite 8.4.2                 │  │
│   │    • AppLayout, PatientBrowser, ViewportGrid / RemoteViewport   │  │
│   └─────────────────────────────────────────────────────────────────┘  │
│                              │                                          │
│   ┌─────────────────────────────────────────────────────────────────┐  │
│   │                  Server API Layer (`server/`)                    │  │
│   │    Crow v1.3.5 + standalone Asio (REST /api/v1/* + WS v2)       │  │
│   │    • auth / session / study / pacs / render / flow / cardiac    │  │
│   └─────────────────────────────────────────────────────────────────┘  │
│                              │                                          │
│   ┌─────────────────────────────────────────────────────────────────┐  │
│   │                       Service Layer                              │  │
│   │                                                                   │  │
│   │  ┌────────────────┐  ┌────────────────┐  ┌───────────────────┐  │  │
│   │  │ ImageService   │  │ RenderService  │  │  NetworkService   │  │  │
│   │  │ (ITK-based)    │  │ (VTK-based)    │  │  (pacs_system)    │  │  │
│   │  └────────────────┘  └────────────────┘  └───────────────────┘  │  │
│   │                                                                   │  │
│   └─────────────────────────────────────────────────────────────────┘  │
│                              │                                          │
│   ┌─────────────────────────────────────────────────────────────────┐  │
│   │                        Data Layer                                │  │
│   │                                                                   │  │
│   │    pacs_system (DICOM Core) + ITK (Processing) + VTK (Render)   │  │
│   │                                                                   │  │
│   └─────────────────────────────────────────────────────────────────┘  │
│                                                                         │
└─────────────────────────────────────────────────────────────────────────┘
```

---

## 2. Functional Requirements

### 2.1 DICOM Series Loading (CT/MRI)

#### SRS-FR-001: DICOM File Parsing
**Traces to**: PRD FR-001.1, FR-001.4

| Attribute | Value |
|-----------|-------|
| Priority | P0 (Critical) |
| Source | PRD FR-001 |
| Dependency | pacs_system/core |

**Description**: The system shall read and parse DICOM files from the local file system.

**Specification**:
- Use pacs_system's `dicom_file::open()` API for DICOM file parsing
- Supported DICOM Part 10 format: Preamble(128 bytes) + "DICM" Prefix + Meta Information + Dataset
- Required metadata extraction:
  - Patient Module: (0010,0010) Patient Name, (0010,0020) Patient ID
  - Study Module: (0020,000D) Study Instance UID, (0008,0020) Study Date
  - Series Module: (0020,000E) Series Instance UID, (0008,0060) Modality
  - Image Module: (0028,0010) Rows, (0028,0011) Columns, (0028,0100) Bits Allocated

**Input**:
- File path (std::filesystem::path)

**Output**:
- pacs::dicom_file object or error code

**Verification**:
- Return success when loading valid DICOM file
- Return clear error message when loading invalid file

---

#### SRS-FR-002: DICOM Series Assembly
**Traces to**: PRD FR-001.2

| Attribute | Value |
|-----------|-------|
| Priority | P0 (Critical) |
| Source | PRD FR-001 |
| Dependency | SRS-FR-001 |

**Description**: The system shall automatically detect DICOM series from a directory and assemble them into a 3D volume.

**Specification**:
- Scan directory to detect all DICOM files
- Group by Series Instance UID (0020,000E)
- Slice sorting algorithm:
  1. **Primary**: Sort by Z coordinate of Image Position Patient (0020,0032)
  2. **Fallback 1**: Sort by Slice Location (0020,1041)
  3. **Fallback 2**: Sort by Instance Number (0020,0013)
- Convert sorted slices to ITK Image

**Algorithm**:
```cpp
struct SliceInfo {
    std::filesystem::path path;
    double sliceLocation;       // (0020,1041) or computed from (0020,0032)
    int instanceNumber;         // (0020,0013)
    std::array<double, 3> imagePosition; // (0020,0032)
};

// Sort by slice location (ascending)
std::sort(slices.begin(), slices.end(),
    [](const SliceInfo& a, const SliceInfo& b) {
        return a.sliceLocation < b.sliceLocation;
    });
```

**Input**:
- Directory path

**Output**:
- `itk::Image<short, 3>` (CT) or `itk::Image<unsigned short, 3>` (MRI)

---

#### SRS-FR-003: Transfer Syntax Decoding
**Traces to**: PRD FR-001.3

| Attribute | Value |
|-----------|-------|
| Priority | P0 (Critical) |
| Source | PRD FR-001 |
| Dependency | pacs_system/encoding |

**Description**: The system shall automatically decode compressed data from various DICOM Transfer Syntaxes.

**Specification**:

| Transfer Syntax UID | Name | Support |
|---------------------|------|---------|
| 1.2.840.10008.1.2 | Implicit VR Little Endian | Required |
| 1.2.840.10008.1.2.1 | Explicit VR Little Endian | Required |
| 1.2.840.10008.1.2.4.50 | JPEG Baseline (Process 1) | Required |
| 1.2.840.10008.1.2.4.70 | JPEG Lossless, Non-Hierarchical | Required |
| 1.2.840.10008.1.2.4.90 | JPEG 2000 Image Compression (Lossless Only) | Required |
| 1.2.840.10008.1.2.4.91 | JPEG 2000 Image Compression | Required |
| 1.2.840.10008.1.2.4.80 | JPEG-LS Lossless | Required |
| 1.2.840.10008.1.2.5 | RLE Lossless | Required |

**Implementation**:
- Use pacs_system's `codec_factory::create(transferSyntaxUID)`
- Determine compression method from Transfer Syntax UID (0002,0010)
- Automatic codec selection and decoding

---

#### SRS-FR-004: Hounsfield Unit Conversion
**Traces to**: PRD FR-001.5

| Attribute | Value |
|-----------|-------|
| Priority | P0 (Critical) |
| Source | PRD FR-001 |
| Dependency | SRS-FR-001 |

**Description**: CT image stored pixel values shall be converted to Hounsfield Units.

**Specification**:
```
HU = StoredValue × RescaleSlope + RescaleIntercept
```

- **Rescale Slope**: (0028,1053), default 1.0
- **Rescale Intercept**: (0028,1052), default 0.0

**Reference HU Values** (Ref: REF-004):

| Tissue | HU Range |
|--------|----------|
| Air | -1000 |
| Lung | -500 ~ -900 |
| Fat | -100 ~ -50 |
| Water | 0 |
| Soft Tissue | 10 ~ 80 |
| Bone (Cancellous) | 100 ~ 300 |
| Bone (Cortical) | 300 ~ 3000 |

---

### 2.2 Volume Rendering

#### SRS-FR-005: GPU-Accelerated Volume Rendering
**Traces to**: PRD FR-002.1

| Attribute | Value |
|-----------|-------|
| Priority | P0 (Critical) |
| Source | PRD FR-002 |
| Dependency | VTK RenderingVolumeOpenGL2 |

**Description**: The system shall perform volume rendering using GPU-accelerated Ray Casting.

**Specification**:
- **Primary Mapper**: `vtkGPUVolumeRayCastMapper`
- **Fallback Mapper**: `vtkSmartVolumeMapper` (fallback to CPU when GPU not supported)
- Blend Mode: Composite (default), Maximum Intensity Projection (MIP)
- Sampling Distance: Automatic (based on data spacing)

**Performance Requirements**:
- 512×512×300 volume: 30 FPS or higher (Ref: PRD NFR-002)
- Interactive rendering: Apply LOD (Level of Detail)

**Implementation** (Ref: REF-002):
```cpp
auto volumeMapper = vtkSmartPointer<vtkGPUVolumeRayCastMapper>::New();
volumeMapper->SetInputConnection(imageData->GetOutputPort());
volumeMapper->SetBlendModeToComposite();

// GPU support check and fallback
if (!volumeMapper->IsRenderSupported(renderWindow, volumeProperty)) {
    auto smartMapper = vtkSmartPointer<vtkSmartVolumeMapper>::New();
    // ... CPU fallback setup
}
```

---

#### SRS-FR-006: Transfer Function Management
**Traces to**: PRD FR-002.2, FR-002.3, FR-002.4

| Attribute | Value |
|-----------|-------|
| Priority | P0 (Critical) |
| Source | PRD FR-002 |
| Dependency | SRS-FR-005 |

**Description**: The system shall manage Color/Opacity Transfer Functions for volume rendering.

**Specification**:

**Color Transfer Function** (`vtkColorTransferFunction`):
- Add/modify/delete RGB color mapping points
- Linear interpolation (default) or step interpolation

**Opacity Transfer Function** (`vtkPiecewiseFunction`):
- Scalar value → opacity mapping
- Gradient Opacity support (edge enhancement)

**Built-in Presets** (Ref: PRD FR-002.4):

| Preset | Window Width | Window Center | Color Scheme |
|--------|--------------|---------------|--------------|
| CT Bone | 2000 | 400 | White/Ivory |
| CT Soft Tissue | 400 | 40 | Skin tones |
| CT Lung | 1500 | -600 | Gray scale |
| CT Angio | 400 | 200 | Red (vessels) |
| CT Abdomen | 400 | 50 | Multi-tissue |
| MRI Default | Auto | Auto | Gray scale |

**Data Structure**:
```cpp
struct TransferFunctionPreset {
    std::string name;
    std::vector<std::tuple<double, double, double, double>> colorPoints; // (value, r, g, b)
    std::vector<std::pair<double, double>> opacityPoints; // (value, opacity)
    double windowWidth;
    double windowCenter;
};
```

---

#### SRS-FR-007: Volume Clipping
**Traces to**: PRD FR-002.6

| Attribute | Value |
|-----------|-------|
| Priority | P1 (High) |
| Source | PRD FR-002 |
| Dependency | SRS-FR-005 |

**Description**: The system shall support clipping (cutting) part of the volume to view internal structures.

**Specification**:
- `vtkBoxWidget2` based interactive clipping box
- Individual adjustment of 6-plane clipping
- Toggle inside/outside clipping region

---

### 2.3 Multi-Planar Reconstruction (MPR)

#### SRS-FR-008: Orthogonal MPR Views
**Traces to**: PRD FR-003.1, FR-003.2, FR-003.3

| Attribute | Value |
|-----------|-------|
| Priority | P0 (Critical) |
| Source | PRD FR-003 |
| Dependency | VTK ImagingCore |

**Description**: The system shall display three orthogonal plane views (Axial, Coronal, Sagittal) simultaneously.

**Specification**:

**Reslice Matrix Definitions** (Ref: REF-002):

| View | Orientation | vtkImageReslice Matrix |
|------|-------------|------------------------|
| Axial (XY) | Top-down | Identity + Z translation |
| Coronal (XZ) | Front | Rotate -90° around X axis |
| Sagittal (YZ) | Side | Rotate 90° around Y axis |

**Features**:
- Mouse wheel: Slice scroll
- Mouse drag (Left): Window/Level adjustment
- Mouse drag (Right): Pan
- Mouse drag (Middle): Zoom

**Crosshair Synchronization**:
- Click in one view updates crosshairs in other views
- Physical coordinate-based synchronization (LPS coordinate system)

**Implementation** (Ref: REF-002):
```cpp
// Coronal reslice matrix
auto coronalMatrix = vtkSmartPointer<vtkMatrix4x4>::New();
coronalMatrix->DeepCopy({
    1, 0, 0, 0,
    0, 0, 1, 0,
    0, -1, 0, slicePosition,
    0, 0, 0, 1
});
reslice->SetResliceAxes(coronalMatrix);
```

---

#### SRS-FR-009: Window/Level Adjustment
**Traces to**: PRD FR-003.4

| Attribute | Value |
|-----------|-------|
| Priority | P0 (Critical) |
| Source | PRD FR-003 |
| Dependency | SRS-FR-008 |

**Description**: The system shall allow real-time Window/Level adjustment via mouse drag.

**Specification**:
- **Window Width (W)**: Width of displayed HU range
- **Window Level/Center (L)**: Center value of displayed HU range
- **Display Range**: [L - W/2, L + W/2]

**Mouse Interaction**:
- X direction drag: Adjust Window Width
- Y direction drag: Adjust Window Level
- Sensitivity: 1 pixel = 1 HU unit

**Presets** (2D Viewing):

| Preset | Window Width | Window Center | Use |
|--------|--------------|---------------|-----|
| Chest | 1500 | -600 | Chest X-ray |
| Abdomen | 400 | 40 | Abdomen |
| Bone | 2000 | 300 | Skeleton |
| Brain | 80 | 40 | Brain CT |
| Liver | 150 | 30 | Liver |
| Mediastinum | 350 | 50 | Mediastinum |

---

#### SRS-FR-010: Oblique Reslicing
**Traces to**: PRD FR-003.5

| Attribute | Value |
|-----------|-------|
| Priority | P1 (High) |
| Source | PRD FR-003 |
| Dependency | SRS-FR-008 |

**Description**: The system shall extract slices from arbitrarily angled planes.

**Specification**:
- Use `vtkImagePlaneWidget` or `vtkImageReslice`
- Rotation angle: -180° ~ +180° (all axes)
- Plane definition: Center point + normal vector
- Real-time interactive manipulation

---

#### SRS-FR-011: Thick Slab Reconstruction
**Traces to**: PRD FR-003.6

| Attribute | Value |
|-----------|-------|
| Priority | P1 (High) |
| Source | PRD FR-003 |
| Dependency | SRS-FR-008 |

**Description**: The system shall generate Thick Slab images by combining multiple slices.

**Specification**:

| Mode | Algorithm | Use Case |
|------|-----------|----------|
| MIP | Maximum Intensity Projection | Vascular imaging |
| MinIP | Minimum Intensity Projection | Airway visualization |
| AverageIP | Average Intensity Projection | Noise reduction |

**Parameters**:
- Slab Thickness: 1mm ~ 50mm (user configurable)
- Slab Type: MIP, MinIP, Average

---

### 2.4 Surface Rendering

#### SRS-FR-012: Isosurface Extraction
**Traces to**: PRD FR-004.1, FR-004.2

| Attribute | Value |
|-----------|-------|
| Priority | P0 (Critical) |
| Source | PRD FR-004 |
| Dependency | VTK FiltersCore |

**Description**: The system shall extract isosurfaces using `vtkFlyingEdges3D`.

**Specification** (Ref: REF-002):
- **Algorithm**: `vtkFlyingEdges3D` (parallel flying edges isosurface extraction)
- **Input**: `vtkImageData` (3D volume)
- **Output**: `vtkPolyData` (triangle mesh)
- **Threshold**: User-specified isovalue (HU-based for CT)

**Default Thresholds**:

| Tissue | Isovalue (HU) |
|--------|---------------|
| Bone | 200 ~ 400 |
| Soft Tissue | 40 ~ 80 |
| Skin | -100 ~ 0 |

---

#### SRS-FR-013: Surface Smoothing and Decimation
**Traces to**: PRD FR-004.3

| Attribute | Value |
|-----------|-------|
| Priority | P1 (High) |
| Source | PRD FR-004 |
| Dependency | SRS-FR-012 |

**Description**: The system shall smooth extracted surfaces and reduce polygon count to improve rendering performance.

**Specification**:

**Smoothing**:
- `vtkWindowedSincPolyDataFilter` (recommended) or `vtkSmoothPolyDataFilter`
- Iterations: 10 ~ 50 (user configurable)
- Pass Band: 0.05 ~ 0.2

**Decimation**:
- `vtkDecimatePro` or `vtkQuadricDecimation`
- Target Reduction: 0.3 ~ 0.8 (30% ~ 80% reduction)
- Preserve Topology: On

---

#### SRS-FR-014: Multi-Surface Rendering
**Traces to**: PRD FR-004.4

| Attribute | Value |
|-----------|-------|
| Priority | P1 (High) |
| Source | PRD FR-004 |
| Dependency | SRS-FR-012 |

**Description**: The system shall render multiple tissue surfaces simultaneously with different colors.

**Specification**:
- Create separate `vtkActor` for each surface
- Individual color, transparency, specular properties
- Show/hide toggle per surface

---

#### SRS-FR-015: Mesh Export
**Traces to**: PRD FR-004.5

| Attribute | Value |
|-----------|-------|
| Priority | P2 (Medium) |
| Source | PRD FR-004 |
| Dependency | SRS-FR-012 |

**Description**: The system shall export extracted surface meshes to external formats.

**Supported Formats**:

| Format | Extension | Writer Class | Use Case |
|--------|-----------|--------------|----------|
| STL (Binary) | .stl | `vtkSTLWriter` | 3D printing |
| STL (ASCII) | .stl | `vtkSTLWriter` | Compatibility |
| PLY | .ply | `vtkPLYWriter` | With color |
| OBJ | .obj | `vtkOBJWriter` | General purpose |

---

### 2.5 Image Preprocessing

#### SRS-FR-016: Gaussian Smoothing
**Traces to**: PRD FR-005.1

| Attribute | Value |
|-----------|-------|
| Priority | P1 (High) |
| Source | PRD FR-005 |
| Dependency | ITK Smoothing |

**Description**: The system shall apply Gaussian filter to remove noise.

**Specification** (Ref: REF-001):
- **Filter**: `itk::DiscreteGaussianImageFilter`
- **Parameter**: Variance (σ²), default 1.0
- **Kernel Width**: Automatic (default) or user specified (max 32)

**Input**: `itk::Image<short, 3>`
**Output**: `itk::Image<short, 3>` (same type)

---

#### SRS-FR-017: Anisotropic Diffusion
**Traces to**: PRD FR-005.2

| Attribute | Value |
|-----------|-------|
| Priority | P1 (High) |
| Source | PRD FR-005 |
| Dependency | ITK Smoothing |

**Description**: The system shall apply anisotropic diffusion filter that removes noise while preserving edges.

**Specification** (Ref: REF-001):
- **Filter**: `itk::CurvatureAnisotropicDiffusionImageFilter`
- **Parameters**:
  - Time Step: 0.0625 (3D stability condition)
  - Iterations: 5 ~ 20
  - Conductance: 1.0 ~ 5.0

---

#### SRS-FR-018: N4 Bias Field Correction
**Traces to**: PRD FR-005.4

| Attribute | Value |
|-----------|-------|
| Priority | P2 (Medium) |
| Source | PRD FR-005 |
| Dependency | ITK BiasCorrection |

**Description**: The system shall correct non-uniform intensity distribution in MRI images.

**Specification** (Ref: REF-004):
- **Filter**: `itk::N4BiasFieldCorrectionImageFilter`
- **Parameters**:
  - Fitting Levels: 4 (default)
  - Maximum Iterations: [50, 50, 50, 50]
  - Convergence Threshold: 0.001

**Input**: `itk::Image<float, 3>` + mask (optional)
**Output**: Corrected `itk::Image<float, 3>`

---

#### SRS-FR-019: Isotropic Resampling
**Traces to**: PRD FR-005.5

| Attribute | Value |
|-----------|-------|
| Priority | P1 (High) |
| Source | PRD FR-005 |
| Dependency | ITK ImageFunction |

**Description**: The system shall resample anisotropic voxels to isotropic voxels.

**Specification** (Ref: REF-004):
- **Filter**: `itk::ResampleImageFilter`
- **Interpolator**: `itk::LinearInterpolateImageFunction` (default)
- **Target Spacing**: User specified (e.g., 1.0mm isotropic)

**Algorithm**:
```cpp
// Calculate new size
for (int i = 0; i < 3; ++i) {
    outputSize[i] = static_cast<unsigned int>(
        inputSize[i] * inputSpacing[i] / targetSpacing
    );
}
```

---

#### SRS-FR-041: Histogram Equalization
**Traces to**: PRD FR-005.3

| Attribute | Value |
|-----------|-------|
| Priority | P1 (High) |
| Source | PRD FR-005 |
| Dependency | ITK ImageStatistics |

**Description**: The system shall apply adaptive histogram equalization to enhance image contrast.

**Specification** (Ref: REF-001):
- **Filter**: `itk::AdaptiveHistogramEqualizationImageFilter`
- **Parameters**:
  - Alpha: 0.0 ~ 1.0 (controls classic vs. unsharp mask behavior, default 0.5)
  - Beta: 0.0 ~ 1.0 (controls amount of enhancement, default 0.5)
  - Radius: Neighborhood radius (default 5 voxels)

**Input**: `itk::Image<short, 3>`
**Output**: `itk::Image<short, 3>` (contrast-enhanced)

**Use Case**: Enhancing low-contrast soft tissue regions in CT/MRI

---

### 2.6 Segmentation

#### SRS-FR-020: Threshold Segmentation
**Traces to**: PRD FR-006.1, FR-006.2

| Attribute | Value |
|-----------|-------|
| Priority | P1 (High) |
| Source | PRD FR-006 |
| Dependency | ITK Thresholding |

**Description**: The system shall segment regions based on HU value range.

**Specification** (Ref: REF-001, REF-004):

**Manual Threshold**:
- **Filter**: `itk::BinaryThresholdImageFilter`
- **Parameters**: Lower, Upper threshold (HU)
- **Output**: Binary mask (`itk::Image<unsigned char, 3>`)

**Otsu Automatic Threshold**:
- **Filter**: `itk::OtsuThresholdImageFilter`
- **Multi-class**: `itk::OtsuMultipleThresholdsImageFilter`

**Preset Thresholds** (CT):

| Target | Lower HU | Upper HU | Algorithm |
|--------|----------|----------|-----------|
| Bone | 200 | 3000 | Threshold + Morphology |
| Soft Tissue | -100 | 200 | Region Growing |
| Lung | -950 | -400 | Threshold + Hole Fill |
| Liver | 40 | 80 | Region Growing |
| Vessel (Contrast) | 150 | 500 | Threshold |
| Fat | -150 | -50 | Threshold |

---

#### SRS-FR-021: Region Growing Segmentation
**Traces to**: PRD FR-006.3, FR-006.4

| Attribute | Value |
|-----------|-------|
| Priority | P1 (High) |
| Source | PRD FR-006 |
| Dependency | ITK RegionGrowing |

**Description**: The system shall segment using seed point-based region growing algorithm.

**Specification** (Ref: REF-001):

**Connected Threshold**:
- **Filter**: `itk::ConnectedThresholdImageFilter`
- **Input**: Seed point (3D index), Lower/Upper threshold
- **Output**: Binary mask

**Confidence Connected**:
- **Filter**: `itk::ConfidenceConnectedImageFilter`
- **Parameters**:
  - Multiplier: Standard deviation multiplier (default 2.5)
  - Iterations: 5 (default)
  - Initial Neighborhood Radius: 2 (default)

**User Interaction**:
- Click in MPR view to set seed point
- Physical coordinates → index coordinates conversion required

---

#### SRS-FR-022: Level Set Segmentation
**Traces to**: PRD FR-006.5

| Attribute | Value |
|-----------|-------|
| Priority | P2 (Medium) |
| Source | PRD FR-006 |
| Dependency | ITK LevelSets |

**Description**: The system shall apply Level Set-based segmentation algorithm.

**Specification** (Ref: REF-001):
- **Pipeline**:
  1. Gradient Magnitude (`itk::GradientMagnitudeRecursiveGaussianImageFilter`)
  2. Sigmoid Feature (`itk::SigmoidImageFilter`)
  3. Fast Marching (Initial Level Set) (`itk::FastMarchingImageFilter`)
  4. Geodesic Active Contour (`itk::GeodesicActiveContourLevelSetImageFilter`)
  5. Binary Thresholding

**Parameters**:
- Propagation Scaling: 1.0 (default)
- Curvature Scaling: 1.0 (default)
- Advection Scaling: 1.0 (default)
- Maximum RMS Error: 0.02
- Maximum Iterations: 800

---

#### SRS-FR-042: Watershed Segmentation
**Traces to**: PRD FR-006.6

| Attribute | Value |
|-----------|-------|
| Priority | P2 (Medium) |
| Source | PRD FR-006 |
| Dependency | ITK Watersheds |

**Description**: The system shall apply watershed transform-based segmentation algorithm.

**Specification** (Ref: REF-001, REF-004):
- **Pipeline**:
  1. Gradient Magnitude (`itk::GradientMagnitudeImageFilter`)
  2. Watershed Transform (`itk::WatershedImageFilter`)
- **Parameters**:
  - Threshold: 0.0 ~ 1.0 (minimum object size, default 0.01)
  - Level: 0.0 ~ 1.0 (merge level for over-segmentation control, default 0.1)
- **Output**: Labeled image (`itk::Image<unsigned long, 3>`)

**Use Case**: Automatic region splitting for complex tissue boundaries

---

#### SRS-FR-023: Manual Segmentation Tools
**Traces to**: PRD FR-006.7 ~ FR-006.12

| Attribute | Value |
|-----------|-------|
| Priority | P1 (High) |
| Source | PRD FR-006 |
| Dependency | React Canvas / SVG Overlay, VTK / ITK |

**Description**: The system shall provide drawing tools for manual segmentation.

**Tools**:

| Tool | Description | Interaction |
|------|-------------|-------------|
| **Brush** | Draw with circular/square brush | Click & Drag |
| **Eraser** | Remove segmentation region | Click & Drag |
| **Fill** | Fill closed region | Click |
| **Freehand** | Draw freehand curve | Click & Drag |
| **Polygon** | Polygon ROI | Click (add vertex) + Double-click (complete) |
| **Smart Scissors** | Edge tracking (LiveWire) | Click (anchor) + Move (track) |

**Brush Parameters**:
- Size: 1px ~ 50px
- Shape: Circle, Square

---

#### SRS-FR-024: Multi-Label Segmentation
**Traces to**: PRD FR-006.13 ~ FR-006.18

| Attribute | Value |
|-----------|-------|
| Priority | P1 (High) |
| Source | PRD FR-006 |
| Dependency | SRS-FR-020 ~ SRS-FR-023 |

**Description**: The system shall segment and manage multiple organs/tissues simultaneously.

**Specification**:

**Label Management**:
- Label ID: 1 ~ 255 (0 is background)
- Label properties: name, color (RGBA), visibility
- Active label selection (current editing target)

**Data Structure**:
```cpp
struct SegmentationLabel {
    uint8_t id;
    std::string name;
    std::array<uint8_t, 4> color; // RGBA
    bool visible;
};
```

**Storage Format**:
- NRRD (.nrrd) - recommended
- NIfTI (.nii, .nii.gz)
- ITK MetaImage (.mha, .mhd)

---

#### SRS-FR-025: Morphological Post-Processing
**Traces to**: PRD FR-006.19 ~ FR-006.25

| Attribute | Value |
|-----------|-------|
| Priority | P1 (High) |
| Source | PRD FR-006 |
| Dependency | ITK MathematicalMorphology |

**Description**: The system shall apply morphological operations to segmentation results.

**Operations** (Ref: REF-004):

| Operation | Filter | Effect |
|-----------|--------|--------|
| **Opening** | `itk::BinaryMorphologicalOpeningImageFilter` | Remove small protrusions |
| **Closing** | `itk::BinaryMorphologicalClosingImageFilter` | Fill small holes |
| **Dilation** | `itk::BinaryDilateImageFilter` | Expand region |
| **Erosion** | `itk::BinaryErodeImageFilter` | Shrink region |
| **Fill Holes** | `itk::BinaryFillholeImageFilter` | Fill internal holes |
| **Island Removal** | `itk::BinaryShapeKeepNObjectsImageFilter` | Remove small connected components |

**Structuring Element**:
- Type: Ball (sphere in 3D)
- Radius: 1 ~ 10 voxels (user configurable)

---

### 2.7 Measurement

#### SRS-FR-026: Linear Measurement
**Traces to**: PRD FR-007.1 ~ FR-007.5

| Attribute | Value |
|-----------|-------|
| Priority | P1 (High) |
| Source | PRD FR-007 |
| Dependency | VTK Widgets |

**Description**: The system shall measure distance between two points.

**Specification**:

**Distance Measurement**:
- Widget: `vtkDistanceWidget` or `vtkLineWidget2`
- Unit: mm (based on DICOM Pixel Spacing)
- Precision: 2 decimal places

**Angle Measurement**:
- Widget: `vtkAngleWidget`
- Unit: degrees (°)
- Specify 3 points (vertex is the angle point)

**Annotation Display**:
- Overlay measurement results on screen
- User configurable font size and color

---

#### SRS-FR-027: Area Measurement (ROI)
**Traces to**: PRD FR-007.6 ~ FR-007.10

| Attribute | Value |
|-----------|-------|
| Priority | P1 (High) |
| Source | PRD FR-007 |
| Dependency | VTK Widgets |

**Description**: The system shall measure area inside 2D ROI.

**ROI Types**:

| Type | Widget | Calculation |
|------|--------|-------------|
| Ellipse | `vtkEllipseWidget` | π × a × b |
| Rectangle | `vtkBorderWidget` | width × height |
| Polygon | `vtkContourWidget` | Shoelace formula |
| Freehand | `vtkContourWidget` | Polygon approximation |

**Output**:
- Area: mm²
- Perimeter: mm

---

#### SRS-FR-028: ROI Statistics
**Traces to**: PRD FR-007.15 ~ FR-007.20

| Attribute | Value |
|-----------|-------|
| Priority | P1 (High) |
| Source | PRD FR-007 |
| Dependency | ITK LabelStatistics |

**Description**: The system shall calculate statistics within ROI or segmented regions.

**Statistics** (Ref: REF-004):
- **Mean**: Average HU/signal intensity
- **Standard Deviation**: Standard deviation
- **Minimum/Maximum**: Min/max values
- **Median**: Median value
- **Pixel/Voxel Count**: Number of pixels/voxels

**Implementation**:
```cpp
using LabelStatisticsFilterType = itk::LabelStatisticsImageFilter<
    ImageType, MaskImageType>;
auto labelStatistics = LabelStatisticsFilterType::New();
labelStatistics->SetInput(image);
labelStatistics->SetLabelInput(labelImage);
labelStatistics->Update();

double mean = labelStatistics->GetMean(labelValue);
double stdDev = labelStatistics->GetSigma(labelValue);
```

**Histogram**:
- Display histogram (browser SVG/Canvas chart in web client or VTK Charts)
- Bin count: automatic or user specified

---

#### SRS-FR-029: Volume Measurement
**Traces to**: PRD FR-007.11 ~ FR-007.14

| Attribute | Value |
|-----------|-------|
| Priority | P1 (High) |
| Source | PRD FR-007 |
| Dependency | SRS-FR-024 |

**Description**: The system shall calculate 3D volume of segmented regions.

**Calculation** (Ref: REF-004):
```
Volume (mm³) = Voxel Count × (Spacing[0] × Spacing[1] × Spacing[2])
Volume (cm³) = Volume (mm³) / 1000
Volume (mL) = Volume (cm³)  // 1 cm³ = 1 mL
```

**Output**:
- Volume: mm³, cm³, mL
- For multiple labels: Volume comparison table per label

---

#### SRS-FR-030: Advanced Quantitative Analysis
**Traces to**: PRD FR-007.21 ~ FR-007.25

| Attribute | Value |
|-----------|-------|
| Priority | P2 (Medium) |
| Source | PRD FR-007 |
| Dependency | ITK ShapeLabelMap |

**Description**: The system shall analyze advanced morphological characteristics of segmented regions.

**Metrics** (Ref: REF-004):

| Metric | Description | Formula |
|--------|-------------|---------|
| Surface Area | Surface area (mm²) | `vtkFlyingEdges3D` → mesh area |
| Sphericity | Sphericity | (π^(1/3) × (6V)^(2/3)) / A |
| Elongation | Elongation ratio | (major axis) / (minor axis) |
| Centroid | Center of mass | Σ(position × intensity) / Σ(intensity) |
| Principal Axes | Principal axis directions | PCA on voxel positions |

**Implementation**:
- Use `itk::ShapeLabelMap` and `itk::BinaryImageToShapeLabelMapFilter`

---

### 2.8 ROI Management

#### SRS-FR-031: ROI List Management
**Traces to**: PRD FR-012.1 ~ FR-012.8

| Attribute | Value |
|-----------|-------|
| Priority | P1 (High) |
| Source | PRD FR-012 |
| Dependency | Web Client `MeasurementPanel` + Server `measurement_routes` |

**Description**: The system shall manage all created ROIs in a list.

**Features**:
- ROI list panel (TreeView or TableView)
- Edit ROI name (double-click)
- Change ROI color (Color picker)
- Show/hide toggle (checkbox)
- Delete ROI (Delete key or button)
- Copy/paste ROI (to other slices)

**ROI Serialization Formats**:

| Format | Extension | Use Case |
|--------|-----------|----------|
| JSON | .json | General purpose, editable |
| CSV | .csv | Spreadsheet compatible |
| DICOM SR | .dcm | PACS storage |

---

### 2.9 Analysis Report

#### SRS-FR-032: Report Generation
**Traces to**: PRD FR-013.1 ~ FR-013.6

| Attribute | Value |
|-----------|-------|
| Priority | P2 (Medium) |
| Source | PRD FR-013 |
| Dependency | `export_service` (`ReportGenerator`, `DicomSRWriter`) |

**Description**: The system shall generate documented reports of analysis results.

**Report Contents**:
1. **Header**: Patient information, exam date, modality
2. **Segmentation Summary**: Volume, mean values, surface area per label
3. **Measurement Results**: List of ROI measurements
4. **Screenshots**: Key view screenshots

**Export Formats**:

| Format | Library | Features |
|--------|---------|----------|
| PDF / HTML | `ReportGenerator` (`export_service`) | Print-ready clinical summaries |
| JSON / CSV | `MeasurementSerializer` (`nlohmann::json`) | Data analysis |
| DICOM SR | `DicomSRWriter` + `pacs_system` | PACS storage |

---

### 2.10 DR/CR 2D Viewing

#### SRS-FR-033: 2D Image Display
**Traces to**: PRD FR-008.1 ~ FR-008.6

| Attribute | Value |
|-----------|-------|
| Priority | P2 (Medium) |
| Source | PRD FR-008 |
| Dependency | VTK ImagingCore |

**Description**: The system shall display single-frame DICOM images (DR, CR) in 2D.

**Features**:
- `vtkImageViewer2` based 2D viewer
- Window/Level adjustment (mouse drag)
- Zoom/Pan (mouse wheel, drag)
- Rotation (90° steps, free rotation)
- Flip (horizontal, vertical)
- Grid View (multiple image comparison)

---

### 2.11 PACS Integration

#### SRS-FR-034: DICOM C-ECHO
**Traces to**: PRD FR-010.1

| Attribute | Value |
|-----------|-------|
| Priority | P1 (High) |
| Source | PRD FR-010 |
| Dependency | pacs_system/network |

**Description**: The system shall test connectivity with PACS server.

**Specification**:
- C-ECHO SCU functionality implementation
- Verification SOP Class (1.2.840.10008.1.1)

---

#### SRS-FR-035: DICOM C-FIND
**Traces to**: PRD FR-010.2

| Attribute | Value |
|-----------|-------|
| Priority | P1 (High) |
| Source | PRD FR-010 |
| Dependency | pacs_system/services |

**Description**: The system shall search for patient/study/series/images on PACS server.

**Query Levels**:

| Level | SOP Class UID |
|-------|---------------|
| Patient | 1.2.840.10008.5.1.4.1.2.1.1 |
| Study | 1.2.840.10008.5.1.4.1.2.2.1 |
| Series | Included in Study |
| Image | Included in Series |

**Search Fields**:
- Patient Name (partial match with *)
- Patient ID
- Study Date (range)
- Modality
- Accession Number

---

#### SRS-FR-036: DICOM C-MOVE
**Traces to**: PRD FR-010.3

| Attribute | Value |
|-----------|-------|
| Priority | P1 (High) |
| Source | PRD FR-010 |
| Dependency | pacs_system/services |

**Description**: The system shall retrieve images from PACS server.

**Specification**:
- C-MOVE SCU functionality
- Progress display (Pending status handling)
- Requires receive SCP (SRS-FR-037)

---

#### SRS-FR-037: DICOM C-STORE SCP
**Traces to**: PRD FR-010.4

| Attribute | Value |
|-----------|-------|
| Priority | P1 (High) |
| Source | PRD FR-010 |
| Dependency | pacs_system/services |

**Description**: The system shall receive DICOM images transmitted from external sources.

**Specification** (Ref: REF-005):
- Storage SCP implementation
- Supported SOP Classes: CT, MRI, Secondary Capture, etc.
- Receive callback: Auto-load or notification on image receive

---

#### SRS-FR-038: PACS Server Configuration
**Traces to**: PRD FR-010.5

| Attribute | Value |
|-----------|-------|
| Priority | P1 (High) |
| Source | PRD FR-010 |
| Dependency | `nlohmann_json`, `PacsConfigManager` |

**Description**: The system shall manage PACS server connection information.

**Configuration Parameters**:
- AE Title (Calling)
- AE Title (Called)
- Host (IP or hostname)
- Port (default: 104)
- Description (optional)

**Storage**: JSON configuration persisted via `PacsConfigManager` (`nlohmann::json`)

---

### 2.12 User Interface

#### SRS-FR-039: Web Application Layout
**Traces to**: PRD FR-011.1 ~ FR-011.6

| Attribute | Value |
|-----------|-------|
| Priority | P1 (High) |
| Source | PRD FR-011 |
| Dependency | React 18 / TypeScript / Vite + Zustand (`client/`) |

**Description**: The system shall configure the browser-based clinical workspace layout.

**Components**:
- **TopBar**: Study/PACS controls, layout presets (`1x1`, `2x2`), export, and session actions
- **SidePanel (`PatientBrowser` / `SeriesList`)**: Patient/Study/Series navigation (left)
- **Main Viewport (`ViewportGrid` / `RemoteViewport`)**: Offscreen 2D/3D WebSocket v2 `<canvas>` views + `MeasurementOverlay` (center)
- **Tool Panels (`Panels`)**: Segmentation, measurement, 4D Flow, overlay, and report controls (right)
- **StatusBar**: Active study, session ID, FPS/latency, and cursor HU telemetry (bottom)

**Features**:
- Collapsible responsive panel layout (`SidePanel`, `ViewportGrid`)
- Client state persistence (Zustand stores) and render session restoration (`/api/v1/sessions`)
- Cross-platform modern browser viewport responsiveness
- Dark clinical theme default support

---

#### SRS-FR-040: Keyboard Shortcuts
**Traces to**: PRD FR-011.4

| Attribute | Value |
|-----------|-------|
| Priority | P1 (High) |
| Source | PRD FR-011 |
| Dependency | Browser Keyboard Event Handlers (`client/`) |

**Default Shortcuts**:

| Action | Shortcut |
|--------|----------|
| Open File | Ctrl+O |
| Save | Ctrl+S |
| Undo | Ctrl+Z |
| Redo | Ctrl+Y |
| Zoom In | + |
| Zoom Out | - |
| Reset View | R |
| Next Slice | PgDn / Mouse Wheel Down |
| Previous Slice | PgUp / Mouse Wheel Up |
| Toggle Crosshair | C |
| Toggle Annotations | A |

### 2.13 4D Flow MRI

#### SRS-FR-043: 4D Flow DICOM Parsing
**Traces to**: PRD FR-014.1, FR-014.2

| Attribute | Value |
|-----------|-------|
| Priority | P1 (High) |
| Source | PRD FR-014 |
| Dependency | GDCM, pacs_system |

**Description**: The system shall parse vendor-specific 4D Flow MRI DICOM series and identify velocity-encoded components per cardiac phase.

**Specification** (Ref: REF-004):

**Vendor Detection**:
- Check DICOM tag (0018,0020) Scanning Sequence for "PC" (Phase Contrast)
- Check DICOM tag (0018,9014) Phase Contrast for "YES"
- Check DICOM tag (0008,0008) Image Type for "P" (phase) or "VELOCITY"

**Vendor-Specific Parsing**:

| Vendor | IOD Type | Velocity Tag | VENC Tag |
|--------|----------|-------------|----------|
| Siemens | Enhanced MR | (0051,1014) | (0018,9197) |
| Philips | Classic MR | (2005,1071) scale slope | (0018,9197) |
| GE | Classic MR | (0019,10cc) | (0019,10cc) partial |

**Output**:
- Frame sorting into (cardiac_phase × velocity_component) matrix
- Velocity component classification: Magnitude, Vx, Vy, Vz
- VENC value extraction (cm/s)
- Cardiac phase count and temporal resolution (ms)

---

#### SRS-FR-044: Velocity Field Assembly
**Traces to**: PRD FR-014.3

| Attribute | Value |
|-----------|-------|
| Priority | P1 (High) |
| Source | PRD FR-014 |
| Dependency | ITK ImageIO, ITK ComposeImageFilter |

**Description**: The system shall assemble 3D velocity vector fields from velocity-encoded DICOM components with VENC scaling.

**Specification** (Ref: REF-001):

**ITK Pipeline**:
```
itk::ImageSeriesReader<Image<float,3>> (per component: Vx, Vy, Vz)
    → itk::ComposeImageFilter<Image<float,3>, VectorImage<float,3>>
    → VelocityPhase { velocityField, magnitudeImage, phaseIndex, triggerTime }
```

**VENC Scaling**:
- Signed phase images: `velocity = (pixel_value / max_possible_value) × VENC`
- Unsigned phase images: `velocity = ((pixel_value - midpoint) / midpoint) × VENC`
- Where: `max_possible_value = 2^(bits_stored - 1)`, `midpoint = 2^(bits_stored - 1)`

**Input**: Sorted DICOM frames from SRS-FR-043
**Output**: `itk::VectorImage<float, 3>` per cardiac phase (3-component: Vx, Vy, Vz)

---

#### SRS-FR-045: Phase Correction
**Traces to**: PRD FR-014.4

| Attribute | Value |
|-----------|-------|
| Priority | P1 (High) |
| Source | PRD FR-014 |
| Dependency | ITK Statistics, Eigen (least-squares) |

**Description**: The system shall apply velocity aliasing unwrap, eddy current correction, and Maxwell term correction to raw 4D Flow velocity data.

**Specification** (Ref: REF-001):

**Velocity Aliasing Unwrap**:
- Detect phase wraps where `|V[i] - V[neighbor]| > threshold × VENC`
- Apply Laplacian-based 3D phase unwrapping
- Threshold default: 0.8 × VENC

**Eddy Current Correction**:
1. Create stationary tissue mask from magnitude image (Otsu threshold + erosion)
2. Fit 2nd-order polynomial to velocity in stationary regions: `V_bg(x,y,z) = a₀ + a₁x + a₂y + a₃z + a₄xy + ...`
3. Subtract polynomial background: `V_corrected = V_raw - V_bg`

**Maxwell Term Correction**:
- Compute concomitant gradient phase: `Δφ = γ/(4B₀) × ∫(G²_cross) dt`
- Requires gradient amplitude from DICOM (0018,9089) or (0019,10e0)
- Apply only when sequence parameters are available

**Input**: `itk::VectorImage<float, 3>` from SRS-FR-044
**Output**: Corrected `itk::VectorImage<float, 3>` (each correction independently configurable)

---

#### SRS-FR-046: Flow Visualization
**Traces to**: PRD FR-014.5, FR-014.6, FR-014.7, FR-014.8

| Attribute | Value |
|-----------|-------|
| Priority | P1 (High) |
| Source | PRD FR-014 |
| Dependency | VTK StreamTracer, VTK ParticleTracer, VTK Glyph3D |

**Description**: The system shall render 4D Flow velocity fields as streamlines, pathlines, and vector glyphs with configurable color mapping.

**Specification** (Ref: REF-002):

**Streamline Pipeline**:
```
vtkImageData (from ITK-VTK bridge)
    → vtkPointSource (seed points on user-defined plane/surface)
    → vtkStreamTracer (integrator: vtkRungeKutta45)
        MaximumPropagation, TerminalSpeed=0.1 cm/s
    → vtkTubeFilter (radius=0.5mm, sides=8)
    → vtkPolyDataMapper → vtkActor
```

**Pathline Pipeline**:
```
std::vector<VelocityPhase> → vtkTemporalDataSet
    → vtkParticleTracer (time-dependent integration)
    → vtkTubeFilter → vtkPolyDataMapper → vtkActor
```

**Vector Glyph Pipeline**:
```
vtkImageData (subsampled by skipFactor=4)
    → vtkGlyph3D (source: vtkArrowSource, orient=true, scaleByVector)
    → vtkPolyDataMapper → vtkActor
```

**Color Mapping Modes**:

| Mode | Scalar Range | Colormap |
|------|-------------|----------|
| Velocity Magnitude | [0, VENC] | Rainbow/Jet |
| Velocity Component | [-VENC, VENC] | Diverging (blue-white-red) |
| Flow Direction | RGB encoding | Direction-to-RGB |
| Trigger Time | [0, RR_interval] | Sequential (viridis) |

**Input**: `itk::VectorImage<float, 3>`, seed geometry (plane, surface, or volume bounds)
**Output**: `vtkActor` for renderer integration

---

#### SRS-FR-047: Flow Quantification
**Traces to**: PRD FR-014.12 ~ FR-014.21

| Attribute | Value |
|-----------|-------|
| Priority | P1 (High) / P2 (Medium) for advanced metrics |
| Source | PRD FR-014 |
| Dependency | VTK Cutter, ITK Statistics |

**Description**: The system shall compute quantitative hemodynamic measurements from 4D Flow velocity data.

**Specification** (Ref: REF-001, REF-002):

**Flow Rate Calculation (P1)**:
- Define measurement plane: center point + normal vector, or 3 points
- Extract through-plane velocity: `V_through = V(P) · n` (dot product with plane normal)
- Integrate within vessel contour: `FlowRate = Σ V_through[i] × ΔA[i]` (mL/s)
- Auto-detect vessel boundary from magnitude thresholding

**Time-Velocity Curve (P1)**:
- Compute mean/max velocity and flow rate per cardiac phase
- Stroke volume = integral of positive flow rates × temporal resolution (mL)
- Regurgitant volume = integral of negative flow rates × temporal resolution (mL)
- Regurgitant fraction = regurgitant volume / stroke volume × 100 (%)

**Pressure Gradient (P2)**:
- Simplified Bernoulli: `ΔP = 4 × V²_max` (mmHg, when V in m/s)

**Wall Shear Stress (P2)**:
- `WSS = μ × (∂V/∂n)|_wall` where μ = 0.004 Pa·s (blood viscosity)
- Sample velocity at 1-2 voxels from vessel wall along inward normal
- Time-Averaged WSS (TAWSS): `TAWSS = (1/N) × Σ |τ_wall[phase_i]|`

**Oscillatory Shear Index (P2)**:
- `OSI = 0.5 × (1 - |Σ τ_wall[i]| / Σ |τ_wall[i]|)`, range [0, 0.5]

**Turbulent Kinetic Energy (P2)**:
- `TKE = 0.5 × (σ²_Vx + σ²_Vy + σ²_Vz)` where σ² = temporal variance per voxel

**Input**: Corrected `itk::VectorImage<float, 3>`, measurement plane, vessel contour
**Output**: `FlowMeasurement`, `TimeVelocityCurve`, `WSSResult` data structures; CSV export

---

#### SRS-FR-048: Temporal Navigation
**Traces to**: PRD FR-014.9, FR-014.10, FR-014.11

| Attribute | Value |
|-----------|-------|
| Priority | P1 (High) |
| Source | PRD FR-014 |
| Dependency | C++ `std::chrono`, `WebSocketFrameStreamer` / React timer |

**Description**: The system shall provide cardiac phase navigation with cine playback, sliding window memory management, and ECG-gated timeline display.

**Specification** (Ref: REF-007):

**Sliding Window Cache**:
- Window size: 5 phases (current ± 2)
- LRU eviction policy when cache exceeds window size
- Background prefetch thread for adjacent phases
- Memory budget per phase (256×256×64, 3 components): ~50 MB → 5 phases = ~250 MB

**Cine Playback**:
- Playback controls: play, pause, stop
- Configurable frame rate: 1-30 fps (default 15)
- Playback speed: 0.5x, 1x, 2x, 4x multipliers
- Loop mode: continuous cycling through all phases
- Phase transition latency: ≤50 ms (cached), ≤500 ms (uncached)

**Timeline Display**:
- Phase slider with current phase indicator
- ECG-gated markers: systole/diastole boundaries (P2)
- Cache status indicator: visual display of cached vs. uncached phases

**Input**: `std::vector<VelocityPhase>` via `PhaseCache`
**Output**: Current phase index, playback state updates (REST / WebSocket events)

### 2.14 Enhanced DICOM IOD Support

#### SRS-FR-049: Enhanced Multi-Frame DICOM Parser
**Traces to**: PRD FR-015.1 ~ FR-015.6

| Attribute | Value |
|-----------|-------|
| Priority | P0 (Critical) |
| Source | PRD FR-015 |
| Dependency | pacs_system, GDCM |

**Description**: The system shall parse Enhanced (multi-frame) DICOM IODs where a single file contains multiple image frames with shared and per-frame metadata.

**Specification**:

**Supported Enhanced SOP Classes**:

| SOP Class | UID | Use |
|-----------|-----|-----|
| Enhanced CT Image Storage | 1.2.840.10008.5.1.4.1.1.2.1 | Modern CT scanners |
| Enhanced MR Image Storage | 1.2.840.10008.5.1.4.1.1.4.1 | Modern MR scanners |
| Enhanced XA Image Storage | 1.2.840.10008.5.1.4.1.1.12.1.1 | Angiography |

**Multi-Frame Parsing**:
- Read NumberOfFrames (0028,0008) to determine frame count
- Parse SharedFunctionalGroupsSequence (5200,9229) for common metadata
- Parse PerFrameFunctionalGroupsSequence (5200,9230) for per-frame metadata
- Extract per-frame: Image Position, Image Orientation, Pixel Value Transformation, Frame Content

**Frame Ordering**:
- Parse DimensionIndexSequence (0020,9222) for multi-dimensional frame organization
- Support dimension indices: Stack ID, In-Stack Position, Temporal Position, etc.
- Sort frames by dimension indices for correct spatial/temporal ordering

**Pixel Data Extraction**:
- Extract individual frames from concatenated pixel data using frame offset table
- Handle both encapsulated (compressed) and native (uncompressed) multi-frame pixel data
- Support Basic Offset Table and Extended Offset Table

**Backward Compatibility**:
- Auto-detect Enhanced vs. Classic IOD by SOP Class UID
- Route to existing `DicomLoader` for Classic IODs
- Route to new `EnhancedDicomParser` for Enhanced IODs

**Input**: DICOM file path
**Output**: Vector of frame images with per-frame metadata, or assembled 3D/4D volume

---

### 2.15 Cardiac CT Analysis

#### SRS-FR-050: ECG-Gated Cardiac Phase Separation
**Traces to**: PRD FR-016.1 ~ FR-016.4

| Attribute | Value |
|-----------|-------|
| Priority | P1 (High) |
| Source | PRD FR-016 |
| Dependency | SRS-FR-049 (Enhanced IOD), SRS-FR-002 (Series Assembly) |

**Description**: The system shall detect ECG-gated cardiac CT series and separate multi-phase data into individual cardiac phase volumes.

**Specification**:

**ECG Gating Detection**:
- Check Trigger Time (0018,1060) presence
- Check Cardiac Synchronization Technique (0018,9037): PROSPECTIVE, RETROSPECTIVE
- Check Nominal Percentage of Cardiac Phase (0018,9241)

**Phase Separation Algorithm**:
```cpp
struct CardiacPhaseInfo {
    int phaseIndex;
    double triggerTime;        // ms from R-wave
    double nominalPercentage;  // % of R-R interval
    std::string phaseLabel;    // e.g., "75% diastole"
};
```
- Group slices by Trigger Time or Nominal Percentage of Cardiac Phase
- Build separate 3D volumes per cardiac phase
- Maintain slice ordering within each phase

**Best Phase Selection**:
- Diastole (default): ~70-80% of R-R interval (least cardiac motion)
- Systole: ~35-45% of R-R interval
- User-selectable phase with preview

**Temporal Navigation**:
- Reuse `TemporalNavigator` pattern from 4D Flow module (SRS-FR-048)
- Sliding window cache for memory-efficient multi-phase browsing
- Cine playback across cardiac phases

**Input**: ECG-gated cardiac CT series (Classic or Enhanced IOD)
**Output**: Vector of phase-separated `itk::Image<short, 3>` volumes with CardiacPhaseInfo

---

#### SRS-FR-051: Coronary CTA Analysis
**Traces to**: PRD FR-016.5 ~ FR-016.8

| Attribute | Value |
|-----------|-------|
| Priority | P1 (High) |
| Source | PRD FR-016 |
| Dependency | SRS-FR-050 (Phase Separation), SRS-FR-012 (Surface Rendering) |

**Description**: The system shall extract coronary artery centerlines and provide Curved Planar Reformation (CPR) views for stenosis assessment.

**Specification**:

**Centerline Extraction Pipeline**:
1. Vessel enhancement: `itk::HessianRecursiveGaussianImageFilter` → eigenvalue analysis (Frangi vesselness)
2. Seed point selection: User clicks on coronary ostium in MPR view
3. Path tracking: Fast marching or minimal path extraction along vesselness ridge
4. Centerline smoothing: B-spline fitting

**Curved Planar Reformation (CPR)**:
- Straightened CPR: Unfold vessel along centerline onto a flat 2D plane
- Cross-sectional CPR: Perpendicular slices at regular intervals along centerline
- Stretched CPR: Preserve proportional distances along path

**Vessel Measurements**:
- Cross-sectional area at any point along centerline
- Minimum lumen diameter
- Stenosis percentage: `(1 - Dmin/Dref) × 100%`
- Length measurement along centerline

**Input**: Best-phase cardiac CT volume, user-defined seed point(s)
**Output**: Centerline path, CPR view actors, measurement results

---

#### SRS-FR-052: Calcium Scoring
**Traces to**: PRD FR-016.9 ~ FR-016.12

| Attribute | Value |
|-----------|-------|
| Priority | P1 (High) |
| Source | PRD FR-016 |
| Dependency | SRS-FR-004 (HU Conversion) |

**Description**: The system shall compute Agatston calcium score from non-contrast cardiac CT acquisitions.

**Specification**:

**Agatston Score Algorithm**:
1. Threshold: Identify voxels ≥ 130 HU
2. Connected component analysis: Group adjacent calcified voxels into lesions
3. For each lesion:
   - Measure peak HU density
   - Assign density weighting factor:
     | Peak HU | Weight Factor |
     |---------|--------------|
     | 130-199 | 1 |
     | 200-299 | 2 |
     | 300-399 | 3 |
     | ≥ 400 | 4 |
   - Score = Area (mm²) × Weight Factor
4. Total Agatston Score = sum of all lesion scores

**Per-Artery Scoring**:
- ROI-based assignment: User draws or auto-detects artery territories
- Arteries: LAD (Left Anterior Descending), LCx (Left Circumflex), RCA (Right Coronary Artery), LM (Left Main)

**Risk Classification**:

| Agatston Score | Risk Category |
|---------------|---------------|
| 0 | No identifiable disease |
| 1-10 | Minimal |
| 11-100 | Mild |
| 101-400 | Moderate |
| > 400 | Severe |

**Alternative Scores**:
- Volume Score: Sum of calcified voxel volumes (mm³)
- Mass Score: Sum of (mean_HU × volume × calibration_factor) per lesion

**Input**: Non-contrast cardiac CT `itk::Image<short, 3>`, slice thickness
**Output**: `CalciumScoreResult` { totalAgatston, perArteryScores, riskCategory, volumeScore }

---

### 2.16 Cine MRI

#### SRS-FR-053: Cine MRI Temporal Display
**Traces to**: PRD FR-017.1 ~ FR-017.4

| Attribute | Value |
|-----------|-------|
| Priority | P2 (Medium) |
| Source | PRD FR-017 |
| Dependency | SRS-FR-002 (Series Assembly), SRS-FR-048 (Temporal Navigation pattern) |

**Description**: The system shall detect, organize, and display multi-phase cine MRI series with temporal playback.

**Specification**:

**Cine MRI Series Detection**:
- Check for multiple Trigger Times (0018,1060) within same series
- Check Temporal Position Index (0020,9128) or Temporal Position Identifier (0020,0100)
- Modality = "MR" with cardiac acquisition context

**Series Organization**:
```cpp
struct CineSeriesInfo {
    int phaseCount;
    int sliceCount;
    double temporalResolution;    // ms between phases
    std::string orientation;      // "SA" (short-axis), "2CH", "3CH", "4CH"
    std::vector<double> triggerTimes;
};
```

**View Reconstruction**:
- Short-axis (SA) stack: Multiple parallel slices from base to apex
- Long-axis views: 2-chamber (2CH), 3-chamber (3CH), 4-chamber (4CH)
- Auto-detect orientation from Image Orientation Patient (0020,0037)

**Temporal Display**:
- Reuse TemporalNavigator from SRS-FR-048
- Phase slider, cine playback, configurable frame rate
- Synchronized multi-view: SA and LA views play in phase sync

**Input**: Multi-phase cine MRI DICOM series
**Output**: Organized phase volumes with temporal playback controls

---

#### SRS-FR-054: Data Export Service

**Traces to**: PRD FR-018

| Sub-ID | Requirement | Description |
|--------|-------------|-------------|
| SRS-FR-054.1 | Multi-format image export | Export volumetric data in NRRD format with full metadata preservation; export as DICOM series with proper SOP Instance UID generation |
| SRS-FR-054.2 | 3D mesh export | Export surface meshes in STL (binary and ASCII modes), OBJ (with material files), and PLY formats; support coordinate system transformation |
| SRS-FR-054.3 | Measurement serialization | Serialize measurement data to JSON (with schema validation) and CSV (tabular format); support batch export of all measurements |
| SRS-FR-054.4 | DICOM Structured Report | Generate DICOM SR IOD compliant reports with measurement references and coded terminology |
| SRS-FR-054.5 | CFD interoperability export | Export velocity fields and mesh data in Ensight Gold format for external CFD analysis tools |
| SRS-FR-054.6 | Research data export | Export analysis results in MATLAB .mat v5 format including velocity fields, segmentation masks, and measurement data |
| SRS-FR-054.7 | Video generation | Generate video files (AVI/MP4/MOV) from temporal sequences with configurable FPS (1-60), codec selection, and optional overlay rendering |
| SRS-FR-054.8 | Report generation | Generate medical imaging reports in PDF and HTML formats with customizable templates, embedded images, and measurement summaries |

#### SRS-FR-055: Advanced Segmentation Tools

**Traces to**: PRD FR-006

| Sub-ID | Requirement | Description |
|--------|-------------|-------------|
| SRS-FR-055.1 | Centerline Tracing | Extract vessel centerline between two user-defined seed points using minimal path algorithm on vesselness-enhanced image |
| SRS-FR-055.2 | Level Tracing | Generate contour by following intensity edge boundary from a seed point; output closed contour at iso-intensity level |
| SRS-FR-055.3 | Hollow Tool | Create hollow shell from solid segmentation mask with user-configurable wall thickness (1-10 voxels) |
| SRS-FR-055.4 | Mask Smoothing | Smooth binary segmentation masks using morphological opening/closing with configurable kernel radius |
| SRS-FR-055.5 | Slice Interpolation | Interpolate segmentation masks between annotated slices using morphological interpolation algorithm |
| SRS-FR-055.6 | Mask Boolean Operations | Perform union, intersection, difference, and XOR operations between two segmentation masks |
| SRS-FR-055.7 | Undo/Redo | Command pattern with snapshot-based undo stack; support unlimited undo depth with memory-managed snapshot pruning |

#### SRS-FR-056: Project Management

**Traces to**: PRD FR-011

| Sub-ID | Requirement | Description |
|--------|-------------|-------------|
| SRS-FR-056.1 | Project file format | Define .flo project file format as ZIP-based container with manifest, settings, and data references |
| SRS-FR-056.2 | Project save | Persist patient info, DICOM file references, display settings (window/level, presets), view state (camera, layout), velocity fields, segmentation masks, and analysis results |
| SRS-FR-056.3 | Project load | Restore complete application state from .flo project file with validation of referenced DICOM data availability |
| SRS-FR-056.4 | Recent projects | Maintain list of recently opened projects with quick access from File menu and intro page |

---

## 3. Non-Functional Requirements

### 3.1 Performance Requirements

#### SRS-NFR-001: DICOM Series Loading Time
**Traces to**: PRD NFR-001

| Attribute | Value |
|-----------|-------|
| Metric | Time to load and display |
| Target | ≤ 3 seconds |
| Condition | 512×512×300 CT volume |
| Measurement | From menu click to first render |

**Implementation Considerations**:
- Asynchronous loading (`thread_system` / `std::async`)
- Progress bar display
- Streaming loading (when possible)

---

#### SRS-NFR-002: Volume Rendering Frame Rate
**Traces to**: PRD NFR-002

| Attribute | Value |
|-----------|-------|
| Metric | Frames per second |
| Target | ≥ 30 FPS |
| Condition | Interactive rotation/zoom |
| Hardware | OpenGL 4.1+ GPU |

**Implementation Considerations**:
- GPU Ray Casting (`vtkGPUVolumeRayCastMapper`)
- LOD (Level of Detail) during interaction
- Reduced sampling distance during rotation

---

#### SRS-NFR-003: MPR Slice Navigation Response
**Traces to**: PRD NFR-003

| Attribute | Value |
|-----------|-------|
| Metric | Latency |
| Target | ≤ 100ms |
| Condition | Slice scroll with mouse wheel |

---

#### SRS-NFR-004: Memory Usage
**Traces to**: PRD NFR-004

| Attribute | Value |
|-----------|-------|
| Metric | Peak memory usage |
| Target | ≤ 2GB |
| Condition | 1GB volume data loaded |

**Implementation Considerations**:
- Maintain single data copy (ITK→VTK direct connection)
- Release unused data
- Memory mapping (large files)

---

#### SRS-NFR-005: Application Startup Time
**Traces to**: PRD NFR-005

| Attribute | Value |
|-----------|-------|
| Metric | Cold start time |
| Target | ≤ 5 seconds |
| Condition | No files opened |

---

#### SRS-NFR-021: 4D Flow Loading Time (Small Dataset)
**Traces to**: PRD NFR-016

| Attribute | Value |
|-----------|-------|
| Metric | Time to parse and assemble velocity fields |
| Target | ≤ 5 seconds |
| Condition | 4D Flow dataset ≤ 300 MB (e.g., 128×128×32, 20 phases) |
| Measurement | From file selection to first phase displayed |

---

#### SRS-NFR-022: 4D Flow Loading Time (Standard Dataset)
**Traces to**: PRD NFR-017

| Attribute | Value |
|-----------|-------|
| Metric | Time to parse and assemble velocity fields |
| Target | ≤ 15 seconds |
| Condition | 4D Flow dataset 300 MB – 2 GB (e.g., 256×256×64, 20 phases) |
| Measurement | From file selection to first phase displayed |

---

#### SRS-NFR-023: 4D Flow Loading Time (Large Dataset)
**Traces to**: PRD NFR-018

| Attribute | Value |
|-----------|-------|
| Metric | Time to load first phase with streaming |
| Target | ≤ 45 seconds |
| Condition | 4D Flow dataset 2 – 8 GB (e.g., 320×320×128, 30 phases) |
| Measurement | First phase interactive; remaining phases load in background |
| Strategy | On-demand loading with sliding window cache (SRS-FR-048) |

---

#### SRS-NFR-024: 4D Flow Memory Management
**Traces to**: PRD NFR-019

| Attribute | Value |
|-----------|-------|
| Metric | Maximum phases in RAM simultaneously |
| Target | ≤ 5 phases |
| Condition | Sliding window cache active |
| Measurement | Peak RSS during cine playback |
| Example | 256×256×64 × 3 components × float × 5 phases ≈ 250 MB |

---

#### SRS-NFR-025: Flow Visualization Frame Rate
**Traces to**: PRD NFR-020

| Attribute | Value |
|-----------|-------|
| Metric | Rendering frames per second |
| Target | ≥ 15 FPS |
| Condition | ≤ 10,000 streamline seed points |
| Measurement | VTK render window FPS counter during interaction |

---

#### SRS-NFR-026: Velocity Measurement Accuracy
**Traces to**: PRD FR-014 (implicit quality requirement)

| Attribute | Value |
|-----------|-------|
| Metric | Velocity measurement error |
| Target | ≤ 2% relative error |
| Condition | Compared to analytical phantom reference (Poiseuille flow) |
| Measurement | `|V_measured - V_analytical| / V_analytical × 100` |

#### SRS-NFR-027: Enhanced DICOM Multi-Frame Parsing Time
**Traces to**: PRD NFR-021

| Attribute | Value |
|-----------|-------|
| Metric | Time to parse and assemble volume from multi-frame DICOM |
| Target | ≤ 5 seconds |
| Condition | Enhanced CT/MR IOD with ≤ 1000 frames |
| Measurement | From file open to first volume rendered |

---

#### SRS-NFR-028: Cardiac CT Multi-Phase Loading Time
**Traces to**: PRD NFR-022

| Attribute | Value |
|-----------|-------|
| Metric | Time to load and separate ECG-gated phases |
| Target | ≤ 5 seconds |
| Condition | 10-phase cardiac CT (512×512×200 per phase) |
| Measurement | From directory scan to best-phase volume displayed |

---

#### SRS-NFR-029: Calcium Scoring Computation Time
**Traces to**: PRD NFR-023

| Attribute | Value |
|-----------|-------|
| Metric | Agatston score calculation time |
| Target | ≤ 2 seconds |
| Condition | Standard cardiac CT volume (512×512×200) |
| Measurement | From computation start to score display |

---

#### SRS-NFR-030: Coronary Centerline Extraction Time
**Traces to**: PRD NFR-024

| Attribute | Value |
|-----------|-------|
| Metric | Time from seed point to complete centerline |
| Target | ≤ 10 seconds |
| Condition | Single coronary artery branch from ostium |
| Measurement | From user seed click to centerline display |

---

### 3.2 Compatibility Requirements

#### SRS-NFR-006: Operating System Support
**Traces to**: PRD NFR-006

| OS | Minimum Version |
|----|-----------------|
| macOS (Server) | 14 (Sonoma) |
| Windows (Server) | 10 (64-bit) |
| Ubuntu (Server) | 20.04 LTS |
| Web Client | Chromium / Firefox / Safari (modern ES2020+ browsers) |

---

#### SRS-NFR-007: Graphics Requirements
**Traces to**: PRD NFR-007

| Requirement | Specification |
|-------------|---------------|
| OpenGL | 4.1+ |
| VRAM | 2GB+ (recommended 4GB) |
| GPU | Discrete GPU recommended |

---

#### SRS-NFR-008: DICOM Standard Compliance
**Traces to**: PRD NFR-008

| Standard | Parts |
|----------|-------|
| DICOM PS3 | Part 3 (IOD), Part 5 (Encoding), Part 6 (Dictionary), Part 10 (Media), Part 18 (Web) |

---

#### SRS-NFR-009: Transfer Syntax Support
**Traces to**: PRD NFR-009

See SRS-FR-003 for supported Transfer Syntax list.

---

### 3.3 Usability Requirements

#### SRS-NFR-010: Feature Accessibility
**Traces to**: PRD NFR-010

| Requirement | Target |
|-------------|--------|
| Main features access | ≤ 3 clicks |
| Tool discovery | Toolbar + Menu consistency |

---

#### SRS-NFR-011: Learning Curve
**Traces to**: PRD NFR-011

| Requirement | Target |
|-------------|--------|
| Basic operation training | ≤ 30 minutes |
| Documentation | Context-sensitive help (F1) |

---

#### SRS-NFR-012: Error Handling
**Traces to**: PRD NFR-012

| Requirement | Implementation |
|-------------|----------------|
| Error messages | Clear, actionable messages |
| Error logging | File-based log with severity levels |
| Recovery | Graceful degradation, no crash |

---

### 3.4 Security Requirements

#### SRS-NFR-013: Patient Information Anonymization
**Traces to**: PRD NFR-013

| Tags to Anonymize |
|-------------------|
| (0010,0010) Patient's Name |
| (0010,0020) Patient ID |
| (0010,0030) Patient's Birth Date |
| (0010,0040) Patient's Sex |
| (0008,0050) Accession Number |

**Implementation**: Use pacs_system anonymization module

---

#### SRS-NFR-014: PACS Communication Encryption
**Traces to**: PRD NFR-014

| Requirement | Implementation |
|-------------|----------------|
| TLS Support | pacs_system TLS 1.2+ |
| Certificate | Configurable CA certificate |

---

#### SRS-NFR-015: Local Configuration Encryption
**Traces to**: PRD NFR-015

| Data | Encryption |
|------|------------|
| PACS Credentials | AES-256 encrypted storage |
| Settings | Plain (non-sensitive) |

---

## 4. Interface Requirements

### 4.1 Software Interfaces

#### SRS-IF-001: ITK Interface
**Traces to**: REF-001, REF-003

| Component | Interface |
|-----------|-----------|
| Image Processing | `itk::Image<TPixel, VDimension>` |
| Segmentation | `itk::ImageToImageFilter` subclasses |
| VTK Bridge | `itk::ImageToVTKImageFilter`, `itk::VTKImageToImageFilter` |

---

#### SRS-IF-002: VTK Interface
**Traces to**: REF-002, REF-003

| Component | Interface |
|-----------|-----------|
| Rendering | `vtkRenderer`, `vtkRenderWindow` |
| Volume | `vtkGPUVolumeRayCastMapper`, `vtkVolume` |
| Surface | `vtkPolyDataMapper`, `vtkActor`, `vtkFlyingEdges3D` |
| Offscreen Streaming | `OffscreenRenderContext`, `FrameEncoder`, `WebSocketFrameStreamer` |

---

#### SRS-IF-003: pacs_system Interface
**Traces to**: REF-005

| Component | Interface |
|-----------|-----------|
| File I/O | `pacs::dicom_file`, `pacs::dicom_dataset` |
| Network | `pacs::association`, `pacs::query_scu`, `pacs::retrieve_scu` |
| Encoding | `pacs::codec_factory`, `pacs::transfer_syntax` |

---

### 4.2 User Interfaces

#### SRS-IF-004: Web Client UI & Server API
**Traces to**: PRD FR-011

See SRS-FR-039 for workspace layout and `/api/v1/*` + WebSocket v2 streaming interfaces.

---

### 4.3 Hardware Interfaces

#### SRS-IF-005: Graphics Hardware

| Requirement | Specification |
|-------------|---------------|
| OpenGL | 4.1 Core Profile (Server offscreen EGL / OSMesa / Cocoa) |
| Framebuffer | Off-screen GPU/CPU rendering support |
| Browser Display | HTML5 `<canvas>` + WebSocket binary v2 frame decoding |

---

## 5. Data Requirements

### 5.1 Input Data

#### SRS-DR-001: DICOM Data
**Traces to**: PRD Section 9 Appendix A

| Modality | SOP Class | Support |
|----------|-----------|---------|
| CT | CT Image Storage | Required |
| MRI | MR Image Storage | Required |
| DR | Digital X-Ray Image Storage | Required |
| CR | Computed Radiography Image Storage | Required |
| CT (Enhanced) | Enhanced CT Image Storage | Required |
| MRI (Enhanced) | Enhanced MR Image Storage | Required |
| Secondary Capture | Secondary Capture Image Storage | Required |

---

### 5.2 Output Data

#### SRS-DR-002: Export Formats

| Data Type | Formats |
|-----------|---------|
| Segmentation Mask | NRRD, NIfTI, ITK MetaImage |
| Surface Mesh | STL, PLY, OBJ |
| Measurement Data | JSON, CSV |
| Report | PDF, DICOM SR |
| Screenshot | PNG, JPEG |

---

## 6. Constraints

### 6.1 Development Constraints

#### SRS-CR-001: Technology Stack

| Component | Technology |
|-----------|------------|
| Language | C++23 (`std::expected`) |
| Build System | CMake 3.20+ |
| Server API | Crow `v1.3.5` + standalone Asio `asio-1-30-2` |
| Web Client | React `18.3.1` + TypeScript `5.5.3` + Vite `8.4.2` |
| Image Processing | ITK 5.4+ |
| Visualization | VTK 9.3+ (Offscreen, `vtkFlyingEdges3D`) |
| DICOM Processing | pacs_system (kcenon ecosystem) |

---

#### SRS-CR-002: Coding Standards

| Standard | Application |
|----------|-------------|
| C++ Core Guidelines | C++23 server & service libraries |
| TypeScript / React ESLint | Browser web client (`client/`) |
| pacs_system conventions | DICOM handling |

---

### 6.2 Regulatory Constraints

#### SRS-CR-003: Medical Device Considerations

> **Note**: The current version (v0.x.x) is for research/development purposes and is not subject to medical device certification. If medical device certification is required in the future, IEC 62304 (Medical Device Software) compliance will be necessary.

---

## 7. Traceability Matrix

### 7.1 PRD to SRS Traceability

| PRD ID | PRD Description | SRS ID(s) |
|--------|-----------------|-----------|
| FR-001.1 | DICOM series load | SRS-FR-001, SRS-FR-002 |
| FR-001.2 | Automatic slice sorting | SRS-FR-002 |
| FR-001.3 | Compression format decoding | SRS-FR-003 |
| FR-001.4 | Metadata extraction | SRS-FR-001 |
| FR-001.5 | HU value conversion | SRS-FR-004 |
| FR-002.1 | GPU Ray Casting | SRS-FR-005 |
| FR-002.2 | Color Transfer Function | SRS-FR-006 |
| FR-002.3 | Opacity Transfer Function | SRS-FR-006 |
| FR-002.4 | Presets | SRS-FR-006 |
| FR-002.5 | Lighting/Shading | SRS-FR-005 |
| FR-002.6 | Volume Clipping | SRS-FR-007 |
| FR-003.1 | Axial/Coronal/Sagittal | SRS-FR-008 |
| FR-003.2 | Slice scroll | SRS-FR-008 |
| FR-003.3 | Crosshair synchronization | SRS-FR-008 |
| FR-003.4 | Window/Level | SRS-FR-009 |
| FR-003.5 | Oblique reslice | SRS-FR-010 |
| FR-003.6 | Thick Slab | SRS-FR-011 |
| FR-004.1 | `vtkFlyingEdges3D` isosurface extraction | SRS-FR-012 |
| FR-004.2 | Threshold surface generation | SRS-FR-012 |
| FR-004.3 | Smoothing/Decimation | SRS-FR-013 |
| FR-004.4 | Multi-surface rendering | SRS-FR-014 |
| FR-004.5 | STL/PLY export | SRS-FR-015 |
| FR-005.1 | Gaussian Smoothing | SRS-FR-016 |
| FR-005.2 | Anisotropic Diffusion | SRS-FR-017 |
| FR-005.3 | Histogram Equalization | SRS-FR-041 |
| FR-005.4 | N4 Bias Correction | SRS-FR-018 |
| FR-005.5 | Isotropic Resampling | SRS-FR-019 |
| FR-006.1 | Manual threshold segmentation | SRS-FR-020 |
| FR-006.2 | Otsu automatic threshold | SRS-FR-020 |
| FR-006.3 | Region Growing | SRS-FR-021 |
| FR-006.4 | Confidence Connected | SRS-FR-021 |
| FR-006.5 | Level Set | SRS-FR-022 |
| FR-006.6 | Watershed Segmentation | SRS-FR-042 |
| FR-006.7~12 | Manual segmentation tools | SRS-FR-023 |
| FR-006.13~18 | Multi-label | SRS-FR-024 |
| FR-006.19~25 | Morphological post-processing | SRS-FR-025 |
| FR-007.1~5 | Linear measurement | SRS-FR-026 |
| FR-007.6~10 | Area measurement | SRS-FR-027 |
| FR-007.15~20 | ROI statistics | SRS-FR-028 |
| FR-007.11~14 | Volume measurement | SRS-FR-029 |
| FR-007.21~25 | Advanced quantitative analysis | SRS-FR-030 |
| FR-012.1~8 | ROI management | SRS-FR-031 |
| FR-013.1~6 | Analysis report | SRS-FR-032 |
| FR-008.1~6 | 2D image viewing | SRS-FR-033 |
| FR-010.1 | C-ECHO | SRS-FR-034 |
| FR-010.2 | C-FIND | SRS-FR-035 |
| FR-010.3 | C-MOVE | SRS-FR-036 |
| FR-010.4 | C-STORE SCP | SRS-FR-037 |
| FR-010.5 | PACS configuration | SRS-FR-038 |
| FR-011.1~6 | UI requirements | SRS-FR-039, SRS-FR-040 |
| FR-014.1~2 | 4D Flow DICOM parsing | SRS-FR-043 |
| FR-014.3 | Velocity field assembly | SRS-FR-044 |
| FR-014.4 | Phase correction | SRS-FR-045 |
| FR-014.5~8 | Flow visualization | SRS-FR-046 |
| FR-014.9~11 | Temporal navigation | SRS-FR-048 |
| FR-014.12~15 | Flow quantification (basic) | SRS-FR-047 |
| FR-014.16~19 | Advanced hemodynamic analysis | SRS-FR-047 |
| FR-014.20~21 | Flow export and reporting | SRS-FR-047 |
| FR-015.1~6 | Enhanced DICOM IOD parsing | SRS-FR-049 |
| FR-016.1~4 | ECG-gated cardiac phase separation | SRS-FR-050 |
| FR-016.5~8 | Coronary CTA analysis | SRS-FR-051 |
| FR-016.9~12 | Calcium scoring | SRS-FR-052 |
| FR-016.13~14 | Cardiac function (EF) | SRS-FR-050 |
| FR-017.1~4 | Cine MRI temporal display | SRS-FR-053 |
| FR-018.1~2 | Data export (image, mesh) | SRS-FR-054 |
| FR-018.3 | Measurement serialization | SRS-FR-054 |
| FR-018.4~5 | CFD and research export | SRS-FR-054 |
| FR-018.6 | Video export | SRS-FR-054 |
| FR-018.7 | Medical report generation | SRS-FR-054 |
| NFR-001 | Loading time | SRS-NFR-001 |
| NFR-002 | Rendering FPS | SRS-NFR-002 |
| NFR-003 | Slice transition response | SRS-NFR-003 |
| NFR-004 | Memory usage | SRS-NFR-004 |
| NFR-005 | Startup time | SRS-NFR-005 |
| NFR-006 | Operating systems | SRS-NFR-006 |
| NFR-007 | Graphics card | SRS-NFR-007 |
| NFR-008 | DICOM standard | SRS-NFR-008 |
| NFR-009 | Transfer Syntax | SRS-NFR-009, SRS-FR-003 |
| NFR-010 | 3-click access | SRS-NFR-010 |
| NFR-011 | Learning time | SRS-NFR-011 |
| NFR-012 | Error messages | SRS-NFR-012 |
| NFR-013 | Anonymization | SRS-NFR-013 |
| NFR-014 | TLS encryption | SRS-NFR-014 |
| NFR-015 | Settings encryption | SRS-NFR-015 |
| NFR-016 | 4D Flow loading (≤300 MB) | SRS-NFR-021 |
| NFR-017 | 4D Flow loading (300 MB–2 GB) | SRS-NFR-022 |
| NFR-018 | 4D Flow loading (2–8 GB) | SRS-NFR-023 |
| NFR-019 | 4D Flow memory (sliding window) | SRS-NFR-024 |
| NFR-020 | 4D Flow streamline rendering | SRS-NFR-025 |
| NFR-021 | Enhanced DICOM multi-frame parsing | SRS-NFR-027 |
| NFR-022 | Cardiac CT multi-phase loading | SRS-NFR-028 |
| NFR-023 | Calcium scoring computation | SRS-NFR-029 |
| NFR-024 | Coronary centerline extraction | SRS-NFR-030 |

### 7.2 SRS to Reference Document Traceability

| SRS ID | Reference Document |
|--------|-------------------|
| SRS-FR-001~004 | REF-004, REF-005 |
| SRS-FR-005~007 | REF-002 |
| SRS-FR-008~011 | REF-002 |
| SRS-FR-012~015 | REF-002 |
| SRS-FR-016~019, SRS-FR-041 | REF-001, REF-004 |
| SRS-FR-020~025, SRS-FR-042 | REF-001, REF-004 |
| SRS-FR-026~030 | REF-002, REF-004 |
| SRS-FR-034~037 | REF-005 |
| SRS-FR-043~044 | REF-001, REF-004 |
| SRS-FR-045 | REF-001 |
| SRS-FR-046 | REF-002 |
| SRS-FR-047 | REF-001, REF-002 |
| SRS-FR-048 | REF-004, REF-007 |
| SRS-FR-049 | REF-004, REF-005 |
| SRS-FR-050 | REF-004 |
| SRS-FR-051 | REF-001, REF-002 |
| SRS-FR-052 | REF-004 |
| SRS-FR-053 | REF-004, REF-007 |
| SRS-FR-054 | REF-004, REF-005 |
| SRS-FR-055 | REF-001 |
| SRS-FR-056 | — |

---

## 8. Appendix

### A. Glossary

| Term | Definition |
|------|------------|
| Axial | XY plane (Top-down view) |
| Coronal | XZ plane (Front view) |
| Sagittal | YZ plane (Side view) |
| Isosurface | 3D surface of constant value |
| `vtkFlyingEdges3D` | Parallel isosurface extraction algorithm (replaces Marching Cubes) |
| Ray Casting | Volume rendering technique |
| Transfer Function | Function mapping scalar values to color/opacity |
| Voxel | 3D pixel (Volume Element) |

### B. File Formats Summary

| Format | Extension | Read | Write | Use |
|--------|-----------|------|-------|-----|
| DICOM | .dcm | ✅ | ✅ | Medical images |
| NRRD | .nrrd | ✅ | ✅ | Segmentation masks |
| NIfTI | .nii, .nii.gz | ✅ | ✅ | Segmentation masks |
| STL | .stl | ❌ | ✅ | 3D mesh |
| PLY | .ply | ❌ | ✅ | 3D mesh (with color) |
| PNG | .png | ❌ | ✅ | Screenshots |
| PDF | .pdf | ❌ | ✅ | Reports |

---

## Version History

| Version | Date | Author | Changes |
|---------|------|--------|---------|
| 0.1.0 | 2025-12-31 | Development Team | Initial SRS |
| 0.2.0 | 2025-12-31 | Development Team | Added segmentation (SRS-FR-020~025), measurement (SRS-FR-026~030), ROI management (SRS-FR-031) |
| 0.3.0 | 2026-02-11 | Development Team | Replaced DCMTK with pacs_system for DICOM network operations; version sync with build system |
| 0.4.0 | 2026-02-11 | Development Team | Added SRS-FR-041 (Histogram Equalization), SRS-FR-042 (Watershed Segmentation); fixed PRD traceability gaps for FR-005.3 and FR-006.6 |
| 0.5.0 | 2026-02-11 | Development Team | Added SRS-FR-043~048 (4D Flow MRI: DICOM parsing, velocity assembly, phase correction, visualization, quantification, temporal navigation); added SRS-NFR-021~026 (tiered performance targets); updated PRD→SRS and SRS→Reference traceability |
| 0.6.0 | 2026-02-12 | Development Team | Added SRS-FR-049 (Enhanced DICOM IOD), SRS-FR-050 (ECG-Gated Phase Separation), SRS-FR-051 (Coronary CTA), SRS-FR-052 (Calcium Scoring), SRS-FR-053 (Cine MRI); added SRS-NFR-027~030; updated traceability matrices |
| 0.7.0 | 2026-02-20 | Development Team | Added SRS-FR-054 (Data Export Service), SRS-FR-055 (Advanced Segmentation Tools), SRS-FR-056 (Project Management); updated traceability matrices |
| 0.3.0 | 2026-12-21 | Development Team | Re-aligned document version with `CMakeLists.txt` (`0.3.0`); migrated legacy desktop/C++20 specs to Headless Crow C++23 + React 18 Web Client + `vtkFlyingEdges3D` + `nlohmann::json` |

---

*This document is subject to change based on design decisions and technical discoveries during development.*
