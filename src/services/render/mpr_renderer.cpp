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

#include "services/mpr_renderer.hpp"
#include "services/render/offscreen_render_context.hpp"
#include <kcenon/common/logging/log_macros.h>
#include "services/coordinate/mpr_coordinate_transformer.hpp"
#include "services/segmentation/mpr_segmentation_renderer.hpp"

#include <vtkImageReslice.h>
#include <vtkImageActor.h>
#include <vtkImageMapper3D.h>
#include <vtkImageMapToColors.h>
#include <vtkLookupTable.h>
#include <vtkRenderer.h>
#include <vtkRenderWindow.h>
#include <vtkCamera.h>
#include <vtkMatrix4x4.h>
#include <vtkTransform.h>
#include <vtkActor.h>
#include <vtkCellArray.h>
#include <vtkPoints.h>
#include <vtkPolyData.h>
#include <vtkPolyDataMapper.h>
#include <vtkProperty.h>
#include <vtkNew.h>

#include <algorithm>
#include <cmath>
#include <format>

namespace dicom_viewer::services {

class MPRRenderer::Impl {
public:
    // Input data
    vtkSmartPointer<vtkImageData> inputData;

    // Renderers for each plane (Axial=0, Coronal=1, Sagittal=2)
    std::array<vtkSmartPointer<vtkRenderer>, 3> renderers;

    // Reslice filters for extracting slices
    std::array<vtkSmartPointer<vtkImageReslice>, 3> reslicers;

    // Color mapping for window/level
    std::array<vtkSmartPointer<vtkImageMapToColors>, 3> colorMappers;

    // Image actors for displaying slices
    std::array<vtkSmartPointer<vtkImageActor>, 3> imageActors;

    // Lookup table for window/level
    vtkSmartPointer<vtkLookupTable> lookupTable;

    // Crosshair actors and pre-allocated geometry for each plane
    std::array<vtkSmartPointer<vtkActor>, 3> crosshairActors;
    std::array<vtkSmartPointer<vtkPoints>, 3> crosshairPoints;
    std::array<vtkSmartPointer<vtkPolyData>, 3> crosshairPolyData;

    // Slice positions in world coordinates
    std::array<double, 3> slicePositions = {0.0, 0.0, 0.0};

    // Crosshair position in world coordinates
    std::array<double, 3> crosshairPosition = {0.0, 0.0, 0.0};

    // Volume bounds [xmin, xmax, ymin, ymax, zmin, zmax]
    std::array<double, 6> bounds = {0.0, 0.0, 0.0, 0.0, 0.0, 0.0};

    // Volume spacing
    std::array<double, 3> spacing = {1.0, 1.0, 1.0};

    // Window/Level
    double windowWidth = 400.0;
    double windowCenter = 40.0;

    // Slab mode settings (global)
    SlabMode slabMode = SlabMode::None;
    double slabThickness = 1.0;

    // Per-plane slab settings (index: 0=Axial, 1=Coronal, 2=Sagittal)
    std::array<SlabMode, 3> planeSlabModes = {SlabMode::None, SlabMode::None, SlabMode::None};
    std::array<double, 3> planeSlabThicknesses = {1.0, 1.0, 1.0};
    std::array<bool, 3> usePlaneSpecificSlab = {false, false, false};

    // Crosshair visibility
    bool crosshairVisible = true;

    // Callbacks
    SlicePositionCallback slicePositionCallback;
    CrosshairCallback crosshairCallback;

    // Segmentation support (using unified coordinate service)
    std::unique_ptr<coordinate::MPRCoordinateTransformer> coordinateTransformer;
    std::unique_ptr<MPRSegmentationRenderer> segmentationRenderer;

    // Off-screen rendering (one context per plane)
    std::array<std::unique_ptr<OffscreenRenderContext>, 3> offscreenContexts;

