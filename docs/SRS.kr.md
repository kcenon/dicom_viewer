---
doc_id: "DCV-ARCH-006"
doc_title: "DICOM Viewer - 소프트웨어 요구사항 명세서 (SRS)"
doc_version: "0.3.0"
doc_date: "2026-12-21"
doc_status: "Accepted"
project: "dicom_viewer"
category: "ARCH"
---

# DICOM Viewer - Software Requirements Specification (SRS)

> **Language:** [English](SRS.md) | **한국어**

> **Version**: 0.3.0
> **Created**: 2025-12-31
> **Last Updated**: 2026-12-21
> **Status**: Accepted
> **Author**: Development Team
> **Based on**: [PRD v0.3.0](PRD.kr.md)

---

## Document Information

### Revision History

| Version | Date | Author | Description |
|---------|------|--------|-------------|
| 0.1.0 | 2025-12-31 | Development Team | Initial SRS based on PRD 0.1.0 |
| 0.2.0 | 2025-12-31 | Development Team | Added segmentation and measurement requirements (FR-006, FR-007 expansion) |
| 0.3.0 | 2026-02-11 | Development Team | Replaced DCMTK with pacs_system for DICOM network operations; version sync with build system |
| 0.4.0 | 2026-02-11 | Development Team | SRS-FR-041, SRS-FR-042 추가 및 PRD 추적성 누락 보완 |
| 0.5.0 | 2026-02-11 | Development Team | SRS-FR-043~048 (4D Flow MRI), SRS-NFR-021~026 추가 |
| 0.6.0 | 2026-02-12 | Development Team | SRS-FR-049~053 (Enhanced DICOM, Cardiac CT, Cine MRI), SRS-NFR-027~030 추가 |
| 0.7.0 | 2026-02-20 | Development Team | SRS-FR-054 (Data Export), SRS-FR-055 (Advanced Segmentation), SRS-FR-056 (Project Management) 추가 |
| 0.3.0 | 2026-12-21 | Development Team | `CMakeLists.txt`(`0.3.0`) 기준으로 문서 버전 통일 및 EN/KR 완전 동기화; 명세를 헤드리스 Crow C++23 + React 18 웹 클라이언트 + `vtkFlyingEdges3D` + `nlohmann::json` 기준으로 현행화 |

### Referenced Documents

| Document ID | Title | Location |
|-------------|-------|----------|
| PRD-001 | Product Requirements Document | [PRD.kr.md](PRD.kr.md) |
| REF-001 | ITK Overview | [reference/01-itk-overview.kr.md](reference/01-itk-overview.kr.md) |
| REF-002 | VTK Overview | [reference/02-vtk-overview.kr.md](reference/02-vtk-overview.kr.md) |
| REF-003 | ITK-VTK Integration | [reference/03-itk-vtk-integration.kr.md](reference/03-itk-vtk-integration.kr.md) |
| REF-004 | DICOM Pipeline | [reference/04-dicom-pipeline.kr.md](reference/04-dicom-pipeline.kr.md) |
| REF-005 | PACS Integration | [reference/05-pacs-integration.kr.md](reference/05-pacs-integration.kr.md) |
| REF-006 | GUI Framework Comparison (아카이브) | [archive/06-gui-framework-comparison.kr.md](archive/06-gui-framework-comparison.kr.md) |
| REF-007 | Remote Visualization | [reference/07-remote-visualization.kr.md](reference/07-remote-visualization.kr.md) |

### Requirement ID Convention

- **SRS-FR-XXX**: Functional Requirements (기능 요구사항)
- **SRS-NFR-XXX**: Non-Functional Requirements (비기능 요구사항)
- **SRS-IF-XXX**: Interface Requirements (인터페이스 요구사항)
- **SRS-DR-XXX**: Data Requirements (데이터 요구사항)
- **SRS-CR-XXX**: Constraint Requirements (제약사항)

---

## 1. Introduction

### 1.1 Purpose

본 문서는 DICOM Viewer 소프트웨어의 상세 소프트웨어 요구사항 명세서(SRS)입니다. PRD에서 정의된 제품 요구사항을 기술적 소프트웨어 요구사항으로 변환하고, 구현에 필요한 상세 명세를 제공합니다.

### 1.2 Scope

DICOM Viewer는 의료 영상(CT, MRI, DR/CR) 워크플로우를 위한 클라이언트-서버 플랫폼(헤드리스 C++23 렌더링 서버 + React 18 / TypeScript 웹 클라이언트)으로 다음을 제공합니다:
- CT/MRI 3D 볼륨 렌더링 및 MPR 뷰
- 영역 세그먼테이션 및 측정
- 4D Flow MRI 속도 필드 시각화 및 혈류역학 정량 분석
- DR/CR 2D 뷰잉
- PACS 연동

### 1.3 Definitions, Acronyms, and Abbreviations

| 용어 | 정의 |
|------|------|
| **DICOM** | Digital Imaging and Communications in Medicine - 의료 영상 표준 |
| **HU** | Hounsfield Unit - CT 영상의 밀도 측정 단위 |
| **MPR** | Multi-Planar Reconstruction - 다평면 재구성 |
| **PACS** | Picture Archiving and Communication System |
| **ROI** | Region of Interest - 관심 영역 |
| **VR** | Volume Rendering - 볼륨 렌더링 |
| **LPS** | Left-Posterior-Superior 좌표계 |
| **Transfer Syntax** | DICOM 데이터 인코딩 방식 |
| **SCP** | Service Class Provider - DICOM 서비스 제공자 |
| **SCU** | Service Class User - DICOM 서비스 사용자 |
| **VENC** | Velocity Encoding - 위상 대조 MRI의 최대 측정 가능 속도 (cm/s) |
| **WSS** | Wall Shear Stress - 혈관 벽에 작용하는 혈류 마찰 응력 (Pa) |
| **OSI** | Oscillatory Shear Index - 혈류 역전 지표 (무차원, 0-0.5) |
| **TKE** | Turbulent Kinetic Energy - 난류 속도 변동 관련 운동 에너지 (J/m³) |
| **4D Flow** | 속도 인코딩 혈류를 포착하는 시간 분해 3D 위상 대조 MRI |
| **Enhanced IOD** | 단일 파일에 다수 프레임을 저장하는 다중 프레임 DICOM IOD |
| **CPR** | Curved Planar Reformation - 곡선 중심선을 따른 재구성 |
| **Agatston Score** | ≥130 HU 임계값과 면적 가중 밀도를 사용하는 표준 칼슘 점수 방식 |
| **ECG Gating** | 심전도 트리거 타이밍을 이용한 심장 위상 동기화 |
| **Cine MRI** | 심장 벽 운동 평가를 위해 심장 주기 전반에 획득한 다중 위상 심장 MRI |

### 1.4 System Overview

