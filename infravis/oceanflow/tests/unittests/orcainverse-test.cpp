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

#include <cmath>

namespace inviwo {

namespace {

struct GridPoint {
    float lat;
    float lon;
    float i;
    float j;
};

// (nav_lat, nav_lon, i, j) of ocean T-points taken from an ORCA12 grid file
constexpr GridPoint samples[] = {
    {-66.711731f, -60.333332f, 2721.0f, 408.0f}, {-25.903008f, 83.833336f, 131.0f, 1172.0f},
    {42.819004f, 130.810959f, 701.0f, 2081.0f},  {42.030338f, 136.178009f, 764.0f, 2062.0f},
    {69.216171f, 18.276833f, 3490.0f, 2639.0f},  {76.250237f, 135.933121f, 970.0f, 2751.0f},
    {69.451332f, -95.588226f, 2572.0f, 2871.0f}, {72.461700f, 42.182915f, 3578.0f, 2820.0f},
};

float wrapI(float di) { return di - orca::nPeriod * std::round(di / orca::nPeriod); }

}  // namespace

TEST(OrcaInverse, MercatorIsExact) {
    const auto ij = orca::latLonToIJ(0.0f, orca::lon0);
    EXPECT_NEAR(ij.x, 0.0f, 1e-3f);
    EXPECT_NEAR(ij.y, orca::jEq, 1e-3f);

    const auto ij2 = orca::latLonToIJ(0.0f, orca::lon0 + 90.0f);
    EXPECT_NEAR(ij2.x, 90.0f / orca::dlon, 1e-2f);
}

TEST(OrcaInverse, LongitudeIsPeriodic) {
    const auto a = orca::latLonToIJ(-30.0f, 10.0f);
    const auto b = orca::latLonToIJ(-30.0f, 370.0f);
    EXPECT_NEAR(a.x, b.x, 1e-2f);
    EXPECT_NEAR(a.y, b.y, 1e-3f);
}

TEST(OrcaInverse, MatchesGridPoints) {
    for (const auto& s : samples) {
        const auto ij = orca::latLonToIJ(s.lat, s.lon);
        const float err = std::hypot(wrapI(ij.x - s.i), ij.y - s.j);
        EXPECT_LT(err, 0.75f) << "lat " << s.lat << " lon " << s.lon << " got (" << ij.x << ", "
                              << ij.y << ") expected (" << s.i << ", " << s.j << ")";
    }
}

TEST(OrcaInverse, TextureXYIsNormalizedIJ) {
    for (const auto& s : samples) {
        const auto ij = orca::latLonToIJ(s.lat, s.lon);
        const auto xy = orca::latLonToTextureXY(s.lat, s.lon);
        EXPECT_NEAR(xy.x, (ij.x + 0.5f) / orca::dims.x, 1e-6f);
        EXPECT_NEAR(xy.y, (ij.y + 0.5f) / orca::dims.y, 1e-6f);
        EXPECT_GE(xy.x, 0.0f);
        EXPECT_LE(xy.x, 1.0f);
        EXPECT_GE(xy.y, 0.0f);
        EXPECT_LE(xy.y, 1.0f);
    }
}

}  // namespace inviwo