    Impl() {
        coordinateTransformer = std::make_unique<coordinate::MPRCoordinateTransformer>();
        segmentationRenderer = std::make_unique<MPRSegmentationRenderer>();
        lookupTable = vtkSmartPointer<vtkLookupTable>::New();
        lookupTable->SetTableRange(0, 1);
        lookupTable->SetSaturationRange(0, 0);
        lookupTable->SetHueRange(0, 0);
        lookupTable->SetValueRange(0, 1);
        lookupTable->Build();

        // Initialize components for each plane
        for (int i = 0; i < 3; ++i) {
            renderers[i] = vtkSmartPointer<vtkRenderer>::New();
            renderers[i]->SetBackground(0.0, 0.0, 0.0);

            reslicers[i] = vtkSmartPointer<vtkImageReslice>::New();
            reslicers[i]->SetOutputDimensionality(2);
            reslicers[i]->SetInterpolationModeToLinear();

            colorMappers[i] = vtkSmartPointer<vtkImageMapToColors>::New();
            colorMappers[i]->SetLookupTable(lookupTable);
            colorMappers[i]->SetInputConnection(reslicers[i]->GetOutputPort());

            imageActors[i] = vtkSmartPointer<vtkImageActor>::New();
            imageActors[i]->GetMapper()->SetInputConnection(
                colorMappers[i]->GetOutputPort());

            renderers[i]->AddActor(imageActors[i]);

            // Initialize crosshair actor with pre-allocated polydata
            crosshairActors[i] = createCrosshairActor(i);
            renderers[i]->AddActor(crosshairActors[i]);
        }

        // Setup reslice matrices for each orientation
        setupResliceMatrices();
    }

    void setupResliceMatrices() {
        // Axial (XY plane): Default orientation - viewing from top (superior)
        auto axialMatrix = vtkSmartPointer<vtkMatrix4x4>::New();
        axialMatrix->Identity();
        // Default orientation: X right, Y anterior, Z superior
        reslicers[0]->SetResliceAxes(axialMatrix);

        // Coronal (XZ plane): Viewing from front (anterior)
        auto coronalMatrix = vtkSmartPointer<vtkMatrix4x4>::New();
        coronalMatrix->Identity();
        // Rotate -90 degrees around X axis
        coronalMatrix->SetElement(1, 1, 0);
        coronalMatrix->SetElement(1, 2, 1);
        coronalMatrix->SetElement(2, 1, -1);
        coronalMatrix->SetElement(2, 2, 0);
        reslicers[1]->SetResliceAxes(coronalMatrix);

        // Sagittal (YZ plane): Viewing from right (lateral)
        auto sagittalMatrix = vtkSmartPointer<vtkMatrix4x4>::New();
        sagittalMatrix->Identity();
        // Rotate 90 degrees around Y axis
        sagittalMatrix->SetElement(0, 0, 0);
        sagittalMatrix->SetElement(0, 2, -1);
        sagittalMatrix->SetElement(2, 0, 1);
        sagittalMatrix->SetElement(2, 2, 0);
        reslicers[2]->SetResliceAxes(sagittalMatrix);
    }

    vtkSmartPointer<vtkActor> createCrosshairActor(int planeIndex) {
        auto points = vtkSmartPointer<vtkPoints>::New();
        points->SetNumberOfPoints(4);
        for (vtkIdType p = 0; p < 4; ++p) {
            points->SetPoint(p, 0.0, 0.0, 0.0);
        }

        auto lines = vtkSmartPointer<vtkCellArray>::New();
        vtkIdType hIds[2] = {0, 1};
        vtkIdType vIds[2] = {2, 3};
        lines->InsertNextCell(2, hIds);
        lines->InsertNextCell(2, vIds);

        auto polyData = vtkSmartPointer<vtkPolyData>::New();
        polyData->SetPoints(points);
        polyData->SetLines(lines);

        crosshairPoints[planeIndex] = points;
        crosshairPolyData[planeIndex] = polyData;

        auto actor = vtkSmartPointer<vtkActor>::New();
        auto mapper = vtkSmartPointer<vtkPolyDataMapper>::New();
        mapper->SetInputData(polyData);
        actor->SetMapper(mapper);
        actor->GetProperty()->SetColor(1.0, 1.0, 0.0);  // Yellow crosshair
        actor->GetProperty()->SetLineWidth(1.0);
        return actor;
    }

