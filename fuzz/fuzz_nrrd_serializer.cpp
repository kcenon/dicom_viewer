// BSD 3-Clause License
// Copyright (c) 2025, kcenon
// See the LICENSE file in the project root for full license information.

#include "core/data_serializer.hpp"

#include <cstddef>
#include <cstdint>
#include <vector>

extern "C" int LLVMFuzzerTestOneInput(const uint8_t* data, size_t size) {
    if (size == 0 || size > 4 * 1024 * 1024) {
        return 0;
    }

    std::vector<uint8_t> buf(data, data + size);
    (void)dicom_viewer::core::DataSerializer::nrrdToScalarImage(buf);
    (void)dicom_viewer::core::DataSerializer::nrrdToVectorImage(buf);
    (void)dicom_viewer::core::DataSerializer::nrrdToLabelMap(buf);
    return 0;
}
