// BSD 3-Clause License
// Copyright (c) 2025, kcenon
// See the LICENSE file in the project root for full license information.

#include "services/enhanced_dicom/enhanced_dicom_parser.hpp"

#include <cstddef>
#include <cstdint>
#include <filesystem>
#include <fstream>
#include <string>
#include <unistd.h>

extern "C" int LLVMFuzzerTestOneInput(const uint8_t* data, size_t size) {
    if (size == 0 || size > 2 * 1024 * 1024) {
        return 0;
    }

    // Exercise SOP Class UID detector directly on raw input bytes.
    const std::string as_uid(reinterpret_cast<const char*>(data),
                             size < 128 ? size : 128);
    (void)dicom_viewer::services::EnhancedDicomParser::detectEnhancedIOD(as_uid);

    // Write fuzz input to a per-process temp file and exercise GDCM-backed parser.
    static const std::filesystem::path tmp_path =
        std::filesystem::temp_directory_path() /
        ("fuzz_enhanced_dicom_" + std::to_string(static_cast<long>(getpid())) + ".dcm");

    {
        std::ofstream out(tmp_path, std::ios::binary | std::ios::trunc);
        if (!out) {
            return 0;
        }
        out.write(reinterpret_cast<const char*>(data),
                  static_cast<std::streamsize>(size));
    }

    const std::string path_str = tmp_path.string();
    (void)dicom_viewer::services::EnhancedDicomParser::isEnhancedDicom(path_str);

    dicom_viewer::services::EnhancedDicomParser parser;
    (void)parser.parseFile(path_str);
    return 0;
}
