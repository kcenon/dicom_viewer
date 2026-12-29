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

#include "core/dicom_loader.hpp"
#include "core/transfer_syntax_decoder.hpp"

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <format>
#include <fstream>
#include <map>
#include <set>
#include <sstream>
#include <string_view>

#include <kcenon/common/logging/log_macros.h>

#include <gdcmReader.h>
#include <gdcmTag.h>

#include <itkGDCMImageIO.h>
#include <itkGDCMSeriesFileNames.h>
#include <itkImageSeriesReader.h>
#include <itkImageFileReader.h>
#include <itkMetaDataObject.h>

namespace dicom_viewer::core {

namespace {

bool isTruncatedPart10Preamble(const std::filesystem::path& filePath)
{
    constexpr std::uintmax_t kDicomPreambleBytes = 128;
    constexpr std::uintmax_t kDicomPreambleWithMagicBytes = 132;
    constexpr std::uintmax_t kMinPart10WithTagHeaderBytes = 140;
    std::error_code ec;
    const auto fileSize = std::filesystem::file_size(filePath, ec);
    if (ec) {
        return false;
    }
    if (fileSize >= kDicomPreambleWithMagicBytes
        && fileSize < kMinPart10WithTagHeaderBytes) {
        std::ifstream ifs(filePath, std::ios::binary);
        char magic[4] = {};
        if (ifs.seekg(static_cast<std::streamoff>(kDicomPreambleBytes))
            && ifs.read(magic, 4)
            && std::string_view(magic, 4) == "DICM") {
            return true;
        }
    }
    return false;
}

} // namespace

class DicomLoader::Impl {
public:
    itk::GDCMImageIO::Pointer gdcmIO;

