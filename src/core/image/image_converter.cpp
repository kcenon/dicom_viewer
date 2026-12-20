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

#include "core/image_converter.hpp"
#include "core/detail/parallel_for.hpp"

#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <memory>

#include <itkImageRegionIterator.h>
#include <itkVTKImageToImageFilter.h>

#include <vtkCallbackCommand.h>
#include <vtkCommand.h>
#include <vtkDataObject.h>
#include <vtkFloatArray.h>
#include <vtkInformation.h>
#include <vtkPointData.h>
#include <vtkShortArray.h>
#include <vtkUnsignedShortArray.h>

namespace dicom_viewer::core {

namespace {

template <typename ImageType, typename VtkArrayType>
vtkSmartPointer<vtkImageData> convertItkToVtkZeroCopy(
    typename ImageType::Pointer itkImage)
{
    if (!itkImage) {
        return nullptr;
    }

    const auto region = itkImage->GetBufferedRegion();
    const auto size = region.GetSize();
    const auto index = region.GetIndex();
    const size_t numPixels = region.GetNumberOfPixels();

    if (size[0] == 0 || size[1] == 0 || size[2] == 0 || numPixels == 0) {
        return nullptr;
    }

    auto* buffer = itkImage->GetBufferPointer();
    const auto* container = itkImage->GetPixelContainer();
    if (!buffer || !container || container->Size() < numPixels) {
        return nullptr;
    }

    auto vtkImage = vtkSmartPointer<vtkImageData>::New();
    vtkImage->SetExtent(
        static_cast<int>(index[0]),
        static_cast<int>(index[0]) + static_cast<int>(size[0]) - 1,
        static_cast<int>(index[1]),
        static_cast<int>(index[1]) + static_cast<int>(size[1]) - 1,
        static_cast<int>(index[2]),
        static_cast<int>(index[2]) + static_cast<int>(size[2]) - 1);

    const auto spacing = itkImage->GetSpacing();
    vtkImage->SetSpacing(spacing[0], spacing[1], spacing[2]);

    const auto origin = itkImage->GetOrigin();
    vtkImage->SetOrigin(origin[0], origin[1], origin[2]);

    const auto& direction = itkImage->GetDirection();
    const double dirMatrix[9] = {
        direction(0, 0), direction(0, 1), direction(0, 2),
        direction(1, 0), direction(1, 1), direction(1, 2),
        direction(2, 0), direction(2, 1), direction(2, 2)
    };
    vtkImage->SetDirectionMatrix(dirMatrix);

    auto scalars = vtkSmartPointer<VtkArrayType>::New();
    scalars->SetName("ImageScalars");
    scalars->SetNumberOfComponents(1);
    // save=1: ITK PixelContainer retains ownership; VTK must not free buffer
    scalars->SetArray(buffer, static_cast<vtkIdType>(numPixels), 1);

    struct ImageLifetimeHolder {
        typename ImageType::Pointer image;
    };
    auto* holder = new ImageLifetimeHolder{itkImage};

    auto deleteObserver = vtkSmartPointer<vtkCallbackCommand>::New();
    deleteObserver->SetClientData(holder);
    deleteObserver->SetCallback(
        [](vtkObject* /*caller*/, unsigned long eventId,
           void* clientData, void* /*callData*/) {
            if (eventId == vtkCommand::DeleteEvent && clientData) {
                static_cast<ImageLifetimeHolder*>(clientData)->image = nullptr;
            }
        });
    deleteObserver->SetClientDataDeleteCallback([](void* clientData) {
        delete static_cast<ImageLifetimeHolder*>(clientData);
    });
    scalars->AddObserver(vtkCommand::DeleteEvent, deleteObserver);

    vtkDataObject::SetPointDataActiveScalarInfo(
        vtkImage->GetInformation(), scalars->GetDataType(), 1);
    vtkImage->GetPointData()->SetScalars(scalars);

    return vtkImage;
}

}  // namespace

vtkSmartPointer<vtkImageData>
ImageConverter::itkToVtk(CTImageType::Pointer itkImage)
{
    return convertItkToVtkZeroCopy<CTImageType, vtkShortArray>(itkImage);
}

vtkSmartPointer<vtkImageData>
ImageConverter::itkToVtk(MRImageType::Pointer itkImage)
{
    return convertItkToVtkZeroCopy<MRImageType, vtkUnsignedShortArray>(itkImage);
}

vtkSmartPointer<vtkImageData>
ImageConverter::itkToVtk(FloatImageType::Pointer itkImage)
{
    return convertItkToVtkZeroCopy<FloatImageType, vtkFloatArray>(itkImage);
}

ImageConverter::CTImageType::Pointer
ImageConverter::vtkToItkCT(vtkSmartPointer<vtkImageData> vtkImage)
{
    if (!vtkImage) {
        return nullptr;
    }

    using ConnectorType = itk::VTKImageToImageFilter<CTImageType>;
    auto connector = ConnectorType::New();
    connector->SetInput(vtkImage);
    connector->Update();

    auto output = CTImageType::New();
    output->Graft(connector->GetOutput());
    return output;
}

ImageConverter::FloatImageType::Pointer
ImageConverter::vtkToItkFloat(vtkSmartPointer<vtkImageData> vtkImage)
{
    if (!vtkImage) {
        return nullptr;
    }

    using ConnectorType = itk::VTKImageToImageFilter<FloatImageType>;
    auto connector = ConnectorType::New();
    connector->SetInput(vtkImage);
    connector->Update();

    auto output = FloatImageType::New();
    output->Graft(connector->GetOutput());
    return output;
}

void ImageConverter::applyHUConversion(
    CTImageType::Pointer image,
    double slope,
    double intercept)
{
    if (!image) {
        return;
    }

    if (slope == 1.0 && intercept == 0.0) {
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
            const double value = static_cast<double>(it.Get()) * slope + intercept;
            it.Set(static_cast<short>(std::clamp(value, -32768.0, 32767.0)));
        }
        image->Modified();
        return;
    }

    if (numPixels < 4096) {
        for (size_t i = 0; i < numPixels; ++i) {
            const double value = static_cast<double>(buffer[i]) * slope + intercept;
            buffer[i] = static_cast<short>(std::clamp(value, -32768.0, 32767.0));
        }
        image->Modified();
        return;
    }

    auto lut = std::make_unique<short[]>(65536);
    for (int v = -32768; v <= 32767; ++v) {
        const double value = static_cast<double>(v) * slope + intercept;
        lut[static_cast<size_t>(v + 32768)] =
            static_cast<short>(std::clamp(value, -32768.0, 32767.0));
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

} // namespace dicom_viewer::core
