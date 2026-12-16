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

#pragma once

#include <inviwo/oceanflow/oceanflowmoduledefine.h>

#include <inviwo/core/util/glmvec.h>

#include <cstddef>

namespace inviwo::orca {

/**
 * A contiguous, 0-based range of ORCA grid indices along one axis, in the form used by HDF5
 * hyperslabs (first index and number of elements).
 */
struct IndexRange {
    std::size_t start{0};
    std::size_t count{0};

    constexpr std::size_t end() const { return start + count; }  // one past the last index
    constexpr bool operator==(const IndexRange&) const = default;
};

struct IndexRegion {
    IndexRange i;  // grid x axis, nominally longitude
    IndexRange j;  // grid y axis, nominally latitude

    constexpr bool operator==(const IndexRegion&) const = default;
};

/**
 * The smallest axis-aligned box of ORCA T-point indices covering the geographic region
 * @p latRange x @p lonRange (degrees), using the analytic inverse in orcainverse.h.
 *
 * The region is sampled on a @p samples x @p samples lattice of (lat, lon) positions and the
 * extent of the mapped indices is padded by @p margin cells (to cover the fit error and
 * interpolation footprints) and clamped to the grid, @see dims. Since the i axis is periodic
 * the tightest arc covering the samples is used; when that arc crosses i = 0 (the 72.9°E
 * meridian) the whole i axis is selected, as a single hyperslab cannot wrap around. A longitude
 * range of 360° or more also selects the whole i axis.
 */
IVW_MODULE_OCEANFLOW_API IndexRegion latLonRangeToIndexRegion(vec2 latRange, vec2 lonRange,
                                                              std::size_t margin = 2,
                                                              std::size_t samples = 64);

/**
 * Texture coordinate of the full-grid index @p ij inside a loaded sub-volume of @p loadedDims
 * voxels that covers the grid indices `start + stride * [0, loadedDims)` along i and j. Mirrors
 * `orcaIJToRegionTextureXY` in orca_util.glsl. Positions outside the region end up outside
 * [0, 1].
 */
inline vec2 ijToRegionTextureXY(vec2 ij, vec2 start, vec2 stride, vec2 loadedDims) {
    return ((ij - start) / stride + 0.5f) / loadedDims;
}

}  // namespace inviwo::orca