    void updateSlicePosition(int planeIndex) {
        if (!inputData) {
            return;
        }

        auto matrix = reslicers[planeIndex]->GetResliceAxes();
        double position = slicePositions[planeIndex];

        // Update the translation component based on plane
        switch (planeIndex) {
            case 0:  // Axial - translate along Z
                matrix->SetElement(2, 3, position);
                break;
            case 1:  // Coronal - translate along Y
                matrix->SetElement(1, 3, position);
                break;
            case 2:  // Sagittal - translate along X
                matrix->SetElement(0, 3, position);
                break;
        }

        reslicers[planeIndex]->Modified();
    }

    void updateWindowLevel() {
        double lower = windowCenter - windowWidth / 2.0;
        double upper = windowCenter + windowWidth / 2.0;

        lookupTable->SetTableRange(lower, upper);
        lookupTable->Build();

        for (int i = 0; i < 3; ++i) {
            colorMappers[i]->Modified();
        }
    }

    void updateCrosshair(int planeIndex) {
        if (!inputData || !crosshairVisible) {
            crosshairActors[planeIndex]->SetVisibility(false);
            return;
        }

        crosshairActors[planeIndex]->SetVisibility(true);

        const double cx = crosshairPosition[0];
        const double cy = crosshairPosition[1];
        const double cz = crosshairPosition[2];

        // Get image extent for line length
        int extent[6];
        inputData->GetExtent(extent);
        const double* origin = inputData->GetOrigin();

        const double xMin = origin[0] + extent[0] * spacing[0];
        const double xMax = origin[0] + extent[1] * spacing[0];
        const double yMin = origin[1] + extent[2] * spacing[1];
        const double yMax = origin[1] + extent[3] * spacing[1];
        const double zMin = origin[2] + extent[4] * spacing[2];
        const double zMax = origin[2] + extent[5] * spacing[2];

        auto& pts = crosshairPoints[planeIndex];
        switch (planeIndex) {
            case 0:  // Axial (XY plane) - horizontal=X, vertical=Y
                pts->SetPoint(0, xMin, cy, cz);
                pts->SetPoint(1, xMax, cy, cz);
                pts->SetPoint(2, cx, yMin, cz);
                pts->SetPoint(3, cx, yMax, cz);
                break;
            case 1:  // Coronal (XZ plane) - horizontal=X, vertical=Z
                pts->SetPoint(0, xMin, cy, cz);
                pts->SetPoint(1, xMax, cy, cz);
                pts->SetPoint(2, cx, cy, zMin);
                pts->SetPoint(3, cx, cy, zMax);
                break;
            case 2:  // Sagittal (YZ plane) - horizontal=Y, vertical=Z
                pts->SetPoint(0, cx, yMin, cz);
                pts->SetPoint(1, cx, yMax, cz);
                pts->SetPoint(2, cx, cy, zMin);
                pts->SetPoint(3, cx, cy, zMax);
                break;
        }

        pts->Modified();
        crosshairPolyData[planeIndex]->Modified();
    }

    void setupCamera(int planeIndex) {
        if (!inputData) {
            return;
        }

        auto camera = renderers[planeIndex]->GetActiveCamera();
        camera->ParallelProjectionOn();

        double* center = inputData->GetCenter();
        double* bounds = inputData->GetBounds();

        // Calculate appropriate parallel scale
        double maxDim = 0;

        switch (planeIndex) {
            case 0:  // Axial - looking down Z axis
                camera->SetPosition(center[0], center[1], bounds[5] + 100);
                camera->SetFocalPoint(center[0], center[1], center[2]);
                camera->SetViewUp(0, 1, 0);
                maxDim = std::max(bounds[1] - bounds[0], bounds[3] - bounds[2]);
                break;
            case 1:  // Coronal - looking down Y axis
                camera->SetPosition(center[0], bounds[3] + 100, center[2]);
                camera->SetFocalPoint(center[0], center[1], center[2]);
                camera->SetViewUp(0, 0, 1);
                maxDim = std::max(bounds[1] - bounds[0], bounds[5] - bounds[4]);
                break;
            case 2:  // Sagittal - looking down X axis
                camera->SetPosition(bounds[1] + 100, center[1], center[2]);
                camera->SetFocalPoint(center[0], center[1], center[2]);
                camera->SetViewUp(0, 0, 1);
                maxDim = std::max(bounds[3] - bounds[2], bounds[5] - bounds[4]);
                break;
        }

        camera->SetParallelScale(maxDim / 2.0 * 1.1);
        renderers[planeIndex]->ResetCameraClippingRange();
    }

