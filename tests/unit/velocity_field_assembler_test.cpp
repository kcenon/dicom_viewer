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

#include <gtest/gtest.h>

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <filesystem>
#include <stdexcept>
#include <string>
#include <vector>

#include <gdcmDataElement.h>
#include <gdcmDataSet.h>
#include <gdcmFile.h>
#include <gdcmFileMetaInformation.h>
#include <gdcmTag.h>
#include <gdcmTransferSyntax.h>
#include <gdcmUIDGenerator.h>
#include <gdcmVR.h>
#include <gdcmWriter.h>
#include <itkImage.h>
#include <itkImageRegionIterator.h>
#include <itkVectorImage.h>

#include "services/flow/flow_dicom_types.hpp"
#include "services/flow/velocity_field_assembler.hpp"

using namespace dicom_viewer::services;

// =============================================================================
// VelocityPhase default tests
// =============================================================================

TEST(VelocityPhaseTest, Defaults) {
    VelocityPhase phase;
    EXPECT_EQ(phase.phaseIndex, 0);
    EXPECT_DOUBLE_EQ(phase.triggerTime, 0.0);
    EXPECT_EQ(phase.velocityField, nullptr);
    EXPECT_EQ(phase.magnitudeImage, nullptr);
}

// =============================================================================
// VelocityFieldAssembler construction tests
// =============================================================================

TEST(VelocityFieldAssemblerTest, DefaultConstruction) {
    VelocityFieldAssembler assembler;
    // Should not throw
}

TEST(VelocityFieldAssemblerTest, MoveConstruction) {
    VelocityFieldAssembler assembler;
    VelocityFieldAssembler moved(std::move(assembler));
    // Should not throw
}

TEST(VelocityFieldAssemblerTest, MoveAssignment) {
    VelocityFieldAssembler assembler;
    VelocityFieldAssembler other;
    other = std::move(assembler);
    // Should not throw
}

TEST(VelocityFieldAssemblerTest, ProgressCallback) {
    VelocityFieldAssembler assembler;
    double lastProgress = -1.0;
    assembler.setProgressCallback([&](double p) { lastProgress = p; });
    EXPECT_DOUBLE_EQ(lastProgress, -1.0);
}

// =============================================================================
// VENC Scaling tests (static method, no I/O needed)
// =============================================================================

TEST(VENCScalingTest, SignedZeroIsZeroVelocity) {
    // pixel=0 with signed → velocity=0
    float v = VelocityFieldAssembler::applyVENCScaling(0.0f, 150.0, 2048, true);
    EXPECT_FLOAT_EQ(v, 0.0f);
}

TEST(VENCScalingTest, SignedMaxIsVENC) {
    // pixel=max → velocity=VENC
    float v = VelocityFieldAssembler::applyVENCScaling(2048.0f, 150.0, 2048, true);
    EXPECT_FLOAT_EQ(v, 150.0f);
}

TEST(VENCScalingTest, SignedNegMaxIsNegVENC) {
    // pixel=-max → velocity=-VENC
    float v = VelocityFieldAssembler::applyVENCScaling(-2048.0f, 150.0, 2048, true);
    EXPECT_FLOAT_EQ(v, -150.0f);
}

TEST(VENCScalingTest, SignedHalfIsHalfVENC) {
    // pixel=max/2 → velocity=VENC/2
    float v = VelocityFieldAssembler::applyVENCScaling(1024.0f, 200.0, 2048, true);
    EXPECT_FLOAT_EQ(v, 100.0f);
}

TEST(VENCScalingTest, UnsignedMidpointIsZeroVelocity) {
    // pixel=midpoint → velocity=0
    float v = VelocityFieldAssembler::applyVENCScaling(2048.0f, 150.0, 4096, false);
    EXPECT_FLOAT_EQ(v, 0.0f);
}

TEST(VENCScalingTest, UnsignedMaxIsVENC) {
    // pixel=max → velocity=VENC
    float v = VelocityFieldAssembler::applyVENCScaling(4096.0f, 150.0, 4096, false);
    EXPECT_FLOAT_EQ(v, 150.0f);
}

TEST(VENCScalingTest, UnsignedZeroIsNegVENC) {
    // pixel=0 → velocity=-VENC
    float v = VelocityFieldAssembler::applyVENCScaling(0.0f, 150.0, 4096, false);
    EXPECT_FLOAT_EQ(v, -150.0f);
}

