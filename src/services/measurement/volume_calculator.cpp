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

#include "services/measurement/volume_calculator.hpp"

#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <format>
#include <fstream>
#include <iomanip>
#include <limits>
#include <numeric>
#include <sstream>

#include <kcenon/common/logging/log_macros.h>

#include <itkImageRegionConstIteratorWithIndex.h>

#include <vtkFlyingEdges3D.h>
#include <vtkImageData.h>
#include <vtkMassProperties.h>
#include <vtkSmartPointer.h>

namespace dicom_viewer::services {

// =============================================================================
// VolumeResult implementation
// =============================================================================

std::string VolumeResult::toString() const {
    std::ostringstream oss;
    oss << std::fixed << std::setprecision(2);

    oss << "Volume Measurement";
    if (!labelName.empty()) {
        oss << " (" << labelName << ")";
    }
    oss << ":\n";

    oss << "  Label ID:    " << static_cast<int>(labelId) << "\n";
    oss << "  Voxel Count: " << voxelCount << "\n";
    oss << "  Volume:      " << volumeMm3 << " mm^3\n";
    oss << "               " << volumeCm3 << " cm^3\n";
    oss << "               " << volumeML << " mL\n";

    if (surfaceAreaMm2.has_value()) {
        oss << "  Surface:     " << surfaceAreaMm2.value() << " mm^2\n";
    }

    if (sphericity.has_value()) {
        oss << "  Sphericity:  " << sphericity.value() << "\n";
    }

    oss << "  Bounding:    " << boundingBoxMm[0] << " x "
        << boundingBoxMm[1] << " x " << boundingBoxMm[2] << " mm\n";

    return oss.str();
}

std::vector<std::string> VolumeResult::getCsvHeader() {
    return {
        "LabelID", "LabelName", "VoxelCount",
        "VolumeMm3", "VolumeCm3", "VolumeML",
        "SurfaceAreaMm2", "Sphericity",
        "BoundingX_mm", "BoundingY_mm", "BoundingZ_mm"
    };
}

std::vector<std::string> VolumeResult::getCsvRow() const {
    auto format = [](double val) {
        std::ostringstream oss;
        oss << std::fixed << std::setprecision(4) << val;
        return oss.str();
    };

    auto formatOpt = [&format](const std::optional<double>& val) {
        return val.has_value() ? format(val.value()) : "";
    };

    return {
        std::to_string(labelId),
        labelName,
        std::to_string(voxelCount),
        format(volumeMm3),
        format(volumeCm3),
        format(volumeML),
        formatOpt(surfaceAreaMm2),
        formatOpt(sphericity),
        format(boundingBoxMm[0]),
        format(boundingBoxMm[1]),
        format(boundingBoxMm[2])
    };
}

// =============================================================================
// VolumeComparisonTable implementation
// =============================================================================

std::string VolumeComparisonTable::toString() const {
    std::ostringstream oss;
    oss << std::fixed << std::setprecision(2);

    oss << "Volume Comparison Table\n";
    oss << "==================================================\n";
    oss << std::left << std::setw(20) << "Label"
        << std::right << std::setw(15) << "Volume (mL)"
        << std::setw(12) << "Percentage" << "\n";
    oss << "--------------------------------------------------\n";

    for (size_t i = 0; i < results.size(); ++i) {
        oss << std::left << std::setw(20);
        if (results[i].labelName.empty()) {
            oss << ("Label " + std::to_string(results[i].labelId));
        } else {
            oss << results[i].labelName;
        }
        oss << std::right << std::setw(15) << results[i].volumeML
            << std::setw(11) << percentages[i] << "%" << "\n";
    }

    oss << "--------------------------------------------------\n";
    oss << std::left << std::setw(20) << "Total"
        << std::right << std::setw(15) << (totalVolumeMm3 / 1000.0)
        << std::setw(11) << "100.00" << "%" << "\n";

    return oss.str();
}

std::expected<void, std::string>
VolumeComparisonTable::exportToCsv(const std::filesystem::path& filePath) const {
    std::ofstream file(filePath);
    if (!file.is_open()) {
        return std::unexpected("Failed to open file for writing: " + filePath.string());
    }

    // Write header
    auto header = VolumeResult::getCsvHeader();
    for (const auto& col : header) {
        file << col << ",";
    }
    file << "Percentage\n";

    // Write data rows
    for (size_t i = 0; i < results.size(); ++i) {
        auto row = results[i].getCsvRow();
        for (const auto& val : row) {
            file << val << ",";
        }
        std::ostringstream pct;
        pct << std::fixed << std::setprecision(2) << percentages[i];
        file << pct.str() << "\n";
    }

    // Write total row
    file << ",Total," << std::accumulate(
        results.begin(), results.end(), int64_t(0),
        [](int64_t sum, const VolumeResult& r) { return sum + r.voxelCount; }
    ) << ",";

    std::ostringstream total;
    total << std::fixed << std::setprecision(4);
    total << totalVolumeMm3 << "," << (totalVolumeMm3 / 1000.0) << ","
          << (totalVolumeMm3 / 1000.0) << ",,,,,100.00\n";
    file << total.str();

    return {};
}

// =============================================================================
// VolumeCalculator::Impl
// =============================================================================

class VolumeCalculator::Impl {
public:
    ProgressCallback progressCallback;

