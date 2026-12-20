// BSD 3-Clause License
//
// Copyright (c) 2021-2025, kcenon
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

/**
 * @file parallel_for.hpp
 * @brief Lightweight thread-bounded parallel range execution utility
 * @details Executes range-based compute kernels across hardware threads using
 *          standard C++ threads without relying on std::execution parallel
 *          algorithms.
 */

#pragma once

#include <algorithm>
#include <cstddef>
#include <thread>
#include <vector>

namespace dicom_viewer::core::detail {

/**
 * @brief Execute a callable over contiguous index chunks in parallel
 * @tparam Func Callable invoked as fn(size_t begin, size_t end)
 * @param totalItems Total number of items in [0, totalItems)
 * @param minParallelItems Minimum total items required to spawn worker threads
 * @param fn Range callback receiving half-open bounds [begin, end)
 */
template <typename Func>
inline void parallelForChunks(
    size_t totalItems,
    size_t minParallelItems,
    Func&& fn)
{
    if (totalItems == 0) {
        return;
    }

    const unsigned int hw = std::thread::hardware_concurrency();
    const size_t maxWorkers = (hw > 1) ? static_cast<size_t>(hw) : size_t{1};
    const size_t effectiveMin = std::max<size_t>(minParallelItems, 1);

    if (maxWorkers <= 1 || totalItems < effectiveMin) {
        fn(size_t{0}, totalItems);
        return;
    }

    const size_t numWorkers = std::min<size_t>(
        maxWorkers, (totalItems + effectiveMin - 1) / effectiveMin);
    if (numWorkers <= 1) {
        fn(size_t{0}, totalItems);
        return;
    }

    const size_t chunkSize = (totalItems + numWorkers - 1) / numWorkers;

    struct ThreadJoiner {
        std::vector<std::thread> threads;
        ~ThreadJoiner() {
            for (auto& t : threads) {
                if (t.joinable()) {
                    t.join();
                }
            }
        }
    } joiner;

    joiner.threads.reserve(numWorkers - 1);

    for (size_t w = 1; w < numWorkers; ++w) {
        const size_t begin = w * chunkSize;
        if (begin >= totalItems) {
            break;
        }
        const size_t end = std::min(begin + chunkSize, totalItems);
        joiner.threads.emplace_back([&fn, begin, end]() {
            fn(begin, end);
        });
    }

    const size_t firstEnd = std::min(chunkSize, totalItems);
    fn(size_t{0}, firstEnd);
}

}  // namespace dicom_viewer::core::detail
