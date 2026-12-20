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

#include "services/enhanced_dicom/frame_extractor.hpp"
#include "core/detail/parallel_for.hpp"
#include <kcenon/common/logging/log_macros.h>

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <cstring>
#include <format>
#include <memory>
#include <numeric>
#include <type_traits>

#include <gdcmBoxRegion.h>
#include <gdcmImage.h>
#include <gdcmImageReader.h>
#include <gdcmImageRegionReader.h>

#include <itkImage.h>
#include <itkImportImageFilter.h>

namespace dicom_viewer::services {

class FrameExtractor::Impl {
public:
};

FrameExtractor::FrameExtractor() : impl_(std::make_unique<Impl>()) {}

FrameExtractor::~FrameExtractor() = default;

FrameExtractor::FrameExtractor(FrameExtractor&&) noexcept = default;
FrameExtractor& FrameExtractor::operator=(FrameExtractor&&) noexcept = default;

std::expected<std::vector<char>, EnhancedDicomError>
FrameExtractor::extractFrame(const std::string& filePath,
                             int frameIndex,
                             const EnhancedSeriesInfo& info)
{
    LOG_DEBUG(std::format("Extracting frame {} from {}", frameIndex, filePath));

    if (frameIndex < 0 || frameIndex >= info.numberOfFrames) {
        return std::unexpected(EnhancedDicomError{
            EnhancedDicomError::Code::InvalidInput,
            "Frame index " + std::to_string(frameIndex) + " out of range [0, "
                + std::to_string(info.numberOfFrames) + ")"
        });
    }

    try {
        // Fast path: read only the requested frame region without decoding all frames
        gdcm::ImageRegionReader regionReader;
        regionReader.SetFileName(filePath.c_str());
        if (regionReader.ReadInformation()) {
            const auto& image = regionReader.GetImage();
            const unsigned int numDims = image.GetNumberOfDimensions();
            const unsigned int* dims = image.GetDimensions();
            const unsigned int zCount = (numDims >= 3) ? dims[2] : 1u;

            if (dims && dims[0] > 0 && dims[1] > 0 &&
                static_cast<unsigned int>(frameIndex) < zCount) {
                gdcm::BoxRegion box;
                box.SetDomain(0, dims[0] - 1,
                              0, dims[1] - 1,
                              static_cast<unsigned int>(frameIndex),
                              static_cast<unsigned int>(frameIndex));
                regionReader.SetRegion(box);

                const size_t regionBytes = regionReader.ComputeBufferLength();
                if (regionBytes > 0) {
                    std::vector<char> frameBuffer(regionBytes);
                    if (regionReader.ReadIntoBuffer(frameBuffer.data(),
                                                    frameBuffer.size())) {
                        return frameBuffer;
                    }
                }
            }
        }

        // Fallback: full image decode for transfer syntaxes unsupported by ImageRegionReader
        gdcm::ImageReader reader;
        reader.SetFileName(filePath.c_str());
        if (!reader.Read()) {
            return std::unexpected(EnhancedDicomError{
                EnhancedDicomError::Code::ParseFailed,
                "Failed to read image data from: " + filePath
            });
        }

        const auto& image = reader.GetImage();
        const size_t totalBytes = image.GetBufferLength();
        const size_t bytesPerFrame =
            totalBytes / static_cast<size_t>(info.numberOfFrames);
        const size_t offset = static_cast<size_t>(frameIndex) * bytesPerFrame;

        if (bytesPerFrame == 0 || offset + bytesPerFrame > totalBytes) {
            return std::unexpected(EnhancedDicomError{
                EnhancedDicomError::Code::FrameExtractionFailed,
                "Invalid frame buffer bounds for frame "
                    + std::to_string(frameIndex)
            });
        }

        std::vector<char> fullBuffer(totalBytes);
        if (!image.GetBuffer(fullBuffer.data())) {
            return std::unexpected(EnhancedDicomError{
                EnhancedDicomError::Code::FrameExtractionFailed,
                "Failed to decode pixel data"
            });
        }

        std::vector<char> frameBuffer(
            fullBuffer.begin() + static_cast<ptrdiff_t>(offset),
            fullBuffer.begin() + static_cast<ptrdiff_t>(offset + bytesPerFrame));

        return frameBuffer;

    } catch (const std::exception& e) {
        return std::unexpected(EnhancedDicomError{
            EnhancedDicomError::Code::FrameExtractionFailed,
            std::string("Exception extracting frame: ") + e.what()
        });
    }
}

namespace {

/// Sort frame indices by spatial position along the slice normal
std::vector<int> sortFramesBySpatialPosition(
    const EnhancedSeriesInfo& info,
    const std::vector<int>& frameIndices)
{
    if (frameIndices.empty()) {
        return {};
    }

    // Calculate slice normal from first frame's orientation
    const auto& orient = info.frames[frameIndices[0]].imageOrientation;
    std::array<double, 3> normal = {
        orient[1] * orient[5] - orient[2] * orient[4],
        orient[2] * orient[3] - orient[0] * orient[5],
        orient[0] * orient[4] - orient[1] * orient[3]
    };

    // Sort by projection onto slice normal
    auto sorted = frameIndices;
    std::sort(sorted.begin(), sorted.end(),
        [&info, &normal](int a, int b) {
            const auto& posA = info.frames[a].imagePosition;
            const auto& posB = info.frames[b].imagePosition;
            double projA = posA[0] * normal[0] + posA[1] * normal[1]
                         + posA[2] * normal[2];
            double projB = posB[0] * normal[0] + posB[1] * normal[1]
                         + posB[2] * normal[2];
            return projA < projB;
        });

    return sorted;
}

template <typename SrcPixelT>
void convertSlicePixels(
    const char* srcPtr,
    short* dstPtr,
    size_t pixelCount,
    double slope,
    double intercept)
{
    if (slope == 1.0 && intercept == 0.0) {
        if constexpr (std::is_same_v<SrcPixelT, int16_t>) {
            std::memcpy(dstPtr, srcPtr, pixelCount * sizeof(int16_t));
            return;
        } else if constexpr (std::is_same_v<SrcPixelT, uint16_t>) {
            for (size_t px = 0; px < pixelCount; ++px) {
                uint16_t uval = 0;
                std::memcpy(&uval, srcPtr + px * sizeof(uint16_t), sizeof(uint16_t));
                dstPtr[px] = static_cast<short>(std::min<uint16_t>(uval, 32767));
            }
            return;
        } else {
            for (size_t px = 0; px < pixelCount; ++px) {
                dstPtr[px] = static_cast<short>(static_cast<SrcPixelT>(srcPtr[px]));
            }
            return;
        }
    }

    for (size_t px = 0; px < pixelCount; ++px) {
        SrcPixelT rawValue = 0;
        std::memcpy(&rawValue, srcPtr + px * sizeof(SrcPixelT), sizeof(SrcPixelT));
        const double hu = slope * static_cast<double>(rawValue) + intercept;
        dstPtr[px] = static_cast<short>(std::clamp(hu, -32768.0, 32767.0));
    }
}

void fillUnsupportedPixelFormatSlice(
    short* dstPtr,
    size_t pixelCount,
    double intercept)
{
    const short fillVal = static_cast<short>(std::clamp(intercept, -32768.0, 32767.0));
    std::fill_n(dstPtr, pixelCount, fillVal);
}

}  // anonymous namespace

std::expected<itk::Image<short, 3>::Pointer, EnhancedDicomError>
FrameExtractor::assembleVolume(const std::string& filePath,
                               const EnhancedSeriesInfo& info)
{
    // Assemble all frames
    std::vector<int> allIndices(info.numberOfFrames);
    std::iota(allIndices.begin(), allIndices.end(), 0);
    return assembleVolumeFromFrames(filePath, info, allIndices);
}

std::expected<itk::Image<short, 3>::Pointer, EnhancedDicomError>
FrameExtractor::assembleVolumeFromFrames(
    const std::string& filePath,
    const EnhancedSeriesInfo& info,
    const std::vector<int>& frameIndices)
{
    LOG_INFO(std::format("Assembling volume from {} frames", frameIndices.size()));

    if (frameIndices.empty()) {
        return std::unexpected(EnhancedDicomError{
            EnhancedDicomError::Code::InvalidInput,
            "No frame indices provided for volume assembly"
        });
    }

    for (int idx : frameIndices) {
        if (idx < 0 || static_cast<size_t>(idx) >= info.frames.size() ||
            (info.numberOfFrames > 0 && idx >= info.numberOfFrames)) {
            return std::unexpected(EnhancedDicomError{
                EnhancedDicomError::Code::InvalidInput,
                "Frame index " + std::to_string(idx) + " out of range"
            });
        }
    }

    try {
        // Sort frames by spatial position
        auto sortedIndices = sortFramesBySpatialPosition(info, frameIndices);
        const int sliceCount = static_cast<int>(sortedIndices.size());

        const int bytesPerPixel = info.bitsAllocated / 8;
        if (info.rows <= 0 || info.columns <= 0 || bytesPerPixel <= 0) {
            return std::unexpected(EnhancedDicomError{
                EnhancedDicomError::Code::InvalidInput,
                "Invalid image dimensions or bit depth for volume assembly"
            });
        }
        const size_t pixelsPerSlice =
            static_cast<size_t>(info.rows) * static_cast<size_t>(info.columns);
        const size_t bytesPerFrame =
            pixelsPerSlice * static_cast<size_t>(bytesPerPixel);

        // When assembling a strict subset of frames (e.g. a single cardiac phase),
        // prefer gdcm::ImageRegionReader to avoid decoding unused frames.
        std::vector<char> sourceBuffer;
        bool usingCompactBuffer = false;

        if (bytesPerFrame > 0 && info.numberOfFrames > 0 &&
            sortedIndices.size() < static_cast<size_t>(info.numberOfFrames)) {
            gdcm::ImageRegionReader regionReader;
            regionReader.SetFileName(filePath.c_str());
            if (regionReader.ReadInformation()) {
                const auto& regionImage = regionReader.GetImage();
                const unsigned int numDims = regionImage.GetNumberOfDimensions();
                const unsigned int* dims = regionImage.GetDimensions();
                const unsigned int zCount = (numDims >= 3) ? dims[2] : 1u;
                if (dims && dims[0] > 0 && dims[1] > 0) {
                    std::vector<char> compact(
                        sortedIndices.size() * bytesPerFrame);
                    bool allOk = true;
                    for (int s = 0; s < sliceCount; ++s) {
                        const int frameIdx = sortedIndices[s];
                        if (static_cast<unsigned int>(frameIdx) >= zCount) {
                            allOk = false;
                            break;
                        }
                        gdcm::BoxRegion box;
                        box.SetDomain(0, dims[0] - 1,
                                      0, dims[1] - 1,
                                      static_cast<unsigned int>(frameIdx),
                                      static_cast<unsigned int>(frameIdx));
                        regionReader.SetRegion(box);
                        if (regionReader.ComputeBufferLength() != bytesPerFrame ||
                            !regionReader.ReadIntoBuffer(
                                compact.data() + static_cast<size_t>(s) * bytesPerFrame,
                                bytesPerFrame)) {
                            allOk = false;
                            break;
                        }
                    }
                    if (allOk) {
                        sourceBuffer = std::move(compact);
                        usingCompactBuffer = true;
                    }
                }
            }
        }

        if (!usingCompactBuffer) {
            gdcm::ImageReader reader;
            reader.SetFileName(filePath.c_str());
            if (!reader.Read()) {
                return std::unexpected(EnhancedDicomError{
                    EnhancedDicomError::Code::ParseFailed,
                    "Failed to read image data from: " + filePath
                });
            }

            const auto& image = reader.GetImage();
            const size_t totalBytes = image.GetBufferLength();
            sourceBuffer.resize(totalBytes);
            if (!image.GetBuffer(sourceBuffer.data())) {
                return std::unexpected(EnhancedDicomError{
                    EnhancedDicomError::Code::FrameExtractionFailed,
                    "Failed to decode pixel data"
                });
            }
        }

        // Create ITK image via ImportImageFilter
        using ImportFilterType = itk::ImportImageFilter<short, 3>;
        auto importFilter = ImportFilterType::New();

        ImportFilterType::SizeType itkSize;
        itkSize[0] = info.columns;
        itkSize[1] = info.rows;
        itkSize[2] = sliceCount;

        ImportFilterType::IndexType start;
        start.Fill(0);

        ImportFilterType::RegionType region;
        region.SetIndex(start);
        region.SetSize(itkSize);
        importFilter->SetRegion(region);

        // Set origin from first frame
        const auto& firstFrame = info.frames[sortedIndices[0]];
        double origin[3] = {
            firstFrame.imagePosition[0],
            firstFrame.imagePosition[1],
            firstFrame.imagePosition[2]
        };
        importFilter->SetOrigin(origin);

        // Set spacing
        double spacing[3] = {info.pixelSpacingX, info.pixelSpacingY, 0.0};

        // Calculate Z spacing from frame positions
        if (sliceCount >= 2) {
            const auto& orient = firstFrame.imageOrientation;
            std::array<double, 3> normal = {
                orient[1] * orient[5] - orient[2] * orient[4],
                orient[2] * orient[3] - orient[0] * orient[5],
                orient[0] * orient[4] - orient[1] * orient[3]
            };

            const auto& pos0 = info.frames[sortedIndices[0]].imagePosition;
            const auto& pos1 = info.frames[sortedIndices[1]].imagePosition;
            double zDist = std::abs(
                (pos1[0] - pos0[0]) * normal[0]
                + (pos1[1] - pos0[1]) * normal[1]
                + (pos1[2] - pos0[2]) * normal[2]);
            spacing[2] = (zDist > 0.001) ? zDist : firstFrame.sliceThickness;
        } else {
            spacing[2] = firstFrame.sliceThickness;
        }
        importFilter->SetSpacing(spacing);

        // Set direction cosines
        ImportFilterType::DirectionType direction;
        direction.SetIdentity();
        direction[0][0] = firstFrame.imageOrientation[0];
        direction[1][0] = firstFrame.imageOrientation[1];
        direction[2][0] = firstFrame.imageOrientation[2];
        direction[0][1] = firstFrame.imageOrientation[3];
        direction[1][1] = firstFrame.imageOrientation[4];
        direction[2][1] = firstFrame.imageOrientation[5];
        // Z direction = cross product of row and column
        direction[0][2] = firstFrame.imageOrientation[1]
                        * firstFrame.imageOrientation[5]
                        - firstFrame.imageOrientation[2]
                        * firstFrame.imageOrientation[4];
        direction[1][2] = firstFrame.imageOrientation[2]
                        * firstFrame.imageOrientation[3]
                        - firstFrame.imageOrientation[0]
                        * firstFrame.imageOrientation[5];
        direction[2][2] = firstFrame.imageOrientation[0]
                        * firstFrame.imageOrientation[4]
                        - firstFrame.imageOrientation[1]
                        * firstFrame.imageOrientation[3];
        importFilter->SetDirection(direction);

        // Allocate output buffer with RAII until ITK takes ownership
        const size_t totalPixels = pixelsPerSlice * static_cast<size_t>(sliceCount);
        auto outputBuffer = std::make_unique<short[]>(totalPixels);

        const bool isSigned = (info.pixelRepresentation == 1);
        const char* srcBase = sourceBuffer.data();
        const size_t sourceSize = sourceBuffer.size();
        short* dstBase = outputBuffer.get();

        // Validate source offsets before parallel conversion
        for (int s = 0; s < sliceCount; ++s) {
            const size_t srcSlot = usingCompactBuffer
                ? static_cast<size_t>(s)
                : static_cast<size_t>(sortedIndices[s]);
            if (srcSlot * bytesPerFrame + bytesPerFrame > sourceSize) {
                return std::unexpected(EnhancedDicomError{
                    EnhancedDicomError::Code::FrameExtractionFailed,
                    "Decoded pixel buffer smaller than expected frame offset"
                });
            }
        }

        // Only spawn worker threads when volume work justifies thread overhead
        const size_t minParallelSlices =
            (totalPixels >= 65536 && sliceCount >= 4)
                ? size_t{2}
                : static_cast<size_t>(sliceCount) + 1;

        core::detail::parallelForChunks(
            static_cast<size_t>(sliceCount), minParallelSlices,
            [&](size_t beginSlice, size_t endSlice) {
                for (size_t s = beginSlice; s < endSlice; ++s) {
                    const int frameIdx = sortedIndices[s];
                    const auto& frame = info.frames[frameIdx];
                    const size_t srcSlot = usingCompactBuffer
                        ? s
                        : static_cast<size_t>(frameIdx);
                    const char* srcPtr = srcBase + srcSlot * bytesPerFrame;
                    short* dstPtr = dstBase + s * pixelsPerSlice;

                    if (bytesPerPixel == 2) {
                        if (isSigned) {
                            convertSlicePixels<int16_t>(
                                srcPtr, dstPtr, pixelsPerSlice,
                                frame.rescaleSlope, frame.rescaleIntercept);
                        } else {
                            convertSlicePixels<uint16_t>(
                                srcPtr, dstPtr, pixelsPerSlice,
                                frame.rescaleSlope, frame.rescaleIntercept);
                        }
                    } else if (bytesPerPixel == 1) {
                        if (isSigned) {
                            convertSlicePixels<int8_t>(
                                srcPtr, dstPtr, pixelsPerSlice,
                                frame.rescaleSlope, frame.rescaleIntercept);
                        } else {
                            convertSlicePixels<uint8_t>(
                                srcPtr, dstPtr, pixelsPerSlice,
                                frame.rescaleSlope, frame.rescaleIntercept);
                        }
                    } else {
                        fillUnsupportedPixelFormatSlice(
                            dstPtr, pixelsPerSlice, frame.rescaleIntercept);
                    }
                }
            });

        const bool letITKManageMemory = true;
        importFilter->SetImportPointer(outputBuffer.release(), totalPixels,
                                       letITKManageMemory);
        importFilter->Update();

        auto output = importFilter->GetOutput();
        auto size = output->GetLargestPossibleRegion().GetSize();
        LOG_INFO(std::format("Volume assembled: {}x{}x{}", size[0], size[1],
                           size[2]));

        return output;

    } catch (const std::exception& e) {
        return std::unexpected(EnhancedDicomError{
            EnhancedDicomError::Code::FrameExtractionFailed,
            std::string("Exception assembling volume: ") + e.what()
        });
    }
}

}  // namespace dicom_viewer::services