    struct LabelAccumulator {
        int64_t voxelCount = 0;
        int minX = std::numeric_limits<int>::max();
        int maxX = std::numeric_limits<int>::min();
        int minY = std::numeric_limits<int>::max();
        int maxY = std::numeric_limits<int>::min();
        int minZ = std::numeric_limits<int>::max();
        int maxZ = std::numeric_limits<int>::min();

        void update(int x, int y, int z) noexcept {
            ++voxelCount;
            minX = std::min(minX, x);
            maxX = std::max(maxX, x);
            minY = std::min(minY, y);
            maxY = std::max(maxY, y);
            minZ = std::min(minZ, z);
            maxZ = std::max(maxZ, z);
        }
    };

    static VolumeResult buildVolumeResult(
        uint8_t labelId,
        const LabelAccumulator& acc,
        const SpacingType& spacing)
    {
        VolumeResult result;
        result.labelId = labelId;
        result.voxelCount = acc.voxelCount;

        const double voxelVolume = spacing[0] * spacing[1] * spacing[2];
        result.volumeMm3 = static_cast<double>(acc.voxelCount) * voxelVolume;
        result.volumeCm3 = result.volumeMm3 / 1000.0;
        result.volumeML = result.volumeCm3;

        if (acc.maxX >= acc.minX) {
            result.boundingBoxMm = {
                static_cast<double>(acc.maxX - acc.minX + 1) * spacing[0],
                static_cast<double>(acc.maxY - acc.minY + 1) * spacing[1],
                static_cast<double>(acc.maxZ - acc.minZ + 1) * spacing[2]
            };
        }

        return result;
    }

    static vtkSmartPointer<vtkImageData> allocateBinaryVtkImage(
        LabelMapType::Pointer labelMap,
        const SpacingType& spacing)
    {
        const auto region = labelMap->GetLargestPossibleRegion();
        const auto size = region.GetSize();
        const auto origin = labelMap->GetOrigin();

        auto vtkImage = vtkSmartPointer<vtkImageData>::New();
        vtkImage->SetDimensions(
            static_cast<int>(size[0]),
            static_cast<int>(size[1]),
            static_cast<int>(size[2]));
        vtkImage->SetSpacing(spacing[0], spacing[1], spacing[2]);
        vtkImage->SetOrigin(origin[0], origin[1], origin[2]);
        vtkImage->AllocateScalars(VTK_UNSIGNED_CHAR, 1);
        return vtkImage;
    }

