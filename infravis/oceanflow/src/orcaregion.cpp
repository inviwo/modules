/*********************************************************************************
 *
 * Inviwo - Interactive Visualization Workshop
 *
 * Copyright (c) 2026 Inviwo Foundation
 * All rights reserved.
 *
 * Redistribution and use in source and binary forms, with or without
 * modification, are permitted provided that the following conditions are met:
 *
 * 1. Redistributions of source code must retain the above copyright notice, this
 * list of conditions and the following disclaimer.
 * 2. Redistributions in binary form must reproduce the above copyright notice,
 * this list of conditions and the following disclaimer in the documentation
 * and/or other materials provided with the distribution.
 *
 * THIS SOFTWARE IS PROVIDED BY THE COPYRIGHT HOLDERS AND CONTRIBUTORS "AS IS" AND
 * ANY EXPRESS OR IMPLIED WARRANTIES, INCLUDING, BUT NOT LIMITED TO, THE IMPLIED
 * WARRANTIES OF MERCHANTABILITY AND FITNESS FOR A PARTICULAR PURPOSE ARE
 * DISCLAIMED. IN NO EVENT SHALL THE COPYRIGHT OWNER OR CONTRIBUTORS BE LIABLE FOR
 * ANY DIRECT, INDIRECT, INCIDENTAL, SPECIAL, EXEMPLARY, OR CONSEQUENTIAL DAMAGES
 * (INCLUDING, BUT NOT LIMITED TO, PROCUREMENT OF SUBSTITUTE GOODS OR SERVICES;
 * LOSS OF USE, DATA, OR PROFITS; OR BUSINESS INTERRUPTION) HOWEVER CAUSED AND
 * ON ANY THEORY OF LIABILITY, WHETHER IN CONTRACT, STRICT LIABILITY, OR TORT
 * (INCLUDING NEGLIGENCE OR OTHERWISE) ARISING IN ANY WAY OUT OF THE USE OF THIS
 * SOFTWARE, EVEN IF ADVISED OF THE POSSIBILITY OF SUCH DAMAGE.
 *
 *********************************************************************************/

#include <inviwo/oceanflow/orcaregion.h>
#include <inviwo/oceanflow/orcainverse.h>

#include <algorithm>
#include <cmath>
#include <limits>
#include <vector>

namespace inviwo::orca {

namespace {

// Pad [lo, hi] (continuous indices) by margin cells and clamp to [0, size - 1]
IndexRange toRange(float lo, float hi, std::size_t margin, std::size_t size) {
    const auto maxIndex = static_cast<float>(size - 1);
    const float first = std::clamp(std::floor(lo) - static_cast<float>(margin), 0.0f, maxIndex);
    const float last = std::clamp(std::ceil(hi) + static_cast<float>(margin), 0.0f, maxIndex);
    const auto start = static_cast<std::size_t>(first);
    const auto end = static_cast<std::size_t>(last);
    return IndexRange{.start = start, .count = end - start + 1};
}

}  // namespace

IndexRegion latLonRangeToIndexRegion(vec2 latRange, vec2 lonRange, std::size_t margin,
                                     std::size_t samples) {
    const auto nx = static_cast<std::size_t>(dims.x);
    const auto ny = static_cast<std::size_t>(dims.y);
    const IndexRange fullI{.start = 0, .count = nx};

    const float latMin = std::clamp(std::min(latRange.x, latRange.y), -90.0f, 90.0f);
    const float latMax = std::clamp(std::max(latRange.x, latRange.y), -90.0f, 90.0f);
    const float lonMin = std::min(lonRange.x, lonRange.y);
    const float lonMax = std::max(lonRange.x, lonRange.y);
    const bool fullLon = lonMax - lonMin >= 360.0f - 1.0e-3f;

    samples = std::max<std::size_t>(samples, 2);
    const float step = 1.0f / static_cast<float>(samples - 1);

    std::vector<float> is;
    is.reserve(samples * samples);
    float jMin = std::numeric_limits<float>::infinity();
    float jMax = -std::numeric_limits<float>::infinity();

    for (std::size_t a = 0; a < samples; ++a) {
        const float lat = std::lerp(latMin, latMax, static_cast<float>(a) * step);
        for (std::size_t b = 0; b < samples; ++b) {
            const float lon = std::lerp(lonMin, lonMax, static_cast<float>(b) * step);
            const vec2 ij = latLonToIJ(lat, lon);
            // the Mercator part diverges at the poles, clamp instead of discarding
            if (!std::isnan(ij.y)) {
                const float j = std::clamp(ij.y, 0.0f, dims.y - 1.0f);
                jMin = std::min(jMin, j);
                jMax = std::max(jMax, j);
            }
            if (!std::isnan(ij.x)) is.push_back(ij.x);
        }
    }

    if (is.empty() || !std::isfinite(jMin)) {
        return IndexRegion{.i = fullI, .j = IndexRange{.start = 0, .count = ny}};
    }
    const IndexRange jRange = toRange(jMin, jMax, margin, ny);
    if (fullLon) return IndexRegion{.i = fullI, .j = jRange};

    // Tightest arc on the periodic i axis: the complement of the largest gap between samples
    std::ranges::sort(is);
    float largestGap = is.front() + nPeriod - is.back();  // the gap that wraps around i = 0
    std::size_t gapIndex = is.size();                     // marks the wrap-around gap
    for (std::size_t k = 0; k + 1 < is.size(); ++k) {
        if (const float gap = is[k + 1] - is[k]; gap > largestGap) {
            largestGap = gap;
            gapIndex = k;
        }
    }
    if (gapIndex != is.size()) {
        // the arc [is[gapIndex + 1], is[gapIndex] + period] crosses i = 0, a single hyperslab
        // cannot represent it
        return IndexRegion{.i = fullI, .j = jRange};
    }
    return IndexRegion{.i = toRange(is.front(), is.back(), margin, nx), .j = jRange};
}

}  // namespace inviwo::orca
