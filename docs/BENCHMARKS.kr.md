---
doc_id: "DCV-PERF-004"
doc_title: "DICOM Viewer 성능 벤치마크"
doc_version: "0.3.0"
doc_date: "2026-12-21"
doc_status: "Released"
project: "dicom_viewer"
category: "PERF"
---

# DICOM Viewer 성능 벤치마크

> **SSOT**: 이 문서는 `kcenon/dicom_viewer`의 측정된 CI A/B 및 CTest 벤치마크 결과를 요약합니다. 전체 러너 매니페스트, 라운드별 원시 데이터, 새니타이저 검증 하네스 및 최적화 세부 사항은 [performance/BASELINE.kr.md](performance/BASELINE.kr.md)에 기록되어 있습니다.

**버전**: 0.3.0
**최종 업데이트**: 2026-12-21
**언어**: [English](BENCHMARKS.md) | **한국어**

---

## 요약

GitHub Actions `macos-15` Release 빌드(AppleClang, C++23, `DICOM_VIEWER_BENCHMARK_MULTIPLIER: 3.0`)에서 `.github/workflows/performance-regression.yml`(바이너리당 교차 3라운드, 회귀 임계치 15%)을 통해 `373341ab`(기준)와 `82be7936`(`#586`, `#587`, `#588`)을 비교 측정했습니다.

- **`rendering_benchmark_test` (3라운드 A/B 중앙값)**: **445.516 ms** (Head `82be7936`) vs. **459.019 ms** (Base `373341ab`), 변화율 **-2.9%** (`p = 0.3827`, `OK (NEUTRAL)`), CV `3.2%`.
- **`performance_benchmark_test` (3라운드 A/B 중앙값)**: **785.890 ms** (Head `82be7936`) vs. **798.016 ms** (Base `373341ab`), 변화율 **-1.5%** (`p = 0.6625`, `OK (NEUTRAL)`), CV `2.8%`.
- **단일 실행 CTest 벤치마크 (`82be7936`)**: `performance_benchmark_test` (`0.83 s`) + `rendering_benchmark_test` (`0.57 s`) = 총 **1.40 s**.
- **전체 CI 검증 (`82be7936`, 7/7 체크 통과)**: CTest `197 / 197` 통과(유닛 `188 / 188`, 동시성 `1 / 1`, 벤치마크 `2 / 2`, 통합 `6 / 6`), 퍼징(`fuzz_enhanced_dicom_parser`, `fuzz_zip_archive`) 통과, 회귀 `0`건 / 노이즈 `0`건.

---

## 교차 A/B 벤치마크 요약 (`macos-15` Release CI)

| 대상 바이너리 | Base 중앙값 (ms) | Base CV | Head 중앙값 (ms) | Head CV | 변화율 | p-value | 단일 실행 (`82be7936`) | 상태 |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: | --- |
| `rendering_benchmark_test` | 459.019 | 4.5% | 445.516 | 3.2% | -2.9% | 0.3827 | 0.57 s | `OK (NEUTRAL)` |
| `performance_benchmark_test` | 798.016 | 1.7% | 785.890 | 2.8% | -1.5% | 0.6625 | 0.83 s | `OK (NEUTRAL)` |

라운드별 소요 시간 및 워밍업 비교는 [performance/BASELINE.kr.md](performance/BASELINE.kr.md#2-라이브-macos-15-ci-ab-벤치마크-결과-performance-regressionyml)를 참조하세요.

---

## 최적화 요약 (`#586`, `#587`, `#588`)

1. **DICOM 수집 및 제로 카피 ITK/VTK 브릿지 (`#586`)**:
   - `DicomLoader::loadFile()`, `scanDirectory()`(`gdcm::Reader::ReadSelectedTags`) 및 `isEnhancedDicom()`에서 메타데이터 전용 태그 파싱 적용.
   - `vtkCallbackCommand` 수명 고정을 통한 제로 카피 `ImageConverter::itkToVtk`(`SetArray(..., save=1)`).
   - 영역 기반 멀티프레임 추출(`gdcm::ImageRegionReader`) 및 `parallelForChunks` 병렬 슬라이스 변환.
2. **렌더 세션 동시성 및 버퍼 재사용 (`#587`)**:
   - `RenderSessionManager`의 락프리 `renderAllSessions()` 루프 스냅샷 및 `WebSocketFrameStreamer`의 재진입 `onClose` 안전 프레이밍.
   - `OffscreenRenderContext`의 macOS `pthread_main_np()` OpenGL 프로브 캐싱, `ShouldRerenderOff()`, 재사용 가능한 `captureFrame(std::vector<uint8_t>&)`, 라이터 재사용 및 `FrameEncoder`의 ARM64 NEON RGBA-to-RGB 변환.
   - 인플레이스 크로스헤어 갱신(`MPRRenderer`) 및 재사용 라벨 슬라이스 버퍼(`MPRSegmentationRenderer`).
3. **HU LUT, 병렬 4D Flow, 단일 패스 볼륨 및 `vtkFlyingEdges3D` (`#588`)**:
   - 유계 `parallelForChunks` 헬퍼(`include/core/detail/parallel_for.hpp`), `HounsfieldConverter` 항등 리스케일 단축 경로 및 16비트 LUT.
   - `VelocityFieldAssembler`의 병렬 VENC 스케일링 및 심장 위상 조립.
   - `VolumeCalculator`의 단일 패스 라벨 스캔 융합 및 `SurfaceRenderer`, `MeshExporter`, `VolumeCalculator` 전반의 구조화 격자 등표면 추출을 `vtkMarchingCubes`에서 **`vtkFlyingEdges3D`**로 전환.

---

## 재현 방법

```bash
# 벤치마크 포함 Release 테스트 구성 및 빌드
cmake -B build -DCMAKE_BUILD_TYPE=Release -DBUILD_TESTS=ON
cmake --build build --parallel

# CTest로 벤치마크 스위트 실행
ctest --test-dir build -R "[Bb]enchmark" --output-on-failure
```

독립 실행 방법 및 로컬 ASan/UBSan/TSan 커널 검증 하네스는 [benchmarks/README.md](../benchmarks/README.md)와 [performance/BASELINE.kr.md](performance/BASELINE.kr.md)를 참조하세요.
