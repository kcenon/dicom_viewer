---
doc_id: "DCV-ARCH-002"
doc_title: "dicom_viewer 아키텍처"
doc_version: "0.3.0"
doc_date: "2026-12-21"
doc_status: "Accepted"
project: "dicom_viewer"
category: "ARCH"
---

# dicom_viewer 아키텍처

> **Language:** [English](ARCHITECTURE.md) | **한국어**

## 목차

1. [개요](#개요)
2. [시스템 구조](#시스템-구조)
3. [코어 컴포넌트](#코어-컴포넌트)
4. [서비스 레이어](#서비스-레이어)
5. [웹 클라이언트 및 서버 API 레이어](#웹-클라이언트-및-서버-api-레이어)
6. [데이터 흐름](#데이터-흐름)
7. [설계 원칙](#설계-원칙)
8. [의존성](#의존성)
9. [성능 목표](#성능-목표)
10. [테스트 인프라](#테스트-인프라)

---

## 개요

### 목적

`dicom_viewer`는 영상의학 전문의와 연구자를 위한 고성능 의료 영상 뷰어입니다. 헤드리스 C++23 렌더링 서버(`server/`)와 브라우저 기반 React 18 / TypeScript 웹 클라이언트(`client/`) 구성을 통해 오프스크린 GPU/CPU 3D 볼륨 렌더링, MPR(Multi-Planar Reconstruction), 인터랙티브·자동 세그멘테이션, 4D Flow MRI 분석, 심장 CT/MRI 워크플로우를 제공합니다.

### 설계 목표

- **성능**: 바이너리 WebSocket v2로 스트리밍되는 오프스크린 GPU 가속 볼륨 렌더링으로 인터랙티브 프레임 레이트 달성
- **모듈성**: 명확한 의존성 경계를 갖춘 14개의 독립 CMake 정적 라이브러리 타깃
- **확장성**: 플러그인 방식의 벤더별 파서(`IVendorFlowParser`) 및 다중 포맷 내보내기 파이프라인
- **정확성**: DICOM 표준 준수, 명시적 C++23 `std::expected` 오류 처리, 정확한 Hounsfield Unit 보정

---

## 시스템 구조

### 4계층 Server-Client 아키텍처

본 시스템은 헤드리스 C++23 렌더링 서버(`server/`, Crow `v1.3.5` REST + WebSocket v2 over standalone Asio `asio-1-30-2`)와 브라우저 기반 React `18.3.1` / TypeScript `5.5.3` / Vite `8.4.2` 웹 클라이언트(`client/`)를 결합합니다.

<picture>
  <source media="(prefers-color-scheme: dark)" srcset="assets/diagrams/architecture-layers-dark.svg">
  <img src="assets/diagrams/architecture-layers.svg" alt="dicom_viewer 4계층 Server-Client 아키텍처">
</picture>

### 디렉토리 구조

```
dicom_viewer/
├── include/
│   ├── core/                       # 핵심 데이터 구조, 로더, ZIP/NRRD 직렬화 (11개 헤더)
│   │   ├── detail/parallel_for.hpp
│   │   ├── platform/macos_math_fix.hpp
│   │   └── *.hpp                   # dicom_loader, series_builder, image_converter, ...
│   └── services/                   # 평탄화된 서비스 헤더 (15개 헤더: PACS, DICOMweb, audit_service, 렌더러)
│       ├── auth/                   # AuthProvider, LdapAuthProvider, OidcAuthProvider, RbacChecker
│       ├── cardiac/                # CalciumScorer, CardiacPhaseDetector, CineOrganizer, CPR, Centerline
│       ├── config/                 # DeploymentConfig YAML/env 설정
│       ├── coordinate/             # MPRCoordinateTransformer
│       ├── enhanced_dicom/         # EnhancedDicomParser, FunctionalGroupParser, FrameExtractor
│       ├── export/                 # Data/Mesh/EnSight/MATLAB/Video/SR 내보내기, ReportGenerator
│       ├── flow/                   # FlowDicomParser, VelocityFieldAssembler, VendorParsers, VesselAnalyzer
│       ├── measurement/            # Linear/Area/Volume/ROI/Shape 계측 도구
│       ├── preprocessing/          # Gaussian, Anisotropic, N4Bias, Isotropic, HistogramEqualizer
│       ├── render/                 # OffscreenRenderContext, RenderSessionManager, FrameEncoder, WebSocketFrameStreamer (14개 헤더)
│       ├── segmentation/           # Threshold/Region/LevelSet/Watershed, Brush/Hollow/Morphological (20개 헤더)
│       └── store/                  # InMemorySessionStore, RedisSessionStore, PostgresAuditSink
├── src/                            # 서비스 및 코어 C++23 구현체
│   ├── core/                       # 8개 구현 파일
│   └── services/                   # auth (4), cardiac (5), config (1), coordinate (1), enhanced_dicom (5),
│                                   # export (8), flow (10), measurement (5), pacs (9, audit_service.cpp 포함),
│                                   # preprocessing (5), render (19), segmentation (19), store (3)
├── server/                         # 헤드리스 C++ REST/WebSocket 렌더링 서버 실행 파일 (`dicom_viewer`)
│   ├── CMakeLists.txt
│   ├── Dockerfile
│   ├── nginx/
│   └── src/
│       ├── main.cpp
│       └── api/                    # api_server + 11개 도메인 *_routes 파일 (auth, cardiac, export, flow, health, measurement, pacs, render, segmentation, session, study)
├── client/                         # React 18.3.1 + TypeScript 5.5.3 + Vite 8.4.2 웹 클라이언트
│   └── src/
│       ├── api/                    # httpClient, wsManager (WebSocket v2), endpoints
│       ├── components/             # auth (3), dialogs (2), layout (4), panels (7), viewport (3)
│       ├── stores/                 # 9개 Zustand 스토어
│       └── types/                  # api.ts, models.ts, websocket.ts
├── config/                         # deployment.yaml 설정 템플릿
├── tests/
│   ├── unit/                       # 106개 유닛 테스트 소스 파일
│   ├── integration/                # 7개 통합 테스트 소스 파일
│   └── test_utils/                 # 팬텀 및 벤치마크 픽스처
├── fuzz/                           # 3개 libFuzzer 타깃 (ZIP, NRRD, Enhanced DICOM 파서)
├── docs/                           # 아키텍처, PRD, SRS, SDS, 체크리스트, 레퍼런스 가이드
└── benchmarks/                     # 성능 벤치마크 하네스 및 기준선 문서
```

### CMake 타깃 의존성 아키텍처

<picture>
  <source media="(prefers-color-scheme: dark)" srcset="assets/diagrams/cmake-targets-dark.svg">
  <img src="assets/diagrams/cmake-targets.svg" alt="dicom_viewer CMake 타깃 의존성 그래프">
</picture>

---

## 코어 컴포넌트

### 1. DicomLoader & SeriesBuilder

**역할**: DICOM 파일 파싱 및 3D 볼륨 조립

- `DicomLoader`: 파일/디렉토리 스캐닝, 메타데이터 및 문자셋 추출
- `SeriesBuilder`: 위치와 방향 기준으로 슬라이스를 정렬해 `itk::Image<short, 3>` 볼륨을 조립하고 시리즈 일관성 검증

### 2. ImageConverter

**역할**: ITK와 VTK 이미지 표현 간의 브릿지

- `itk::Image`에서 `vtkImageData`로의 변환 (8비트, 16비트, float)
- ITK LPS와 VTK RAS 좌표계 정렬

### 3. HounsfieldConverter

**역할**: CT 픽셀 값을 Hounsfield Unit으로 매핑

- DICOM Rescale Slope 및 Intercept 적용
- 조직 유형 분류(공기, 지방, 물, 연조직, 뼈) 및 저장값 역변환 지원

### 4. TransferSyntaxDecoder

**역할**: 압축·비압축 DICOM Transfer Syntax 디코딩

- Implicit/Explicit VR Little Endian, JPEG Baseline, JPEG Lossless (Processes 14, 18), JPEG 2000, HTJ2K, JPEG-LS, RLE Lossless

### 5. ProjectManager & DataSerializer

**역할**: 프로젝트 파일 영속화(`.flo` 포맷) 및 ZIP/NRRD 아카이브 처리

- `ZipArchive`: 경로 탐색(path traversal) 및 크기 제한 검사를 포함한 안전한 ZIP 컨테이너 직렬화
- NRRD 볼륨 이미지, 압축 세그멘테이션 라벨 맵, 계측값 및 어노테이션 저장

---

## 서비스 레이어

각 서비스는 독립적인 CMake 정적 라이브러리(총 14개 정적 라이브러리)로 빌드되어, 격리된 단위 테스트와 명확한 의존성 경계를 보장합니다.

### Render Service (`render_service` — 19 `.cpp` 유닛)

| 컴포넌트 | 설명 |
|---------|------|
| `VolumeRenderer` | 오프스크린 GPU ray casting(CPU 폴백 지원) 및 Transfer Function 프리셋 |
| `SurfaceRenderer` | `vtkFlyingEdges3D` 기반 등표면(isosurface) 추출 (3D 삼각 메시 생성) |
| `MPRRenderer` | 동기화된 Axial/Coronal/Sagittal 슬라이스 뷰 |
| `ObliqueResliceRenderer` | 임의 각도 경사(oblique) 평면 리슬라이싱 |
| `HemodynamicOverlayRenderer` | 3D 볼륨 및 MPR 평면 위 4D Flow 스칼라/벡터 오버레이 |
| `HemodynamicSurfaceManager` | 혈류역학 스칼라 매핑을 위한 표면 오버레이 수명 주기 관리 |
| `StreamlineOverlayRenderer` | 유선(streamline) 및 LIC 오버레이 시각화 |
| `TransferFunctionManager` | 색상/투명도 LUT 프리셋 관리 |
| `AscViewController` | Axial/Sagittal/Coronal 뷰포트 조정 |
| `OffscreenRenderContext` | 헤드리스 OpenGL/EGL/OSMesa 오프스크린 VTK 렌더 윈도우 관리 |
| `RenderSession` | 세션별 상태 유지 렌더링 파이프라인 (볼륨 + MPR + 세그멘테이션 오버레이) |
| `RenderSessionManager` | 동시 세션 수명 주기, 한도 및 유휴 세션 정리 관리 |
| `FrameEncoder` | 스트리밍용 JPEG/PNG/raw 프레임 및 변경 타일 델타 인코더 |
| `WebSocketFrameStreamer` | 바이너리 WebSocket v2 프레임 송신 및 입력 이벤트 수신 |
| `InputEventDispatcher` | WebSocket 포인터/휠/키보드 이벤트를 VTK 인터랙터로 전달 |
| `AdaptiveQualityController` | 카메라 조작 중 해상도/JPEG 품질 동적 스케일링 |
| `DirtyRegionTracker` | 대역폭 절감을 위한 바운딩 박스 기반 변경 타일 탐지 |
| `SessionTokenValidator` | 세션 토큰 암호 검증 및 세션 바인딩 |
| `GpuMemoryBudgetManager` | GPU VRAM 할당 추적 및 퇴거(eviction) 정책 적용 |

### Segmentation Service (`segmentation_service` — 19 `.cpp` 유닛)

| 컴포넌트 | 설명 |
|---------|------|
| `ThresholdSegmenter` | Otsu 자동 및 수동 임계값 세그멘테이션 |
| `RegionGrowingSegmenter` | Confidence-connected 및 근접 영역 성장 |
| `LevelSetSegmenter` | Geodesic active contour (GAC) 및 형상 검출 레벨 셋 |
| `WatershedSegmenter` | 형태학적 워터셰드 세그멘테이션 |
| `ManualSegmentationController` | 브러시, 지우개, 다각형 채우기, 자유형 편집 컨트롤러 |
| `LabelManager` | 다중 라벨 팔레트, 이름, 가시성 및 투명도 관리 |
| `LabelMapOverlay` | 2D 슬라이스용 RGBA 라벨 맵 합성 |
| `MprSegmentationRenderer` | MPR 평면 세그멘테이션 마스크 블렌딩 |
| `MorphologicalProcessor` | 이진/라벨 열림, 닫힘, 침식, 팽창, 고립점 제거 |
| `MaskBooleanOperations` | 라벨 마스크 간 합집합, 교집합, 차집합 연산 |
| `SliceInterpolator` | 건너뛴 슬라이스 간 형태학적 등고선 보간 |
| `CenterlineTracer` | 이진 마스크로부터 혈관 중심선 추적 |
| `LevelTracingTool` | 등강도(iso-intensity) 등고선 스냅 도구 |
| `HollowTool` | 솔리드 마스크에서 중공 껍질(hollow shell) 생성 |
| `MaskSmoother` | 라벨 맵 가우시안 스무딩 |
| `PhaseTracker` | 심장 위상 간 시간적 마스크 전파 |
| `SegmentationCommand` | Command 패턴 기반 실행 취소/다시 실행 스택 |
| `BrushStrokeCommand` / `SnapshotCommand` | 세밀한 브러시 단위 취소 및 RLE 압축 전체 마스크 스냅샷 |

### Measurement Service (`measurement_service` — 5 `.cpp` 유닛)

| 컴포넌트 | 설명 |
|---------|------|
| `LinearMeasurementTool` | 거리, 폴리라인, 각도 및 Cobb 각도 계측 |
| `AreaMeasurementTool` | 원형, 타원형, 다각형, 자유형 ROI 면적 계산 |
| `VolumeCalculator` | `vtkFlyingEdges3D` / 복셀 카운팅 기반 세그멘트 영역 체적 계산 (`mm3`, `cm3`, `mL`) |
| `ROIStatistics` | Mean, StdDev, Min/Max, 왜도, 첨도 및 HU 히스토그램 |
| `ShapeAnalyzer` | 표면적, 구형도, 편평도 및 질량 중심 |

### Preprocessing Service (`preprocessing_service` — 5 `.cpp` 유닛)

| 컴포넌트 | 설명 |
|---------|------|
| `GaussianSmoother` | 3D 이산 가우시안 노이즈 저감 |
| `AnisotropicDiffusionFilter` | 에지 보존 곡률 비등방성 확산 필터 |
| `N4BiasCorrector` | MRI B1 바이어스 필드 보정 |
| `IsotropicResampler` | Windowed Sinc / B-spline / 선형 등방성 복셀 리샘플링 |
| `HistogramEqualizer` | 적응형 CLAHE / 히스토그램 대비 향상 |

### PACS Service (`pacs_service` — 9 `.cpp` 유닛)

| 컴포넌트 | 설명 |
|---------|------|
| `DicomEchoScu` / `DicomFindScu` / `DicomMoveScu` | `pacs_system` 기반 C-ECHO, C-FIND, C-MOVE DIMSE 연산 |
| `DicomStoreScp` | 수신 DICOM 어소시에이션용 C-STORE SCP 서버 |
| `DicomwebService` | WADO-RS, STOW-RS, QIDO-RS HTTP/DICOMweb 게이트웨이 |
| `PacsConfigManager` | `nlohmann::json` 기반 JSON 서버 설정 영속화 |
| `QueryCacheManager` | 반복 PACS 조회용 쿼리 결과 캐싱 |
| `StorageCommitmentService` | N-ACTION / N-EVENT-REPORT 스토리지 커밋먼트 워크플로우 |
| `AuditService` | HIPAA/ATNA 감사 이벤트 발행 (`include/services/audit_service.hpp`, `src/services/pacs/audit_service.cpp`) |

### Export, Flow, Enhanced DICOM, Cardiac, Auth, Store, Config, Coordinate 서비스

- **Export Service (`export_service` — 8 `.cpp`)**: `DataExporter` (NRRD), `MeshExporter` (`vtkFlyingEdges3D` 기반 STL, OBJ, PLY), `ReportGenerator` (PDF/HTML), `MeasurementSerializer` (JSON/CSV), `DicomSRWriter`, `EnsightExporter`, `MatlabExporter`, `VideoExporter`.
- **Flow Service (`flow_service` — 10 `.cpp`)**: `FlowDicomParser`, `VelocityFieldAssembler`, `PhaseCorrector`, `TemporalNavigator` (`PhaseCache`), `FlowVisualizer`, `FlowQuantifier`, `VesselAnalyzer` 및 Strategy 패턴 벤더 파서 (`SiemensFlowParser`, `PhilipsFlowParser`, `GEFlowParser`).
- **Enhanced DICOM Service (`enhanced_dicom_service` — 5 `.cpp`)**: `EnhancedDicomParser`, `FunctionalGroupParser`, `FrameExtractor`, `DimensionIndexSorter`, `SeriesClassifier`.
- **Cardiac Service (`cardiac_service` — 5 `.cpp`)**: `CardiacPhaseDetector`, `CalciumScorer`, `CoronaryCenterlineExtractor`, `CurvedPlanarReformatter`, `CineOrganizer`.
- **Coordinate Service (`coordinate_service` — 1 `.cpp`)**: `MPRCoordinateTransformer` (3면 크로스헤어 동기화 및 월드/복셀 좌표 변환).
- **Auth (`auth_service` — 4 `.cpp`), Store (`store_service` — 3 `.cpp`), Config (`config_service` — 1 `.cpp`)**: `AuthProviderFactory`, `LdapAuthProvider`, `OidcAuthProvider` (RS256 JWKS), `RbacChecker`, `InMemorySessionStore`, `RedisSessionStore`, `PostgresAuditSink`, `DeploymentConfig`.

---

## 웹 클라이언트 및 서버 API 레이어

### 헤드리스 서버 REST & WebSocket API (`server/`)

`server/src/main.cpp`는 Crow `v1.3.5` 및 standalone Asio `asio-1-30-2` 기반의 `ApiServer`를 구동하며 11개 도메인 라우트 모듈을 등록합니다:

- `/api/v1/health` (`health_routes`): Liveness, readiness 및 버전(`0.3.0`) 응답
- `/api/v1/auth` (`auth_routes`): 쿠키/JWT + CSRF 인증, LDAP/OIDC 로그인, 토큰 갱신
- `/api/v1/sessions` (`session_routes`): 렌더 세션 생성, 기능 협상 및 종료
- `/api/v1/studies` (`study_routes`): 로컬/업로드 DICOM 스터디 스캔 및 시리즈 조회
- `/api/v1/pacs` (`pacs_routes`): C-ECHO, C-FIND, C-MOVE, SCP 상태 및 서버 프로파일 관리
- `/api/v1/render` (`render_routes`): 볼륨 렌더링 프리셋, MPR 슬라이싱, 경사 리슬라이싱, Transfer Function 제어
- `/api/v1/segmentation` (`segmentation_routes`): 자동/수동 세그멘테이션, 라벨 편집, 형태학 연산, 취소/재실행
- `/api/v1/measurements` (`measurement_routes`): 거리, 각도, ROI 면적/통계, 체적, 형상 분석
- `/api/v1/flow` (`flow_routes`): 4D Flow 조립, VENC 언래핑, 유선 파라미터, WSS/OSI/TKE 정량 분석
- `/api/v1/cardiac` (`cardiac_routes`): 관상동맥 중심선/CPR, 칼슘 점수, Cine 위상 제어
- `/api/v1/export` (`export_routes`): 메시(STL/OBJ/PLY), NRRD, EnSight, MATLAB, DICOM SR, CSV/JSON, PDF/HTML, 비디오 다운로드
- `ws://<host>:<ws-port>/ws/render/<sessionId>`: WebSocket v2 다중화 바이너리 프레임(16바이트 빅엔디안 헤더 + JPEG/PNG/델타 타일) 및 JSON 입력·제어 메시지

### 브라우저 웹 클라이언트 계층 (`client/`)

React `18.3.1` + TypeScript `5.5.3` + Vite `8.4.2`는 `httpClient`(httpOnly 쿠키 + CSRF 토큰 주입), TanStack Query(`@tanstack/react-query ^5.56.2`), `wsManager`(바이너리 WebSocket v2 디코더)를 통해 `server/`와 통신하며 9개 Zustand(`^4.5.4`) 스토어(`authStore`, `flowStore`, `measurementStore`, `pacsStore`, `segmentationStore`, `sessionStore`, `studyStore`, `uiStore`, `viewportStore`)로 상태를 관리합니다.

<picture>
  <source media="(prefers-color-scheme: dark)" srcset="assets/diagrams/react-client-hierarchy-dark.svg">
  <img src="assets/diagrams/react-client-hierarchy.svg" alt="dicom_viewer React 웹 클라이언트 컴포넌트 계층 구조">
</picture>

---

## 데이터 흐름

### 영상 처리, 4D Flow, 심장 및 내보내기 파이프라인

<picture>
  <source media="(prefers-color-scheme: dark)" srcset="assets/diagrams/data-flow-pipelines-dark.svg">
  <img src="assets/diagrams/data-flow-pipelines.svg" alt="dicom_viewer 데이터 흐름 파이프라인">
</picture>

1. **DICOM 수집 및 조립**: `DicomLoader`가 시리즈를 스캔하고 다중 프레임 IOD는 `EnhancedDicomParser`(`FrameExtractor`, `DimensionIndexSorter`)에 위임하며, `SeriesBuilder`가 `itk::Image<short, 3>` 볼륨을 생성합니다.
2. **전처리 및 변환**: 선택적 ITK 필터(`GaussianSmoother`, `AnisotropicDiffusionFilter`, `N4BiasCorrector`, `IsotropicResampler`, `HistogramEqualizer`) 결과를 `ImageConverter`가 `vtkImageData`로 변환합니다.
3. **오프스크린 렌더링 및 스트리밍**: `RenderSession`이 `OffscreenRenderContext` 내에서 `VolumeRenderer`, `MPRRenderer`, `SurfaceRenderer`(`vtkFlyingEdges3D`), `LabelMapOverlay`를 업데이트하고, `DirtyRegionTracker`와 `FrameEncoder`가 인코딩한 프레임을 `WebSocketFrameStreamer`가 `RemoteViewport`의 `<canvas>`로 전송합니다.
4. **4D Flow 및 심장 파이프라인**: 벤더 파서(`SiemensFlowParser`, `PhilipsFlowParser`, `GEFlowParser`)가 VENC와 위상 영상을 추출해 `PhaseCorrector` -> `VelocityFieldAssembler` -> `FlowVisualizer` / `FlowQuantifier` / `VesselAnalyzer`로 전달하며, 심장 CT/MR은 `CardiacPhaseDetector`, `CalciumScorer`, `CoronaryCenterlineExtractor`, `CurvedPlanarReformatter`로 처리합니다.
5. **내보내기 파이프라인**: 볼륨, 표면(`vtkFlyingEdges3D`), 통계 및 혈류역학 데이터를 NRRD, STL, OBJ, PLY, PDF/HTML, JSON/CSV, DICOM SR, EnSight Gold, MATLAB `.mat`, OGG 비디오로 내보냅니다.

---

## 설계 원칙

1. **Pimpl (Pointer to Implementation)**: 모든 주요 서비스 클래스가 VTK/ITK/GDCM 헤더 의존성을 `struct Impl` 뒤로 은닉해 빠른 증분 빌드와 ABI 안정성을 확보합니다.
2. **C++23 `std::expected` 오류 처리**: 서비스 연산이 모듈 경계 간 예외를 던지는 대신 `std::expected<T, std::string>`(또는 도메인 오류 구조체)을 반환합니다.
3. **Strategy 패턴**: 벤더별 4D Flow DICOM 파서가 공통 인터페이스 `IVendorFlowParser`를 구현하여 제조사 확장을 단순화합니다.
4. **Command 패턴**: `SegmentationCommand`, `BrushStrokeCommand`, `SnapshotCommand`가 RLE 압축 기반 실행 취소/다시 실행 히스토리를 제공합니다.
5. **서비스 레이어 격리**: 각 도메인이 독립적인 CMake 정적 라이브러리(`render_service`, `segmentation_service` 등)로 빌드되어 `dicom_viewer` 서버와 테스트 타깃이 깔끔하게 링크합니다.

---

## 의존성

### 외부 라이브러리

| 라이브러리 | 버전 | 용도 |
|-----------|------|------|
| Crow + standalone Asio | `v1.3.5` / `asio-1-30-2` | 헤드리스 HTTP REST + WebSocket v2 서버 (`CROW_ENABLE_SSL=OFF`; 리버스 프록시에서 TLS 종단) |
| React + TypeScript + Vite | `18.3.1` / `5.5.3` / `8.4.2` | `client/` 브라우저 웹 클라이언트 |
| VTK | `9.3+` | 오프스크린 3D 볼륨 렌더링, `vtkFlyingEdges3D` 표면 추출, MPR |
| ITK | `5.4+` | 의료 영상 처리, 세그멘테이션, 정합 및 DICOM I/O |
| GDCM | 시스템 / vcpkg | 저수준 DICOM 태그 파싱 및 Enhanced DICOM |
| FFTW3 | 시스템 / vcpkg | 영상 필터링 및 N4 바이어스 보정용 FFT 가속 |
| OpenSSL | `3.x` (`3.4.1` 오버라이드) | 암호화 연산, TLS 지원 및 JWT/JWKS 검증 |
| jwt-cpp | 시스템 / vcpkg | JWT 액세스/리프레시 토큰 서명 및 OIDC RS256 검증 |
| libcurl / libldap | 선택 | HTTPS JWKS 조회(`OidcAuthProvider`) 및 LDAP 바인드(`LdapAuthProvider`) |
| hiredis / libpq | 선택 | Redis 세션 저장(`RedisSessionStore`) 및 PostgreSQL 감사 싱크(`PostgresAuditSink`) |
| spdlog / fmt / nlohmann_json / zlib | 시스템 / vcpkg | 구조화된 로깅, 포매팅, JSON 영속화 및 `.flo` ZIP 압축 |
| Google Test / Benchmark | 시스템 / vcpkg | 유닛, 통합 및 벤치마크 테스트 스위트 |

### kcenon 에코시스템 통합

`dicom_viewer`는 kcenon 에코시스템 Tier 5에 위치하며 [pacs_system](https://github.com/kcenon/pacs_system) 및 기반 런타임 라이브러리(`common_system`, `thread_system`, `logger_system`, `container_system`, `network_system`) 위에서 동작합니다.

<picture>
  <source media="(prefers-color-scheme: dark)" srcset="assets/diagrams/ecosystem-self-dark.svg">
  <img src="assets/diagrams/ecosystem-self.svg" alt="dicom_viewer의 kcenon 에코시스템 의존성 토폴로지">
</picture>

---

## 성능 목표

측정된 기준선은 [성능 기준선](performance/BASELINE.kr.md) 및 [벤치마크](BENCHMARKS.kr.md)를 참조하세요.

| 지표 | 목표 | 조건 |
|------|------|------|
| CT 시리즈 로딩 | <= 3초 | `512 x 512 x 300` 볼륨 |
| 볼륨 렌더링 | >= 30 FPS | 오프스크린 WebSocket v2 인터랙티브 회전/줌 |
| MPR 슬라이스 전환 | <= 100 ms | 인터랙티브 슬라이스 탐색 |
| 메모리 사용량 | <= 2 GB | 1 GB 단일 볼륨 로드 시 |
| 서버 시작 시간 | <= 5초 | 헤드리스 서버 콜드 스타트 |

---

## 테스트 인프라

| 카테고리 | 범위 | 예시 |
|---------|------|------|
| 유닛 테스트 | `106`개 테스트 소스 파일 (`tests/unit/`) | 렌더 세션, WebSocket 스트리머, 세그멘테이션, PACS, Flow, 심장, Enhanced DICOM |
| 통합 테스트 | `7`개 테스트 소스 파일 (`tests/integration/`) | Flow 파이프라인, 심장 파이프라인, 시리즈 로딩, 슬라이스 정렬, Redis, PostgreSQL, WebSocket 다중화 |
| 퍼징 타깃 | `3`개 libFuzzer 하네스 (`fuzz/`) | ZIP 아카이브, NRRD 직렬화, Enhanced DICOM 파서 |
| 벤치마크 | `benchmarks/` | 시리즈 로딩, 렌더링 처리량 및 WS 프레임 지연 시간 벤치마크 |
