---
doc_id: "DCV-PERF-002"
doc_title: "DICOM Viewer 성능 기준선 및 최적화 보고서"
doc_version: "0.3.0"
doc_date: "2026-12-20"
doc_status: "Released"
project: "dicom_viewer"
category: "PERF"
---

# DICOM Viewer 성능 기준선 및 최적화 보고서

> **언어:** [English](BASELINE.md) | **한국어**

## 1. 측정 환경 및 방법론

- **CI 러너**: GitHub Actions `macos-15` (Release 빌드, AppleClang, C++23)
- **A/B 벤치마크 워크플로**: `performance-regression.yml` (바이너리당 교차 실행 3라운드, 회귀 임계치 15%, `DICOM_VIEWER_BENCHMARK_MULTIPLIER: 3.0`)
- **기준 커밋 (Base)**: `373341ab` (Tier 6 최적화 시리즈 이전 `main`)
- **대상 커밋 (Head)**: `82be7936` (`perf/tier6-dicom-viewer-optimizations` / PR #589)

CTest는 전체 벤치마크 테스트 바이너리(`performance_benchmark_test` 및 `rendering_benchmark_test`)를 실행합니다. 교차 A/B 중앙값은 번갈아 수행된 3라운드 전체 바이너리 실행 시간을 비교하며, 단일 실행 벽시계 시간(`performance-regression` 워밍업 및 `Build & Test` 벤치마크 단계)은 개별 순차 호출 결과를 반영합니다.

---

## 2. 라이브 `macos-15` CI A/B 벤치마크 결과 (`performance-regression.yml`)

### 2.1 교차 A/B 중앙값 (3라운드, Base `373341ab` vs Head `82be7936`)

| 대상 바이너리 | Base 라운드 (ms) | Base 중앙값 (ms) | Base CV | Head 라운드 (ms) | Head 중앙값 (ms) | Head CV | 변화율 | p-value | 상태 |
|---|---|---|---|---|---|---|---|---|---|
| `rendering_benchmark_test` | 455.959, 494.271, 459.019 | **459.019** | 4.5% | 467.539, 440.409, 445.516 | **445.516** | 3.2% | **-2.9%** | 0.3827 | `OK (NEUTRAL)` |
| `performance_benchmark_test` | 798.016, 816.361, 790.415 | **798.016** | 1.7% | 823.487, 784.983, 785.890 | **785.890** | 2.8% | **-1.5%** | 0.6625 | `OK (NEUTRAL)` |

- **회귀 요약**: **회귀 0건**, **노이즈(noisy) 벤치마크 0건**.
- **측정 맥락**: CTest 전체 바이너리 측정에는 미최적화 영상 처리·렌더링 워크로드(Gaussian 및 이방성 스무딩, 형태학 연산, region growing, 합성 테스트 픽스처 할당 등)가 포함되어 전체 실행 시간의 상당 부분을 차지합니다. `#586`, `#587`, `#588`의 세부 최적화는 메타데이터 스캔 시 전체 픽셀 데이터 읽기 제거, ITK-to-VTK 전체 볼륨 깊은 복사 제거, NEON RGBA-to-RGB 변환을 통한 프레임 캡처 및 인코더 버퍼 재사용, 렌더 루프 및 WebSocket 전송 락 경합 제거, LUT HU 변환 및 4D Flow 위상 조립 병렬화, 다중 패스 라벨 볼륨 스캔 융합, 구조화 격자 등표면 추출의 `vtkFlyingEdges3D` 전환을 수행합니다.

### 2.2 단일 실행 벤치마크 소요 시간 (워밍업 vs `82be7936` 교차 참조)

| 스위트 | `performance-regression` 워밍업 (Base -> Head) | `Build & Test` 벤치마크 단계 (`82be7936`) | 측정 종류 |
|---|---|---|---|
| `performance_benchmark_test` | 2.01 s -> 0.85 s | 0.83 s | 단일 실행 CTest 벽시계 시간 |
| `rendering_benchmark_test` | 0.48 s -> 0.47 s | 0.57 s | 단일 실행 CTest 벽시계 시간 |
| 합계 (`ctest -R "[Bb]enchmark"`) | - | **1.40 s** | 단일 실행 CTest 총합 |

참고: 위 단일 실행 `ctest` 시간은 2.1절의 3라운드 교차 A/B 중앙값(`445.516 ms` 및 `785.890 ms`)과 별개의 측정입니다.

---

## 3. 검증 매트릭스 (`82be7936` `macos-15` Release CI 및 로컬 새니타이저)

### 3.1 `macos-15` CI 스위트 (`82be7936`, 7/7 체크 통과)

| 검증 스위트 | 통과 / 전체 | 건너뜀 | 실패 | 소요 시간 | 비고 |
|---|---|---|---|---|---|
| 유닛 테스트 | `188 / 188` | 0 | 0 | `83.45 s` | `offscreen_render_context_test` (`1.92 s`) 및 `render_session_manager_test` (`32.80 s`) 포함 |
| 동시성 테스트 | `1 / 1` | 0 | 0 | `3.74 s` | 다중 스레드 동기화 및 스트레스 스위트 |
| 벤치마크 테스트 | `2 / 2` | 0 | 0 | `1.40 s` | `performance_benchmark_test` (`0.83 s`), `rendering_benchmark_test` (`0.57 s`) |
| 통합 테스트 | `6 / 6` | 0 | 0 | `5.53 s` | 종단간 DICOM 로딩, 슬라이스 정렬, 스트리밍 테스트 |
| **합계 (`Test Results`)** | **`197 / 197`** | **0** | **0** | - | 등록된 모든 테스트 실행 파일의 전체 CTest 통과 |
| 퍼징 (`fuzz_enhanced_dicom_parser`, `fuzz_zip_archive`) | 통과 | 0 | 0 | - | Fuzzing CI 체크 통과 |
| 성능 회귀 게이트 (`performance-regression.yml`) | 통과 | 0 | 0 | - | 회귀 0건, 노이즈 0건 |

### 3.2 로컬 호스트 새니타이저 검증

`-fsanitize=address,undefined` 및 `-fsanitize=thread` 옵션으로 `clang++ -std=c++23 -O2 -Wall -Wextra -Werror -Wconversion`에서 컴파일한 독립 C++23 커널 하네스가 경고 0건 및 새니타이저 발견 0건으로 다음 항목을 통과했습니다:

- `include/core/detail/parallel_for.hpp` (`parallelForChunks` 경계 사례 및 동시 청크 쓰기)
- 정렬 및 비정렬 테일 너비에 대한 ARM64 NEON(`vld4q_u8`/`vst3q_u8`) 및 스칼라 RGBA-to-RGB 변환
- `FrameExtractor`의 16비트 부호 있는 HU LUT 절삭/반올림 일치성 및 `uint16_t` 오버플로 클램핑
- `RenderSessionManager` 및 `WebSocketFrameStreamer`와 일치하는 락프리 스냅샷 및 `std::recursive_mutex` 재진입 `onClose` 안전성
- `OffscreenRenderContext`의 `pthread_main_np()` 메인 스레드 OpenGL 프로브 캐싱 상태 머신 (`test_opengl_guard`)

---

## 4. 구현된 최적화 요약

### 4.1 `#586`: DICOM 수집 및 제로 카피 ITK/VTK 브릿지
- **메타데이터 전용 태그 파싱** (`src/core/dicom/dicom_loader.cpp`, `src/services/enhanced_dicom/enhanced_dicom_parser.cpp`): `DicomLoader::loadFile()`을 `UpdateOutputInformation()`으로 전환하고, `extractSliceInfo()`(`scanDirectory()`)가 `gdcm::Reader::ReadSelectedTags`(`itk::GDCMImageIO::ReadImageInformation()` 폴백)를 통해 `(0020,0013)`, `(0020,0032)`, `(0020,0037)`, `(0020,1041)`만 읽도록 갱신했으며, 두 `isEnhancedDicom()` 헬퍼가 `(0008,0016)`만 읽도록 전환했습니다.
- **제로 카피 `ImageConverter::itkToVtk`** (`src/core/image/image_converter.cpp`): `CTImageType`, `MRImageType`, `FloatImageType` 전반의 `itk::ImageToVTKImageFilter` + `DeepCopy`를 `SetArray(..., save=1)`로 교체하여 spacing, origin, extent, 방향 행렬 및 활성 스칼라 정보를 유지하면서 `vtkDataArray`의 `vtkCommand::DeleteEvent`를 관찰하는 `vtkCallbackCommand`로 `ImageType::Pointer` 수명을 고정했습니다.
- **영역 기반 프레임 디코딩 및 16비트 클램핑 수정** (`src/services/enhanced_dicom/frame_extractor.cpp`): `extractFrame()` 및 엄격 부분집합 `assembleVolumeFromFrames()`에 `gdcm::ImageRegionReader` + `gdcm::BoxRegion`(`gdcm::ImageReader` 폴백 포함)을 적용하고, 원시 `new short[]`를 `std::unique_ptr<short[]>`로 교체하며, 픽셀별 분기를 `convertSlicePixels<SrcPixelT>`로 호이스팅하고, 리스케일 전 `uint16_t` 음수 래핑 버그를 수정하고, `parallelForChunks`로 슬라이스 변환을 병렬화했습니다.

### 4.2 `#587`: 렌더 세션 동시성, 스트리밍 교착 수정 및 버퍼 재사용
- **락프리 렌더 루프 틱** (`src/services/render/render_session_manager.cpp`): 세션을 `std::atomic<bool> active` 및 `std::atomic<uint32_t> frameSeq`가 포함된 `std::shared_ptr<SessionEntry>`로 저장하여 `renderAllSessions()`가 활성 엔트리를 스냅샷한 뒤 프레임 캡처 및 콜백 호출 전에 `mutex_`를 해제합니다.
- **WebSocket 재진입 `onClose` 교착 및 UAF 방지** (`src/services/render/websocket_frame_streamer.cpp`): `ConnectionEntry`(`std::shared_ptr`, `std::atomic<bool> open`, `std::recursive_mutex sendMutex`)로 연결을 관리하며, `pushFrame()`이 `mutex_` 아래에서 대상을 스냅샷한 후 락을 해제하고 프레임 생성 및 `send_binary`를 동시 또는 재진입 `onClose`에 대해 안전하게 동기화합니다.
- **오프스크린 캡처, macOS 메인 스레드 OpenGL 안전성 및 인코더 재사용** (`offscreen_render_context.{hpp,cpp}`, `render_session.{hpp,cpp}`, `volume_renderer.{hpp,cpp}`, `mpr_renderer.{hpp,cpp}`, `frame_encoder.cpp`): `#ifdef __APPLE__` `pthread_main_np()` 메인 스레드 초기화 및 `captureInto()` 예외 가드와 함께 컨텍스트당 `SupportsOpenGL()`을 캐싱하고, `windowToImage->ShouldRerenderOff()` 적용, 호출자 재사용 `captureFrame(std::vector<uint8_t>&)` 오버로드 노출, `vtkJPEGWriter`/`vtkPNGWriter` 및 차원 일치 `vtkImageData` 재사용, ARM64 NEON + 언롤된 스칼라 RGBA-to-RGB 변환을 구현했습니다.
- **인플레이스 MPR 지오메트리 및 라벨 맵 슬라이싱** (`src/services/render/mpr_renderer.cpp`, `src/services/segmentation/mpr_segmentation_renderer.cpp`): `updateCrosshair()`에서 사전 할당된 크로스헤어 `vtkPoints`/`vtkPolyData`를 인플레이스로 갱신하고 `extractSlice()`에서 ITK `LabelMapType`을 재사용 가능한 `sliceData` 버퍼로 직접 슬라이싱합니다.

### 4.3 `#588`: HU LUT, 병렬 4D Flow 조립, 단일 패스 볼륨 및 `vtkFlyingEdges3D`
- **유계 C++23 스레드 풀 헬퍼** (`include/core/detail/parallel_for.hpp`): `std::execution::par` 없이 RAII 조인을 수행하는 `std::thread` 기반 `parallelForChunks`를 추가했습니다.
- **HU 변환 고속 경로** (`src/core/image/image_converter.cpp`, `src/core/image/hounsfield_converter.cpp`): 항등 리스케일(`slope == 1.0 && intercept == 0.0`) 단축 경로를 적용하고, 정확한 절삭 및 반올림/클램핑 계약을 유지하면서 대용량 볼륨을 16비트 LUT + `parallelForChunks`로 벡터화했습니다.
- **병렬 4D Flow 조립** (`src/services/flow/velocity_field_assembler.cpp`): `applyVENCScalingToImage()`의 원시 버퍼 최대값 리덕션 및 VENC 스케일링을 병렬화하고, `std::once_flag` ITK 팩토리 워밍업 및 `std::mutex`로 동기화된 단조 진행률 보고와 함께 `assembleAllPhases()`를 유계 병렬 실행했습니다.
- **융합 볼륨 계산 및 `vtkFlyingEdges3D` 마이그레이션** (`src/services/measurement/volume_calculator.cpp`, `src/services/render/surface_renderer.cpp`, `src/services/export/mesh_exporter.cpp`): 개수, 바운딩 박스, 이진 마스크 생성을 단일 원시 버퍼 스캔(`scanSingleLabel` / `scanAllLabels`)으로 융합하고, 구조화 `vtkImageData` 등표면 추출을 `dims >= 2` 가드와 함께 `vtkMarchingCubes`에서 `vtkFlyingEdges3D`로 전환했습니다.
