#pragma once

#include <string_view>
#include <vector>

#include "model.hpp"

class ModelBuilder
{
public:
    // Load all parts from a 3D asset file (OBJ, FBX, …) via Assimp.
    [[nodiscard]] static ModelBuilder load(std::string_view path, TextureManager &textureManager);

    // Build a unit cube (1×1×1 centered at origin) with pre-computed normals,
    // tangents, bitangents and UV coords.  All six faces share the same material.
    [[nodiscard]] static ModelBuilder cube(Material material);

    // Start an empty builder for procedural geometry.
    [[nodiscard]] static ModelBuilder procedural();

    // Append one geometry + material pair (chainable).
    ModelBuilder &addPart(std::vector<Vertex> vertices, std::vector<unsigned int> indices, Material material);

    // Finalize and return the Model.
    Model build();

private:
    ModelBuilder() = default;

    std::vector<ModelPart> parts_;
};