```
┌─────────────────────────────────────────────────────────────────────────┐
│                    DICOM Viewer System Architecture                       │
├─────────────────────────────────────────────────────────────────────────┤
│                                                                         │
│   ┌─────────────────────────────────────────────────────────────────┐  │
│   │                 웹 클라이언트 레이어 (`client/`)                 │  │
│   │    React 18.3.1 + TypeScript 5.5.3 + Vite 8.4.2                 │  │
│   │    • AppLayout, PatientBrowser, ViewportGrid / RemoteViewport   │  │
│   └─────────────────────────────────────────────────────────────────┘  │
│                              │                                          │
│   ┌─────────────────────────────────────────────────────────────────┐  │
│   │                  서버 API 레이어 (`server/`)                     │  │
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

**Description**: 시스템은 로컬 파일 시스템에서 DICOM 파일을 읽고 파싱할 수 있어야 한다.

**Specification**:
- pacs_system의 `dicom_file::open()` API를 사용하여 DICOM 파일 파싱
- 지원 DICOM Part 10 형식: Preamble(128 bytes) + "DICM" Prefix + Meta Information + Dataset
- 필수 메타데이터 추출:
  - Patient Module: (0010,0010) Patient Name, (0010,0020) Patient ID
  - Study Module: (0020,000D) Study Instance UID, (0008,0020) Study Date
  - Series Module: (0020,000E) Series Instance UID, (0008,0060) Modality
  - Image Module: (0028,0010) Rows, (0028,0011) Columns, (0028,0100) Bits Allocated

**Input**:
- 파일 경로 (std::filesystem::path)

**Output**:
- pacs::dicom_file 객체 또는 에러 코드

**Verification**:
- 유효한 DICOM 파일 로드 시 성공 반환
- 유효하지 않은 파일 로드 시 명확한 에러 메시지

---

#### SRS-FR-002: DICOM Series Assembly
**Traces to**: PRD FR-001.2

| Attribute | Value |
|-----------|-------|
| Priority | P0 (Critical) |
| Source | PRD FR-001 |
| Dependency | SRS-FR-001 |

**Description**: 시스템은 디렉토리에서 DICOM 시리즈를 자동으로 감지하고 3D 볼륨으로 조합할 수 있어야 한다.

**Specification**:
- 디렉토리 스캔하여 모든 DICOM 파일 탐지
- Series Instance UID (0020,000E)로 시리즈 그룹화
- 슬라이스 정렬 알고리즘:
  1. **Primary**: Image Position Patient (0020,0032)의 Z 좌표 기반 정렬
  2. **Fallback 1**: Slice Location (0020,1041) 기반 정렬
  3. **Fallback 2**: Instance Number (0020,0013) 기반 정렬
- 정렬된 슬라이스를 ITK Image로 변환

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
- 디렉토리 경로

**Output**:
- `itk::Image<short, 3>` (CT) 또는 `itk::Image<unsigned short, 3>` (MRI)

---

#### SRS-FR-003: Transfer Syntax Decoding
**Traces to**: PRD FR-001.3

| Attribute | Value |
|-----------|-------|
| Priority | P0 (Critical) |
| Source | PRD FR-001 |
| Dependency | pacs_system/encoding |

**Description**: 시스템은 다양한 DICOM Transfer Syntax의 압축 데이터를 자동으로 디코딩할 수 있어야 한다.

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
- pacs_system의 `codec_factory::create(transferSyntaxUID)` 사용
- Transfer Syntax UID (0002,0010)에서 압축 방식 결정
- 자동 코덱 선택 및 디코딩

---

#### SRS-FR-004: Hounsfield Unit Conversion
**Traces to**: PRD FR-001.5

| Attribute | Value |
|-----------|-------|
| Priority | P0 (Critical) |
| Source | PRD FR-001 |
| Dependency | SRS-FR-001 |

**Description**: CT 영상의 저장된 픽셀 값을 Hounsfield Unit으로 변환해야 한다.

**Specification**:
```
HU = StoredValue × RescaleSlope + RescaleIntercept
```

- **Rescale Slope**: (0028,1053), 기본값 1.0
- **Rescale Intercept**: (0028,1052), 기본값 0.0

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

**Description**: 시스템은 GPU 가속 Ray Casting을 사용하여 볼륨 렌더링을 수행해야 한다.

**Specification**:
- **Primary Mapper**: `vtkGPUVolumeRayCastMapper`
- **Fallback Mapper**: `vtkSmartVolumeMapper` (GPU 미지원 시 CPU로 폴백)
- Blend Mode: Composite (기본), Maximum Intensity Projection (MIP)
- Sampling Distance: Automatic (based on data spacing)

**Performance Requirements**:
- 512×512×300 볼륨: 30 FPS 이상 (Ref: PRD NFR-002)
- 인터랙티브 렌더링: LOD (Level of Detail) 적용

**Implementation** (Ref: REF-002):
```cpp
auto volumeMapper = vtkSmartPointer<vtkGPUVolumeRayCastMapper>::New();
volumeMapper->SetInputConnection(imageData->GetOutputPort());
volumeMapper->SetBlendModeToComposite();