    // Fused single-pass scan for count, bounding box, and optional binary mask
    LabelAccumulator scanSingleLabel(
        LabelMapType::Pointer labelMap,
        uint8_t labelId,
        const SpacingType& spacing,
        vtkSmartPointer<vtkImageData>* outBinaryImage)
    {
        LabelAccumulator acc;
        const auto largest = labelMap->GetLargestPossibleRegion();
        const auto buffered = labelMap->GetBufferedRegion();
        const auto size = largest.GetSize();
        const auto index = largest.GetIndex();

        const int sx = static_cast<int>(size[0]);
        const int sy = static_cast<int>(size[1]);
        const int sz = static_cast<int>(size[2]);

        vtkSmartPointer<vtkImageData> vtkImage;
        unsigned char* dstPtr = nullptr;
        if (outBinaryImage) {
            vtkImage = allocateBinaryVtkImage(labelMap, spacing);
            dstPtr = static_cast<unsigned char*>(vtkImage->GetScalarPointer());
        }

        const uint8_t* srcBase = labelMap->GetBufferPointer();
        if (srcBase && buffered == largest && sx > 0 && sy > 0 && sz > 0) {
            const int ix0 = static_cast<int>(index[0]);
            const int iy0 = static_cast<int>(index[1]);
            const int iz0 = static_cast<int>(index[2]);
            const size_t sliceStride = static_cast<size_t>(sx) * static_cast<size_t>(sy);

            for (int z = 0; z < sz; ++z) {
                const uint8_t* sliceSrc = srcBase + static_cast<size_t>(z) * sliceStride;
                unsigned char* sliceDst = dstPtr
                    ? (dstPtr + static_cast<size_t>(z) * sliceStride)
                    : nullptr;

                for (int y = 0; y < sy; ++y) {
                    const uint8_t* rowSrc = sliceSrc + static_cast<size_t>(y) * static_cast<size_t>(sx);
                    unsigned char* rowDst = sliceDst
                        ? (sliceDst + static_cast<size_t>(y) * static_cast<size_t>(sx))
                        : nullptr;

                    int rowMinX = sx;
                    int rowMaxX = -1;
                    int64_t rowCount = 0;

                    for (int x = 0; x < sx; ++x) {
                        const bool match = (rowSrc[x] == labelId);
                        if (rowDst) {
                            rowDst[x] = match ? 255 : 0;
                        }
                        if (match) {
                            if (rowCount == 0) {
                                rowMinX = x;
                            }
                            rowMaxX = x;
                            ++rowCount;
                        }
                    }

                    if (rowCount > 0) {
                        acc.voxelCount += rowCount;
                        acc.minX = std::min(acc.minX, ix0 + rowMinX);
                        acc.maxX = std::max(acc.maxX, ix0 + rowMaxX);
                        acc.minY = std::min(acc.minY, iy0 + y);
                        acc.maxY = std::max(acc.maxY, iy0 + y);
                        acc.minZ = std::min(acc.minZ, iz0 + z);
                        acc.maxZ = std::max(acc.maxZ, iz0 + z);
                    }
                }
            }
        } else {
            using IteratorType = itk::ImageRegionConstIteratorWithIndex<LabelMapType>;
            IteratorType it(labelMap, largest);
            size_t i = 0;
            for (it.GoToBegin(); !it.IsAtEnd(); ++it, ++i) {
                const bool match = (it.Get() == labelId);
                if (dstPtr) {
                    dstPtr[i] = match ? 255 : 0;
                }
                if (match) {
                    const auto idx = it.GetIndex();
                    acc.update(
                        static_cast<int>(idx[0]),
                        static_cast<int>(idx[1]),
                        static_cast<int>(idx[2]));
                }
            }
        }

        if (outBinaryImage) {
            *outBinaryImage = std::move(vtkImage);
        }
        return acc;
    }

