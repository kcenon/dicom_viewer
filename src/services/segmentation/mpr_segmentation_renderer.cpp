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

#include "services/segmentation/mpr_segmentation_renderer.hpp"

#include <vtkImageActor.h>
#include <vtkImageData.h>
#include <vtkImageMapToColors.h>
#include <vtkImageSlice.h>
#include <vtkImageSliceMapper.h>
#include <vtkLookupTable.h>
#include <vtkImageProperty.h>
#include <vtkPointData.h>

#include <algorithm>
#include <cmath>
#include <cstring>
#include <unordered_map>

namespace dicom_viewer::services {

class MPRSegmentationRenderer::Impl {
public:
    LabelMapType::Pointer labelMap;
    LabelManager* labelManager = nullptr;

    // Renderers for each plane
    std::array<vtkSmartPointer<vtkRenderer>, 3> renderers;

    // VTK pipeline components for each plane
    std::array<vtkSmartPointer<vtkImageData>, 3> sliceData;
    std::array<vtkSmartPointer<vtkImageMapToColors>, 3> colorMappers;
    std::array<vtkSmartPointer<vtkImageActor>, 3> imageActors;
    std::array<vtkSmartPointer<vtkLookupTable>, 3> lookupTables;

    // Current slice indices for each plane
    std::array<int, 3> sliceIndices = {0, 0, 0};

    // Visibility settings
    bool visible = true;
    double opacity = 0.5;
    std::unordered_map<uint8_t, bool> labelVisibility;
    std::unordered_map<uint8_t, LabelColor> labelColors;

    // Callback
    UpdateCallback updateCallback;

    Impl() {
        // Initialize VTK components for each plane
        for (int i = 0; i < 3; ++i) {
            sliceData[i] = vtkSmartPointer<vtkImageData>::New();
            lookupTables[i] = vtkSmartPointer<vtkLookupTable>::New();
            colorMappers[i] = vtkSmartPointer<vtkImageMapToColors>::New();
            imageActors[i] = vtkSmartPointer<vtkImageActor>::New();

            // Setup lookup table for label colors
            setupDefaultLookupTable(lookupTables[i]);

            // Setup color mapper
            colorMappers[i]->SetLookupTable(lookupTables[i]);
            colorMappers[i]->SetOutputFormatToRGBA();

            // Setup image actor
            imageActors[i]->GetMapper()->SetInputConnection(colorMappers[i]->GetOutputPort());
            imageActors[i]->SetOpacity(opacity);

            // Make sure overlay is rendered on top
            auto property = imageActors[i]->GetProperty();
            property->SetInterpolationTypeToNearest();
        }
    }

    void setupDefaultLookupTable(vtkSmartPointer<vtkLookupTable> lut) {
        // 256 entries for label IDs 0-255
        lut->SetNumberOfTableValues(256);
        lut->SetRange(0, 255);

        // Label 0 is transparent (background)
        lut->SetTableValue(0, 0.0, 0.0, 0.0, 0.0);

        // Default colors for labels 1-255
        // Use a color palette that provides good contrast
        for (int i = 1; i < 256; ++i) {
            double hue = (i * 0.618033988749895) - std::floor(i * 0.618033988749895);
            double sat = 0.8;
            double val = 0.9;

            // HSV to RGB conversion
            double c = val * sat;
            double x = c * (1 - std::abs(std::fmod(hue * 6, 2) - 1));
            double m = val - c;

            double r, g, b;
            if (hue < 1.0/6.0) { r = c; g = x; b = 0; }
            else if (hue < 2.0/6.0) { r = x; g = c; b = 0; }
            else if (hue < 3.0/6.0) { r = 0; g = c; b = x; }
            else if (hue < 4.0/6.0) { r = 0; g = x; b = c; }
            else if (hue < 5.0/6.0) { r = x; g = 0; b = c; }
            else { r = c; g = 0; b = x; }

            lut->SetTableValue(i, r + m, g + m, b + m, 1.0);
        }

        lut->Build();
    }

