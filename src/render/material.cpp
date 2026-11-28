#include "render/material.hpp"

#include <string>

#include <glad/glad.h>

#include "render/shaderProgram.hpp"
#include "utils/jsonCommon.hpp"

void Material::bind(ShaderProgram &shader, TextureManager &texMgr) const
{
    auto bindSlot = [&](int unit, const char *sampler, const char *hasFlag, TextureHandle h)
    {
        bool has = (h != TextureHandle::Invalid);
        shader.setUniform<bool>(hasFlag, has);
        if (has)
        {
            texMgr.get(h).bind(unit);
            shader.setUniform<int>(sampler, unit);
        }
    };

    bindSlot(0, "material.albedoMap", "material.hasAlbedoMap", albedoMap);
    bindSlot(1, "material.normalMap", "material.hasNormalMap", normalMap);
    bindSlot(2, "material.metallicMap", "material.hasMetallicMap", metallicMap);
    bindSlot(3, "material.roughnessMap", "material.hasRoughnessMap", roughnessMap);
    bindSlot(4, "material.aoMap", "material.hasAoMap", aoMap);

    shader.setUniform<glm::vec3>("material.albedo", albedo);
    shader.setUniform<float>("material.metallic", metallic);
    shader.setUniform<float>("material.roughness", roughness);
    shader.setUniform<float>("material.ao", ao);
}

// -----------------------------------------------------------------------------
// Serialization
// -----------------------------------------------------------------------------
namespace serialization
{
    Json materialToJson(const Material &material, const TextureManager &texMgr)
    {
        Json j = Json::object();

        auto writeMap = [&](const char *key, TextureHandle handle)
        {
            if (handle != TextureHandle::Invalid)
                j[key] = texMgr.get(handle).path();
        };
        writeMap("albedoMap", material.albedoMap);
        writeMap("normalMap", material.normalMap);
        writeMap("metallicMap", material.metallicMap);
        writeMap("roughnessMap", material.roughnessMap);
        writeMap("aoMap", material.aoMap);

        j["albedo"] = material.albedo;
        j["metallic"] = material.metallic;
        j["roughness"] = material.roughness;
        j["ao"] = material.ao;
        return j;
    }

    Material materialFromJson(const Json &j, TextureManager &texMgr)
    {
        Material material; // missing keys keep these defaults

        auto readMap = [&](const char *key)
        {
            const auto it = j.find(key);
            return it != j.end() ? texMgr.load(it->get<std::string>()) : TextureHandle::Invalid;
        };
        material.albedoMap = readMap("albedoMap");
        material.normalMap = readMap("normalMap");
        material.metallicMap = readMap("metallicMap");
        material.roughnessMap = readMap("roughnessMap");
        material.aoMap = readMap("aoMap");

        material.albedo = j.value("albedo", material.albedo);
        material.metallic = j.value("metallic", material.metallic);
        material.roughness = j.value("roughness", material.roughness);
        material.ao = j.value("ao", material.ao);
        return material;
    }
} // namespace serialization