TEST(VENCScalingTest, UnsignedQuarterIsNegHalfVENC) {
    // pixel=max/4 → velocity=-VENC/2
    float v = VelocityFieldAssembler::applyVENCScaling(1024.0f, 200.0, 4096, false);
    EXPECT_FLOAT_EQ(v, -100.0f);
}

TEST(VENCScalingTest, ZeroMaxPixelReturnsZero) {
    float v = VelocityFieldAssembler::applyVENCScaling(100.0f, 150.0, 0, true);
    EXPECT_FLOAT_EQ(v, 0.0f);
}

TEST(VENCScalingTest, ZeroVENCReturnsZero) {
    float v = VelocityFieldAssembler::applyVENCScaling(2048.0f, 0.0, 4096, true);
    EXPECT_FLOAT_EQ(v, 0.0f);
}

TEST(VENCScalingTest, TypicalSiemens12Bit) {
    // 12-bit signed: max = 2047, VENC = 150 cm/s
    // pixel = 1024 → velocity = (1024/2047) × 150 ≈ 75.037
    float v = VelocityFieldAssembler::applyVENCScaling(1024.0f, 150.0, 2047, true);
    EXPECT_NEAR(v, 75.037f, 0.1f);
}

TEST(VENCScalingTest, TypicalPhilips12BitUnsigned) {
    // 12-bit unsigned: max = 4095, VENC = 100 cm/s
    // pixel = 3072 → velocity = ((3072-2047.5)/2047.5) × 100 ≈ 50.012
    float v = VelocityFieldAssembler::applyVENCScaling(3072.0f, 100.0, 4095, false);
    EXPECT_NEAR(v, 50.012f, 0.1f);
}

// =============================================================================
// assembleAllPhases error handling tests
// =============================================================================

TEST(VelocityFieldAssemblerTest, AssembleAllPhasesEmptyFrameMatrix) {
    VelocityFieldAssembler assembler;
    FlowSeriesInfo info;
    // frameMatrix is empty
    auto result = assembler.assembleAllPhases(info);
    ASSERT_FALSE(result.has_value());
    EXPECT_EQ(result.error().code, FlowError::Code::InvalidInput);
}

// =============================================================================
// assemblePhase error handling tests
// =============================================================================

TEST(VelocityFieldAssemblerTest, AssemblePhaseNegativeIndex) {
    VelocityFieldAssembler assembler;
    FlowSeriesInfo info;
    info.frameMatrix.resize(1);
    auto result = assembler.assemblePhase(info, -1);
    ASSERT_FALSE(result.has_value());
    EXPECT_EQ(result.error().code, FlowError::Code::InvalidInput);
}

TEST(VelocityFieldAssemblerTest, AssemblePhaseOutOfRange) {
    VelocityFieldAssembler assembler;
    FlowSeriesInfo info;
    info.frameMatrix.resize(3);
    auto result = assembler.assemblePhase(info, 5);
    ASSERT_FALSE(result.has_value());
    EXPECT_EQ(result.error().code, FlowError::Code::InvalidInput);
}

TEST(VelocityFieldAssemblerTest, AssemblePhaseMissingComponents) {
    VelocityFieldAssembler assembler;
    FlowSeriesInfo info;
    info.frameMatrix.resize(1);
    // Only add Vx, missing Vy and Vz
    info.frameMatrix[0][VelocityComponent::Vx] = {"/fake/vx.dcm"};
    auto result = assembler.assemblePhase(info, 0);
    ASSERT_FALSE(result.has_value());
    EXPECT_EQ(result.error().code, FlowError::Code::InconsistentData);
}

TEST(VelocityFieldAssemblerTest, AssemblePhaseMissingVz) {
    VelocityFieldAssembler assembler;
    FlowSeriesInfo info;
    info.frameMatrix.resize(1);
    info.frameMatrix[0][VelocityComponent::Vx] = {"/fake/vx.dcm"};
    info.frameMatrix[0][VelocityComponent::Vy] = {"/fake/vy.dcm"};
    // Vz missing
    auto result = assembler.assemblePhase(info, 0);
    ASSERT_FALSE(result.has_value());
    EXPECT_EQ(result.error().code, FlowError::Code::InconsistentData);
}

