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

#include "core/hounsfield_converter.hpp"
#include "core/detail/parallel_for.hpp"

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <memory>

#include <itkImageRegionIterator.h>

namespace dicom_viewer::core {

namespace hounsfield {

const char* getTissueTypeName(double hu) {
    if (hu <= Air + 100) {
        return "Air";
    }
    if (isInTissueRange(hu, Lung)) {
        return Lung.name;
    }
    if (isInTissueRange(hu, Fat)) {
        return Fat.name;
    }
    if (std::abs(hu - Water) < 10.0) {
        return "Water";
    }
    if (isInTissueRange(hu, Muscle)) {
        return Muscle.name;
    }
    if (isInTissueRange(hu, Blood)) {
        return Blood.name;
    }
    if (isInTissueRange(hu, Liver)) {
        return Liver.name;
    }
    if (isInTissueRange(hu, SoftTissue)) {
        return SoftTissue.name;
    }
    if (isInTissueRange(hu, CancellousBone)) {
        return CancellousBone.name;
    }
    if (isInTissueRange(hu, CorticalBone)) {
        return CorticalBone.name;
    }
    return "Unknown";
}

} // namespace hounsfield

double HounsfieldConverter::convert(int storedValue, double slope, double intercept) {
    return static_cast<double>(storedValue) * slope + intercept;
}

double HounsfieldConverter::convert(int storedValue, const RescaleParameters& params) {
    return convert(storedValue, params.slope, params.intercept);
}

int HounsfieldConverter::convertToStoredValue(double huValue, double slope, double intercept) {
    if (std::abs(slope) < std::numeric_limits<double>::epsilon()) {
        return 0;
    }
    return static_cast<int>(std::round((huValue - intercept) / slope));
}

void HounsfieldConverter::applyToImage(
    CTImageType::Pointer image,
    double slope,
    double intercept,
    bool clamp)
{
    if (!image) {
        return;
    }

    if (slope == 1.0 && intercept == 0.0 && !clamp) {
        return;
    }

    const auto buffered = image->GetBufferedRegion();
    const auto largest = image->GetLargestPossibleRegion();
    short* buffer = image->GetBufferPointer();
    const size_t numPixels = buffered.GetNumberOfPixels();

    if (!buffer || numPixels == 0) {
        return;
    }

    if (buffered != largest) {
        using IteratorType = itk::ImageRegionIterator<CTImageType>;
        IteratorType it(image, largest);

        for (it.GoToBegin(); !it.IsAtEnd(); ++it) {
            double hu = convert(it.Get(), slope, intercept);
            if (clamp) {
                hu = clampHU(hu);
            }
            it.Set(static_cast<short>(std::round(std::clamp(hu, -32768.0, 32767.0))));
        }
        image->Modified();
        return;
    }

    if (slope == 1.0 && intercept == 0.0) {
        // Pure clamp fast path when rescale is identity
        constexpr short kMinHu = static_cast<short>(hounsfield::MinHU);
        constexpr short kMaxHu = static_cast<short>(hounsfield::MaxHU);
        detail::parallelForChunks(
            numPixels, 65536,
            [buffer, kMinHu, kMaxHu](size_t begin, size_t end) {
                for (size_t i = begin; i < end; ++i) {
                    buffer[i] = std::clamp(buffer[i], kMinHu, kMaxHu);
                }
            });
        image->Modified();
        return;
    }

    if (numPixels < 4096) {
        for (size_t i = 0; i < numPixels; ++i) {
            double hu = convert(buffer[i], slope, intercept);
            if (clamp) {
                hu = clampHU(hu);
            }
            buffer[i] = static_cast<short>(
                std::round(std::clamp(hu, -32768.0, 32767.0)));
        }
        image->Modified();
        return;
    }

    auto lut = std::make_unique<short[]>(65536);
    for (int v = -32768; v <= 32767; ++v) {
        double hu = static_cast<double>(v) * slope + intercept;
        if (clamp) {
            hu = clampHU(hu);
        }
        lut[static_cast<size_t>(v + 32768)] =
            static_cast<short>(std::round(std::clamp(hu, -32768.0, 32767.0)));
    }

    const short* lutPtr = lut.get();
    detail::parallelForChunks(
        numPixels, 65536,
        [buffer, lutPtr](size_t begin, size_t end) {
            for (size_t i = begin; i < end; ++i) {
                buffer[i] = lutPtr[static_cast<size_t>(
                    static_cast<int>(buffer[i]) + 32768)];
            }
        });
    image->Modified();
}

void HounsfieldConverter::applyToImage(
    CTImageType::Pointer image,
    const RescaleParameters& params,
    bool clamp)
{
    applyToImage(image, params.slope, params.intercept, clamp);
}

bool HounsfieldConverter::validateParameters(double slope, double intercept) {
    // Slope must be non-zero
    if (std::abs(slope) < std::numeric_limits<double>::epsilon()) {
        return false;
    }

    // Check for NaN or infinity
    if (!std::isfinite(slope) || !std::isfinite(intercept)) {
        return false;
    }

    return true;
}

double HounsfieldConverter::clampHU(double hu) {
    return std::clamp(hu, hounsfield::MinHU, hounsfield::MaxHU);
}

HounsfieldConverter::RescaleParameters HounsfieldConverter::getDefaultParameters() {
    return RescaleParameters{
        hounsfield::DefaultSlope,
        hounsfield::DefaultIntercept
    };
}

} // namespace dicom_viewer::core
