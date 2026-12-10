#include "render/renderer.hpp"

#include <algorithm>

#include <glad/glad.h>

#include "model.hpp"
#include "render/mesh.hpp"
#include "render/material.hpp"
#include "render/shaderProgram.hpp"
#include "render/textureManager.hpp"
#include "scene/entity.hpp"
#include "scene/scene.hpp"
#include "modelManager.hpp"

Renderer::Renderer(Scene &scene, TextureManager &texMgr, ModelManager &modelMgr)
    : scene_{scene}, texMgr_{texMgr}, modelMgr_{modelMgr}
{
}

void Renderer::beginFrame(const Camera &camera, float aspect)
{
    cameraUBO_.update(camera, aspect);
    ::glClearColor(scene_.ambientColor.r, scene_.ambientColor.g, scene_.ambientColor.b, scene_.ambientColor.a);
    ::glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT | GL_STENCIL_BUFFER_BIT);
}

void Renderer::submit(RenderCommand cmd)
{
    renderQueue_.push_back(std::move(cmd));
}

void Renderer::submit(const Entity &entity, ShaderProgram &shader)
{
    if (entity.model == ModelHandle::Invalid)
        return;

    const glm::mat4 modelMatrix = entity.transform.getModelMatrix();
    const glm::mat3 normalMatrix = entity.transform.getNormalMatrix();

    for (ModelPart &part : modelMgr_.get(entity.model).parts())
    {
        submit(RenderCommand{
            .mesh = &part.mesh,
            .material = &part.material,
            .shader = &shader,
            .modelMatrix = modelMatrix,
            .normalMatrix = normalMatrix,
        });
    }
}

void Renderer::flush()
{
    // Sort by shader pointer first, then by material pointer.
    // This minimises GPU state switches (shader changes are the most expensive).
    std::stable_sort(renderQueue_.begin(), renderQueue_.end(),
                     [](const RenderCommand &a, const RenderCommand &b)
                     {
                         if (a.shader != b.shader)
                             return a.shader < b.shader;
                         return a.material < b.material;
                     });

    ShaderProgram *activeShader = nullptr;
    const Material *activeMaterial = nullptr;

    for (const RenderCommand &cmd : renderQueue_)
    {
        if (!cmd.mesh || !cmd.shader)
            continue;

        // Shader switch: re-upload camera matrices and scene lights once per shader.
        if (cmd.shader != activeShader)
        {
            activeShader = cmd.shader;
            activeMaterial = nullptr; // force material rebind after a shader switch
            activeShader->use();
            uploadLightsAndBindCameraUBO(*activeShader);
        }

        // Material switch: rebind textures and material uniforms.
        if (cmd.material != activeMaterial)
        {
            activeMaterial = cmd.material;
            if (activeMaterial)
                activeMaterial->bind(*activeShader, texMgr_);
        }

        // Per-object uniforms.
        activeShader->setUniform<glm::mat4>("model", cmd.modelMatrix);
        activeShader->setUniform<glm::mat3>("normal", cmd.normalMatrix);

        cmd.mesh->draw();
    }

    renderQueue_.clear();
}

void Renderer::endFrame()
{
    flush();
}

void Renderer::uploadLightsAndBindCameraUBO(ShaderProgram &shader)
{
    shader.bindUniformBlock("CameraUBO", 0);
    scene_.uploadLights(shader);
}
