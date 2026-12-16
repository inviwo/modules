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

#include <inviwo/oceanflow/processors/orcaregionselector.h>

#include <inviwo/oceanflow/orcainverse.h>
#include <inviwo/oceanflow/orcaregion.h>

#include <inviwo/core/algorithm/markdown.h>
#include <inviwo/core/network/networklock.h>
#include <inviwo/core/properties/constraintbehavior.h>
#include <inviwo/core/util/glmvec.h>

#include <cstddef>

namespace inviwo {

const ProcessorInfo OrcaRegionSelector::processorInfo_{
    "org.inviwo.OrcaRegionSelector",  // Class identifier
    "ORCA Region Selector",           // Display name
    "Ocean Flow",                     // Category
    CodeState::Experimental,          // Code state
    Tags::CPU | Tag{"Ocean"} | Tag{"HDF5"},
    R"(Selects a latitude/longitude region of an ORCA grid and derives the matching HDF5
    dimension selections, so only the visible part of a dataset has to be loaded.

    Link `latitude`/`longitude` to the entry/exit sphere of an Ocean Raycaster, and `selection`
    to the `region` of the Ocean Raycaster and to the first two dimension selections of a HDF5
    To Temporal Volume reading the same ORCA dataset.)"_unindentHelp,
};

const ProcessorInfo& OrcaRegionSelector::getProcessorInfo() const { return processorInfo_; }

OrcaRegionSelector::OrcaRegionSelector()
    : Processor()
    , latitude_{"latitude", "Latitude",
                MinMaxPropertyState<float>{.valueMin = -90.0f,
                                           .valueMax = 90.0f,
                                           .rangeMin = -90.0f,
                                           .rangeMax = 90.0f,
                                           .increment = 1.0f}
                    .set("Latitude range in degrees, -90 is the south and 90 the north pole. "
                         "Same convention as the entry/exit sphere of the Ocean Raycaster"_help)}
    , longitude_{"longitude", "Longitude",
                 MinMaxPropertyState<float>{.valueMin = -180.0f,
                                            .valueMax = 180.0f,
                                            .rangeMin = -360.0f,
                                            .rangeMax = 360.0f,
                                            .increment = 1.0f}
                     .set("Longitude range in degrees, east of Greenwich is positive. A range "
                          "of 360 degrees or more selects all columns. Same convention as the "
                          "entry/exit sphere of the Ocean Raycaster"_help)}
    , margin_{"margin",
              "Margin",
              "Number of extra grid cells to load around the region, to cover the error of the "
              "analytic index lookup and the interpolation footprint"_help,
              std::size_t{2},
              {std::size_t{0}, ConstraintBehavior::Immutable},
              {std::size_t{64}, ConstraintBehavior::Ignore}}
    , selection_{"selection", "HDF5 Selection",
                 "Derived ORCA grid index ranges covering the region. Link to the dimension "
                 "selections of the HDF5 source and to the region of the Ocean Raycaster"_help}
    , xSelection_{"x", "X (i, longitude axis)"}
    , ySelection_{"y", "Y (j, latitude axis)"} {

    selection_.addProperties(xSelection_, ySelection_);
    selection_.setReadOnly(true);
    addProperties(latitude_, longitude_, margin_, selection_);

    xSelection_.update(static_cast<std::size_t>(orca::dims.x));
    ySelection_.update(static_cast<std::size_t>(orca::dims.y));

    latitude_.onChange([this]() { updateSelection(); });
    longitude_.onChange([this]() { updateSelection(); });
    margin_.onChange([this]() { updateSelection(); });
    updateSelection();
}

void OrcaRegionSelector::process() {}

void OrcaRegionSelector::updateSelection() {
    const NetworkLock lock{this};
    const auto region =
        orca::latLonRangeToIndexRegion(latitude_.get(), longitude_.get(), margin_.get());
    xSelection_.start.set(region.i.start);
    xSelection_.count.set(region.i.count);
    ySelection_.start.set(region.j.start);
    ySelection_.count.set(region.j.count);
}

}  // namespace inviwo
