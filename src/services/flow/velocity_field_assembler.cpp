// BSD 3-Clause License
//
// Copyright (c) 2021-2025, 🍀☀🌕🌥 🌊
//
// Redistribution and use in source and binary forms, with or without
// modification, are permitted provided that the following conditions are met:
//
// 1. Redistributions of source code must retain the above copyright notice, this
//    list of conditions and the following disclaimer.
//
// 2. Redistributions in binary form must reproduce the above copyright notice,
//    this list of conditions and the following disclaimer in the documentation
//    and/or other materials provided with the distribution.
//
// 3. Neither the name of the copyright holder nor the names of its
//    contributors may be used to endorse or promote products derived from
//    this software without specific prior written permission.
//
// THIS SOFTWARE IS PROVIDED BY THE COPYRIGHT HOLDERS AND CONTRIBUTORS "AS IS"
// AND ANY EXPRESS OR IMPLIED WARRANTIES, INCLUDING, BUT NOT LIMITED TO, THE
// IMPLIED WARRANTIES OF MERCHANTABILITY AND FITNESS FOR A PARTICULAR PURPOSE ARE
// DISCLAIMED. IN NO EVENT SHALL THE COPYRIGHT HOLDER OR CONTRIBUTORS BE LIABLE
// FOR ANY DIRECT, INDIRECT, INCIDENTAL, SPECIAL, EXEMPLARY, OR CONSEQUENTIAL
// DAMAGES (INCLUDING, BUT NOT LIMITED TO, PROCUREMENT OF SUBSTITUTE GOODS OR
// SERVICES; LOSS OF USE, DATA, OR PROFITS; OR BUSINESS INTERRUPTION) HOWEVER
// CAUSED AND ON ANY THEORY OF LIABILITY, WHETHER IN CONTRACT, STRICT LIABILITY,
// OR TORT (INCLUDING NEGLIGENCE OR OTHERWISE) ARISING IN ANY WAY OUT OF THE USE
// OF THIS SOFTWARE, EVEN IF ADVISED OF THE POSSIBILITY OF SUCH DAMAGE.

#include "services/flow/velocity_field_assembler.hpp"
#include "core/detail/parallel_for.hpp"

#include <algorithm>
#include <atomic>
#include <cmath>
#include <cstddef>
#include <format>
#include <mutex>
#include <optional>
#include <thread>
#include <vector>

#include <itkComposeImageFilter.h>
#include <itkGDCMImageIO.h>
#include <itkImageRegionIterator.h>
#include <itkImageSeriesReader.h>

#include <kcenon/common/logging/log_macros.h>

