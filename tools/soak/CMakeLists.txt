cmake_minimum_required(VERSION 3.20)
project(dicom_viewer_headless_soak LANGUAGES C CXX)

set(CMAKE_CXX_STANDARD 23)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

set(REPO_ROOT "${CMAKE_CURRENT_SOURCE_DIR}/../..")

find_package(ZLIB REQUIRED)
find_package(nlohmann_json REQUIRED)
find_package(ITK REQUIRED COMPONENTS ITKCommon)
include(${ITK_USE_FILE})

add_executable(headless_serializer_soak
    headless_serializer_soak.cpp
    ${REPO_ROOT}/src/core/data_serializer.cpp
    ${REPO_ROOT}/src/core/zip_archive.cpp
)
target_include_directories(headless_serializer_soak PRIVATE ${REPO_ROOT}/include)
target_compile_features(headless_serializer_soak PRIVATE cxx_std_23)
target_compile_options(headless_serializer_soak PRIVATE -std=c++23)
target_link_libraries(headless_serializer_soak PRIVATE
    ${ITK_LIBRARIES}
    nlohmann_json::nlohmann_json
    ZLIB::ZLIB
)
