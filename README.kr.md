# DICOM Viewer

**Status: active** | **Source version:** 0.3.0 (no tagged release published yet)

> **고성능 의료 영상 뷰어** - CT/MRI 3D 볼륨 렌더링 및 MPR 뷰 지원

[![Version](https://img.shields.io/badge/version-0.3.0--pre-orange)](https://github.com)
[![C++](https://img.shields.io/badge/C++-23-blue.svg)](https://isocpp.org)
[![License](https://img.shields.io/badge/license-BSD--3--Clause-green.svg)](LICENSE)

## 개요

**DICOM Viewer**는 영상의학과 전문의와 의료 영상 연구자를 위한 고성능 의료 영상 뷰어입니다. CT와 MRI 영상의 3D 볼륨 렌더링 및 MPR(Multi-Planar Reconstruction) 뷰를 우선적으로 지원하며, DR/CR 영상의 기본 2D 뷰잉 기능을 제공합니다.

```
┌─────────────────────────────────────────────────────────────────────────┐
│                          DICOM Viewer                                    │
├─────────────────────────────────────────────────────────────────────────┤
│                                                                         │
│   ┌─────────────┐    ┌─────────────┐    ┌─────────────────────────────┐│
│   │ pacs_system │ →  │     ITK     │ →  │           VTK               ││
│   │             │    │             │    │                             ││
│   │ DICOM I/O   │    │ Processing  │    │ Visualization               ││
│   │ Network     │    │ Filtering   │    │ Volume Rendering            ││
│   │ Storage     │    │ Segmentation│    │ Surface Rendering           ││
│   │             │    │ Registration│    │ MPR Views                   ││
│   └─────────────┘    └─────────────┘    └─────────────────────────────┘│
│         │                   │                        │                 │
│         └───────────────────┴────────────────────────┘                 │
│                              │                                         │
│              ┌───────────────┴───────────────┐                         │
│              │   Headless Rendering Server    │                         │
│              │   REST API + WebSocket Stream  │                         │
│              └───────────────┬───────────────┘                         │
│                              │                                         │
│              ┌───────────────┴───────────────┐                         │
│              │   React Web Client (Browser)  │                         │
│              └───────────────────────────────┘                         │
│                                                                         │
└─────────────────────────────────────────────────────────────────────────┘
```

## 주요 기능

### CT/MRI 3D 시각화 (P0 - Critical)

| 기능 | 설명 |
|------|------|
| **볼륨 렌더링** | GPU 가속 Ray Casting, Transfer Function 편집, 프리셋 (CT Bone, Soft Tissue, Lung, Angio) |
| **MPR 뷰** | Axial, Coronal, Sagittal 동시 표시, 크로스헤어 동기화, Oblique 리슬라이싱 |
| **표면 렌더링** | Marching Cubes 등표면 추출, 다중 표면 동시 렌더링, STL/PLY 내보내기 |
| **볼륨 클리핑** | 인터랙티브 클리핑 박스로 내부 구조 확인 |

### 영역 세그먼테이션 (P1 - High)

| 분할 방법 | 설명 |
|-----------|------|
| **자동 분할** | Otsu 임계값, Region Growing, Confidence Connected |
| **반자동 분할** | Level Set (Geodesic Active Contour), Watershed |
| **수동 분할** | 브러시, 지우개, 채우기, 다각형, 자유곡선, 스마트 시저 (LiveWire) |
| **후처리** | Opening, Closing, Fill Holes, Island Removal |

### 영역 측정 및 분석 (P1 - High)

- **선형 측정**: 거리 (2점), 각도 (3점), Cobb 각도
- **면적 측정**: 원형/타원형, 다각형, 자유곡선 ROI
- **볼륨 측정**: 분할 영역 볼륨 계산 (mm³, cm³, mL)
- **ROI 통계**: Mean, StdDev, Min/Max, 히스토그램
- **고급 분석**: 표면적, 구형도, 무게중심

### PACS 연동 (P1 - High)

| 서비스 | 기능 |
|--------|------|
| **C-ECHO** | 연결 테스트 |
| **C-FIND** | Patient/Study/Series/Image 레벨 검색 |
| **C-MOVE** | 영상 가져오기 |
| **C-STORE SCP** | 영상 수신 |

### DR/CR 2D 뷰잉 (P2 - Medium)

- Window/Level 조절 (마우스 드래그)
- 확대/축소, 팬, 회전
- 좌우/상하 반전
- 그리드 뷰 (다중 영상 비교)

## 기술 스택

| Component | Technology | Version |
|-----------|------------|---------|
| **언어** | C++ | C++23 |
| **빌드** | CMake | 3.20+ |
| **웹 클라이언트** | React + TypeScript | Latest |
| **영상 처리** | ITK | 5.4+ |
| **시각화** | VTK | 9.3+ |
| **DICOM 네트워크** | pacs_system | Latest |
| **DICOM I/O** | GDCM (via ITK) | Latest |

> **참고**: DICOM 네트워크 작업은 kcenon 에코시스템의 순수 C++20 PACS 구현체인 [pacs_system](https://github.com/kcenon/pacs_system)을 사용합니다.

## 아키텍처

DICOM Viewer는 **Server-Client 아키텍처**를 채택하여 관심사 분리와 유지보수성을 극대화합니다. 헤드리스 C++ 렌더링 서버와 React 웹 클라이언트로 구성됩니다.

```
┌─────────────────────────────────────────────────────────────────────────┐
│  Web Client Layer (React + TypeScript)                                  │
│  • Browser-based UI via REST API + WebSocket frame streaming            │
├─────────────────────────────────────────────────────────────────────────┤
│  Server API Layer (Crow REST + WebSocket)                               │
│  • REST endpoints: auth, study, render, segmentation, measurement      │
│  • JWT authentication (RS256), RBAC, HIPAA-compliant audit              │
├─────────────────────────────────────────────────────────────────────────┤
│  Service Layer                                                          │
│  • Render: VolumeRenderer, SurfaceRenderer, MPRRenderer (VTK)           │
│  • Segmentation: Threshold, RegionGrowing, LevelSet, Watershed (ITK)    │
│  • Measurement: Linear, Area, Volume, ROI Statistics, ShapeAnalyzer     │
│  • Preprocessing: Gaussian, AnisotropicDiffusion, N4Bias, Resampler     │
│  • PACS: DicomFind/Move/Store/Echo (pacs_system)                        │
│  • Export: Report, MeshExporter, DicomSR, DataExporter                  │
├─────────────────────────────────────────────────────────────────────────┤
│  Core / Data Layer                                                      │
│  • DicomLoader, SeriesBuilder, TransferSyntaxDecoder                    │
│  • HounsfieldConverter, ImageConverter (ITK↔VTK)                        │
│  • ImageData (ITK/VTK), DicomData (pacs_system), SegmentData            │
└─────────────────────────────────────────────────────────────────────────┘
```

## 성능 목표

| 메트릭 | 목표 | 조건 |
|--------|------|------|
| CT 시리즈 로딩 | ≤ 3초 | 512×512×300 볼륨 |
| 볼륨 렌더링 FPS | ≥ 30 FPS | 인터랙티브 회전/줌 |
| MPR 슬라이스 전환 | ≤ 100ms | 마우스 휠 스크롤 |
| 메모리 사용량 | ≤ 2GB | 1GB 볼륨 데이터 기준 |
| 애플리케이션 시작 | ≤ 5초 | Cold Start |

## 지원 환경

### 운영체제

- macOS 12+ (Monterey)
- Windows 10+ (64-bit)
- Ubuntu 20.04 LTS+

### 하드웨어 요구사항

- **GPU**: OpenGL 4.1+ 지원 (VRAM 2GB+, 4GB 권장)
- **RAM**: 8GB+ (16GB 권장)
- **저장공간**: 1GB+ (설치용)

### 지원 DICOM 포맷

| Transfer Syntax | 지원 |
|-----------------|------|
| Implicit VR Little Endian | ✅ |
| Explicit VR Little Endian | ✅ |
| JPEG Baseline | ✅ |
| JPEG Lossless | ✅ |
| JPEG 2000 | ✅ |
| JPEG-LS | ✅ |
| RLE Lossless | ✅ |

## 시작하기

### 의존성 설치

```bash
# macOS (Homebrew)
brew install itk vtk qt@6 fftw spdlog fmt nlohmann-json

# vcpkg 사용 시
vcpkg install itk[vtk] vtk[qt] qt6 fftw3 spdlog fmt nlohmann-json
```

### 에코시스템 의존성

DICOM Viewer는 14개 저장소로 구성된 [kcenon](https://github.com/kcenon) 에코시스템의 **Tier 6** 애플리케이션입니다. [pacs_system](https://github.com/kcenon/pacs_system)과 그 전이적 Core 스택(`common_system`, `thread_system`, `container_system`, `logger_system`, `network_system`)을 필수로 사용하며, `pacs_system`을 통해 `monitoring_system` 및 `database_system`을 선택적으로 연동합니다. PACS 연동 및 상호운용성 테스트 대상은 `pacs_system`과 [dcmtk-docker](https://github.com/kcenon/dcmtk-docker)입니다.

자세한 의존성 매트릭스는 [docs/ECOSYSTEM.md](docs/ECOSYSTEM.md), 전체 14개 저장소 개요는 [kcenon Ecosystem Overview](https://github.com/kcenon/common_system/blob/main/docs/ECOSYSTEM_OVERVIEW.md)를 참조하세요.

### 빌드

```bash
mkdir build && cd build
cmake .. -DCMAKE_BUILD_TYPE=Release
cmake --build . --parallel
```

### 실행

```bash
./dicom_viewer
```

## 프로젝트 구조

```
dicom_viewer/
├── docs/                           # 문서
│   ├── PRD.md / PRD.kr.md         # 제품 요구사항 문서
│   ├── SRS.md / SRS.kr.md         # 소프트웨어 요구사항 명세서
│   ├── SDS.md / SDS.kr.md         # 소프트웨어 설계 명세서
│   └── reference/                  # 기술 참조 문서 (ITK, VTK, pacs_system)
├── include/                        # 헤더 파일
│   ├── core/                       # 코어 모듈 헤더
│   │   ├── dicom_loader.hpp        # DICOM 파일 로딩
│   │   ├── series_builder.hpp      # 시리즈 조립 및 3D 볼륨
│   │   ├── transfer_syntax_decoder.hpp  # 전송 구문 디코딩
│   │   ├── hounsfield_converter.hpp  # CT 픽셀 → HU 변환
│   │   └── image_converter.hpp     # ITK↔VTK 포맷 변환
│   ├── services/                   # 서비스 레이어 헤더
│   │   ├── render/                 # Oblique reslice 렌더러
│   │   ├── measurement/            # 거리, 면적, 부피, ROI, 형상 분석
│   │   ├── preprocessing/          # Gaussian, 이방성 확산, N4, 리샘플러
│   │   ├── segmentation/           # 분할 알고리즘 및 라벨 관리
│   │   ├── export/                 # 리포트, 메시, DICOM SR, 데이터 내보내기
│   │   ├── coordinate/             # MPR 좌표 변환기
│   │   ├── volume_renderer.hpp     # GPU 볼륨 렌더링 (CPU 폴백 지원)
│   │   ├── surface_renderer.hpp    # 등위면 추출 및 렌더링
│   │   ├── mpr_renderer.hpp        # MPR (다중 평면 재구성) 뷰
│   │   └── dicom_*_scu.hpp        # PACS 서비스 (Echo, Find, Move, Store)
├── src/                            # 소스 코드
│   ├── core/                       # 핵심 데이터 구조
│   │   ├── dicom/                  # DICOM 로딩 및 시리즈 조립
│   │   ├── image/                  # 이미지 처리 및 HU 변환
│   │   └── logging/                # spdlog 기반 로깅
│   └── services/                   # 서비스 레이어
│       ├── render/                 # Volume/Surface/MPR/Oblique 렌더링
│       ├── measurement/            # 측정 및 통계 도구
│       ├── preprocessing/          # 이미지 필터 (Gaussian, N4 등)
│       ├── segmentation/           # 분할 알고리즘 및 라벨 관리
│       ├── pacs/                   # PACS 연결 (C-ECHO, C-FIND 등)
│       ├── export/                 # 리포트 생성, 메시/데이터 내보내기
│       └── coordinate/             # MPR 좌표 변환
├── server/                         # 헤드리스 렌더링 서버
│   └── src/api/                    # REST + WebSocket 라우트 핸들러
├── client/                         # React 웹 클라이언트
├── tests/                          # 테스트 스위트
│   ├── unit/                       # 유닛 테스트 (40+ 파일)
│   ├── integration/                # 통합 테스트
│   └── data/                       # 테스트 DICOM 데이터
├── LICENSE
└── README.md
```

## 문서

| 문서 | 설명 |
|------|------|
| [PRD](docs/PRD.md) | 제품 요구사항 문서 - 비전, 목표, 기능 요구사항 |
| [SRS](docs/SRS.md) | 소프트웨어 요구사항 명세서 - 상세 기술 요구사항 |
| [SDS](docs/SDS.md) | 소프트웨어 설계 명세서 - 아키텍처 및 모듈 설계 |
| [SaMD Checklists (English)](docs/checklists/README.md) | SaMD 인증 준비 체크리스트 및 검토 기록 양식 |
| [Ecosystem Integration](docs/ECOSYSTEM.md) | 14개 저장소 kcenon 에코시스템 내 위치 및 의존성 매트릭스 |
| [Reference](docs/reference/README.md) | 기술 참조 문서 - ITK, VTK, pacs_system |

## 로드맵

```
v0.1 → v0.2 → v0.3 (MVP) → v0.4 → v0.5 → v1.0
───────────────────────────────────────────────
Phase 1        Phase 2: Core     Phase 3
Foundation     Features          Enhancement
```

| 버전 | 목표 | 주요 기능 |
|------|------|-----------|
| v0.3 (MVP) | CT/MRI Viewer | DICOM 로딩, 볼륨/표면 렌더링, MPR, 프리셋 |
| v0.4 | Core Features | PACS 연동, 측정 도구, 기본 분할, 전처리 |
| v0.5 | Enhancement | DR/CR 뷰잉, 고급 분할, 리포트 생성 |
| v1.0 | Release | 안정화, 사용자 설정, 레이아웃 저장 |

## 대상 사용자

| 사용자 | 주요 요구사항 |
|--------|--------------|
| **영상의학과 전문의** | CT/MRI 판독, 3D 재구성, 측정/정량 분석 |
| **연구자/개발자** | 알고리즘 검증, 분할 연구, API 접근성 |
| **방사선사/기사** | DR/CR 확인, PACS 연동, 간편한 조작 |

## 관련 프로젝트

- [pacs_system](https://github.com/kcenon/pacs_system) - DICOM 처리 및 PACS 기능 (kcenon 에코시스템)
- [dcmtk-docker](https://github.com/kcenon/dcmtk-docker) - Docker 기반 DCMTK PACS 통합 테스트 피어 (kcenon 에코시스템)
- [kcenon Ecosystem Overview](https://github.com/kcenon/common_system/blob/main/docs/ECOSYSTEM_OVERVIEW.md) - 14개 저장소 kcenon C++20 에코시스템 허브
- [3D Slicer](https://www.slicer.org/) - 의료 영상 분석 플랫폼
- [MITK](https://www.mitk.org/) - ITK+VTK 통합 프레임워크

## 참고 자료

- [ITK Documentation](https://itk.org/)
- [VTK Documentation](https://vtk.org/)
- [DICOM Standard](https://dicom.nema.org/)
- [React Documentation](https://react.dev/)

## 라이선스

BSD 3-Clause License - 자세한 내용은 [LICENSE](LICENSE) 파일을 참조하세요.

---

> **Note**: 현재 버전(v0.x.x)은 Pre-release로 개발 중인 상태입니다. 정식 릴리스는 v1.0.0부터 시작됩니다.
