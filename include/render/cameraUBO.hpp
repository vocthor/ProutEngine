#pragma once

#include "camera.hpp"
#include "render/gpuBuffer.hpp"

class CameraUBO
{
public:
    CameraUBO();

    void update(const Camera &camera, float aspect);

private:
    UBO ubo_;
};