    Impl()
        : gdcmIO(itk::GDCMImageIO::New())
    {}
};

DicomLoader::DicomLoader() : impl_(std::make_unique<Impl>()) {}

DicomLoader::~DicomLoader() = default;

DicomLoader::DicomLoader(DicomLoader&&) noexcept = default;
DicomLoader& DicomLoader::operator=(DicomLoader&&) noexcept = default;

std::expected<DicomMetadata, DicomErrorInfo>
DicomLoader::loadFile(const std::filesystem::path& filePath)
{
    LOG_DEBUG(std::format("Loading DICOM file: {}", filePath.string()));

    if (!std::filesystem::exists(filePath)) {
        LOG_ERROR(std::format("File not found: {}", filePath.string()));
        return std::unexpected(DicomErrorInfo{
            DicomError::FileNotFound,
            "File not found: " + filePath.string()
        });
    }

    if (isTruncatedPart10Preamble(filePath)) {
        LOG_ERROR(std::format("Truncated DICOM preamble: {}", filePath.string()));
        return std::unexpected(DicomErrorInfo{
            DicomError::InvalidDicomFormat,
            "Truncated DICOM preamble: " + filePath.string()
        });
    }

    try {
        auto gdcmIO = itk::GDCMImageIO::New();
        using ReaderType = itk::ImageFileReader<itk::Image<short, 2>>;
        auto reader = ReaderType::New();
        reader->SetFileName(filePath.string());
        reader->SetImageIO(gdcmIO);
        reader->UpdateOutputInformation();
        impl_->gdcmIO = gdcmIO;

        // Extract metadata from GDCM dictionary
        const auto& dictionary = gdcmIO->GetMetaDataDictionary();

        auto getString = [&dictionary](const std::string& key) -> std::string {
            std::string value;
            itk::ExposeMetaData<std::string>(dictionary, key, value);
            return value;
        };

        metadata_.patientName = getString("0010|0010");
        metadata_.patientId = getString("0010|0020");
        metadata_.patientBirthDate = getString("0010|0030");
        metadata_.patientSex = getString("0010|0040");

        metadata_.studyInstanceUid = getString("0020|000d");
        metadata_.studyDate = getString("0008|0020");
        metadata_.studyTime = getString("0008|0030");
        metadata_.studyDescription = getString("0008|1030");
        metadata_.accessionNumber = getString("0008|0050");

        metadata_.seriesInstanceUid = getString("0020|000e");
        metadata_.seriesNumber = getString("0020|0011");
        metadata_.seriesDescription = getString("0008|103e");
        metadata_.modality = getString("0008|0060");

        metadata_.rows = gdcmIO->GetDimensions(1);
        metadata_.columns = gdcmIO->GetDimensions(0);
        metadata_.bitsAllocated = gdcmIO->GetComponentSize() * 8;

        // Pixel spacing
        metadata_.pixelSpacingX = gdcmIO->GetSpacing(0);
        metadata_.pixelSpacingY = gdcmIO->GetSpacing(1);

        // Rescale parameters
        metadata_.rescaleSlope = gdcmIO->GetRescaleSlope();
        metadata_.rescaleIntercept = gdcmIO->GetRescaleIntercept();

        LOG_INFO(std::format("Loaded DICOM: {}x{}, {}", metadata_.columns, metadata_.rows, metadata_.modality));
        return metadata_;

    } catch (const itk::ExceptionObject& e) {
        LOG_ERROR(std::format("Failed to load DICOM file: {}", e.what()));
        return std::unexpected(DicomErrorInfo{
            DicomError::InvalidDicomFormat,
            std::string("Failed to load DICOM file: ") + e.what()
        });
    }
}

namespace {

/// Parse a DICOM multi-value string (backslash-separated) into doubles
std::vector<double> parseMultiValueDouble(const std::string& str)
{
    std::vector<double> values;
    if (str.empty()) {
        return values;
    }

    std::stringstream ss(str);
    std::string token;
    while (std::getline(ss, token, '\\')) {
        try {
            values.push_back(std::stod(token));
        } catch (...) {
            values.push_back(0.0);
        }
    }
    return values;
}

/// Trim leading and trailing whitespace/null padding from a DICOM string
std::string trimDicomString(const std::string& value)
{
    size_t start = 0;
    while (start < value.size() &&
           (value[start] == ' ' || value[start] == '\t' ||
            value[start] == '\r' || value[start] == '\n' ||
            value[start] == '\0')) {
        ++start;
    }
    size_t end = value.size();
    while (end > start &&
           (value[end - 1] == ' ' || value[end - 1] == '\t' ||
            value[end - 1] == '\r' || value[end - 1] == '\n' ||
            value[end - 1] == '\0')) {
        --end;
    }
    return value.substr(start, end - start);
}

/// Extract slice information using metadata-only tag reads (no pixel decoding)
SliceInfo extractSliceInfo(const std::filesystem::path& filePath)
{
    SliceInfo info;
    info.filePath = filePath;

    if (isTruncatedPart10Preamble(filePath)) {
        return info;
    }

    static const gdcm::Tag kInstanceNumberTag{0x0020, 0x0013};
    static const gdcm::Tag kImagePositionTag{0x0020, 0x0032};
    static const gdcm::Tag kImageOrientationTag{0x0020, 0x0037};
    static const gdcm::Tag kSliceLocationTag{0x0020, 0x1041};
    static const std::set<gdcm::Tag> kSliceInfoTags = {
        kInstanceNumberTag,
        kImagePositionTag,
        kImageOrientationTag,
        kSliceLocationTag,
    };

    std::string positionStr;
    std::string orientationStr;
    std::string sliceLocStr;
    std::string instanceStr;

    gdcm::Reader reader;
    reader.SetFileName(filePath.string().c_str());
    if (reader.ReadSelectedTags(kSliceInfoTags, true)) {
        const auto& ds = reader.GetFile().GetDataSet();
        auto readTagStr = [&ds](const gdcm::Tag& tag) -> std::string {
            if (!ds.FindDataElement(tag)) {
                return "";
            }
            const auto& de = ds.GetDataElement(tag);
            if (de.IsEmpty() || de.GetByteValue() == nullptr) {
                return "";
            }
            return trimDicomString(std::string(
                de.GetByteValue()->GetPointer(),
                de.GetByteValue()->GetLength()));
        };

        positionStr = readTagStr(kImagePositionTag);
        orientationStr = readTagStr(kImageOrientationTag);
        sliceLocStr = readTagStr(kSliceLocationTag);
        instanceStr = readTagStr(kInstanceNumberTag);
    } else {
        // Metadata-only ITK fallback without pixel decompression
        auto gdcmIO = itk::GDCMImageIO::New();
        gdcmIO->SetFileName(filePath.string());
        try {
            gdcmIO->ReadImageInformation();
        } catch (...) {
            return info;
        }

        const auto& dictionary = gdcmIO->GetMetaDataDictionary();
        auto getString = [&dictionary](const std::string& key) -> std::string {
            std::string value;
            itk::ExposeMetaData<std::string>(dictionary, key, value);
            return trimDicomString(value);
        };

        positionStr = getString("0020|0032");
        orientationStr = getString("0020|0037");
        sliceLocStr = getString("0020|1041");
        instanceStr = getString("0020|0013");
    }

    // Image Position Patient (0020,0032)
    auto positionValues = parseMultiValueDouble(positionStr);
    if (positionValues.size() >= 3) {
        info.imagePosition[0] = positionValues[0];
        info.imagePosition[1] = positionValues[1];
        info.imagePosition[2] = positionValues[2];
    }

    // Image Orientation Patient (0020,0037)
    auto orientationValues = parseMultiValueDouble(orientationStr);
    if (orientationValues.size() >= 6) {
        for (size_t i = 0; i < 6; ++i) {
            info.imageOrientation[i] = orientationValues[i];
        }
    }

    // Slice Location (0020,1041)
    if (!sliceLocStr.empty()) {
        try {
            info.sliceLocation = std::stod(sliceLocStr);
        } catch (...) {
            info.sliceLocation = 0.0;
        }
    }

    // Instance Number (0020,0013)
    if (!instanceStr.empty()) {
        try {
            info.instanceNumber = std::stoi(instanceStr);
        } catch (...) {
            info.instanceNumber = 0;
        }
    }

    return info;
}

} // anonymous namespace

std::expected<std::map<std::string, std::vector<SliceInfo>>, DicomErrorInfo>
DicomLoader::scanDirectory(const std::filesystem::path& directoryPath)
{
    LOG_INFO(std::format("Scanning directory: {}", directoryPath.string()));

    if (!std::filesystem::exists(directoryPath) ||
        !std::filesystem::is_directory(directoryPath)) {
        LOG_ERROR(std::format("Directory not found: {}", directoryPath.string()));
        return std::unexpected(DicomErrorInfo{
            DicomError::FileNotFound,
            "Directory not found: " + directoryPath.string()
        });
    }

    try {
        using NamesGeneratorType = itk::GDCMSeriesFileNames;
        auto namesGenerator = NamesGeneratorType::New();
        namesGenerator->SetUseSeriesDetails(true);
        namesGenerator->SetRecursive(false);
        namesGenerator->SetDirectory(directoryPath.string());

        std::map<std::string, std::vector<SliceInfo>> seriesMap;

        const auto& seriesUIDs = namesGenerator->GetSeriesUIDs();
        LOG_DEBUG(std::format("Found {} series in directory", seriesUIDs.size()));

        for (const auto& uid : seriesUIDs) {
            const auto& fileNames = namesGenerator->GetFileNames(uid);
            std::vector<SliceInfo> slices;
            slices.reserve(fileNames.size());

            for (const auto& fileName : fileNames) {
                SliceInfo info = extractSliceInfo(fileName);
                slices.push_back(std::move(info));
            }

            sortSlices(slices);
            seriesMap[uid] = std::move(slices);
            LOG_DEBUG(std::format("Series {}: {} slices", uid.substr(0, 20), slices.size()));
        }

        LOG_INFO(std::format("Directory scan complete: {} series found", seriesMap.size()));
        return seriesMap;

    } catch (const std::exception& e) {
        LOG_ERROR(std::format("Failed to scan directory: {}", e.what()));
        return std::unexpected(DicomErrorInfo{
            DicomError::SeriesAssemblyFailed,
            std::string("Failed to scan directory: ") + e.what()
        });
    }
}

std::expected<CTImageType::Pointer, DicomErrorInfo>
DicomLoader::loadCTSeries(const std::vector<SliceInfo>& slices)
{
    LOG_INFO(std::format("Loading CT series with {} slices", slices.size()));

    if (slices.empty()) {
        LOG_ERROR("No slices provided for CT series");
        return std::unexpected(DicomErrorInfo{
            DicomError::SeriesAssemblyFailed,
            "No slices provided"
        });
    }

    try {
        std::vector<std::string> fileNames;
        fileNames.reserve(slices.size());
        for (const auto& slice : slices) {
            fileNames.push_back(slice.filePath.string());
        }

        using ReaderType = itk::ImageSeriesReader<CTImageType>;
        auto reader = ReaderType::New();
        reader->SetImageIO(impl_->gdcmIO);
        reader->SetFileNames(fileNames);
        reader->Update();

        loadFile(slices.front().filePath);

        auto output = reader->GetOutput();
        auto size = output->GetLargestPossibleRegion().GetSize();
        LOG_INFO(std::format("CT series loaded: {}x{}x{}", size[0], size[1], size[2]));

        return output;

    } catch (const itk::ExceptionObject& e) {
        LOG_ERROR(std::format("Failed to load CT series: {}", e.what()));
        return std::unexpected(DicomErrorInfo{
            DicomError::SeriesAssemblyFailed,
            std::string("Failed to load CT series: ") + e.what()
        });
    }
}

std::expected<MRImageType::Pointer, DicomErrorInfo>
DicomLoader::loadMRSeries(const std::vector<SliceInfo>& slices)
{
    LOG_INFO(std::format("Loading MR series with {} slices", slices.size()));

    if (slices.empty()) {
        LOG_ERROR("No slices provided for MR series");
        return std::unexpected(DicomErrorInfo{
            DicomError::SeriesAssemblyFailed,
            "No slices provided"
        });
    }

    try {
        std::vector<std::string> fileNames;
        fileNames.reserve(slices.size());
        for (const auto& slice : slices) {
            fileNames.push_back(slice.filePath.string());
        }

        using ReaderType = itk::ImageSeriesReader<MRImageType>;
        auto reader = ReaderType::New();
        reader->SetImageIO(impl_->gdcmIO);
        reader->SetFileNames(fileNames);
        reader->Update();

        loadFile(slices.front().filePath);

        auto output = reader->GetOutput();
        auto size = output->GetLargestPossibleRegion().GetSize();
        LOG_INFO(std::format("MR series loaded: {}x{}x{}", size[0], size[1], size[2]));

        return output;

    } catch (const itk::ExceptionObject& e) {
        LOG_ERROR(std::format("Failed to load MR series: {}", e.what()));
        return std::unexpected(DicomErrorInfo{
            DicomError::SeriesAssemblyFailed,
            std::string("Failed to load MR series: ") + e.what()
        });
    }
}

void DicomLoader::sortSlices(std::vector<SliceInfo>& slices)
{
    if (slices.empty()) {
        return;
    }

    // Calculate slice normal from first slice's orientation
    // orientation = [row_x, row_y, row_z, col_x, col_y, col_z]
    // normal = row × col
    const auto& orient = slices.front().imageOrientation;
    std::array<double, 3> normal = {
        orient[1] * orient[5] - orient[2] * orient[4],  // row_y * col_z - row_z * col_y
        orient[2] * orient[3] - orient[0] * orient[5],  // row_z * col_x - row_x * col_z
        orient[0] * orient[4] - orient[1] * orient[3]   // row_x * col_y - row_y * col_x
    };

    // Calculate position along normal for each slice
    for (auto& slice : slices) {
        slice.sliceLocation = calculateSlicePosition(slice, normal);
    }

    // Check if Image Position Patient is available and varies
    bool hasValidPosition = false;
    if (slices.size() >= 2) {
        double firstPos = slices[0].sliceLocation;
        double lastPos = slices[slices.size() - 1].sliceLocation;
        hasValidPosition = std::abs(firstPos - lastPos) > 1e-6;
    }

    std::sort(slices.begin(), slices.end(),
        [hasValidPosition](const SliceInfo& a, const SliceInfo& b) {
            constexpr double epsilon = 1e-6;

            // Primary: position along slice normal (calculated from Image Position Patient)
            if (hasValidPosition && std::abs(a.sliceLocation - b.sliceLocation) > epsilon) {
                return a.sliceLocation < b.sliceLocation;
            }

            // Fallback 1: Instance Number
            if (a.instanceNumber != b.instanceNumber) {
                return a.instanceNumber < b.instanceNumber;
            }

            // Fallback 2: File path (for deterministic ordering)
            return a.filePath < b.filePath;
        });
}

double DicomLoader::calculateSlicePosition(const SliceInfo& slice)
{
    // Default normal for axial orientation
    std::array<double, 3> normal = {0.0, 0.0, 1.0};
    return calculateSlicePosition(slice, normal);
}

double DicomLoader::calculateSlicePosition(const SliceInfo& slice,
                                           const std::array<double, 3>& normal)
{
    // Project image position onto the slice normal to get position along stack
    return slice.imagePosition[0] * normal[0] +
           slice.imagePosition[1] * normal[1] +
           slice.imagePosition[2] * normal[2];
}

bool DicomLoader::isEnhancedDicom(const std::filesystem::path& filePath)
{
    if (filePath.empty()) {
        return false;
    }

    std::error_code ec;
    if (!std::filesystem::exists(filePath, ec) || ec
        || isTruncatedPart10Preamble(filePath)) {
        return false;
    }

    // Known Enhanced multi-frame SOP Class UIDs
    static const std::vector<std::string> kEnhancedSopClasses = {
        "1.2.840.10008.5.1.4.1.1.2.1",     // Enhanced CT Image Storage
        "1.2.840.10008.5.1.4.1.1.4.1",     // Enhanced MR Image Storage
        "1.2.840.10008.5.1.4.1.1.12.1.1",  // Enhanced XA Image Storage
    };

    static const gdcm::Tag sopClassTag{0x0008, 0x0016};
    static const std::set<gdcm::Tag> kSopClassTags = {sopClassTag};

    gdcm::Reader reader;
    reader.SetFileName(filePath.string().c_str());
    if (!reader.ReadSelectedTags(kSopClassTags, true)) {
        return false;
    }

    const auto& ds = reader.GetFile().GetDataSet();
    if (!ds.FindDataElement(sopClassTag)) {
        return false;
    }

    const auto& de = ds.GetDataElement(sopClassTag);
    if (de.IsEmpty() || de.GetByteValue() == nullptr) {
        return false;
    }

    std::string uid(de.GetByteValue()->GetPointer(),
                    de.GetByteValue()->GetLength());
    // Trim trailing whitespace/null
    while (!uid.empty() && (uid.back() == ' ' || uid.back() == '\0')) {
        uid.pop_back();
    }

    return std::find(kEnhancedSopClasses.begin(),
                     kEnhancedSopClasses.end(), uid)
           != kEnhancedSopClasses.end();
}

bool DicomLoader::isTransferSyntaxSupported(const std::string& uid)
{
    return TransferSyntaxDecoder::isSupported(uid);
}

std::vector<std::string> DicomLoader::getSupportedTransferSyntaxes()
{
    return TransferSyntaxDecoder::getSupportedUIDs();
}

} // namespace dicom_viewer::core
