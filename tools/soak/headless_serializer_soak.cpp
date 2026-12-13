// BSD 3-Clause License
// Copyright (c) 2025, kcenon
// See the LICENSE file in the project root for full license information.

#include "core/data_serializer.hpp"
#include "core/zip_archive.hpp"

#include <atomic>
#include <csignal>
#include <cstdint>
#include <filesystem>
#include <iostream>
#include <string>
#include <vector>

using dicom_viewer::core::DataSerializer;
using dicom_viewer::core::ZipArchive;

namespace {

std::atomic<bool> g_stop{false};

void handle_signal(int) {
    g_stop.store(true, std::memory_order_release);
}

DataSerializer::FloatImage3D::Pointer make_scalar_volume(int nx, int ny, int nz, float base) {
    auto img = DataSerializer::FloatImage3D::New();
    DataSerializer::FloatImage3D::RegionType region;
    DataSerializer::FloatImage3D::SizeType sz;
    sz[0] = nx;
    sz[1] = ny;
    sz[2] = nz;
    region.SetSize(sz);
    img->SetRegions(region);
    img->Allocate();
    img->FillBuffer(base);
    return img;
}

DataSerializer::LabelMapType::Pointer make_label_volume(int nx, int ny, int nz, uint8_t label) {
    auto img = DataSerializer::LabelMapType::New();
    DataSerializer::LabelMapType::RegionType region;
    DataSerializer::LabelMapType::SizeType sz;
    sz[0] = nx;
    sz[1] = ny;
    sz[2] = nz;
    region.SetSize(sz);
    img->SetRegions(region);
    img->Allocate(true);
    img->FillBuffer(label);
    return img;
}

}  // namespace

int main() {
    std::signal(SIGTERM, handle_signal);
    std::signal(SIGINT, handle_signal);
    std::signal(SIGPIPE, SIG_IGN);

    const auto tmp_zip =
        std::filesystem::temp_directory_path() / "dicom_viewer_headless_soak.flo";

    uint64_t cycles = 0;
    while (!g_stop.load(std::memory_order_acquire)) {
        // Repeatedly allocate, serialize (NRRD), archive (ZIP deflate), reload,
        // deserialize, and release multi-slice 3D volumes to verify zero RSS/FD leaks.
        auto scalar = make_scalar_volume(32, 32, 16, static_cast<float>(cycles % 255));
        auto labels = make_label_volume(32, 32, 16, static_cast<uint8_t>((cycles % 7) + 1));

        auto scalar_nrrd = DataSerializer::scalarImageToNRRD(scalar.GetPointer());
        auto label_nrrd = DataSerializer::labelMapToNRRD(labels.GetPointer());

        ZipArchive writer;
        writer.addEntry("data/magnitude/phase_0000.nrrd", scalar_nrrd);
        writer.addEntry("data/mask/label_map.nrrd", label_nrrd);

        auto write_res = writer.writeTo(tmp_zip);
        if (!write_res) {
            std::cerr << "ZipArchive::writeTo failed on cycle " << cycles << "\n";
            return 1;
        }

        auto reader_res = ZipArchive::readFrom(tmp_zip);
        if (!reader_res) {
            std::cerr << "ZipArchive::readFrom failed on cycle " << cycles << "\n";
            return 1;
        }

        auto scalar_entry = reader_res->readEntry("data/magnitude/phase_0000.nrrd");
        auto label_entry = reader_res->readEntry("data/mask/label_map.nrrd");
        if (!scalar_entry || !label_entry) {
            std::cerr << "ZipArchive::readEntry failed on cycle " << cycles << "\n";
            return 1;
        }

        auto decoded_scalar = DataSerializer::nrrdToScalarImage(*scalar_entry);
        auto decoded_label = DataSerializer::nrrdToLabelMap(*label_entry);
        if (!decoded_scalar || !decoded_label) {
            std::cerr << "DataSerializer NRRD decode failed on cycle " << cycles << "\n";
            return 1;
        }

        ++cycles;
    }

    std::error_code ec;
    std::filesystem::remove(tmp_zip, ec);
    return 0;
}
