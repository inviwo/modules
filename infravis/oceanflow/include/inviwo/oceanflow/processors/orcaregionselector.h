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

#include <inviwo/core/processors/processor.h>
#include <inviwo/core/properties/compositeproperty.h>
#include <inviwo/core/properties/minmaxproperty.h>
#include <inviwo/core/properties/ordinalproperty.h>

#include <modules/hdf5/properties/dimselectionproperty.h>

namespace inviwo {

/**
 * Utility processor without ports that selects a geographic latitude/longitude region of an ORCA
 * grid and derives the matching HDF5 dimension selections, so that only the visible part of a
 * dataset needs to be loaded.
 *
 * `latitude`/`longitude` use the same convention and ranges as the sphere of the
 * AnalyticEntryExitComponent (north pole along +z, longitude from the x axis), which is how
 * orca_util.glsl maps the ocean onto the sphere, so they can be linked directly to the
 * OceanRaycaster.
 *
 * The derived `selection.x` and `selection.y` are DimSelectionProperties of the grid i and j
 * axes, meant to be linked to the first two dimension selections of a HDF5ToTemporalVolume
 * (or HDF5ToVolume) reading the same ORCA dataset, and to the `region` of the OceanRaycaster.
 */
class IVW_MODULE_OCEANFLOW_API OrcaRegionSelector : public Processor {
public:
    OrcaRegionSelector();
    OrcaRegionSelector(const OrcaRegionSelector&) = delete;
    OrcaRegionSelector& operator=(const OrcaRegionSelector&) = delete;
    OrcaRegionSelector(OrcaRegionSelector&&) = delete;
    OrcaRegionSelector& operator=(OrcaRegionSelector&&) = delete;
    virtual ~OrcaRegionSelector() = default;

    virtual const ProcessorInfo& getProcessorInfo() const override;
    static const ProcessorInfo processorInfo_;

    virtual void process() override;

private:
    void updateSelection();

    FloatMinMaxProperty latitude_;
    FloatMinMaxProperty longitude_;
    IntSizeTProperty margin_;

    CompositeProperty selection_;
    hdf5::DimSelectionProperty xSelection_;
    hdf5::DimSelectionProperty ySelection_;
};

}  // namespace inviwo
