---
doc_id: "DCV-PERF-003"
doc_title: "DICOM Viewer Performance Benchmarks"
doc_version: "0.3.0"
doc_date: "2026-12-21"
doc_status: "Released"
project: "dicom_viewer"
category: "PERF"
---

# DICOM Viewer Performance Benchmarks

> **SSOT**: This document summarizes measured CI A/B and CTest benchmark runs for `kcenon/dicom_viewer`. Complete runner manifests, interleaved round data, sanitizer verification harnesses, and optimization notes are recorded in [performance/BASELINE.md](performance/BASELINE.md).

**Version**: 0.3.0
**Last Updated**: 2026-12-21
**Language**: **English** | [한국어](BENCHMARKS.kr.md)

---

## Executive Summary

Performance benchmarks (`performance_benchmark_test` and `rendering_benchmark_test`) were measured on GitHub Actions `macos-15` Release builds (AppleClang, C++23, `DICOM_VIEWER_BENCHMARK_MULTIPLIER: 3.0`) via `.github/workflows/performance-regression.yml` (3 interleaved rounds per binary, 15% regression threshold) comparing `373341ab` (base) and `82be7936` (`#586`, `#587`, `#588`).

- **`rendering_benchmark_test` (3-round A/B median)**: **445.516 ms** (Head `82be7936`) vs. **459.019 ms** (Base `373341ab`), **-2.9%** delta (`p = 0.3827`, `OK (NEUTRAL)`), CV `3.2%`.
- **`performance_benchmark_test` (3-round A/B median)**: **785.890 ms** (Head `82be7936`) vs. **798.016 ms** (Base `373341ab`), **-1.5%** delta (`p = 0.6625`, `OK (NEUTRAL)`), CV `2.8%`.
- **Single-Run CTest Benchmarks (`82be7936`)**: `performance_benchmark_test` (`0.83 s`) + `rendering_benchmark_test` (`0.57 s`) = **1.40 s** combined.
- **Full CI Verification (`82be7936`, 7/7 checks)**: `197 / 197` CTest suites passing (`188 / 188` unit, `1 / 1` concurrency, `2 / 2` benchmark, `6 / 6` integration), fuzzing passing (`fuzz_enhanced_dicom_parser`, `fuzz_zip_archive`), and `0` regressions / `0` noisy benchmarks.

---

## Interleaved A/B Benchmark Summary (`macos-15` Release CI)

| Target | Base Median (ms) | Base CV | Head Median (ms) | Head CV | Delta | p-value | Single-Run (`82be7936`) | Status |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: | --- |
| `rendering_benchmark_test` | 459.019 | 4.5% | 445.516 | 3.2% | -2.9% | 0.3827 | 0.57 s | `OK (NEUTRAL)` |
| `performance_benchmark_test` | 798.016 | 1.7% | 785.890 | 2.8% | -1.5% | 0.6625 | 0.83 s | `OK (NEUTRAL)` |

See [performance/BASELINE.md](performance/BASELINE.md#2-live-macos-15-ci-ab-benchmark-results-performance-regressionyml) for per-round timings and warmup comparisons.

---

## Optimization Summary (`#586`, `#587`, `#588`)

1. **DICOM Ingest & Zero-Copy ITK/VTK Bridge (`#586`)**:
   - Metadata-only tag parsing in `DicomLoader::loadFile()`, `scanDirectory()` (`gdcm::Reader::ReadSelectedTags`), and `isEnhancedDicom()`.
   - Zero-copy `ImageConverter::itkToVtk` via `SetArray(..., save=1)` with `vtkCallbackCommand` lifetime pinning.
   - Region-based multi-frame extraction (`gdcm::ImageRegionReader`) and parallel slice conversion via `parallelForChunks`.
2. **Render Session Concurrency & Buffer Reuse (`#587`)**:
   - Lock-free `renderAllSessions()` loop snapshots in `RenderSessionManager` and reentrant `onClose`-safe framing in `WebSocketFrameStreamer`.
   - Cached macOS `pthread_main_np()` OpenGL probe in `OffscreenRenderContext`, `ShouldRerenderOff()`, reusable `captureFrame(std::vector<uint8_t>&)`, writer reuse, and ARM64 NEON RGBA-to-RGB conversion in `FrameEncoder`.
   - In-place crosshair updates (`MPRRenderer`) and reusable label slice buffers (`MPRSegmentationRenderer`).
3. **HU LUTs, Parallel 4D Flow, Single-Pass Volumes & `vtkFlyingEdges3D` (`#588`)**:
   - Bounded `parallelForChunks` helper (`include/core/detail/parallel_for.hpp`) with identity rescale short-circuit and 16-bit LUTs in `HounsfieldConverter`.
   - Parallel VENC scaling and cardiac phase assembly in `VelocityFieldAssembler`.
   - Fused single-pass label scans in `VolumeCalculator` and migration of structured grid isosurface extraction from `vtkMarchingCubes` to **`vtkFlyingEdges3D`** across `SurfaceRenderer`, `MeshExporter`, and `VolumeCalculator`.

---

## Reproduction

```bash
# Configure and build Release tests including benchmarks
cmake -B build -DCMAKE_BUILD_TYPE=Release -DBUILD_TESTS=ON
cmake --build build --parallel

# Run benchmark suites via CTest
ctest --test-dir build -R "[Bb]enchmark" --output-on-failure
```

See [benchmarks/README.md](../benchmarks/README.md) and [performance/BASELINE.md](performance/BASELINE.md) for standalone execution details and local ASan/UBSan/TSan kernel verification harnesses.