TEST(VelocityFieldAssemblerTest, AssemblePhaseNonexistentFiles) {
    VelocityFieldAssembler assembler;
    FlowSeriesInfo info;
    info.frameMatrix.resize(1);
    info.frameMatrix[0][VelocityComponent::Vx] = {"/nonexistent/vx.dcm"};
    info.frameMatrix[0][VelocityComponent::Vy] = {"/nonexistent/vy.dcm"};
    info.frameMatrix[0][VelocityComponent::Vz] = {"/nonexistent/vz.dcm"};
    info.venc = {150.0, 150.0, 150.0};
    auto result = assembler.assemblePhase(info, 0);
    ASSERT_FALSE(result.has_value());
    // Should fail at ITK file reading
    EXPECT_EQ(result.error().code, FlowError::Code::ParseFailed);
}

// =============================================================================
// Scanner bit depth variation tests (Issue #202)
// =============================================================================

TEST(VENCScalingTest, Signed10BitRange) {
    // 10-bit signed: max pixel = 511, VENC = 150 cm/s
    // pixel=511 → velocity = VENC
    float v = VelocityFieldAssembler::applyVENCScaling(511.0f, 150.0, 511, true);
    EXPECT_FLOAT_EQ(v, 150.0f);

    // pixel=-511 → velocity = -VENC
    v = VelocityFieldAssembler::applyVENCScaling(-511.0f, 150.0, 511, true);
    EXPECT_FLOAT_EQ(v, -150.0f);
}

TEST(VENCScalingTest, Signed14BitRange) {
    // 14-bit signed: max pixel = 8191, VENC = 200 cm/s
    float v = VelocityFieldAssembler::applyVENCScaling(8191.0f, 200.0, 8191, true);
    EXPECT_FLOAT_EQ(v, 200.0f);

    // Half value
    v = VelocityFieldAssembler::applyVENCScaling(4096.0f, 200.0, 8191, true);
    EXPECT_NEAR(v, 100.0f, 0.1f);
}

TEST(VENCScalingTest, Signed16BitRange) {
    // 16-bit signed: max pixel = 32767, VENC = 300 cm/s
    float v = VelocityFieldAssembler::applyVENCScaling(32767.0f, 300.0, 32767, true);
    EXPECT_FLOAT_EQ(v, 300.0f);

    v = VelocityFieldAssembler::applyVENCScaling(-16384.0f, 300.0, 32767, true);
    EXPECT_NEAR(v, -150.0f, 0.1f);
}

TEST(VENCScalingTest, AsymmetricVENCPerComponent) {
    // Asymmetric VENC: Vx=150, Vy=200, Vz=100 cm/s
    // Max pixel for same max pixel value, different VENC per axis
    int maxPixel = 2047;
    float pixelVal = 1024.0f;

    // Vx: VENC=150 → (1024/2047)*150 ≈ 75.037
    float vx = VelocityFieldAssembler::applyVENCScaling(pixelVal, 150.0, maxPixel, true);
    EXPECT_NEAR(vx, 75.037f, 0.1f);

    // Vy: VENC=200 → (1024/2047)*200 ≈ 100.049
    float vy = VelocityFieldAssembler::applyVENCScaling(pixelVal, 200.0, maxPixel, true);
    EXPECT_NEAR(vy, 100.049f, 0.1f);

    // Vz: VENC=100 → (1024/2047)*100 ≈ 50.024
    float vz = VelocityFieldAssembler::applyVENCScaling(pixelVal, 100.0, maxPixel, true);
    EXPECT_NEAR(vz, 50.024f, 0.1f);
}

TEST(VENCScalingTest, Unsigned10BitRange) {
    // 10-bit unsigned: max pixel = 1023, VENC = 150 cm/s
    // midpoint (511.5) → 0 velocity
    float v = VelocityFieldAssembler::applyVENCScaling(512.0f, 150.0, 1023, false);
    EXPECT_NEAR(v, 0.0f, 0.5f);

    // max → +VENC
    v = VelocityFieldAssembler::applyVENCScaling(1023.0f, 150.0, 1023, false);
    EXPECT_FLOAT_EQ(v, 150.0f);
}

