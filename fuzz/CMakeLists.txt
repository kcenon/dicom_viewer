cmake_minimum_required(VERSION 3.20)
project(dicom_viewer_fuzzers LANGUAGES C CXX)

set(CMAKE_CXX_STANDARD 23)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

set(REPO_ROOT "${CMAKE_CURRENT_SOURCE_DIR}/..")
set(COMMON_SYSTEM_INCLUDE_DIR "${REPO_ROOT}/common_system/include" CACHE PATH "Path to common_system/include")

find_package(ZLIB REQUIRED)
find_package(nlohmann_json REQUIRED)
find_package(ITK REQUIRED COMPONENTS ITKCommon)
include(${ITK_USE_FILE})
find_package(GDCM REQUIRED)
include(${GDCM_USE_FILE})

set(FUZZ_FLAGS -std=c++23 -fsanitize=fuzzer,address,undefined -fno-sanitize-recover=undefined -g -O1)

# 1. ZIP archive parser fuzzer (zero ITK/VTK/Qt deps)
add_executable(fuzz_zip_archive
    fuzz_zip_archive.cpp
    ${REPO_ROOT}/src/core/zip_archive.cpp
)
target_include_directories(fuzz_zip_archive PRIVATE ${REPO_ROOT}/include)
target_link_libraries(fuzz_zip_archive PRIVATE ZLIB::ZLIB)
target_compile_features(fuzz_zip_archive PRIVATE cxx_std_23)
target_compile_options(fuzz_zip_archive PRIVATE ${FUZZ_FLAGS})
target_link_options(fuzz_zip_archive PRIVATE ${FUZZ_FLAGS})

# 2. NRRD data serializer fuzzer (ITKCommon + nlohmann_json + zlib)
add_executable(fuzz_nrrd_serializer
    fuzz_nrrd_serializer.cpp
    ${REPO_ROOT}/src/core/data_serializer.cpp
    ${REPO_ROOT}/src/core/zip_archive.cpp
)
target_include_directories(fuzz_nrrd_serializer PRIVATE ${REPO_ROOT}/include)
target_link_libraries(fuzz_nrrd_serializer PRIVATE
    ${ITK_LIBRARIES}
    nlohmann_json::nlohmann_json
    ZLIB::ZLIB
)
target_compile_features(fuzz_nrrd_serializer PRIVATE cxx_std_23)
target_compile_options(fuzz_nrrd_serializer PRIVATE ${FUZZ_FLAGS})
target_link_options(fuzz_nrrd_serializer PRIVATE ${FUZZ_FLAGS})

# 3. Enhanced DICOM parser fuzzer (GDCM + ITKCommon + common_system headers)
add_executable(fuzz_enhanced_dicom_parser
    fuzz_enhanced_dicom_parser.cpp
    ${REPO_ROOT}/src/services/enhanced_dicom/enhanced_dicom_parser.cpp
    ${REPO_ROOT}/src/services/enhanced_dicom/functional_group_parser.cpp
    ${REPO_ROOT}/src/services/enhanced_dicom/dimension_index_sorter.cpp
    ${REPO_ROOT}/src/services/enhanced_dicom/frame_extractor.cpp
)
target_include_directories(fuzz_enhanced_dicom_parser PRIVATE
    ${REPO_ROOT}/include
    ${COMMON_SYSTEM_INCLUDE_DIR}
)
target_link_libraries(fuzz_enhanced_dicom_parser PRIVATE
    ${ITK_LIBRARIES}
    gdcmMSFF
    gdcmDSED
    gdcmCommon
)
target_compile_features(fuzz_enhanced_dicom_parser PRIVATE cxx_std_23)
target_compile_options(fuzz_enhanced_dicom_parser PRIVATE ${FUZZ_FLAGS})
target_link_options(fuzz_enhanced_dicom_parser PRIVATE ${FUZZ_FLAGS})