namespace {

using FloatImage3D = dicom_viewer::services::FloatImage3D;
using VectorImage3D = dicom_viewer::services::VectorImage3D;

/// Read a 3D scalar volume from a list of DICOM slice files
FloatImage3D::Pointer readScalarVolume(
    const std::vector<std::string>& sliceFiles) {
    using ReaderType = itk::ImageSeriesReader<FloatImage3D>;
    auto reader = ReaderType::New();
    auto gdcmIO = itk::GDCMImageIO::New();
    reader->SetImageIO(gdcmIO);
    reader->SetFileNames(sliceFiles);
    reader->Update();
    return reader->GetOutput();
}

/// Compose 3 scalar images into a vector image
VectorImage3D::Pointer composeVectorField(
    FloatImage3D::Pointer vx,
    FloatImage3D::Pointer vy,
    FloatImage3D::Pointer vz) {
    using ComposerType = itk::ComposeImageFilter<FloatImage3D, VectorImage3D>;
    auto composer = ComposerType::New();
    composer->SetInput(0, vx);
    composer->SetInput(1, vy);
    composer->SetInput(2, vz);
    composer->Update();
    return composer->GetOutput();
}

float findMaxValueParallel(
    const float* data,
    size_t numPixels,
    bool takeAbs,
    bool allowParallel)
{
    constexpr size_t kMinParallelPixels = 65536;
    const unsigned int hw = std::thread::hardware_concurrency();
    const size_t maxWorkers = (hw > 1) ? static_cast<size_t>(hw) : size_t{1};

    if (!allowParallel || maxWorkers <= 1 || numPixels < kMinParallelPixels) {
        float localMax = 0.0f;
        if (takeAbs) {
            for (size_t i = 0; i < numPixels; ++i) {
                const float absVal = std::abs(data[i]);
                if (absVal > localMax) {
                    localMax = absVal;
                }
            }
        } else {
            for (size_t i = 0; i < numPixels; ++i) {
                if (data[i] > localMax) {
                    localMax = data[i];
                }
            }
        }
        return localMax;
    }

    const size_t numWorkers = std::min<size_t>(
        maxWorkers, (numPixels + kMinParallelPixels - 1) / kMinParallelPixels);
    const size_t chunkSize = (numPixels + numWorkers - 1) / numWorkers;

    struct alignas(64) PaddedMax {
        float value = 0.0f;
    };
    std::vector<PaddedMax> workerMax(numWorkers);

    auto scanRange = [data, takeAbs](size_t begin, size_t end) -> float {
        float localMax = 0.0f;
        if (takeAbs) {
            for (size_t i = begin; i < end; ++i) {
                const float absVal = std::abs(data[i]);
                if (absVal > localMax) {
                    localMax = absVal;
                }
            }
        } else {
            for (size_t i = begin; i < end; ++i) {
                if (data[i] > localMax) {
                    localMax = data[i];
                }
            }
        }
        return localMax;
    };

    {
        struct ThreadJoiner {
            std::vector<std::thread> threads;
            ~ThreadJoiner() {
                for (auto& t : threads) {
                    if (t.joinable()) {
                        t.join();
                    }
                }
            }
        } joiner;

        joiner.threads.reserve(numWorkers - 1);
        for (size_t w = 1; w < numWorkers; ++w) {
            const size_t begin = w * chunkSize;
            if (begin >= numPixels) {
                break;
            }
            const size_t end = std::min(begin + chunkSize, numPixels);
            joiner.threads.emplace_back([&, w, begin, end]() {
                workerMax[w].value = scanRange(begin, end);
            });
        }

        const size_t firstEnd = std::min(chunkSize, numPixels);
        workerMax[0].value = scanRange(0, firstEnd);
    }

    float globalMax = 0.0f;
    for (const auto& m : workerMax) {
        if (m.value > globalMax) {
            globalMax = m.value;
        }
    }
    return globalMax;
}

/// Apply VENC scaling to all pixels of a scalar image (in-place)
void applyVENCScalingToImage(
    FloatImage3D::Pointer image,
    double venc,
    bool isSigned,
    bool allowParallel)
{
    if (!image) {
        return;
    }

    const auto buffered = image->GetBufferedRegion();
    const auto largest = image->GetLargestPossibleRegion();
    float* data = image->GetBufferPointer();
    const size_t numPixels = buffered.GetNumberOfPixels();

    if (!data || numPixels == 0) {
        return;
    }

    if (buffered != largest) {
        using IteratorType = itk::ImageRegionIterator<FloatImage3D>;
        IteratorType it(image, largest);
        if (isSigned) {
            float maxAbs = 0.0f;
            for (it.GoToBegin(); !it.IsAtEnd(); ++it) {
                const float absVal = std::abs(it.Get());
                if (absVal > maxAbs) {
                    maxAbs = absVal;
                }
            }
            if (maxAbs > 0.0f) {
                const float scale = static_cast<float>(venc) / maxAbs;
                for (it.GoToBegin(); !it.IsAtEnd(); ++it) {
                    it.Set(it.Get() * scale);
                }
            }
        } else {
            float maxVal = 0.0f;
            for (it.GoToBegin(); !it.IsAtEnd(); ++it) {
                if (it.Get() > maxVal) {
                    maxVal = it.Get();
                }
            }
            if (maxVal > 0.0f) {
                const float midpoint = maxVal / 2.0f;
                const float scale = static_cast<float>(venc) / midpoint;
                for (it.GoToBegin(); !it.IsAtEnd(); ++it) {
                    it.Set((it.Get() - midpoint) * scale);
                }
            }
        }
        image->Modified();
        return;
    }

    const size_t minParallel = allowParallel ? size_t{65536} : (numPixels + 1);

    if (isSigned) {
        const float maxAbs =
            findMaxValueParallel(data, numPixels, true, allowParallel);
        if (maxAbs > 0.0f) {
            const float scale = static_cast<float>(venc) / maxAbs;
            dicom_viewer::core::detail::parallelForChunks(
                numPixels, minParallel,
                [data, scale](size_t begin, size_t end) {
                    for (size_t i = begin; i < end; ++i) {
                        data[i] *= scale;
                    }
                });
        }
    } else {
        const float maxVal =
            findMaxValueParallel(data, numPixels, false, allowParallel);
        if (maxVal > 0.0f) {
            const float midpoint = maxVal / 2.0f;
            const float scale = static_cast<float>(venc) / midpoint;
            dicom_viewer::core::detail::parallelForChunks(
                numPixels, minParallel,
                [data, midpoint, scale](size_t begin, size_t end) {
                    for (size_t i = begin; i < end; ++i) {
                        data[i] = (data[i] - midpoint) * scale;
                    }
                });
        }
    }

    image->Modified();
}

std::expected<dicom_viewer::services::VelocityPhase, dicom_viewer::services::FlowError>
assemblePhaseInternal(
    const dicom_viewer::services::FlowSeriesInfo& seriesInfo,
    int phaseIndex,
    bool allowParallelPixels)
{
    using namespace dicom_viewer::services;

    if (phaseIndex < 0 ||
        phaseIndex >= static_cast<int>(seriesInfo.frameMatrix.size())) {
        return std::unexpected(FlowError{
            FlowError::Code::InvalidInput,
            "Phase index " + std::to_string(phaseIndex) + " out of range [0, " +
                std::to_string(seriesInfo.frameMatrix.size()) + ")"});
    }

    const auto& phaseFrames = seriesInfo.frameMatrix[phaseIndex];

    // Check required velocity components
    auto hasComponent = [&](VelocityComponent comp) {
        auto it = phaseFrames.find(comp);
        return it != phaseFrames.end() && !it->second.empty();
    };

    if (!hasComponent(VelocityComponent::Vx) ||
        !hasComponent(VelocityComponent::Vy) ||
        !hasComponent(VelocityComponent::Vz)) {
        return std::unexpected(FlowError{
            FlowError::Code::InconsistentData,
            "Phase " + std::to_string(phaseIndex) +
                " missing velocity components (need Vx, Vy, Vz)"});
    }

    try {
        // Read velocity component volumes
        LOG_DEBUG(std::format("Reading velocity components for phase {}", phaseIndex));

        auto vxImage = readScalarVolume(phaseFrames.at(VelocityComponent::Vx));
        auto vyImage = readScalarVolume(phaseFrames.at(VelocityComponent::Vy));
        auto vzImage = readScalarVolume(phaseFrames.at(VelocityComponent::Vz));

        // Apply VENC scaling to convert pixel values -> velocity (cm/s)
        const double vencX = seriesInfo.venc[0];
        const double vencY = seriesInfo.venc[1];
        const double vencZ = seriesInfo.venc[2];

        applyVENCScalingToImage(vxImage, vencX, seriesInfo.isSignedPhase, allowParallelPixels);
        applyVENCScalingToImage(vyImage, vencY, seriesInfo.isSignedPhase, allowParallelPixels);
        applyVENCScalingToImage(vzImage, vencZ, seriesInfo.isSignedPhase, allowParallelPixels);

        // Compose into vector field
        auto vectorField = composeVectorField(vxImage, vyImage, vzImage);

        // Read magnitude image if available
        FloatImage3D::Pointer magnitudeImage;
        if (hasComponent(VelocityComponent::Magnitude)) {
            magnitudeImage = readScalarVolume(
                phaseFrames.at(VelocityComponent::Magnitude));
        }

        VelocityPhase phase;
        phase.velocityField = vectorField;
        phase.magnitudeImage = magnitudeImage;
        phase.phaseIndex = phaseIndex;
        phase.triggerTime = seriesInfo.temporalResolution * phaseIndex;

        auto size = vectorField->GetLargestPossibleRegion().GetSize();
        LOG_DEBUG(std::format("Phase {} assembled: {}x{}x{}, VENC=[{:.1f},{:.1f},{:.1f}]",
                              phaseIndex, size[0], size[1], size[2],
                              vencX, vencY, vencZ));

        return phase;

    } catch (const itk::ExceptionObject& e) {
        return std::unexpected(FlowError{
            FlowError::Code::ParseFailed,
            "ITK error assembling phase " + std::to_string(phaseIndex) +
                ": " + e.GetDescription()});
    } catch (const std::exception& e) {
        return std::unexpected(FlowError{
            FlowError::Code::InternalError,
            "Error assembling phase " + std::to_string(phaseIndex) +
                ": " + e.what()});
    }
}

}  // anonymous namespace