    // Single-pass accumulation across all label IDs [1..255]
    std::array<LabelAccumulator, 256> scanAllLabels(LabelMapType::Pointer labelMap) {
        std::array<LabelAccumulator, 256> stats;

        const auto largest = labelMap->GetLargestPossibleRegion();
        const auto buffered = labelMap->GetBufferedRegion();
        const auto size = largest.GetSize();
        const auto index = largest.GetIndex();

        const int sx = static_cast<int>(size[0]);
        const int sy = static_cast<int>(size[1]);
        const int sz = static_cast<int>(size[2]);

        const uint8_t* srcBase = labelMap->GetBufferPointer();
        if (srcBase && buffered == largest && sx > 0 && sy > 0 && sz > 0) {
            const int ix0 = static_cast<int>(index[0]);
            const int iy0 = static_cast<int>(index[1]);
            const int iz0 = static_cast<int>(index[2]);
            const size_t sliceStride = static_cast<size_t>(sx) * static_cast<size_t>(sy);

            for (int z = 0; z < sz; ++z) {
                const uint8_t* sliceSrc = srcBase + static_cast<size_t>(z) * sliceStride;
                const int worldZ = iz0 + z;

                for (int y = 0; y < sy; ++y) {
                    const uint8_t* rowSrc = sliceSrc + static_cast<size_t>(y) * static_cast<size_t>(sx);
                    const int worldY = iy0 + y;

                    for (int x = 0; x < sx; ++x) {
                        const uint8_t val = rowSrc[x];
                        if (val > 0) {
                            stats[val].update(ix0 + x, worldY, worldZ);
                        }
                    }
                }
            }
        } else {
            using IteratorType = itk::ImageRegionConstIteratorWithIndex<LabelMapType>;
            IteratorType it(labelMap, largest);
            for (it.GoToBegin(); !it.IsAtEnd(); ++it) {
                const uint8_t val = it.Get();
                if (val > 0) {
                    const auto idx = it.GetIndex();
                    stats[val].update(
                        static_cast<int>(idx[0]),
                        static_cast<int>(idx[1]),
                        static_cast<int>(idx[2]));
                }
            }
        }

        return stats;
    }

    // Create VTK image data from label map for isosurface extraction
    vtkSmartPointer<vtkImageData> createVtkBinaryImage(
        LabelMapType::Pointer labelMap,
        uint8_t labelId,
        const SpacingType& spacing)
    {
        auto vtkImage = allocateBinaryVtkImage(labelMap, spacing);
        unsigned char* ptr = static_cast<unsigned char*>(vtkImage->GetScalarPointer());

        const auto largest = labelMap->GetLargestPossibleRegion();
        const auto buffered = labelMap->GetBufferedRegion();
        const size_t numPixels = largest.GetNumberOfPixels();
        const uint8_t* srcBase = labelMap->GetBufferPointer();

        if (srcBase && buffered == largest && numPixels > 0) {
            for (size_t i = 0; i < numPixels; ++i) {
                ptr[i] = (srcBase[i] == labelId) ? 255 : 0;
            }
        } else {
            using IteratorType = itk::ImageRegionConstIteratorWithIndex<LabelMapType>;
            IteratorType it(labelMap, largest);
            size_t i = 0;
            for (it.GoToBegin(); !it.IsAtEnd(); ++it, ++i) {
                ptr[i] = (it.Get() == labelId) ? 255 : 0;
            }
        }

        return vtkImage;
    }

    // Calculate surface area using parallel Flying Edges 3D
    std::optional<double> calculateSurfaceAreaFromBinaryImage(
        vtkSmartPointer<vtkImageData> vtkImage)
    {
        if (!vtkImage) {
            return std::nullopt;
        }

        int dims[3] = {0, 0, 0};
        vtkImage->GetDimensions(dims);
        if (dims[0] < 2 || dims[1] < 2 || dims[2] < 2) {
            return std::nullopt;
        }

        try {
            auto flyingEdges = vtkSmartPointer<vtkFlyingEdges3D>::New();
            flyingEdges->SetInputData(vtkImage);
            flyingEdges->SetValue(0, 127.5);  // Threshold between 0 and 255
            flyingEdges->ComputeNormalsOff();
            flyingEdges->ComputeGradientsOff();
            flyingEdges->ComputeScalarsOff();
            flyingEdges->Update();

            auto mesh = flyingEdges->GetOutput();
            if (!mesh || mesh->GetNumberOfPolys() == 0) {
                return std::nullopt;
            }

            auto massProperties = vtkSmartPointer<vtkMassProperties>::New();
            massProperties->SetInputData(mesh);
            massProperties->Update();

            return massProperties->GetSurfaceArea();
        } catch (...) {
            return std::nullopt;
        }
    }