// =============================================================================
// Parallel phase assembly and VENC scaling parity tests (#588)
// =============================================================================
namespace {

void insertStrTag(gdcm::DataSet& ds, const gdcm::Tag& tag, const std::string& val) {
    gdcm::DataElement de(tag);
    de.SetByteValue(val.c_str(), static_cast<uint32_t>(val.size()));
    ds.Insert(de);
}

void insertUsTag(gdcm::DataSet& ds, const gdcm::Tag& tag, uint16_t val) {
    gdcm::DataElement de(tag);
    de.SetByteValue(reinterpret_cast<const char*>(&val), sizeof(uint16_t));
    de.SetVR(gdcm::VR::US);
    ds.Insert(de);
}

std::vector<std::string> writeSyntheticFlowVolumeSlices(
    const std::filesystem::path& dir,
    const std::string& prefix,
    int dimXY,
    int numSlices,
    short fillValue,
    short extremeValue)
{
    std::vector<std::string> paths;
    paths.reserve(static_cast<size_t>(numSlices));

    gdcm::UIDGenerator uidGen;
    const std::string studyUid = uidGen.Generate();
    const std::string seriesUid = uidGen.Generate();
    const std::string mrSopClass = "1.2.840.10008.5.1.4.1.1.4";

    for (int z = 0; z < numSlices; ++z) {
        auto filePath = (dir / (prefix + "_z" + std::to_string(z) + ".dcm")).string();

        gdcm::Writer writer;
        writer.SetFileName(filePath.c_str());
        auto& file = writer.GetFile();
        auto& ds = file.GetDataSet();

        const std::string sopInstUid = uidGen.Generate();
        insertStrTag(ds, gdcm::Tag{0x0008, 0x0016}, mrSopClass);
        insertStrTag(ds, gdcm::Tag{0x0008, 0x0018}, sopInstUid);
        insertStrTag(ds, gdcm::Tag{0x0008, 0x0060}, "MR");
        insertStrTag(ds, gdcm::Tag{0x0020, 0x000d}, studyUid);
        insertStrTag(ds, gdcm::Tag{0x0020, 0x000e}, seriesUid);
        insertStrTag(ds, gdcm::Tag{0x0020, 0x0011}, "1");
        insertStrTag(ds, gdcm::Tag{0x0020, 0x0013}, std::to_string(z + 1));
        insertStrTag(ds, gdcm::Tag{0x0020, 0x0032}, "0.0\\0.0\\" + std::to_string(z * 2.0));
        insertStrTag(ds, gdcm::Tag{0x0020, 0x0037}, "1.0\\0.0\\0.0\\0.0\\1.0\\0.0");

        insertUsTag(ds, gdcm::Tag{0x0028, 0x0002}, 1);
        insertStrTag(ds, gdcm::Tag{0x0028, 0x0004}, "MONOCHROME2");
        insertUsTag(ds, gdcm::Tag{0x0028, 0x0010}, static_cast<uint16_t>(dimXY));
        insertUsTag(ds, gdcm::Tag{0x0028, 0x0011}, static_cast<uint16_t>(dimXY));
        insertStrTag(ds, gdcm::Tag{0x0028, 0x0030}, "1.0\\1.0");
        insertUsTag(ds, gdcm::Tag{0x0028, 0x0100}, 16);
        insertUsTag(ds, gdcm::Tag{0x0028, 0x0101}, 16);
        insertUsTag(ds, gdcm::Tag{0x0028, 0x0102}, 15);
        insertUsTag(ds, gdcm::Tag{0x0028, 0x0103}, 1);
        insertStrTag(ds, gdcm::Tag{0x0028, 0x1052}, "0");
        insertStrTag(ds, gdcm::Tag{0x0028, 0x1053}, "1");

        std::vector<short> pixels(static_cast<size_t>(dimXY) * static_cast<size_t>(dimXY), fillValue);
        if (z == 0 && !pixels.empty()) {
            pixels[0] = extremeValue;
        }
        gdcm::DataElement pxDe(gdcm::Tag{0x7FE0, 0x0010});
        pxDe.SetByteValue(
            reinterpret_cast<const char*>(pixels.data()),
            static_cast<uint32_t>(pixels.size() * sizeof(short)));
        pxDe.SetVR(gdcm::VR::OW);
        ds.Insert(pxDe);

        auto& fmi = file.GetHeader();
        fmi.Clear();
        fmi.SetDataSetTransferSyntax(gdcm::TransferSyntax::ExplicitVRLittleEndian);
        gdcm::DataElement msSop(gdcm::Tag{0x0002, 0x0002});
        msSop.SetByteValue(mrSopClass.c_str(), static_cast<uint32_t>(mrSopClass.size()));
        msSop.SetVR(gdcm::VR::UI);
        fmi.Insert(msSop);
        gdcm::DataElement msInst(gdcm::Tag{0x0002, 0x0003});
        msInst.SetByteValue(sopInstUid.c_str(), static_cast<uint32_t>(sopInstUid.size()));
        msInst.SetVR(gdcm::VR::UI);
        fmi.Insert(msInst);

        if (!writer.Write()) {
            throw std::runtime_error("Failed to write synthetic DICOM slice: " + filePath);
        }
        paths.push_back(filePath);
    }

    return paths;
}

}  // namespace