    void updateLookupTable(int planeIndex) {
        auto lut = lookupTables[planeIndex];

        // Update from label manager if available
        if (labelManager) {
            for (const auto& label : labelManager->getAllLabels()) {
                bool isVisible = labelVisibility.count(label.id) ?
                                 labelVisibility[label.id] : label.visible;

                if (isVisible) {
                    lut->SetTableValue(label.id,
                        label.color.r, label.color.g, label.color.b, label.color.a);
                } else {
                    lut->SetTableValue(label.id, 0.0, 0.0, 0.0, 0.0);
                }
            }
        }

        // Apply manual overrides
        for (const auto& [labelId, color] : labelColors) {
            bool isVisible = labelVisibility.count(labelId) ?
                             labelVisibility[labelId] : true;

            if (isVisible) {
                lut->SetTableValue(labelId, color.r, color.g, color.b, color.a);
            } else {
                lut->SetTableValue(labelId, 0.0, 0.0, 0.0, 0.0);
            }
        }

        lut->Modified();
    }

    void extractSlice(MPRPlane plane) {
        if (!labelMap) {
            return;
        }

        const int planeIndex = static_cast<int>(plane);
        const int sliceIdx = sliceIndices[planeIndex];

        const auto region = labelMap->GetBufferedRegion();
        const auto size = region.GetSize();
        const auto index = region.GetIndex();
        const size_t nx = size[0];
        const size_t ny = size[1];
        const size_t nz = size[2];
        const uint8_t* srcBase = labelMap->GetBufferPointer();

        if (!srcBase || nx == 0 || ny == 0 || nz == 0) {
            return;
        }

        const auto itkSpacing = labelMap->GetSpacing();
        const auto itkOrigin = labelMap->GetOrigin();
        const int ix0 = static_cast<int>(index[0]);
        const int iy0 = static_cast<int>(index[1]);
        const int iz0 = static_cast<int>(index[2]);

        int extent[6] = {0, -1, 0, -1, 0, 0};
        double sliceSpacing[2] = {1.0, 1.0};
        double sliceOrigin[2] = {0.0, 0.0};
        int clampedIdx = 0;

        switch (plane) {
            case MPRPlane::Axial:
                clampedIdx = std::clamp(sliceIdx, 0, static_cast<int>(nz) - 1);
                extent[0] = ix0;
                extent[1] = ix0 + static_cast<int>(nx) - 1;
                extent[2] = iy0;
                extent[3] = iy0 + static_cast<int>(ny) - 1;
                sliceSpacing[0] = itkSpacing[0];
                sliceSpacing[1] = itkSpacing[1];
                sliceOrigin[0] = itkOrigin[0];
                sliceOrigin[1] = itkOrigin[1];
                break;

            case MPRPlane::Coronal:
                clampedIdx = std::clamp(sliceIdx, 0, static_cast<int>(ny) - 1);
                extent[0] = ix0;
                extent[1] = ix0 + static_cast<int>(nx) - 1;
                extent[2] = iz0;
                extent[3] = iz0 + static_cast<int>(nz) - 1;
                sliceSpacing[0] = itkSpacing[0];
                sliceSpacing[1] = itkSpacing[2];
                sliceOrigin[0] = itkOrigin[0];
                sliceOrigin[1] = itkOrigin[2];
                break;

            case MPRPlane::Sagittal:
                clampedIdx = std::clamp(sliceIdx, 0, static_cast<int>(nx) - 1);
                extent[0] = iy0;
                extent[1] = iy0 + static_cast<int>(ny) - 1;
                extent[2] = iz0;
                extent[3] = iz0 + static_cast<int>(nz) - 1;
                sliceSpacing[0] = itkSpacing[1];
                sliceSpacing[1] = itkSpacing[2];
                sliceOrigin[0] = itkOrigin[1];
                sliceOrigin[1] = itkOrigin[2];
                break;
        }

        auto& slice = sliceData[planeIndex];
        int curExtent[6] = {0, -1, 0, -1, 0, -1};
        if (slice) {
            slice->GetExtent(curExtent);
        }

        const bool extentChanged =
            !slice ||
            curExtent[0] != extent[0] || curExtent[1] != extent[1] ||
            curExtent[2] != extent[2] || curExtent[3] != extent[3] ||
            curExtent[4] != extent[4] || curExtent[5] != extent[5] ||
            slice->GetScalarPointer() == nullptr;

        if (extentChanged) {
            slice = vtkSmartPointer<vtkImageData>::New();
            slice->SetExtent(extent);
            slice->AllocateScalars(VTK_UNSIGNED_CHAR, 1);
            colorMappers[planeIndex]->SetInputData(slice);
        }

        slice->SetSpacing(sliceSpacing[0], sliceSpacing[1], 1.0);
        slice->SetOrigin(sliceOrigin[0], sliceOrigin[1], 0.0);

        auto* dst = static_cast<uint8_t*>(slice->GetScalarPointer());
        const size_t offset = static_cast<size_t>(clampedIdx);

        switch (plane) {
            case MPRPlane::Axial: {
                const size_t sliceBytes = nx * ny;
                std::memcpy(dst, srcBase + offset * sliceBytes, sliceBytes);
                break;
            }
            case MPRPlane::Coronal: {
                const size_t sliceStride = nx * ny;
                const size_t rowOffset = offset * nx;
                for (size_t z = 0; z < nz; ++z) {
                    std::memcpy(
                        dst + z * nx,
                        srcBase + z * sliceStride + rowOffset,
                        nx);
                }
                break;
            }
            case MPRPlane::Sagittal: {
                const size_t sliceStride = nx * ny;
                for (size_t z = 0; z < nz; ++z) {
                    uint8_t* dstRow = dst + z * ny;
                    const uint8_t* srcSlice = srcBase + z * sliceStride + offset;
                    for (size_t y = 0; y < ny; ++y) {
                        dstRow[y] = srcSlice[y * nx];
                    }
                }
                break;
            }
        }

        if (auto* scalars = slice->GetPointData()->GetScalars()) {
            scalars->Modified();
        }
        slice->Modified();
        colorMappers[planeIndex]->Modified();
    }

