// BSD 3-Clause License
// Copyright (c) 2025, kcenon
// See the LICENSE file in the project root for full license information.

#include "core/zip_archive.hpp"

#include <cstddef>
#include <cstdint>
#include <span>

extern "C" int LLVMFuzzerTestOneInput(const uint8_t* data, size_t size) {
    if (size == 0 || size > 4 * 1024 * 1024) {
        return 0;
    }

    auto result = dicom_viewer::core::ZipArchive::readFromMemory(
        std::span<const uint8_t>(data, size));
    if (result.has_value()) {
        const auto names = result->entryNames();
        for (const auto& name : names) {
            (void)result->readEntry(name);
        }
    }
    return 0;
}
