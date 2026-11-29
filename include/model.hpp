#pragma once

#include <vector>

#include "render/mesh.hpp"
#include "render/material.hpp"

// One rendered unit: pure geometry paired with its appearance.
struct ModelPart
{
    Mesh mesh;
    Material material;
};

class Model
{
public:
    std::vector<ModelPart> &parts() { return parts_; }

private:
    explicit Model(std::vector<ModelPart> parts);
    friend class ModelBuilder;

    std::vector<ModelPart> parts_;
};