// GPU 지원 확인 및 폴백
if (!volumeMapper->IsRenderSupported(renderWindow, volumeProperty)) {
    auto smartMapper = vtkSmartPointer<vtkSmartVolumeMapper>::New();
    // ... CPU 폴백 설정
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

**Description**: 볼륨 렌더링의 Color/Opacity Transfer Function을 관리할 수 있어야 한다.

**Specification**:

**Color Transfer Function** (`vtkColorTransferFunction`):
- RGB 색상 매핑 포인트 추가/수정/삭제
- 선형 보간 (기본) 또는 단계별 보간

**Opacity Transfer Function** (`vtkPiecewiseFunction`):
- 스칼라 값 → 불투명도 매핑
- Gradient Opacity 지원 (경계면 강조)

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

**Description**: 볼륨의 일부를 클리핑(잘라내기)하여 내부 구조를 볼 수 있어야 한다.

**Specification**:
- `vtkBoxWidget2` 기반 인터랙티브 클리핑 박스
- 6면 클리핑 평면 개별 조절 가능
- 클리핑 영역 내/외부 토글 가능

---

### 2.3 Multi-Planar Reconstruction (MPR)

#### SRS-FR-008: Orthogonal MPR Views
**Traces to**: PRD FR-003.1, FR-003.2, FR-003.3

| Attribute | Value |
|-----------|-------|
| Priority | P0 (Critical) |
| Source | PRD FR-003 |
| Dependency | VTK ImagingCore |

**Description**: Axial, Coronal, Sagittal 세 개의 직교 평면 뷰를 동시에 표시해야 한다.

**Specification**:

**Reslice Matrix Definitions** (Ref: REF-002):

| View | Orientation | vtkImageReslice Matrix |
|------|-------------|------------------------|
| Axial (XY) | Top-down | Identity + Z translation |
| Coronal (XZ) | Front | Rotate -90° around X axis |
| Sagittal (YZ) | Side | Rotate 90° around Y axis |

**Features**:
- 마우스 휠: 슬라이스 스크롤
- 마우스 드래그 (Left): Window/Level 조절
- 마우스 드래그 (Right): Pan
- 마우스 드래그 (Middle): Zoom

**Crosshair Synchronization**:
- 한 뷰에서 클릭 시 다른 뷰의 크로스헤어 업데이트
- 물리적 좌표 기반 동기화 (LPS 좌표계)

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

**Description**: 마우스 드래그로 Window/Level 값을 실시간 조절할 수 있어야 한다.

**Specification**:
- **Window Width (W)**: 표시되는 HU 범위의 폭
- **Window Level/Center (L)**: 표시되는 HU 범위의 중심값
- **표시 범위**: [L - W/2, L + W/2]

**Mouse Interaction**:
- X 방향 드래그: Window Width 조절
- Y 방향 드래그: Window Level 조절
- 감도: 1 pixel = 1 HU 단위

**Presets** (2D Viewing):

| Preset | Window Width | Window Center | Use |
|--------|--------------|---------------|-----|
| Chest | 1500 | -600 | 흉부 X-ray |
| Abdomen | 400 | 40 | 복부 |
| Bone | 2000 | 300 | 골격 |
| Brain | 80 | 40 | 뇌 CT |
| Liver | 150 | 30 | 간 |
| Mediastinum | 350 | 50 | 종격동 |

---

#### SRS-FR-010: Oblique Reslicing
**Traces to**: PRD FR-003.5

| Attribute | Value |
|-----------|-------|
| Priority | P1 (High) |
| Source | PRD FR-003 |
| Dependency | SRS-FR-008 |

**Description**: 임의의 각도로 기울어진 평면에서 슬라이스를 추출할 수 있어야 한다.

**Specification**:
- `vtkImagePlaneWidget` 또는 `vtkImageReslice` 사용
- 회전 각도: -180° ~ +180° (모든 축)
- 평면 정의: 중심점 + 법선 벡터
- 실시간 인터랙티브 조작

---

#### SRS-FR-011: Thick Slab Reconstruction
**Traces to**: PRD FR-003.6

| Attribute | Value |
|-----------|-------|
| Priority | P1 (High) |
| Source | PRD FR-003 |
| Dependency | SRS-FR-008 |

**Description**: 여러 슬라이스를 조합하여 Thick Slab 영상을 생성할 수 있어야 한다.

**Specification**:

| Mode | Algorithm | Use Case |
|------|-----------|----------|
| MIP | Maximum Intensity Projection | 혈관 조영 |
| MinIP | Minimum Intensity Projection | 기도 시각화 |
| AverageIP | Average Intensity Projection | 노이즈 감소 |

**Parameters**:
- Slab Thickness: 1mm ~ 50mm (사용자 설정)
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

**Description**: `vtkFlyingEdges3D` 알고리즘을 사용하여 등표면을 추출해야 한다.

**Specification** (Ref: REF-002):
- **Algorithm**: `vtkFlyingEdges3D` (병렬 등표면 추출 알고리즘)
- **Input**: `vtkImageData` (3D 볼륨)
- **Output**: `vtkPolyData` (삼각형 메시)
- **Threshold**: 사용자 지정 isovaluefor (CT용 HU 기반)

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

**Description**: 추출된 표면을 스무딩하고 폴리곤 수를 줄여 렌더링 성능을 향상시킬 수 있어야 한다.

**Specification**:

**Smoothing**:
- `vtkWindowedSincPolyDataFilter` (권장) 또는 `vtkSmoothPolyDataFilter`
- Iterations: 10 ~ 50 (사용자 설정)
- Pass Band: 0.05 ~ 0.2

**Decimation**:
- `vtkDecimatePro` 또는 `vtkQuadricDecimation`
- Target Reduction: 0.3 ~ 0.8 (30% ~ 80% 감소)
- Preserve Topology: On

---

#### SRS-FR-014: Multi-Surface Rendering
**Traces to**: PRD FR-004.4

| Attribute | Value |
|-----------|-------|
| Priority | P1 (High) |
| Source | PRD FR-004 |
| Dependency | SRS-FR-012 |

**Description**: 여러 조직의 표면을 서로 다른 색상으로 동시에 렌더링할 수 있어야 한다.

**Specification**:
- 각 표면에 대해 별도의 `vtkActor` 생성
- 색상, 투명도, 스펙큘러 속성 개별 설정
- 표면별 표시/숨김 토글

---

#### SRS-FR-015: Mesh Export
**Traces to**: PRD FR-004.5

| Attribute | Value |
|-----------|-------|
| Priority | P2 (Medium) |
| Source | PRD FR-004 |
| Dependency | SRS-FR-012 |

**Description**: 추출된 표면 메시를 외부 포맷으로 내보낼 수 있어야 한다.

**Supported Formats**:

| Format | Extension | Writer Class | Use Case |
|--------|-----------|--------------|----------|
| STL (Binary) | .stl | `vtkSTLWriter` | 3D 프린팅 |
| STL (ASCII) | .stl | `vtkSTLWriter` | 호환성 |
| PLY | .ply | `vtkPLYWriter` | 색상 포함 |
| OBJ | .obj | `vtkOBJWriter` | 범용 |

---

### 2.5 Image Preprocessing

#### SRS-FR-016: Gaussian Smoothing
**Traces to**: PRD FR-005.1

| Attribute | Value |
|-----------|-------|
| Priority | P1 (High) |
| Source | PRD FR-005 |
| Dependency | ITK Smoothing |

**Description**: Gaussian 필터를 적용하여 노이즈를 제거할 수 있어야 한다.

**Specification** (Ref: REF-001):
- **Filter**: `itk::DiscreteGaussianImageFilter`
- **Parameter**: Variance (σ²), 기본값 1.0
- **Kernel Width**: Automatic (기본) 또는 사용자 지정 (최대 32)

**Input**: `itk::Image<short, 3>`
**Output**: `itk::Image<short, 3>` (동일 타입)

---

#### SRS-FR-017: Anisotropic Diffusion
**Traces to**: PRD FR-005.2

| Attribute | Value |
|-----------|-------|
| Priority | P1 (High) |
| Source | PRD FR-005 |
| Dependency | ITK Smoothing |

**Description**: 엣지를 보존하면서 노이즈를 제거하는 비등방성 확산 필터를 적용할 수 있어야 한다.

**Specification** (Ref: REF-001):
- **Filter**: `itk::CurvatureAnisotropicDiffusionImageFilter`
- **Parameters**:
  - Time Step: 0.0625 (3D 안정성 조건)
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

**Description**: MRI 영상의 불균일한 강도 분포를 보정할 수 있어야 한다.

**Specification** (Ref: REF-004):
- **Filter**: `itk::N4BiasFieldCorrectionImageFilter`
- **Parameters**:
  - Fitting Levels: 4 (기본)
  - Maximum Iterations: [50, 50, 50, 50]
  - Convergence Threshold: 0.001

**Input**: `itk::Image<float, 3>` + 마스크(선택)
**Output**: 보정된 `itk::Image<float, 3>`

---

#### SRS-FR-019: Isotropic Resampling
**Traces to**: PRD FR-005.5

| Attribute | Value |
|-----------|-------|
| Priority | P1 (High) |
| Source | PRD FR-005 |
| Dependency | ITK ImageFunction |

**Description**: 비등방성 복셀을 등방성 복셀로 리샘플링할 수 있어야 한다.

**Specification** (Ref: REF-004):
- **Filter**: `itk::ResampleImageFilter`
- **Interpolator**: `itk::LinearInterpolateImageFunction` (기본)
- **Target Spacing**: 사용자 지정 (예: 1.0mm 등방성)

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

**Description**: 영상 대비 향상을 위해 적응형 히스토그램 평활화를 적용해야 한다.

**Specification** (Ref: REF-001):
- **Filter**: `itk::AdaptiveHistogramEqualizationImageFilter`
- **Parameters**: Alpha `0.0 ~ 1.0` (기본 `0.5`), Beta `0.0 ~ 1.0` (기본 `0.5`), Radius (기본 `5` 복셀)
- **Input / Output**: `itk::Image<short, 3>` -> 대비가 향상된 `itk::Image<short, 3>`

---

### 2.6 Segmentation

#### SRS-FR-020: Threshold Segmentation
**Traces to**: PRD FR-006.1, FR-006.2

| Attribute | Value |
|-----------|-------|
| Priority | P1 (High) |
| Source | PRD FR-006 |
| Dependency | ITK Thresholding |

**Description**: HU 값 범위를 기반으로 영역을 분할할 수 있어야 한다.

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

**Description**: 시드 포인트 기반 영역 성장 알고리즘으로 분할할 수 있어야 한다.

**Specification** (Ref: REF-001):

**Connected Threshold**:
- **Filter**: `itk::ConnectedThresholdImageFilter`
- **Input**: Seed point (3D index), Lower/Upper threshold
- **Output**: Binary mask

**Confidence Connected**:
- **Filter**: `itk::ConfidenceConnectedImageFilter`
- **Parameters**:
  - Multiplier: 표준편차 배수 (기본 2.5)
  - Iterations: 5 (기본)
  - Initial Neighborhood Radius: 2 (기본)

**User Interaction**:
- MPR 뷰에서 클릭하여 시드 포인트 설정
- 물리적 좌표 → 인덱스 좌표 변환 필요

---

#### SRS-FR-022: Level Set Segmentation
**Traces to**: PRD FR-006.5

| Attribute | Value |
|-----------|-------|
| Priority | P2 (Medium) |
| Source | PRD FR-006 |
| Dependency | ITK LevelSets |

**Description**: Level Set 기반 분할 알고리즘을 적용할 수 있어야 한다.

**Specification** (Ref: REF-001):
- **Pipeline**:
  1. Gradient Magnitude (`itk::GradientMagnitudeRecursiveGaussianImageFilter`)
  2. Sigmoid Feature (`itk::SigmoidImageFilter`)
  3. Fast Marching (Initial Level Set) (`itk::FastMarchingImageFilter`)
  4. Geodesic Active Contour (`itk::GeodesicActiveContourLevelSetImageFilter`)
  5. Binary Thresholding

**Parameters**:
- Propagation Scaling: 1.0 (기본)
- Curvature Scaling: 1.0 (기본)
- Advection Scaling: 1.0 (기본)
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

**Description**: 워터셰드 변환 기반 세그멘테이션 알고리즘을 적용해야 한다.

**Specification** (Ref: REF-001, REF-004):
- **Pipeline**: Gradient Magnitude (`itk::GradientMagnitudeImageFilter`) -> Watershed Transform (`itk::WatershedImageFilter`)
- **Parameters**: Threshold `0.0 ~ 1.0` (기본 `0.01`), Level `0.0 ~ 1.0` (기본 `0.1`)
- **Output**: 라벨링된 이미지 (`itk::Image<unsigned long, 3>`)

---

#### SRS-FR-023: Manual Segmentation Tools
**Traces to**: PRD FR-006.7 ~ FR-006.12

| Attribute | Value |
|-----------|-------|
| Priority | P1 (High) |
| Source | PRD FR-006 |
| Dependency | React Canvas / SVG Overlay, VTK / ITK |

**Description**: 수동 분할을 위한 그리기 도구를 제공해야 한다.

**Tools**:

| Tool | Description | Interaction |
|------|-------------|-------------|
| **Brush** | 원형/사각형 브러시로 그리기 | 클릭 & 드래그 |
| **Eraser** | 분할 영역 삭제 | 클릭 & 드래그 |
| **Fill** | 폐쇄 영역 채우기 | 클릭 |
| **Freehand** | 자유 곡선 그리기 | 클릭 & 드래그 |
| **Polygon** | 다각형 ROI | 클릭 (정점 추가) + 더블클릭 (완료) |
| **Smart Scissors** | 경계 추적 (LiveWire) | 클릭 (앵커) + 이동 (추적) |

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

**Description**: 여러 장기/조직을 동시에 분할하고 관리할 수 있어야 한다.

**Specification**:

**Label Management**:
- Label ID: 1 ~ 255 (0은 배경)
- Label 속성: 이름, 색상 (RGBA), 표시 여부
- 활성 Label 선택 (현재 편집 대상)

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
- NRRD (.nrrd) - 권장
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

**Description**: 분할 결과에 형태학적 연산을 적용할 수 있어야 한다.

**Operations** (Ref: REF-004):

| Operation | Filter | Effect |
|-----------|--------|--------|
| **Opening** | `itk::BinaryMorphologicalOpeningImageFilter` | 작은 돌기 제거 |
| **Closing** | `itk::BinaryMorphologicalClosingImageFilter` | 작은 구멍 채우기 |
| **Dilation** | `itk::BinaryDilateImageFilter` | 영역 확장 |
| **Erosion** | `itk::BinaryErodeImageFilter` | 영역 축소 |
| **Fill Holes** | `itk::BinaryFillholeImageFilter` | 내부 구멍 채우기 |
| **Island Removal** | `itk::BinaryShapeKeepNObjectsImageFilter` | 작은 연결 요소 제거 |

**Structuring Element**:
- Type: Ball (sphere in 3D)
- Radius: 1 ~ 10 voxels (사용자 설정)

---

### 2.7 Measurement

#### SRS-FR-026: Linear Measurement
**Traces to**: PRD FR-007.1 ~ FR-007.5

| Attribute | Value |
|-----------|-------|
| Priority | P1 (High) |
| Source | PRD FR-007 |
| Dependency | VTK Widgets |

**Description**: 두 점 사이의 거리를 측정할 수 있어야 한다.

**Specification**:

**Distance Measurement**:
- Widget: `vtkDistanceWidget` 또는 `vtkLineWidget2`
- Unit: mm (DICOM Pixel Spacing 기반)
- Precision: 소수점 2자리

**Angle Measurement**:
- Widget: `vtkAngleWidget`
- Unit: degrees (°)
- 3점 지정 (vertex가 각도의 정점)

**Annotation Display**:
- 측정 결과를 화면에 오버레이
- 폰트 크기, 색상 사용자 설정 가능

---

#### SRS-FR-027: Area Measurement (ROI)
**Traces to**: PRD FR-007.6 ~ FR-007.10

| Attribute | Value |
|-----------|-------|
| Priority | P1 (High) |
| Source | PRD FR-007 |
| Dependency | VTK Widgets |

**Description**: 2D ROI 내부의 면적을 측정할 수 있어야 한다.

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

**Description**: ROI 또는 분할 영역 내의 통계값을 계산할 수 있어야 한다.

**Statistics** (Ref: REF-004):
- **Mean**: 평균 HU/신호 강도
- **Standard Deviation**: 표준편차
- **Minimum/Maximum**: 최소/최대값
- **Median**: 중앙값
- **Pixel/Voxel Count**: 픽셀/복셀 개수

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
- 히스토그램 표시 (웹 클라이언트 SVG/Canvas 차트 또는 VTK Charts)
- Bin 수: 자동 또는 사용자 지정

---

#### SRS-FR-029: Volume Measurement
**Traces to**: PRD FR-007.11 ~ FR-007.14

| Attribute | Value |
|-----------|-------|
| Priority | P1 (High) |
| Source | PRD FR-007 |
| Dependency | SRS-FR-024 |

**Description**: 분할된 영역의 3D 볼륨을 계산할 수 있어야 한다.

**Calculation** (Ref: REF-004):
```
Volume (mm³) = Voxel Count × (Spacing[0] × Spacing[1] × Spacing[2])
Volume (cm³) = Volume (mm³) / 1000
Volume (mL) = Volume (cm³)  // 1 cm³ = 1 mL
```

**Output**:
- Volume: mm³, cm³, mL
- 다중 레이블 시: 레이블별 볼륨 비교 테이블

---

#### SRS-FR-030: Advanced Quantitative Analysis
**Traces to**: PRD FR-007.21 ~ FR-007.25

| Attribute | Value |
|-----------|-------|
| Priority | P2 (Medium) |
| Source | PRD FR-007 |
| Dependency | ITK ShapeLabelMap |

**Description**: 분할 영역의 고급 형태학적 특성을 분석할 수 있어야 한다.

**Metrics** (Ref: REF-004):

| Metric | Description | Formula |
|--------|-------------|---------|
| Surface Area | 표면적 (mm²) | `vtkFlyingEdges3D` → 메시 면적 |
| Sphericity | 구형도 | (π^(1/3) × (6V)^(2/3)) / A |
| Elongation | 신장비 | (주축 길이) / (단축 길이) |
| Centroid | 무게 중심 | Σ(position × intensity) / Σ(intensity) |
| Principal Axes | 주축 방향 | PCA on voxel positions |

**Implementation**:
- `itk::ShapeLabelMap` 및 `itk::BinaryImageToShapeLabelMapFilter` 사용

---

### 2.8 ROI Management

#### SRS-FR-031: ROI List Management
**Traces to**: PRD FR-012.1 ~ FR-012.8

| Attribute | Value |
|-----------|-------|
| Priority | P1 (High) |
| Source | PRD FR-012 |
| Dependency | 웹 클라이언트 `MeasurementPanel` + 서버 `measurement_routes` |

**Description**: 생성된 모든 ROI를 목록으로 관리할 수 있어야 한다.

**Features**:
- ROI 목록 패널 (TreeView 또는 TableView)
- ROI 이름 편집 (더블클릭)
- ROI 색상 변경 (Color picker)
- 표시/숨기기 토글 (체크박스)
- ROI 삭제 (Delete 키 또는 버튼)
- ROI 복사/붙여넣기 (다른 슬라이스로)

**ROI Serialization Formats**:

| Format | Extension | Use Case |
|--------|-----------|----------|
| JSON | .json | 범용, 편집 가능 |
| CSV | .csv | 스프레드시트 호환 |
| DICOM SR | .dcm | PACS 저장 |

---

### 2.9 Analysis Report

#### SRS-FR-032: Report Generation
**Traces to**: PRD FR-013.1 ~ FR-013.6

| Attribute | Value |
|-----------|-------|
| Priority | P2 (Medium) |
| Source | PRD FR-013 |
| Dependency | `export_service` (`ReportGenerator`, `DicomSRWriter`) |

**Description**: 분석 결과를 문서화된 리포트로 생성할 수 있어야 한다.

**Report Contents**:
1. **Header**: 환자 정보, 검사 날짜, 모달리티
2. **Segmentation Summary**: 레이블별 볼륨, 평균값, 표면적
3. **Measurement Results**: ROI 측정값 목록
4. **Screenshots**: 주요 뷰 스크린샷

**Export Formats**:

| Format | Library | Features |
|--------|---------|----------|
| PDF / HTML | `ReportGenerator` (`export_service`) | 인쇄용 임상 리포트 |
| JSON / CSV | `MeasurementSerializer` (`nlohmann::json`) | 데이터 분석 |
| DICOM SR | `DicomSRWriter` + `pacs_system` | PACS 저장 |

---

### 2.10 DR/CR 2D Viewing

#### SRS-FR-033: 2D Image Display
**Traces to**: PRD FR-008.1 ~ FR-008.6

| Attribute | Value |
|-----------|-------|
| Priority | P2 (Medium) |
| Source | PRD FR-008 |
| Dependency | VTK ImagingCore |

**Description**: 단일 프레임 DICOM 영상(DR, CR)을 2D로 표시할 수 있어야 한다.

**Features**:
- `vtkImageViewer2` 기반 2D 뷰어
- Window/Level 조절 (마우스 드래그)
- Zoom/Pan (마우스 휠, 드래그)
- Rotation (90° 단위, 자유 회전)
- Flip (좌우, 상하)
- Grid View (다중 영상 비교)

---

### 2.11 PACS Integration

#### SRS-FR-034: DICOM C-ECHO
**Traces to**: PRD FR-010.1

| Attribute | Value |
|-----------|-------|
| Priority | P1 (High) |
| Source | PRD FR-010 |
| Dependency | pacs_system/network |

**Description**: PACS 서버와의 연결을 테스트할 수 있어야 한다.

**Specification**:
- C-ECHO SCU 기능 구현
- Verification SOP Class (1.2.840.10008.1.1)

---

#### SRS-FR-035: DICOM C-FIND
**Traces to**: PRD FR-010.2

| Attribute | Value |
|-----------|-------|
| Priority | P1 (High) |
| Source | PRD FR-010 |
| Dependency | pacs_system/services |

**Description**: PACS 서버에서 환자/연구/시리즈/이미지를 검색할 수 있어야 한다.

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

**Description**: PACS 서버에서 영상을 가져올 수 있어야 한다.

**Specification**:
- C-MOVE SCU 기능
- 진행 상황 표시 (Pending 상태 처리)
- 수신 SCP (SRS-FR-037) 필요

---

#### SRS-FR-037: DICOM C-STORE SCP
**Traces to**: PRD FR-010.4

| Attribute | Value |
|-----------|-------|
| Priority | P1 (High) |
| Source | PRD FR-010 |
| Dependency | pacs_system/services |

**Description**: 외부에서 전송하는 DICOM 영상을 수신할 수 있어야 한다.

**Specification** (Ref: REF-005):
- Storage SCP 구현
- 지원 SOP Classes: CT, MRI, Secondary Capture, etc.
- 수신 콜백: 영상 수신 시 자동 로드 또는 알림

---

#### SRS-FR-038: PACS Server Configuration
**Traces to**: PRD FR-010.5

| Attribute | Value |
|-----------|-------|
| Priority | P1 (High) |
| Source | PRD FR-010 |
| Dependency | `nlohmann_json`, `PacsConfigManager` |

**Description**: PACS 서버 연결 정보를 관리할 수 있어야 한다.

**Configuration Parameters**:
- AE Title (Calling)
- AE Title (Called)
- Host (IP or hostname)
- Port (default: 104)
- Description (optional)

**Storage**: `PacsConfigManager`를 통해 `nlohmann::json` 기반 JSON 설정 파일 영속화

---

### 2.12 User Interface

#### SRS-FR-039: Web Application Layout
**Traces to**: PRD FR-011.1 ~ FR-011.6

| Attribute | Value |
|-----------|-------|
| Priority | P1 (High) |
| Source | PRD FR-011 |
| Dependency | React 18 / TypeScript / Vite + Zustand (`client/`) |

**Description**: 브라우저 기반 임상 워크스페이스 레이아웃을 구성해야 한다.

**Components**:
- **TopBar**: Study/PACS 컨트롤, 레이아웃 프리셋(`1x1`, `2x2`), 내보내기 및 세션 제어
- **SidePanel (`PatientBrowser` / `SeriesList`)**: 환자/연구/시리즈 탐색 (왼쪽)
- **Main Viewport (`ViewportGrid` / `RemoteViewport`)**: 오프스크린 2D/3D WebSocket v2 `<canvas>` 뷰 + `MeasurementOverlay` (중앙)
- **Tool Panels (`Panels`)**: 세그멘테이션, 측정, 4D Flow, 오버레이, 리포트 컨트롤 (오른쪽)
- **StatusBar**: 활성 스터디, 세션 ID, FPS/지연시간, 커서 HU 텔레메트리 (하단)

**Features**:
- 반응형 접이식 패널 구조 (`SidePanel`, `ViewportGrid`)
- 클라이언트 상태 영속화(Zustand 스토어) 및 렌더 세션 복원 (`/api/v1/sessions`)
- 크로스 플랫폼 최신 브라우저 뷰포트 반응형 지원
- 다크 임상 테마 기본 지원

---

#### SRS-FR-040: Keyboard Shortcuts
**Traces to**: PRD FR-011.4

| Attribute | Value |
|-----------|-------|
| Priority | P1 (High) |
| Source | PRD FR-011 |
| Dependency | 브라우저 키보드 이벤트 핸들러 (`client/`) |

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
**Traces to**: PRD FR-014.1, FR-014.2 | **Dependency**: GDCM, `pacs_system`

벤더별(Siemens `(0051,1014)/(0018,9197)`, Philips `(2005,1071)/(0018,9197)`, GE `(0019,10cc)`) 4D Flow MRI DICOM 시리즈를 파싱하여 `(cardiac_phase x velocity_component)` 행렬로 분류하고 Magnitude, Vx, Vy, Vz 및 VENC 값을 추출합니다.

#### SRS-FR-044: Velocity Field Assembly
**Traces to**: PRD FR-014.3 | **Dependency**: ITK ImageIO, `ComposeImageFilter`

`itk::ImageSeriesReader`와 `itk::ComposeImageFilter`를 사용하여 VENC 스케일링을 적용한 3D 속도 벡터 필드(`itk::VectorImage<float, 3>`)를 심장 위상별로 조립합니다.

#### SRS-FR-045: Phase Correction
**Traces to**: PRD FR-014.4 | **Dependency**: ITK Statistics, Eigen

속도 앨리어싱 해제(Laplacian 3D phase unwrap, 기본 임계값 `0.8 * VENC`), 2차 다항식 배경 피팅 기반 와전류 보정, 선택적 Maxwell 항 보정을 제공합니다.

#### SRS-FR-046: Flow Visualization
**Traces to**: PRD FR-014.5 ~ FR-014.8 | **Dependency**: VTK `StreamTracer`, `ParticleTracer`, `Glyph3D`

유선(`vtkStreamTracer` + `vtkTubeFilter`), 경로선(`vtkParticleTracer`), 벡터 글리프(`vtkGlyph3D`) 및 속도 크기/방향/컴포넌트/트리거 시간 컬러 매핑을 지원합니다.

#### SRS-FR-047: Flow Quantification
**Traces to**: PRD FR-014.12 ~ FR-014.21 | **Dependency**: VTK Cutter, ITK Statistics

단면 유량(`mL/s`), 시간-속도 곡선, 일회박출량 및 역류율, 간략 Bernoulli 압력 구배, 벽 전단 응력(WSS), 진동 전단 지수(OSI), 난류 운동 에너지(TKE)를 산출하고 CSV/PDF로 내보냅니다.

#### SRS-FR-048: Temporal Navigation
**Traces to**: PRD FR-014.9 ~ FR-014.11 | **Dependency**: C++ `std::chrono`, `WebSocketFrameStreamer` / React 타이머

슬라이딩 윈도우 `PhaseCache`(최대 5위상), LRU 제거 및 백그라운드 프리페치, 1-30 fps Cine 재생(캐시 히트 <=50 ms 전환) 및 REST/WebSocket 상태 이벤트를 제공합니다(Ref: REF-007).

### 2.14 Enhanced DICOM IOD Support

#### SRS-FR-049: Enhanced Multi-Frame DICOM Parser
**Traces to**: PRD FR-015.1 ~ FR-015.6 | **Dependency**: `pacs_system`, GDCM

Enhanced CT(`1.2.840.10008.5.1.4.1.1.2.1`), Enhanced MR(`1.2.840.10008.5.1.4.1.1.4.1`), Enhanced XA(`1.2.840.10008.5.1.4.1.1.12.1.1`) IOD를 파싱하고 `SharedFunctionalGroupsSequence`/`PerFrameFunctionalGroupsSequence` 및 `DimensionIndexSequence` 기반 프레임 정렬과 Classic DICOM 하위 호환 라우팅을 제공합니다.

### 2.15 Cardiac CT Analysis

#### SRS-FR-050: ECG-Gated Cardiac Phase Separation
**Traces to**: PRD FR-016.1 ~ FR-016.4 | **Dependency**: SRS-FR-049, SRS-FR-002

`Trigger Time (0018,1060)`, `Cardiac Synchronization Technique (0018,9037)`, `Nominal Percentage (0018,9241)`로 위상을 분리하고 최적 이완기(~75%)/수축기(~40%) 위상을 자동 선택합니다.

#### SRS-FR-051: Coronary CTA Analysis
**Traces to**: PRD FR-016.5 ~ FR-016.8 | **Dependency**: SRS-FR-050, SRS-FR-012

Frangi vesselness 필터, 최소 경로 추적 및 B-spline 스무딩을 통한 관상동맥 중심선 추출과 Straightened / Cross-sectional / Stretched CPR 뷰 및 협착률 `(1 - Dmin/Dref) * 100%` 측정을 제공합니다.

#### SRS-FR-052: Calcium Scoring
**Traces to**: PRD FR-016.9 ~ FR-016.12 | **Dependency**: SRS-FR-004

>=130 HU 임계값과 밀도 가중 계수(1~4) 기반 Agatston 점수, 혈관별 점수(LAD/LCx/RCA/LM), 위험도 등급(0, 1-10, 11-100, 101-400, >400) 및 Volume/Mass 점수를 계산합니다.

### 2.16 Cine MRI

#### SRS-FR-053: Cine MRI Temporal Display
**Traces to**: PRD FR-017.1 ~ FR-017.4 | **Dependency**: SRS-FR-002, SRS-FR-048

`Trigger Time`/`Temporal Position Index` 기반 다중 위상 Cine MRI 감지, SA/2CH/3CH/4CH 뷰 재구성 및 다중 뷰 위상 동기화 재생을 지원합니다.

#### SRS-FR-054: Data Export Service
**Traces to**: PRD FR-018

NRRD/DICOM 이미지(54.1), STL/OBJ/PLY 3D 메시(54.2), JSON/CSV 측정(54.3), DICOM SR(54.4), EnSight Gold CFD(54.5), MATLAB `.mat` v5(54.6), AVI/MP4/MOV 비디오(54.7), PDF/HTML 리포트(54.8)를 제공합니다.

#### SRS-FR-055: Advanced Segmentation Tools
**Traces to**: PRD FR-006

중심선 추적(55.1), Level Tracing(55.2), Hollow Tool(55.3), 마스크 스무딩(55.4), 형태학적 슬라이스 보간(55.5), 마스크 불리언 연산(55.6), 스냅샷 기반 무제한 실행 취소/다시 실행(55.7)을 제공합니다.

#### SRS-FR-056: Project Management
**Traces to**: PRD FR-011

ZIP 기반 `.flo` 프로젝트 포맷 정의(56.1), 환자/DICOM 참조/표시 설정/뷰 상태/속도 필드/마스크 저장(56.2) 및 복원(56.3), 최근 프로젝트 목록(56.4)을 지원합니다.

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
- 비동기 로딩 (`thread_system` / `std::async`)
- 프로그레스 바 표시
- 스트리밍 로딩 (가능한 경우)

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
- 단일 데이터 복사본 유지 (ITK→VTK 직접 연결)
- 사용하지 않는 데이터 해제
- 메모리 매핑 (대용량 파일)

---

#### SRS-NFR-005: Application Startup Time
**Traces to**: PRD NFR-005

| Attribute | Value |
|-----------|-------|
| Metric | Cold start time |
| Target | ≤ 5 seconds |
| Condition | No files opened |

#### SRS-NFR-021: 4D Flow Loading Time (Small Dataset)
**Traces to**: PRD NFR-016 | **Target**: ≤ 5 seconds (`≤ 300 MB`, 예: 128×128×32, 20 phases)

#### SRS-NFR-022: 4D Flow Loading Time (Standard Dataset)
**Traces to**: PRD NFR-017 | **Target**: ≤ 15 seconds (`300 MB – 2 GB`, 예: 256×256×64, 20 phases)

#### SRS-NFR-023: 4D Flow Loading Time (Large Dataset)
**Traces to**: PRD NFR-018 | **Target**: ≤ 45 seconds (`2 – 8 GB` 스트리밍 첫 위상 표시)

#### SRS-NFR-024: 4D Flow Memory Management
**Traces to**: PRD NFR-019 | **Target**: 슬라이딩 윈도우 캐시 활성 시 RAM 내 동시 유지 위상 `≤ 5 phases`

#### SRS-NFR-025: Flow Visualization Frame Rate
**Traces to**: PRD NFR-020 | **Target**: ≤ 10,000 유선 시드 기준 `≥ 15 FPS`

#### SRS-NFR-026: Velocity Measurement Accuracy
**Traces to**: PRD FR-014 | **Target**: 해석적 Poiseuille 유동 팬텀 대비 상대 오차 `≤ 2%`

#### SRS-NFR-027: Enhanced DICOM Multi-Frame Parsing Time
**Traces to**: PRD NFR-021 | **Target**: ≤ 1,000프레임 Enhanced CT/MR IOD 파싱 `≤ 5 seconds`

#### SRS-NFR-028: Cardiac CT Multi-Phase Loading Time
**Traces to**: PRD NFR-022 | **Target**: 10위상 ECG 게이트 심장 CT 분리 로딩 `≤ 5 seconds`

#### SRS-NFR-029: Calcium Scoring Computation Time
**Traces to**: PRD NFR-023 | **Target**: Agatston 칼슘 점수 산출 `≤ 2 seconds`

#### SRS-NFR-030: Coronary Centerline Extraction Time
**Traces to**: PRD NFR-024 | **Target**: 단일 관상동맥 분지 중심선 추출 `≤ 10 seconds`

---

### 3.2 Compatibility Requirements

#### SRS-NFR-006: Operating System Support
**Traces to**: PRD NFR-006

| OS | Minimum Version |
|----|-----------------|
| macOS (Server) | 14 (Sonoma) |
| Windows (Server) | 10 (64-bit) |
| Ubuntu (Server) | 20.04 LTS |
| Web Client | Chromium / Firefox / Safari (ES2020+ 최신 브라우저) |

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
| Error messages | Clear, actionable messages in Korean |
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

**Implementation**: pacs_system의 anonymization 모듈 사용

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

워크스페이스 레이아웃 및 `/api/v1/*` + WebSocket v2 스트리밍 명세는 SRS-FR-039를 참조하세요.

---

### 4.3 Hardware Interfaces

#### SRS-IF-005: Graphics Hardware

| Requirement | Specification |
|-------------|---------------|
| OpenGL | 4.1 Core Profile (서버 오프스크린 EGL / OSMesa / Cocoa) |
| Framebuffer | 오프스크린 GPU/CPU 렌더링 지원 |
| Browser Display | HTML5 `<canvas>` + WebSocket 바이너리 v2 프레임 디코딩 |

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
| Visualization | VTK 9.3+ (오프스크린, `vtkFlyingEdges3D`) |
| DICOM Processing | pacs_system (kcenon ecosystem) |

---

#### SRS-CR-002: Coding Standards

| Standard | Application |
|----------|-------------|
| C++ Core Guidelines | C++23 서버 및 서비스 라이브러리 |
| TypeScript / React ESLint | 브라우저 웹 클라이언트 (`client/`) |
| pacs_system conventions | DICOM handling |

---

### 6.2 Regulatory Constraints

#### SRS-CR-003: Medical Device Considerations

> **Note**: 현재 버전(v0.x.x)은 연구/개발 목적으로, 의료기기 인증 대상이 아닙니다. 향후 의료기기 인증이 필요한 경우 IEC 62304 (Medical Device Software) 준수가 필요합니다.

---

## 7. Traceability Matrix

### 7.1 PRD to SRS Traceability

| PRD ID | PRD Description | SRS ID(s) |
|--------|-----------------|-----------|
| FR-001.1 | DICOM 시리즈 로드 | SRS-FR-001, SRS-FR-002 |
| FR-001.2 | 슬라이스 자동 정렬 | SRS-FR-002 |
| FR-001.3 | 압축 포맷 디코딩 | SRS-FR-003 |
| FR-001.4 | 메타데이터 추출 | SRS-FR-001 |
| FR-001.5 | HU 값 변환 | SRS-FR-004 |
| FR-002.1 | GPU Ray Casting | SRS-FR-005 |
| FR-002.2 | Color Transfer Function | SRS-FR-006 |
| FR-002.3 | Opacity Transfer Function | SRS-FR-006 |
| FR-002.4 | 프리셋 | SRS-FR-006 |
| FR-002.5 | 조명/쉐이딩 | SRS-FR-005 |
| FR-002.6 | 볼륨 클리핑 | SRS-FR-007 |
| FR-003.1 | Axial/Coronal/Sagittal | SRS-FR-008 |
| FR-003.2 | 슬라이스 스크롤 | SRS-FR-008 |
| FR-003.3 | 크로스헤어 동기화 | SRS-FR-008 |
| FR-003.4 | Window/Level | SRS-FR-009 |
| FR-003.5 | Oblique 리슬라이스 | SRS-FR-010 |
| FR-003.6 | Thick Slab | SRS-FR-011 |
| FR-004.1 | `vtkFlyingEdges3D` 등표면 추출 | SRS-FR-012 |
| FR-004.2 | 임계값 표면 생성 | SRS-FR-012 |
| FR-004.3 | 스무딩/데시메이션 | SRS-FR-013 |
| FR-004.4 | 다중 표면 렌더링 | SRS-FR-014 |
| FR-004.5 | STL/PLY 내보내기 | SRS-FR-015 |
| FR-005.1 | Gaussian Smoothing | SRS-FR-016 |
| FR-005.2 | Anisotropic Diffusion | SRS-FR-017 |
| FR-005.3 | Histogram Equalization | SRS-FR-041 |
| FR-005.4 | N4 Bias Correction | SRS-FR-018 |
| FR-005.5 | Isotropic Resampling | SRS-FR-019 |
| FR-006.1 | 수동 임계값 분할 | SRS-FR-020 |
| FR-006.2 | Otsu 자동 임계값 | SRS-FR-020 |
| FR-006.3 | Region Growing | SRS-FR-021 |
| FR-006.4 | Confidence Connected | SRS-FR-021 |
| FR-006.5 | Level Set | SRS-FR-022 |
| FR-006.6 | Watershed Segmentation | SRS-FR-042 |
| FR-006.7~12 | 수동 분할 도구 | SRS-FR-023 |
| FR-006.13~18 | 다중 레이블 | SRS-FR-024 |
| FR-006.19~25 | 형태학적 후처리 | SRS-FR-025 |
| FR-007.1~5 | 선형 측정 | SRS-FR-026 |
| FR-007.6~10 | 면적 측정 | SRS-FR-027 |
| FR-007.15~20 | ROI 통계 | SRS-FR-028 |
| FR-007.11~14 | 볼륨 측정 | SRS-FR-029 |
| FR-007.21~25 | 고급 정량 분석 | SRS-FR-030 |
| FR-012.1~8 | ROI 관리 | SRS-FR-031 |
| FR-013.1~6 | 분석 리포트 | SRS-FR-032 |
| FR-008.1~6 | 2D 영상 뷰잉 | SRS-FR-033 |
| FR-010.1 | C-ECHO | SRS-FR-034 |
| FR-010.2 | C-FIND | SRS-FR-035 |
| FR-010.3 | C-MOVE | SRS-FR-036 |
| FR-010.4 | C-STORE SCP | SRS-FR-037 |
| FR-010.5 | PACS 설정 | SRS-FR-038 |
| FR-011.1~6 | UI 요구사항 | SRS-FR-039, SRS-FR-040 |
| FR-014.1~2 | 4D Flow DICOM 파싱 | SRS-FR-043 |
| FR-014.3 | 속도 필드 조립 | SRS-FR-044 |
| FR-014.4 | 위상 보정 | SRS-FR-045 |
| FR-014.5~8 | 혈류 시각화 | SRS-FR-046 |
| FR-014.9~11 | 시간축 탐색 | SRS-FR-048 |
| FR-014.12~15 | 혈류 정량 분석 (기본) | SRS-FR-047 |
| FR-014.16~19 | 고급 혈류역학 분석 | SRS-FR-047 |
| FR-014.20~21 | 혈류 내보내기/리포팅 | SRS-FR-047 |
| FR-015.1~6 | Enhanced DICOM IOD 파싱 | SRS-FR-049 |
| FR-016.1~4 | ECG 게이트 심장 위상 분리 | SRS-FR-050 |
| FR-016.5~8 | 관상동맥 CTA 분석 | SRS-FR-051 |
| FR-016.9~12 | 칼슘 스코어링 | SRS-FR-052 |
| FR-016.13~14 | 심장 기능 평가 (EF) | SRS-FR-050 |
| FR-017.1~4 | Cine MRI 시간축 표시 | SRS-FR-053 |
| FR-018.1~2 | 데이터 내보내기 (이미지, 메시) | SRS-FR-054 |
| FR-018.3 | 측정 데이터 직렬화 | SRS-FR-054 |
| FR-018.4~5 | CFD 및 연구용 내보내기 | SRS-FR-054 |
| FR-018.6 | 비디오 내보내기 | SRS-FR-054 |
| FR-018.7 | 의료 리포트 생성 | SRS-FR-054 |
| NFR-001 | 로딩 시간 | SRS-NFR-001 |
| NFR-002 | 렌더링 FPS | SRS-NFR-002 |
| NFR-003 | 슬라이스 전환 응답 | SRS-NFR-003 |
| NFR-004 | 메모리 사용량 | SRS-NFR-004 |
| NFR-005 | 시작 시간 | SRS-NFR-005 |
| NFR-006 | 운영체제 | SRS-NFR-006 |
| NFR-007 | 그래픽 카드 | SRS-NFR-007 |
| NFR-008 | DICOM 표준 | SRS-NFR-008 |
| NFR-009 | Transfer Syntax | SRS-NFR-009, SRS-FR-003 |
| NFR-010 | 3클릭 접근 | SRS-NFR-010 |
| NFR-011 | 학습 시간 | SRS-NFR-011 |
| NFR-012 | 에러 메시지 | SRS-NFR-012 |
| NFR-013 | 익명화 | SRS-NFR-013 |
| NFR-014 | TLS 암호화 | SRS-NFR-014 |
| NFR-015 | 설정 암호화 | SRS-NFR-015 |
| NFR-016 | 4D Flow 로딩 (≤300 MB) | SRS-NFR-021 |
| NFR-017 | 4D Flow 로딩 (300 MB–2 GB) | SRS-NFR-022 |
| NFR-018 | 4D Flow 로딩 (2–8 GB) | SRS-NFR-023 |
| NFR-019 | 4D Flow 메모리 (슬라이딩 윈도우) | SRS-NFR-024 |
| NFR-020 | 4D Flow 유선 렌더링 | SRS-NFR-025 |
| NFR-021 | Enhanced DICOM 다중 프레임 파싱 | SRS-NFR-027 |
| NFR-022 | 심장 CT 다중 위상 로딩 | SRS-NFR-028 |
| NFR-023 | 칼슘 스코어링 연산 | SRS-NFR-029 |
| NFR-024 | 관상동맥 중심선 추출 | SRS-NFR-030 |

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
| SRS-FR-053 | REF-004 |
| SRS-FR-054 | REF-004, REF-005 |
| SRS-FR-055 | REF-001 |
| SRS-FR-056 | — |

---

## 8. Appendix

### A. Glossary

| Term | Definition |
|------|------------|
| Axial | XY 평면 (Top-down view) |
| Coronal | XZ 평면 (Front view) |
| Sagittal | YZ 평면 (Side view) |
| Isosurface | 특정 값을 가지는 3D 등값면 |
| `vtkFlyingEdges3D` | 병렬 등표면 추출 알고리즘 (Marching Cubes 대체) |
| Ray Casting | 볼륨 렌더링 기법 |
| Transfer Function | 스칼라 값을 색상/투명도로 매핑하는 함수 |
| Voxel | 3D 픽셀 (Volume Element) |

### B. File Formats Summary

| Format | Extension | Read | Write | Use |
|--------|-----------|------|-------|-----|
| DICOM | .dcm | ✅ | ✅ | 의료 영상 |
| NRRD | .nrrd | ✅ | ✅ | 분할 마스크 |
| NIfTI | .nii, .nii.gz | ✅ | ✅ | 분할 마스크 |
| STL | .stl | ❌ | ✅ | 3D 메시 |
| PLY | .ply | ❌ | ✅ | 3D 메시 (색상) |
| PNG | .png | ❌ | ✅ | 스크린샷 |
| PDF | .pdf | ❌ | ✅ | 리포트 |

---

## Version History

| Version | Date | Author | Changes |
|---------|------|--------|---------|
| 0.1.0 | 2025-12-31 | Development Team | Initial SRS |
| 0.2.0 | 2025-12-31 | Development Team | Added segmentation (SRS-FR-020~025), measurement (SRS-FR-026~030), ROI management (SRS-FR-031) |
| 0.3.0 | 2026-02-11 | Development Team | Replaced DCMTK with pacs_system for DICOM network operations; version sync with build system |
| 0.4.0 | 2026-02-11 | Development Team | SRS-FR-041, SRS-FR-042 추가 및 PRD 추적성 누락 보완 |
| 0.5.0 | 2026-02-11 | Development Team | SRS-FR-043~048 (4D Flow MRI) 및 SRS-NFR-021~026 추가 |
| 0.6.0 | 2026-02-12 | Development Team | SRS-FR-049~053 (Enhanced DICOM, Cardiac CT, Cine MRI) 및 SRS-NFR-027~030 추가 |
| 0.7.0 | 2026-02-20 | Development Team | SRS-FR-054 (Data Export), SRS-FR-055 (Advanced Segmentation), SRS-FR-056 (Project Management) 추가 |
| 0.3.0 | 2026-12-21 | Development Team | `CMakeLists.txt`(`0.3.0`) 기준으로 문서 버전 통일 및 EN/KR 완전 동기화; 명세를 헤드리스 Crow C++23 + React 18 웹 클라이언트 + `vtkFlyingEdges3D` + `nlohmann::json` 기준으로 현행화 |

---

*This document is subject to change based on design decisions and technical discoveries during development.*