    // Calculate sphericity (ratio of surface area of equivalent sphere to actual)
    std::optional<double> calculateSphericity(double volume, double surfaceArea) {
        if (surfaceArea <= 0.0 || volume <= 0.0) {
            return std::nullopt;
        }

        // Surface area of sphere with same volume
        // V = (4/3) * pi * r^3  =>  r = cbrt(3V / 4pi)
        // A = 4 * pi * r^2
        double r = std::cbrt(3.0 * volume / (4.0 * M_PI));
        double sphereSurfaceArea = 4.0 * M_PI * r * r;

        return sphereSurfaceArea / surfaceArea;
    }
};

// =============================================================================
// VolumeCalculator implementation
// =============================================================================

VolumeCalculator::VolumeCalculator()
    : impl_(std::make_unique<Impl>())
{
}

VolumeCalculator::~VolumeCalculator() = default;

VolumeCalculator::VolumeCalculator(VolumeCalculator&&) noexcept = default;
VolumeCalculator& VolumeCalculator::operator=(VolumeCalculator&&) noexcept = default;

void VolumeCalculator::setProgressCallback(ProgressCallback callback) {
    impl_->progressCallback = std::move(callback);
}

std::expected<VolumeResult, VolumeError>
VolumeCalculator::calculate(LabelMapType::Pointer labelMap,
                             uint8_t labelId,
                             const SpacingType& spacing,
                             bool computeSurfaceArea) {
    LOG_DEBUG(std::format("Calculating volume for label {}", labelId));

    if (!labelMap) {
        LOG_ERROR("Label map is null");
        return std::unexpected(VolumeError{
            VolumeError::Code::InvalidLabelMap,
            "Label map is null"
        });
    }

    if (labelId == 0) {
        LOG_ERROR("Label ID 0 is reserved");
        return std::unexpected(VolumeError{
            VolumeError::Code::LabelNotFound,
            "Label ID 0 is reserved for background"
        });
    }

    if (spacing[0] <= 0 || spacing[1] <= 0 || spacing[2] <= 0) {
        LOG_ERROR("Invalid spacing values");
        return std::unexpected(VolumeError{
            VolumeError::Code::InvalidSpacing,
            "Spacing values must be positive"
        });
    }

    // Fused single pass: count voxels, compute bounding box, and build binary mask if needed
    vtkSmartPointer<vtkImageData> binaryImage;
    const auto acc = impl_->scanSingleLabel(
        labelMap, labelId, spacing, computeSurfaceArea ? &binaryImage : nullptr);

    if (acc.voxelCount == 0) {
        return std::unexpected(VolumeError{
            VolumeError::Code::LabelNotFound,
            "No voxels found with label ID " + std::to_string(labelId)
        });
    }

    VolumeResult result = Impl::buildVolumeResult(labelId, acc, spacing);

    // Calculate surface area if requested
    if (computeSurfaceArea) {
        result.surfaceAreaMm2 =
            impl_->calculateSurfaceAreaFromBinaryImage(binaryImage);

        if (result.surfaceAreaMm2.has_value()) {
            result.sphericity = impl_->calculateSphericity(
                result.volumeMm3, result.surfaceAreaMm2.value()
            );
        }
    }

    return result;
}

std::vector<std::expected<VolumeResult, VolumeError>>
VolumeCalculator::calculateAll(LabelMapType::Pointer labelMap,
                                const SpacingType& spacing,
                                bool computeSurfaceArea) {
    std::vector<std::expected<VolumeResult, VolumeError>> results;

    if (!labelMap) {
        results.push_back(std::unexpected(VolumeError{
            VolumeError::Code::InvalidLabelMap,
            "Label map is null"
        }));
        return results;
    }

    const auto allStats = impl_->scanAllLabels(labelMap);

    std::vector<uint8_t> labels;
    for (int id = 1; id <= 255; ++id) {
        if (allStats[static_cast<size_t>(id)].voxelCount > 0) {
            labels.push_back(static_cast<uint8_t>(id));
        }
    }

    if (labels.empty()) {
        return results;  // No labels found, return empty vector
    }

    results.reserve(labels.size());

    const bool validSpacing =
        spacing[0] > 0 && spacing[1] > 0 && spacing[2] > 0;

    size_t processed = 0;
    for (uint8_t labelId : labels) {
        if (!validSpacing) {
            results.push_back(std::unexpected(VolumeError{
                VolumeError::Code::InvalidSpacing,
                "Spacing values must be positive"
            }));
        } else {
            VolumeResult res = Impl::buildVolumeResult(
                labelId, allStats[labelId], spacing);
            if (computeSurfaceArea) {
                auto binaryImage =
                    impl_->createVtkBinaryImage(labelMap, labelId, spacing);
                res.surfaceAreaMm2 =
                    impl_->calculateSurfaceAreaFromBinaryImage(binaryImage);
                if (res.surfaceAreaMm2.has_value()) {
                    res.sphericity = impl_->calculateSphericity(
                        res.volumeMm3, res.surfaceAreaMm2.value());
                }
            }
            results.push_back(std::move(res));
        }

        if (impl_->progressCallback) {
            impl_->progressCallback(
                static_cast<double>(++processed) / static_cast<double>(labels.size())
            );
        }
    }

    return results;
}

VolumeComparisonTable
VolumeCalculator::createComparisonTable(const std::vector<VolumeResult>& results) {
    VolumeComparisonTable table;
    table.results = results;

    // Calculate total volume
    table.totalVolumeMm3 = 0.0;
    for (const auto& result : results) {
        table.totalVolumeMm3 += result.volumeMm3;
    }

    // Calculate percentages
    table.percentages.reserve(results.size());
    for (const auto& result : results) {
        if (table.totalVolumeMm3 > 0.0) {
            table.percentages.push_back(
                (result.volumeMm3 / table.totalVolumeMm3) * 100.0
            );
        } else {
            table.percentages.push_back(0.0);
        }
    }

    return table;
}

VolumeTimePoint
VolumeCalculator::calculateChange(const VolumeResult& current,
                                   const VolumeResult& previous,
                                   const std::string& studyDate,
                                   const std::string& studyDescription) {
    VolumeTimePoint timePoint;
    timePoint.studyDate = studyDate;
    timePoint.studyDescription = studyDescription;
    timePoint.volume = current;

    double change = current.volumeMm3 - previous.volumeMm3;
    timePoint.changeFromPreviousMm3 = change;

    if (previous.volumeMm3 > 0.0) {
        timePoint.changePercentage = (change / previous.volumeMm3) * 100.0;
    }

    return timePoint;
}

std::expected<void, VolumeError>
VolumeCalculator::exportToCsv(const std::vector<VolumeResult>& results,
                               const std::filesystem::path& filePath) {
    std::ofstream file(filePath);
    if (!file.is_open()) {
        return std::unexpected(VolumeError{
            VolumeError::Code::ExportFailed,
            "Failed to open file: " + filePath.string()
        });
    }

    // Write header
    auto header = VolumeResult::getCsvHeader();
    for (size_t i = 0; i < header.size(); ++i) {
        file << header[i];
        if (i < header.size() - 1) file << ",";
    }
    file << "\n";

    // Write data rows
    for (const auto& result : results) {
        auto row = result.getCsvRow();
        for (size_t i = 0; i < row.size(); ++i) {
            file << row[i];
            if (i < row.size() - 1) file << ",";
        }
        file << "\n";
    }

    return {};
}

std::expected<void, VolumeError>
VolumeCalculator::exportTrackingToCsv(const std::vector<VolumeTimePoint>& timePoints,
                                       const std::filesystem::path& filePath) {
    std::ofstream file(filePath);
    if (!file.is_open()) {
        return std::unexpected(VolumeError{
            VolumeError::Code::ExportFailed,
            "Failed to open file: " + filePath.string()
        });
    }

    // Write header
    file << "StudyDate,StudyDescription,LabelID,LabelName,VoxelCount,"
         << "VolumeMm3,VolumeCm3,VolumeML,ChangeMm3,ChangePercent\n";

    auto format = [](double val) {
        std::ostringstream oss;
        oss << std::fixed << std::setprecision(4) << val;
        return oss.str();
    };

    // Write data rows
    for (const auto& tp : timePoints) {
        file << tp.studyDate << ","
             << tp.studyDescription << ","
             << static_cast<int>(tp.volume.labelId) << ","
             << tp.volume.labelName << ","
             << tp.volume.voxelCount << ","
             << format(tp.volume.volumeMm3) << ","
             << format(tp.volume.volumeCm3) << ","
             << format(tp.volume.volumeML) << ",";

        if (tp.changeFromPreviousMm3.has_value()) {
            file << format(tp.changeFromPreviousMm3.value());
        }
        file << ",";

        if (tp.changePercentage.has_value()) {
            file << format(tp.changePercentage.value());
        }
        file << "\n";
    }

    return {};
}

}  // namespace dicom_viewer::services