    void addActorsToRenderers() {
        for (int i = 0; i < 3; ++i) {
            if (renderers[i]) {
                // Check if actor is already added
                if (!renderers[i]->HasViewProp(imageActors[i])) {
                    renderers[i]->AddActor(imageActors[i]);
                }
            }
        }
    }

    void removeActorsFromRenderers() {
        for (int i = 0; i < 3; ++i) {
            if (renderers[i]) {
                renderers[i]->RemoveActor(imageActors[i]);
            }
        }
    }

    void updateVisibility() {
        for (int i = 0; i < 3; ++i) {
            imageActors[i]->SetVisibility(visible && labelMap != nullptr);
            imageActors[i]->SetOpacity(opacity);
        }
    }
};

MPRSegmentationRenderer::MPRSegmentationRenderer()
    : impl_(std::make_unique<Impl>()) {}

MPRSegmentationRenderer::~MPRSegmentationRenderer() {
    if (impl_) {
        removeFromRenderers();
    }
}

MPRSegmentationRenderer::MPRSegmentationRenderer(MPRSegmentationRenderer&&) noexcept = default;
MPRSegmentationRenderer& MPRSegmentationRenderer::operator=(MPRSegmentationRenderer&&) noexcept = default;

void MPRSegmentationRenderer::setLabelMap(LabelMapType::Pointer labelMap) {
    impl_->labelMap = labelMap;

    if (labelMap) {
        // Extract initial slices for all planes
        for (int i = 0; i < 3; ++i) {
            impl_->extractSlice(static_cast<MPRPlane>(i));
        }
        impl_->addActorsToRenderers();
    }

    impl_->updateVisibility();

    if (impl_->updateCallback) {
        impl_->updateCallback();
    }
}

MPRSegmentationRenderer::LabelMapType::Pointer
MPRSegmentationRenderer::getLabelMap() const {
    return impl_->labelMap;
}

void MPRSegmentationRenderer::setRenderers(
    vtkSmartPointer<vtkRenderer> axialRenderer,
    vtkSmartPointer<vtkRenderer> coronalRenderer,
    vtkSmartPointer<vtkRenderer> sagittalRenderer) {

    impl_->removeActorsFromRenderers();

    impl_->renderers[0] = axialRenderer;
    impl_->renderers[1] = coronalRenderer;
    impl_->renderers[2] = sagittalRenderer;

    impl_->addActorsToRenderers();
}

void MPRSegmentationRenderer::setRenderer(MPRPlane plane, vtkSmartPointer<vtkRenderer> renderer) {
    int idx = static_cast<int>(plane);

    if (impl_->renderers[idx]) {
        impl_->renderers[idx]->RemoveActor(impl_->imageActors[idx]);
    }

    impl_->renderers[idx] = renderer;

    if (renderer && impl_->labelMap) {
        renderer->AddActor(impl_->imageActors[idx]);
    }
}

void MPRSegmentationRenderer::setLabelManager(LabelManager* labelManager) {
    impl_->labelManager = labelManager;

    // Update all lookup tables with label manager colors
    for (int i = 0; i < 3; ++i) {
        impl_->updateLookupTable(i);
    }
}

void MPRSegmentationRenderer::setSliceIndex(MPRPlane plane, int sliceIndex) {
    int idx = static_cast<int>(plane);
    impl_->sliceIndices[idx] = sliceIndex;
    impl_->extractSlice(plane);

    if (impl_->updateCallback) {
        impl_->updateCallback();
    }
}

int MPRSegmentationRenderer::getSliceIndex(MPRPlane plane) const {
    return impl_->sliceIndices[static_cast<int>(plane)];
}

void MPRSegmentationRenderer::setVisible(bool visible) {
    impl_->visible = visible;
    impl_->updateVisibility();

    if (impl_->updateCallback) {
        impl_->updateCallback();
    }
}

bool MPRSegmentationRenderer::isVisible() const {
    return impl_->visible;
}

void MPRSegmentationRenderer::setLabelVisible(uint8_t labelId, bool visible) {
    impl_->labelVisibility[labelId] = visible;

    for (int i = 0; i < 3; ++i) {
        impl_->updateLookupTable(i);
    }

    if (impl_->updateCallback) {
        impl_->updateCallback();
    }
}

void MPRSegmentationRenderer::setLabelColor(uint8_t labelId, const LabelColor& color) {
    impl_->labelColors[labelId] = color;

    for (int i = 0; i < 3; ++i) {
        impl_->updateLookupTable(i);
    }

    if (impl_->updateCallback) {
        impl_->updateCallback();
    }
}

void MPRSegmentationRenderer::setOpacity(double opacity) {
    impl_->opacity = std::clamp(opacity, 0.0, 1.0);
    impl_->updateVisibility();

    if (impl_->updateCallback) {
        impl_->updateCallback();
    }
}

double MPRSegmentationRenderer::getOpacity() const {
    return impl_->opacity;
}

void MPRSegmentationRenderer::update() {
    if (!impl_->labelMap) {
        return;
    }

    for (int i = 0; i < 3; ++i) {
        impl_->extractSlice(static_cast<MPRPlane>(i));
        impl_->updateLookupTable(i);
    }

    if (impl_->updateCallback) {
        impl_->updateCallback();
    }
}

void MPRSegmentationRenderer::updatePlane(MPRPlane plane) {
    if (!impl_->labelMap) {
        return;
    }

    impl_->extractSlice(plane);
    impl_->updateLookupTable(static_cast<int>(plane));

    if (impl_->updateCallback) {
        impl_->updateCallback();
    }
}

void MPRSegmentationRenderer::setUpdateCallback(UpdateCallback callback) {
    impl_->updateCallback = std::move(callback);
}

void MPRSegmentationRenderer::removeFromRenderers() {
    impl_->removeActorsFromRenderers();
}

void MPRSegmentationRenderer::clear() {
    impl_->labelMap = nullptr;
    impl_->updateVisibility();

    if (impl_->updateCallback) {
        impl_->updateCallback();
    }
}

} // namespace dicom_viewer::services