    void updateSlabMode() {
        for (int i = 0; i < 3; ++i) {
            updateSlabModeForPlane(i);
        }
    }

    void updateSlabModeForPlane(int planeIndex) {
        // Determine which settings to use (plane-specific or global)
        SlabMode mode = usePlaneSpecificSlab[planeIndex] ?
                        planeSlabModes[planeIndex] : slabMode;
        double thickness = usePlaneSpecificSlab[planeIndex] ?
                           planeSlabThicknesses[planeIndex] : slabThickness;

        // Determine the correct spacing for each plane
        // Axial (i=0): slice along Z axis, use spacing[2]
        // Coronal (i=1): slice along Y axis, use spacing[1]
        // Sagittal (i=2): slice along X axis, use spacing[0]
        double planeSpacing = 1.0;
        switch (planeIndex) {
            case 0: planeSpacing = spacing[2]; break;  // Axial - Z spacing
            case 1: planeSpacing = spacing[1]; break;  // Coronal - Y spacing
            case 2: planeSpacing = spacing[0]; break;  // Sagittal - X spacing
        }

        // Calculate number of slices, ensuring at least 1
        int numSlices = std::max(1, static_cast<int>(thickness / planeSpacing));

        switch (mode) {
            case SlabMode::None:
                reslicers[planeIndex]->SetSlabModeToMean();
                reslicers[planeIndex]->SetSlabNumberOfSlices(1);
                break;
            case SlabMode::MIP:
                reslicers[planeIndex]->SetSlabModeToMax();
                reslicers[planeIndex]->SetSlabNumberOfSlices(numSlices);
                break;
            case SlabMode::MinIP:
                reslicers[planeIndex]->SetSlabModeToMin();
                reslicers[planeIndex]->SetSlabNumberOfSlices(numSlices);
                break;
            case SlabMode::Average:
                reslicers[planeIndex]->SetSlabModeToMean();
                reslicers[planeIndex]->SetSlabNumberOfSlices(numSlices);
                break;
        }
        reslicers[planeIndex]->Modified();
    }