TEST(VelocityFieldAssemblerParallelTest, AssembleAllPhasesParityAndMonotonicProgress) {
    auto tempDir = std::filesystem::temp_directory_path() / "vfa_parallel_test";
    std::filesystem::remove_all(tempDir);
    std::filesystem::create_directories(tempDir);

    struct Cleanup {
        std::filesystem::path dir;
        ~Cleanup() { std::filesystem::remove_all(dir); }
    } cleanup{tempDir};

    constexpr int kPhases = 4;
    constexpr int kDimXY = 16;
    constexpr int kSlices = 2;

    FlowSeriesInfo info;
    info.phaseCount = kPhases;
    info.temporalResolution = 40.0;
    info.venc = {150.0, 120.0, 100.0};
    info.isSignedPhase = true;
    info.frameMatrix.resize(kPhases);

    for (int p = 0; p < kPhases; ++p) {
        const std::string pTag = "p" + std::to_string(p);
        info.frameMatrix[p][VelocityComponent::Vx] = writeSyntheticFlowVolumeSlices(
            tempDir, pTag + "_vx", kDimXY, kSlices, static_cast<short>(100 * (p + 1)), 2000);
        info.frameMatrix[p][VelocityComponent::Vy] = writeSyntheticFlowVolumeSlices(
            tempDir, pTag + "_vy", kDimXY, kSlices, static_cast<short>(-50 * (p + 1)), -1000);
        info.frameMatrix[p][VelocityComponent::Vz] = writeSyntheticFlowVolumeSlices(
            tempDir, pTag + "_vz", kDimXY, kSlices, static_cast<short>(25 * (p + 1)), 500);
        info.frameMatrix[p][VelocityComponent::Magnitude] = writeSyntheticFlowVolumeSlices(
            tempDir, pTag + "_mag", kDimXY, kSlices, static_cast<short>(300 + p), 500);
    }

    VelocityFieldAssembler assembler;
    std::vector<double> progressValues;
    assembler.setProgressCallback([&](double p) {
        progressValues.push_back(p);
    });

    auto allRes = assembler.assembleAllPhases(info);
    ASSERT_TRUE(allRes.has_value()) << allRes.error().toString();
    const auto& phases = allRes.value();
    ASSERT_EQ(phases.size(), static_cast<size_t>(kPhases));

    ASSERT_GE(progressValues.size(), 2u);
    EXPECT_DOUBLE_EQ(progressValues.front(), 0.0);
    EXPECT_DOUBLE_EQ(progressValues.back(), 1.0);
    for (size_t i = 1; i < progressValues.size(); ++i) {
        EXPECT_GE(progressValues[i], progressValues[i - 1]);
    }

    for (int p = 0; p < kPhases; ++p) {
        EXPECT_EQ(phases[p].phaseIndex, p);
        ASSERT_NE(phases[p].velocityField, nullptr);
        ASSERT_NE(phases[p].magnitudeImage, nullptr);

        auto singleRes = assembler.assemblePhase(info, p);
        ASSERT_TRUE(singleRes.has_value()) << singleRes.error().toString();

        VectorImage3D::IndexType sampleIdx = {{4, 4, 1}};
        const auto vecAll = phases[p].velocityField->GetPixel(sampleIdx);
        const auto vecSingle = singleRes.value().velocityField->GetPixel(sampleIdx);
        EXPECT_FLOAT_EQ(vecAll[0], vecSingle[0]);
        EXPECT_FLOAT_EQ(vecAll[1], vecSingle[1]);
        EXPECT_FLOAT_EQ(vecAll[2], vecSingle[2]);
    }
}
