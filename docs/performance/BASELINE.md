---
doc_id: "DCV-PERF-001"
doc_title: "DICOM Viewer Performance Baseline and Optimization Report"
doc_version: "1.0.0"
doc_date: "2026-12-20"
doc_status: "Released"
project: "dicom_viewer"
category: "PERF"
---

# DICOM Viewer Performance Baseline and Optimization Report

> **Language:** **English** | [한국어](BASELINE.kr.md)

## 1. Environment and Methodology

- **CI Runner**: GitHub Actions `macos-15` (Release build, AppleClang, C++23)
- **A/B Benchmark Workflow**: `performance-regression.yml` (3 interleaved rounds per binary, 15% regression threshold, `DICOM_VIEWER_BENCHMARK_MULTIPLIER: 3.0`)
- **Base Commit**: `373341ab` (`main` prior to Tier 6 optimization series)
- **Head Commit**: `82be7936` (`perf/tier6-dicom-viewer-optimizations` / PR #589)

CTest executes whole benchmark test binaries (`performance_benchmark_test` and `rendering_benchmark_test`). Interleaved A/B medians compare full binary runtimes across 3 alternating rounds, whereas single-run wall-clock durations (`performance-regression` warmup and `Build & Test` benchmark step) reflect individual sequential invocations.

---

## 2. Live `macos-15` CI A/B Benchmark Results (`performance-regression.yml`)

### 2.1 Interleaved A/B Medians (3 Rounds, Base `373341ab` vs Head `82be7936`)

| Target | Base Rounds (ms) | Base Median (ms) | Base CV | Head Rounds (ms) | Head Median (ms) | Head CV | Delta | p-value | Status |
|---|---|---|---|---|---|---|---|---|---|
| `rendering_benchmark_test` | 455.959, 494.271, 459.019 | **459.019** | 4.5% | 467.539, 440.409, 445.516 | **445.516** | 3.2% | **-2.9%** | 0.3827 | `OK (NEUTRAL)` |
| `performance_benchmark_test` | 798.016, 816.361, 790.415 | **798.016** | 1.7% | 823.487, 784.983, 785.890 | **785.890** | 2.8% | **-1.5%** | 0.6625 | `OK (NEUTRAL)` |

- **Regression Summary**: **0 regressions**, **0 noisy** benchmarks.
- **Measurement Context**: CTest whole-binary measurements include non-optimized processing and rendering workloads (such as Gaussian and anisotropic smoothing, morphological operations, region growing, and synthetic test fixture allocation), which dominate total binary execution time. Targeted micro-level gains from `#586`, `#587`, and `#588` eliminate full pixel-data reads during metadata scanning, remove full-volume ITK-to-VTK deep copies, reuse frame capture and encoder buffers with NEON RGBA-to-RGB conversion, remove render-loop and WebSocket push lock contention, parallelize LUT HU conversion and 4D flow phase assembly, fuse multi-pass label volume scans, and migrate structured grid isosurfaces to `vtkFlyingEdges3D`.

### 2.2 Single-Run Benchmark Durations (Warmup vs Interleaved Reference on `82be7936`)

| Suite | `performance-regression` Warmup (Base -> Head) | `Build & Test` Benchmark Step (`82be7936`) | Measurement Kind |
|---|---|---|---|
| `performance_benchmark_test` | 2.01 s -> 0.85 s | 0.83 s | Single-run CTest wall time |
| `rendering_benchmark_test` | 0.48 s -> 0.47 s | 0.57 s | Single-run CTest wall time |
| Combined (`ctest -R "[Bb]enchmark"`) | - | **1.40 s** | Single-run CTest total |

Note: Single-run `ctest` timings above are distinct from the 3-round interleaved A/B medians in Section 2.1 (`445.516 ms` and `785.890 ms`).

---

## 3. Verification Matrix (`macos-15` Release CI on `82be7936` & Local Sanitizers)

### 3.1 `macos-15` CI Suite (`82be7936`, 7/7 Checks Passing)

| Verification Suite | Passed / Total | Skipped | Failed | Wall Time | Notes |
|---|---|---|---|---|---|
| Unit Tests | `188 / 188` | 0 | 0 | `83.45 s` | Includes `offscreen_render_context_test` (`1.92 s`) and `render_session_manager_test` (`32.80 s`) |
| Concurrency Tests | `1 / 1` | 0 | 0 | `3.74 s` | Multi-threaded synchronization and stress suite |
| Benchmark Tests | `2 / 2` | 0 | 0 | `1.40 s` | `performance_benchmark_test` (`0.83 s`), `rendering_benchmark_test` (`0.57 s`) |
| Integration Tests | `6 / 6` | 0 | 0 | `5.53 s` | End-to-end DICOM loading, slice ordering, and streaming tests |
| **Total (`Test Results`)** | **`197 / 197`** | **0** | **0** | - | Full CTest pass across all registered test executables |
| Fuzzing (`fuzz_enhanced_dicom_parser`, `fuzz_zip_archive`) | Passed | 0 | 0 | - | Fuzzing CI check green |
| Performance Regression Gate (`performance-regression.yml`) | Passed | 0 | 0 | - | 0 regressions, 0 noisy |

### 3.2 Local Host Sanitizer Verification

Standalone C++23 kernel harnesses compiled with `clang++ -std=c++23 -O2 -Wall -Wextra -Werror -Wconversion` under both `-fsanitize=address,undefined` and `-fsanitize=thread` passed with 0 warnings and 0 sanitizer findings covering:

- `include/core/detail/parallel_for.hpp` (`parallelForChunks` edge cases and concurrent chunk writes)
- ARM64 NEON (`vld4q_u8`/`vst3q_u8`) and scalar RGBA-to-RGB conversion across aligned and unaligned tail widths
- 16-bit signed HU LUT truncation/rounding parity and `uint16_t` overflow clamping in `FrameExtractor`
- Lock-free snapshot and `std::recursive_mutex` reentrant `onClose` safety matching `RenderSessionManager` and `WebSocketFrameStreamer`
- `OffscreenRenderContext` `pthread_main_np()` main-thread OpenGL probe caching state machine (`test_opengl_guard`)

---

## 4. Summary of Optimizations Implemented

### 4.1 `#586`: DICOM Ingest & Zero-Copy ITK/VTK Bridge
- **Metadata-only tag parsing** (`src/core/dicom/dicom_loader.cpp`, `src/services/enhanced_dicom/enhanced_dicom_parser.cpp`): Switched `DicomLoader::loadFile()` to `UpdateOutputInformation()`, updated `extractSliceInfo()` (`scanDirectory()`) to read only `(0020,0013)`, `(0020,0032)`, `(0020,0037)`, and `(0020,1041)` via `gdcm::Reader::ReadSelectedTags` with `itk::GDCMImageIO::ReadImageInformation()` fallback, and switched both `isEnhancedDicom()` helpers to read only `(0008,0016)`.
- **Zero-copy `ImageConverter::itkToVtk`** (`src/core/image/image_converter.cpp`): Replaced `itk::ImageToVTKImageFilter` + `DeepCopy` across `CTImageType`, `MRImageType`, and `FloatImageType` with `SetArray(..., save=1)`, preserving spacing, origin, extent, direction matrix, and active scalar info, while pinning `ImageType::Pointer` via a `vtkCallbackCommand` observing `vtkCommand::DeleteEvent` on the `vtkDataArray`.
- **Region-based frame decoding and 16-bit clamping fix** (`src/services/enhanced_dicom/frame_extractor.cpp`): Used `gdcm::ImageRegionReader` + `gdcm::BoxRegion` in `extractFrame()` and strict-subset `assembleVolumeFromFrames()` (with `gdcm::ImageReader` fallback), replaced raw `new short[]` with `std::unique_ptr<short[]>`, hoisted per-pixel branching into `convertSlicePixels<SrcPixelT>`, fixed `uint16_t` wrap-to-negative before rescaling, and parallelized slice conversion via `parallelForChunks`.

### 4.2 `#587`: Render Session Concurrency, Streaming Deadlock Fix & Buffer Reuse
- **Lock-free render loop ticks** (`src/services/render/render_session_manager.cpp`): Stored sessions as `std::shared_ptr<SessionEntry>` with `std::atomic<bool> active` and `std::atomic<uint32_t> frameSeq` so `renderAllSessions()` snapshots active entries and releases `mutex_` prior to frame capture and callbacks.
- **WebSocket reentrant `onClose` deadlock & UAF guard** (`src/services/render/websocket_frame_streamer.cpp`): Managed connections through `ConnectionEntry` (`std::shared_ptr`, `std::atomic<bool> open`, `std::recursive_mutex sendMutex`); `pushFrame()` snapshots targets under `mutex_`, unlocks, frames outside lock, and synchronizes `send_binary` against concurrent or reentrant `onClose`.
- **Offscreen capture, macOS main-thread OpenGL safety & encoder reuse** (`offscreen_render_context.{hpp,cpp}`, `render_session.{hpp,cpp}`, `volume_renderer.{hpp,cpp}`, `mpr_renderer.{hpp,cpp}`, `frame_encoder.cpp`): Cached `SupportsOpenGL()` per context with `#ifdef __APPLE__` `pthread_main_np()` main-thread initialization and exception guards in `captureInto()`, added `windowToImage->ShouldRerenderOff()`, exposed caller-reusable `captureFrame(std::vector<uint8_t>&)` overloads, reused `vtkJPEGWriter`/`vtkPNGWriter` and dimension-matched `vtkImageData`, and added ARM64 NEON + unrolled scalar RGBA-to-RGB conversion.
- **In-place MPR geometry & label-map slicing** (`src/services/render/mpr_renderer.cpp`, `src/services/segmentation/mpr_segmentation_renderer.cpp`): Updated pre-allocated crosshair `vtkPoints`/`vtkPolyData` in place in `updateCrosshair()` and sliced ITK `LabelMapType` directly into reusable `sliceData` buffers in `extractSlice()`.

### 4.3 `#588`: HU LUTs, Parallel 4D Flow Assembly, Single-Pass Volumes & `vtkFlyingEdges3D`
- **Bounded C++23 thread pool helper** (`include/core/detail/parallel_for.hpp`): Added `parallelForChunks` using `std::thread` with RAII joining without requiring `std::execution::par`.
- **HU conversion fast paths** (`src/core/image/image_converter.cpp`, `src/core/image/hounsfield_converter.cpp`): Short-circuited identity rescale (`slope == 1.0 && intercept == 0.0`) and vectorized large volumes through 16-bit LUTs + `parallelForChunks` while preserving exact truncation and rounding/clamping contracts.
- **Parallel 4D flow assembly** (`src/services/flow/velocity_field_assembler.cpp`): Parallelized raw-buffer max reduction and VENC scaling in `applyVENCScalingToImage()`, and bounded parallel cardiac phase assembly in `assembleAllPhases()` with `std::once_flag` ITK factory warmup and `std::mutex`-synchronized monotonic progress reporting.
- **Fused volume calculation & `vtkFlyingEdges3D` migration** (`src/services/measurement/volume_calculator.cpp`, `src/services/render/surface_renderer.cpp`, `src/services/export/mesh_exporter.cpp`): Fused count, bounding box, and binary mask creation into single raw-buffer scans (`scanSingleLabel` / `scanAllLabels`), and migrated structured `vtkImageData` isosurface extraction from `vtkMarchingCubes` to `vtkFlyingEdges3D` with `dims >= 2` guards.