    int getEffectiveSliceCountForPlane(int planeIndex) const {
        SlabMode mode = usePlaneSpecificSlab[planeIndex] ?
                        planeSlabModes[planeIndex] : slabMode;
        double thickness = usePlaneSpecificSlab[planeIndex] ?
                           planeSlabThicknesses[planeIndex] : slabThickness;

        if (mode == SlabMode::None) {
            return 1;
        }

        double planeSpacing = 1.0;
        switch (planeIndex) {
            case 0: planeSpacing = spacing[2]; break;
            case 1: planeSpacing = spacing[1]; break;
            case 2: planeSpacing = spacing[0]; break;
        }

        return std::max(1, static_cast<int>(thickness / planeSpacing));
    }
};

// Constructor
MPRRenderer::MPRRenderer() : impl_(std::make_unique<Impl>()) {}

// Destructor
MPRRenderer::~MPRRenderer() = default;

// Move constructor
MPRRenderer::MPRRenderer(MPRRenderer&&) noexcept = default;

// Move assignment
MPRRenderer& MPRRenderer::operator=(MPRRenderer&&) noexcept = default;

void MPRRenderer::setInputData(vtkSmartPointer<vtkImageData> imageData) {
    impl_->inputData = imageData;

    if (imageData) {
        imageData->GetBounds(impl_->bounds.data());
        imageData->GetSpacing(impl_->spacing.data());

        int* dims = imageData->GetDimensions();
        LOG_INFO(std::format("MPR input data: {}x{}x{}, spacing: [{:.2f}, {:.2f}, {:.2f}]",
            dims[0], dims[1], dims[2],
            impl_->spacing[0], impl_->spacing[1], impl_->spacing[2]));

        for (int i = 0; i < 3; ++i) {
            impl_->reslicers[i]->SetInputData(imageData);
        }

        impl_->coordinateTransformer->setImageData(imageData);

        impl_->segmentationRenderer->setRenderers(
            impl_->renderers[0],
            impl_->renderers[1],
            impl_->renderers[2]);

        resetViews();
    }
}

vtkSmartPointer<vtkRenderer> MPRRenderer::getRenderer(MPRPlane plane) const {
    return impl_->renderers[static_cast<int>(plane)];
}

void MPRRenderer::setSlicePosition(MPRPlane plane, double position) {
    int planeIndex = static_cast<int>(plane);

    // Clamp position to valid range
    auto [minPos, maxPos] = getSliceRange(plane);
    position = std::clamp(position, minPos, maxPos);

    impl_->slicePositions[planeIndex] = position;
    impl_->updateSlicePosition(planeIndex);

    // Update crosshair position for synchronization
    // Map plane index to world coordinate axis: Axial→Z(2), Coronal→Y(1), Sagittal→X(0)
    switch (planeIndex) {
        case 0: impl_->crosshairPosition[2] = position; break;  // Axial → Z
        case 1: impl_->crosshairPosition[1] = position; break;  // Coronal → Y
        case 2: impl_->crosshairPosition[0] = position; break;  // Sagittal → X
    }
    for (int i = 0; i < 3; ++i) {
        impl_->updateCrosshair(i);
    }

    // Update segmentation overlay slice
    int sliceIndex = worldPositionToSliceIndex(plane, position);
    impl_->segmentationRenderer->setSliceIndex(plane, sliceIndex);

    // Notify callback
    if (impl_->slicePositionCallback) {
        impl_->slicePositionCallback(plane, position);
    }
}

double MPRRenderer::getSlicePosition(MPRPlane plane) const {
    return impl_->slicePositions[static_cast<int>(plane)];
}

std::pair<double, double> MPRRenderer::getSliceRange(MPRPlane plane) const {
    if (!impl_->inputData) {
        return {0.0, 0.0};
    }

    switch (plane) {
        case MPRPlane::Axial:
            return {impl_->bounds[4], impl_->bounds[5]};  // Z range
        case MPRPlane::Coronal:
            return {impl_->bounds[2], impl_->bounds[3]};  // Y range
        case MPRPlane::Sagittal:
            return {impl_->bounds[0], impl_->bounds[1]};  // X range
    }
    return {0.0, 0.0};
}

void MPRRenderer::scrollSlice(MPRPlane plane, int delta) {
    int planeIndex = static_cast<int>(plane);
    double currentPos = impl_->slicePositions[planeIndex];

    // Map plane to correct spacing axis: Axial→Z, Coronal→Y, Sagittal→X
    double spacing;
    switch (planeIndex) {
        case 0: spacing = impl_->spacing[2]; break;  // Axial → Z spacing
        case 1: spacing = impl_->spacing[1]; break;  // Coronal → Y spacing
        case 2: spacing = impl_->spacing[0]; break;  // Sagittal → X spacing
        default: spacing = impl_->spacing[0]; break;
    }

    double newPos = currentPos + delta * spacing;
    setSlicePosition(plane, newPos);
}

void MPRRenderer::setWindowLevel(double width, double center) {
    impl_->windowWidth = width;
    impl_->windowCenter = center;
    impl_->updateWindowLevel();
}

std::pair<double, double> MPRRenderer::getWindowLevel() const {
    return {impl_->windowWidth, impl_->windowCenter};
}

void MPRRenderer::setCrosshairPosition(double x, double y, double z) {
    impl_->crosshairPosition = {x, y, z};

    // Map world coordinates to slice positions per plane:
    // Axial (index 0) slices along Z axis
    // Coronal (index 1) slices along Y axis
    // Sagittal (index 2) slices along X axis
    impl_->slicePositions[0] = z;  // Axial → Z
    impl_->slicePositions[1] = y;  // Coronal → Y
    impl_->slicePositions[2] = x;  // Sagittal → X

    for (int i = 0; i < 3; ++i) {
        impl_->updateSlicePosition(i);
        impl_->updateCrosshair(i);
    }

    // Notify callback
    if (impl_->crosshairCallback) {
        impl_->crosshairCallback(x, y, z);
    }
}

std::array<double, 3> MPRRenderer::getCrosshairPosition() const {
    return impl_->crosshairPosition;
}

void MPRRenderer::setCrosshairVisible(bool visible) {
    impl_->crosshairVisible = visible;
    for (int i = 0; i < 3; ++i) {
        impl_->crosshairActors[i]->SetVisibility(visible);
    }
}

void MPRRenderer::setSlabMode(SlabMode mode, double thickness) {
    impl_->slabMode = mode;
    impl_->slabThickness = std::clamp(thickness, 1.0, 100.0);
    // Reset plane-specific settings when global mode is set
    for (int i = 0; i < 3; ++i) {
        impl_->usePlaneSpecificSlab[i] = false;
    }
    impl_->updateSlabMode();
}

SlabMode MPRRenderer::getSlabMode() const {
    return impl_->slabMode;
}

double MPRRenderer::getSlabThickness() const {
    return impl_->slabThickness;
}

void MPRRenderer::setPlaneSlabMode(MPRPlane plane, SlabMode mode, double thickness) {
    int index = static_cast<int>(plane);
    impl_->planeSlabModes[index] = mode;
    impl_->planeSlabThicknesses[index] = std::clamp(thickness, 1.0, 100.0);
    impl_->usePlaneSpecificSlab[index] = true;
    impl_->updateSlabModeForPlane(index);
}

SlabMode MPRRenderer::getPlaneSlabMode(MPRPlane plane) const {
    int index = static_cast<int>(plane);
    if (impl_->usePlaneSpecificSlab[index]) {
        return impl_->planeSlabModes[index];
    }
    return impl_->slabMode;
}

double MPRRenderer::getPlaneSlabThickness(MPRPlane plane) const {
    int index = static_cast<int>(plane);
    if (impl_->usePlaneSpecificSlab[index]) {
        return impl_->planeSlabThicknesses[index];
    }
    return impl_->slabThickness;
}

int MPRRenderer::getEffectiveSliceCount(MPRPlane plane) const {
    return impl_->getEffectiveSliceCountForPlane(static_cast<int>(plane));
}

void MPRRenderer::setSlicePositionCallback(SlicePositionCallback callback) {
    impl_->slicePositionCallback = std::move(callback);
}

void MPRRenderer::setCrosshairCallback(CrosshairCallback callback) {
    impl_->crosshairCallback = std::move(callback);
}

void MPRRenderer::update() {
    for (int i = 0; i < 3; ++i) {
        impl_->reslicers[i]->Update();
        impl_->colorMappers[i]->Update();
        impl_->renderers[i]->Modified();
    }
}

void MPRRenderer::resetViews() {
    if (!impl_->inputData) {
        return;
    }

    // Set slice positions to center of volume
    double* center = impl_->inputData->GetCenter();
    // crosshairPosition stores world coordinates (x, y, z)
    impl_->crosshairPosition = {center[0], center[1], center[2]};
    // slicePositions indexed by plane: Axial→Z, Coronal→Y, Sagittal→X
    impl_->slicePositions[0] = center[2];  // Axial → Z center
    impl_->slicePositions[1] = center[1];  // Coronal → Y center
    impl_->slicePositions[2] = center[0];  // Sagittal → X center

    // Update each plane
    for (int i = 0; i < 3; ++i) {
        impl_->updateSlicePosition(i);
        impl_->setupCamera(i);
        impl_->updateCrosshair(i);

        // Update segmentation overlay slices
        auto plane = static_cast<MPRPlane>(i);
        int sliceIndex = worldPositionToSliceIndex(plane, impl_->slicePositions[i]);
        impl_->segmentationRenderer->setSliceIndex(plane, sliceIndex);
    }

    // Apply default window/level
    impl_->updateWindowLevel();
}

// ==================== Segmentation Support Implementation ====================

void MPRRenderer::setLabelMap(LabelMapType::Pointer labelMap) {
    impl_->segmentationRenderer->setLabelMap(labelMap);
}

MPRRenderer::LabelMapType::Pointer MPRRenderer::getLabelMap() const {
    return impl_->segmentationRenderer->getLabelMap();
}

void MPRRenderer::setLabelManager(LabelManager* labelManager) {
    impl_->segmentationRenderer->setLabelManager(labelManager);
}

void MPRRenderer::setSegmentationVisible(bool visible) {
    impl_->segmentationRenderer->setVisible(visible);
}

bool MPRRenderer::isSegmentationVisible() const {
    return impl_->segmentationRenderer->isVisible();
}

void MPRRenderer::setSegmentationOpacity(double opacity) {
    impl_->segmentationRenderer->setOpacity(opacity);
}

double MPRRenderer::getSegmentationOpacity() const {
    return impl_->segmentationRenderer->getOpacity();
}

void MPRRenderer::updateSegmentationOverlay() {
    impl_->segmentationRenderer->update();
}

void MPRRenderer::updateSegmentationOverlay(MPRPlane plane) {
    impl_->segmentationRenderer->updatePlane(plane);
}

coordinate::MPRCoordinateTransformer* MPRRenderer::getCoordinateTransformer() const {
    return impl_->coordinateTransformer.get();
}

MPRSegmentationRenderer* MPRRenderer::getSegmentationRenderer() const {
    return impl_->segmentationRenderer.get();
}

int MPRRenderer::worldPositionToSliceIndex(MPRPlane plane, double worldPosition) const {
    return impl_->coordinateTransformer->getSliceIndex(plane, worldPosition);
}

double MPRRenderer::sliceIndexToWorldPosition(MPRPlane plane, int sliceIndex) const {
    return impl_->coordinateTransformer->getWorldPosition(plane, sliceIndex);
}

// =============================================================================
// Off-Screen Rendering
// =============================================================================

void MPRRenderer::enableOffscreenMode(uint32_t width, uint32_t height) {
    for (int i = 0; i < 3; ++i) {
        impl_->offscreenContexts[i] = std::make_unique<OffscreenRenderContext>();
        impl_->offscreenContexts[i]->initialize(width, height);

        auto* renderWindow = impl_->offscreenContexts[i]->getRenderWindow();
        renderWindow->AddRenderer(impl_->renderers[i]);
    }

    LOG_INFO(std::format("MPR renderer off-screen mode enabled: {}x{}", width, height));
}

bool MPRRenderer::isOffscreenMode() const {
    return impl_->offscreenContexts[0] != nullptr
        && impl_->offscreenContexts[0]->isInitialized();
}

std::vector<uint8_t> MPRRenderer::captureFrame(MPRPlane plane) {
    int idx = static_cast<int>(plane);
    if (idx < 0 || idx >= 3 || !impl_->offscreenContexts[idx]) {
        return {};
    }
    return impl_->offscreenContexts[idx]->captureFrame();
}

bool MPRRenderer::captureFrame(MPRPlane plane, std::vector<uint8_t>& outBuffer) {
    int idx = static_cast<int>(plane);
    if (idx < 0 || idx >= 3 || !impl_->offscreenContexts[idx]) {
        outBuffer.clear();
        return false;
    }
    return impl_->offscreenContexts[idx]->captureFrame(outBuffer);
}

void MPRRenderer::resizeOffscreen(uint32_t width, uint32_t height) {
    for (int i = 0; i < 3; ++i) {
        if (impl_->offscreenContexts[i]) {
            impl_->offscreenContexts[i]->resize(width, height);
        }
    }
}

} // namespace dicom_viewer::services