namespace dicom_viewer::services {

class VelocityFieldAssembler::Impl {
public:
    VelocityFieldAssembler::ProgressCallback progressCallback;

    void reportProgress(double progress) const {
        if (progressCallback) {
            progressCallback(progress);
        }
    }
};

VelocityFieldAssembler::VelocityFieldAssembler()
    : impl_(std::make_unique<Impl>()) {}

VelocityFieldAssembler::~VelocityFieldAssembler() = default;

VelocityFieldAssembler::VelocityFieldAssembler(VelocityFieldAssembler&&) noexcept = default;
VelocityFieldAssembler& VelocityFieldAssembler::operator=(VelocityFieldAssembler&&) noexcept = default;

void VelocityFieldAssembler::setProgressCallback(ProgressCallback callback) {
    impl_->progressCallback = std::move(callback);
}

std::expected<std::vector<VelocityPhase>, FlowError>
VelocityFieldAssembler::assembleAllPhases(const FlowSeriesInfo& seriesInfo) const {
    if (seriesInfo.frameMatrix.empty()) {
        return std::unexpected(FlowError{
            FlowError::Code::InvalidInput,
            "No frame matrix data provided"});
    }

    impl_->reportProgress(0.0);

    const int phaseCount = seriesInfo.phaseCount;
    if (phaseCount <= 0) {
        return std::unexpected(FlowError{
            FlowError::Code::ParseFailed,
            "No phases could be assembled"});
    }

    // Ensure ITK GDCM object factories are initialized once before worker threads run
    static std::once_flag s_itkFactoryWarmup;
    std::call_once(s_itkFactoryWarmup, []() {
        [[maybe_unused]] auto io = itk::GDCMImageIO::New();
    });

    const unsigned int hw = std::thread::hardware_concurrency();
    const size_t maxPhaseWorkers = std::clamp<size_t>(
        hw > 1 ? static_cast<size_t>(hw) : size_t{1}, 1, 4);
    const size_t numWorkers = std::min<size_t>(
        maxPhaseWorkers, static_cast<size_t>(phaseCount));

    std::vector<VelocityPhase> phases;
    phases.reserve(static_cast<size_t>(phaseCount));

    if (numWorkers <= 1) {
        for (int i = 0; i < phaseCount; ++i) {
            auto result = assemblePhaseInternal(seriesInfo, i, true);
            if (!result) {
                LOG_WARNING(std::format("Failed to assemble phase {}: {}",
                                        i, result.error().toString()));
                continue;
            }
            phases.push_back(std::move(result.value()));
            impl_->reportProgress(
                static_cast<double>(i + 1) / static_cast<double>(phaseCount));
        }
    } else {
        std::vector<std::optional<VelocityPhase>> slotResults(
            static_cast<size_t>(phaseCount));
        std::atomic<int> nextPhase{0};
        std::mutex progressMutex;
        int succeededCount = 0;

        auto workerFn = [&]() {
            while (true) {
                const int i = nextPhase.fetch_add(1, std::memory_order_relaxed);
                if (i >= phaseCount) {
                    break;
                }

                auto result = assemblePhaseInternal(seriesInfo, i, false);
                if (!result) {
                    LOG_WARNING(std::format("Failed to assemble phase {}: {}",
                                            i, result.error().toString()));
                    continue;
                }

                slotResults[static_cast<size_t>(i)] = std::move(result.value());
                if (impl_->progressCallback) {
                    std::lock_guard lock(progressMutex);
                    ++succeededCount;
                    impl_->reportProgress(
                        static_cast<double>(succeededCount) /
                        static_cast<double>(phaseCount));
                }
            }
        };

        {
            struct ThreadJoiner {
                std::vector<std::thread> threads;
                ~ThreadJoiner() {
                    for (auto& t : threads) {
                        if (t.joinable()) {
                            t.join();
                        }
                    }
                }
            } joiner;

            joiner.threads.reserve(numWorkers - 1);
            for (size_t w = 1; w < numWorkers; ++w) {
                joiner.threads.emplace_back(workerFn);
            }
            workerFn();
        }

        for (auto& slot : slotResults) {
            if (slot.has_value()) {
                phases.push_back(std::move(*slot));
            }
        }
    }

    if (phases.empty()) {
        return std::unexpected(FlowError{
            FlowError::Code::ParseFailed,
            "No phases could be assembled"});
    }

    LOG_INFO(std::format("Assembled {} of {} phases", phases.size(), phaseCount));

    impl_->reportProgress(1.0);
    return phases;
}

std::expected<VelocityPhase, FlowError>
VelocityFieldAssembler::assemblePhase(
    const FlowSeriesInfo& seriesInfo, int phaseIndex) const {
    return assemblePhaseInternal(seriesInfo, phaseIndex, true);
}

float VelocityFieldAssembler::applyVENCScaling(
    float pixelValue, double venc, int maxPixelValue, bool isSigned) {
    if (maxPixelValue == 0) {
        return 0.0f;
    }

    if (isSigned) {
        // Signed: velocity = (pixel_value / max_possible_value) × VENC
        return static_cast<float>(
            (static_cast<double>(pixelValue) / static_cast<double>(maxPixelValue)) * venc);
    }

    // Unsigned: velocity = ((pixel_value - midpoint) / midpoint) × VENC
    double midpoint = static_cast<double>(maxPixelValue) / 2.0;
    return static_cast<float>(
        ((static_cast<double>(pixelValue) - midpoint) / midpoint) * venc);
}

}  // namespace dicom_viewer::services
