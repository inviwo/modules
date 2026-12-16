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

#include <warn/push>
#include <warn/ignore/all>
#include <gtest/gtest.h>
#include <warn/pop>

#include <inviwo/oceanflow/orcainverse.h>
#include <inviwo/oceanflow/orcaregion.h>

#include <cmath>
#include <cstddef>
#include <cstdlib>

namespace inviwo {

namespace {

constexpr auto nx = static_cast<std::size_t>(orca::dims.x);
constexpr auto ny = static_cast<std::size_t>(orca::dims.y);

bool contains(const orca::IndexRange& range, float index) {
    return static_cast<float>(range.start) <= index && index < static_cast<float>(range.end());
}

}  // namespace

TEST(OrcaRegion, MercatorBoxIsTight) {
    // South Atlantic, exact Mercator part: corners map directly to the index extremes
    const auto region = orca::latLonRangeToIndexRegion({-40.0f, -30.0f}, {-30.0f, -10.0f}, 0);
    const auto lo = orca::latLonToIJ(-40.0f, -30.0f);
    const auto hi = orca::latLonToIJ(-30.0f, -10.0f);

    EXPECT_EQ(region.i.start, static_cast<std::size_t>(std::floor(lo.x)));
    EXPECT_EQ(region.i.end(), static_cast<std::size_t>(std::ceil(hi.x)) + 1);
    EXPECT_EQ(region.j.start, static_cast<std::size_t>(std::floor(lo.y)));
    EXPECT_EQ(region.j.end(), static_cast<std::size_t>(std::ceil(hi.y)) + 1);
}

TEST(OrcaRegion, MarginPadsAndClamps) {
    const auto tight = orca::latLonRangeToIndexRegion({-40.0f, -30.0f}, {-30.0f, -10.0f}, 0);
    const auto padded = orca::latLonRangeToIndexRegion({-40.0f, -30.0f}, {-30.0f, -10.0f}, 5);
    EXPECT_EQ(padded.i.start + 5, tight.i.start);
    EXPECT_EQ(padded.i.end(), tight.i.end() + 5);
    EXPECT_EQ(padded.j.start + 5, tight.j.start);
    EXPECT_EQ(padded.j.end(), tight.j.end() + 5);

    const auto all = orca::latLonRangeToIndexRegion({-90.0f, 90.0f}, {-180.0f, 180.0f}, 10);
    EXPECT_EQ(all.i, (orca::IndexRange{0, nx}));
    EXPECT_EQ(all.j, (orca::IndexRange{0, ny}));
}

TEST(OrcaRegion, CrossingTheIndexSeamSelectsAllColumns) {
    // i = 0 lies on the 72.9E meridian, a single hyperslab cannot wrap around it
    const auto region = orca::latLonRangeToIndexRegion({-20.0f, -10.0f}, {60.0f, 80.0f}, 0);
    EXPECT_EQ(region.i, (orca::IndexRange{0, nx}));
    EXPECT_LT(region.j.count, ny);
}

TEST(OrcaRegion, HandlesDatelineAndWrappedLongitudes) {
    // The pacific across the dateline is contiguous in i and must not select all columns
    const auto region = orca::latLonRangeToIndexRegion({-10.0f, 10.0f}, {170.0f, 190.0f}, 0);
    EXPECT_LT(region.i.count, nx / 4);
    EXPECT_TRUE(contains(region.i, orca::latLonToIJ(0.0f, 175.0f).x));
    EXPECT_TRUE(contains(region.i, orca::latLonToIJ(0.0f, -175.0f).x));

    const auto same = orca::latLonRangeToIndexRegion({-10.0f, 10.0f}, {-190.0f, -170.0f}, 0);
    EXPECT_LE(std::abs(static_cast<int>(same.i.start) - static_cast<int>(region.i.start)), 1);
    EXPECT_LE(std::abs(static_cast<int>(same.i.end()) - static_cast<int>(region.i.end())), 1);
    EXPECT_EQ(same.j, region.j);
}

TEST(OrcaRegion, RegionTextureXYMatchesFullGridAndSubRegion) {
    const vec2 ij = orca::latLonToIJ(-35.0f, -20.0f);
    const auto full = orca::ijToRegionTextureXY(ij, vec2{0.0f}, vec2{1.0f}, orca::dims);
    const auto expected = orca::latLonToTextureXY(-35.0f, -20.0f);
    EXPECT_NEAR(full.x, expected.x, 1e-6f);
    EXPECT_NEAR(full.y, expected.y, 1e-6f);

    // a sub-volume loaded with start (3000, 900), stride 2: the first loaded grid index maps to
    // the center of the first voxel and indices west of the region fall outside [0, 1]
    const vec2 start{3000.0f, 900.0f};
    const vec2 loaded{100.0f, 120.0f};
    const auto first = orca::ijToRegionTextureXY(start, start, vec2{2.0f}, loaded);
    EXPECT_NEAR(first.x, 0.5f / loaded.x, 1e-6f);
    EXPECT_NEAR(first.y, 0.5f / loaded.y, 1e-6f);
    const auto last =
        orca::ijToRegionTextureXY(start + 2.0f * (loaded - 1.0f), start, vec2{2.0f}, loaded);
    EXPECT_NEAR(last.x, 1.0f - 0.5f / loaded.x, 1e-6f);
    EXPECT_NEAR(last.y, 1.0f - 0.5f / loaded.y, 1e-6f);
    EXPECT_LT(orca::ijToRegionTextureXY(start - vec2{1.0f}, start, vec2{1.0f}, loaded).x, 0.0f);
}

TEST(OrcaRegion, NorthernBoxContainsKnownGridPoints) {
    // Barents sea, curvilinear part. (nav_lat, nav_lon) -> (i, j) samples from the ORCA12 grid
    const auto region = orca::latLonRangeToIndexRegion({68.0f, 74.0f}, {15.0f, 45.0f}, 2);
    EXPECT_TRUE(contains(region.i, 3490.0f) && contains(region.j, 2639.0f));  // 69.2N 18.3E
    EXPECT_TRUE(contains(region.i, 3578.0f) && contains(region.j, 2820.0f));  // 72.5N 42.2E
    EXPECT_LT(region.i.count, nx / 4);
    EXPECT_LT(region.j.count, ny / 4);
}

}  // namespace inviwo
