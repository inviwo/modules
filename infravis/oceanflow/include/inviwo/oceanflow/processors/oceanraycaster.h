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

#include <inviwo/core/datastructures/geometry/mesh.h>
#include <inviwo/core/interaction/cameratrackball.h>
#include <inviwo/core/ports/volumeport.h>
#include <inviwo/core/util/utilities.h>

#include <inviwo/core/interaction/cameratrackball.h>

#include <modules/basegl/algorithm/entryexitpoints.h>
#include <modules/basegl/processors/raycasting/volumeraycasterbase.h>
#include <modules/basegl/shadercomponents/alternativeshadercomponent.h>
#include <modules/basegl/shadercomponents/analyticentryexitcomponent.h>
#include <modules/basegl/shadercomponents/backgroundcomponent.h>
#include <modules/basegl/shadercomponents/cameracomponent.h>
#include <modules/basegl/shadercomponents/entryexitcomponent.h>
#include <modules/basegl/shadercomponents/isotfcomponent.h>
#include <modules/basegl/shadercomponents/lightcomponent.h>
#include <modules/basegl/shadercomponents/positionindicatorcomponent.h>
#include <modules/basegl/shadercomponents/raycastingcomponent.h>
#include <modules/basegl/shadercomponents/sampletransformcomponent.h>
#include <modules/basegl/shadercomponents/volumecomponent.h>
#include <modules/basegl/shadercomponents/maskcomponent.h>
#include <modules/basegl/shadercomponents/temporalvolumecomponent.h>
#include <modules/basegl/shadercomponents/tfcomponent.h>

#include <modules/hdf5/properties/dimselectionproperty.h>

namespace inviwo {

/**
 * Temporal volume component for NEMO/ORCA data mapped onto a sphere. The sample positions are
 * converted from the sphere to ORCA grid indices analytically (orca_inverse.glsl) and then into
 * texture coordinates of the loaded volume. Since the grid indices refer to the full ORCA grid,
 * the `region` property describes which part of the grid the loaded volume covers (start and
 * stride along i and j; the size is taken from the volume itself). Link it from the `selection`
 * of an OrcaRegionSelector when only a sub-region is loaded.
 */
class IVW_MODULE_OCEANFLOW_API NemoVolumeComponent : public TemporalVolumeComponent {
public:
    explicit NemoVolumeComponent(std::string_view name, Gradients gradients = Gradients::Single,
                                 Document help = {});
    virtual ~NemoVolumeComponent();

    virtual void process(Shader& shader, TextureUnitContainer& cont) override;
    virtual std::vector<Property*> getProperties() override;
    virtual std::vector<Segment> getSegments() override;

    FloatProperty zZoom;
    CompositeProperty region;
    hdf5::DimSelectionProperty regionX;
    hdf5::DimSelectionProperty regionY;
};

class IVW_MODULE_OCEANFLOW_API VolumeMaskComponent : public ShaderComponent {
public:
    explicit VolumeMaskComponent(std::string_view maskName, std::string_view volumeName);

    virtual std::string_view getName() const override;
    virtual void process(Shader& shader, TextureUnitContainer& cont) override;
    virtual std::vector<Segment> getSegments() override;
    virtual std::vector<std::tuple<Inport*, std::string>> getInports() override {
        return {{&mask_, std::string{"volumes"}}};
    }

private:
    VolumeInport mask_;
    std::string volumeName_;
};

class IVW_MODULE_OCEANFLOW_API SurfaceComponent : public ShaderComponent {
public:
    SurfaceComponent();
    virtual std::string_view getName() const override;
    virtual void process(Shader& shader, TextureUnitContainer& cont) override;
    virtual std::vector<std::tuple<Inport*, std::string>> getInports() override;
    virtual std::vector<Segment> getSegments() override;
};

class IVW_MODULE_OCEANFLOW_API OceanRaycaster : public VolumeRaycasterBase {
public:
    OceanRaycaster(std::string_view identifier = "", std::string_view displayName = "");
    virtual ~OceanRaycaster() = default;

    virtual const ProcessorInfo& getProcessorInfo() const override;
    static const ProcessorInfo processorInfo_;

    virtual void process() override;

private:
    NemoVolumeComponent volume_;
    CameraComponent camera_;
    AnalyticEntryExitComponent entryExit_;
    BackgroundComponent background_;
    IsoTFComponent<1> isoTF_;
    RaycastingComponent raycasting_;
    LightComponent light_;
    PositionIndicatorComponent positionIndicator_;
    SampleTransformComponent sampleTransform_;
    VolumeMaskComponent mask_;
    SurfaceComponent surface_;
    TFComponent surfaceTF_;
    CameraTrackball trackball_;
};

}  // namespace inviwo
