#pragma once

#include "render/gpuBuffer.hpp"
#include "scene/camera.hpp"

class CameraUBO
{
public:
    CameraUBO();

    void update(const Camera &camera, float aspect);

private:
    UBO ubo_;
};