#include "scene/sceneSerializer.hpp"

#include <cstddef>
#include <fstream>
#include <ranges>
#include <string>
#include <system_error>
#include <utility>
#include <vector>

#include "modelManager.hpp"
#include "scene/entity.hpp"
#include "scene/light.hpp"
#include "scene/scene.hpp"
#include "utils/jsonCommon.hpp"
#include "utils/log.hpp"

namespace fs = std::filesystem;

namespace
{
    // Bump when the format changes in a way old code cannot read.
    constexpr int SCENE_FORMAT_VERSION = 1;
} // namespace

namespace SceneSerializer
{
    bool save(const Scene &scene,
              const fs::path &path,
              const ModelManager &modelMgr,
              [[maybe_unused]] const TextureManager &texMgr) // used by materials (plan step 2)
    {
        Json root = Json::object();
        root["version"] = SCENE_FORMAT_VERSION;
        root["camera"] = {
            {"position", scene.camera.position},
            {"direction", scene.camera.direction},
            {"fov", scene.camera.fovDeg},
            {"near", scene.camera.nearPlane},
            {"far", scene.camera.farPlane},
        };
        root["ambientColor"] = scene.ambientColor;

        Json entities = Json::array();
        for (const Entity &entity : scene.getEntities())
            entities.push_back(serialization::entityToJson(entity, modelMgr));
        root["entities"] = std::move(entities);

        root["lights"] = scene.lights;

        std::error_code ec;
        if (path.has_parent_path())
        {
            fs::create_directories(path.parent_path(), ec);
            if (ec)
            {
                Log::error("SceneSerializer: cannot create '{}': {}", path.parent_path().string(), ec.message());
                return false;
            }
        }

        // Write to a temporary file, then rename it over the target: a failed or
        // interrupted write never leaves a half-written scene file behind.
        fs::path tmpPath = path;
        tmpPath += ".tmp";
        {
            std::ofstream file(tmpPath);
            if (!file)
            {
                Log::error("SceneSerializer: cannot open '{}' for writing", tmpPath.string());
                return false;
            }
            file << root.dump(2) << '\n';
            file.close();
            if (!file)
            {
                Log::error("SceneSerializer: failed to write '{}'", tmpPath.string());
                fs::remove(tmpPath, ec);
                return false;
            }
        }

        fs::rename(tmpPath, path, ec);
        if (ec)
        {
            Log::error("SceneSerializer: cannot replace '{}': {}", path.string(), ec.message());
            fs::remove(tmpPath, ec);
            return false;
        }

        Log::info("Scene saved to '{}'", path.string());
        return true;
    }

    bool load(Scene &scene,
              const fs::path &path,
              ModelManager &modelMgr,
              [[maybe_unused]] TextureManager &texMgr) // used by materials (plan step 2)
    {
        std::ifstream file(path);
        if (!file)
        {
            Log::error("SceneSerializer: cannot open '{}'", path.string());
            return false;
        }

        try
        {
            const Json root = Json::parse(file);
            if (!root.is_object())
            {
                Log::error("SceneSerializer: '{}': root must be a JSON object", path.string());
                return false;
            }

            const int version = root.at("version").get<int>();
            if (version != SCENE_FORMAT_VERSION)
            {
                Log::error("SceneSerializer: '{}': unsupported format version {} (expected {})",
                           path.string(), version, SCENE_FORMAT_VERSION);
                return false;
            }

            // Parse everything into temporaries first: if anything throws,
            // the scene is left untouched. (Models and textures loaded on the
            // way stay in their manager's cache, which is harmless.)
            auto entities = root.value("entities", Json::array()) |
                            std::views::transform([&](const Json &jEntity)
                                                  { return serialization::entityFromJson(jEntity, modelMgr); }) |
                            std::ranges::to<std::vector>();

            auto lights = root.value("lights", std::vector<Light>{});
            if (lights.size() > static_cast<std::size_t>(MAX_LIGHTS))
                Log::warning("SceneSerializer: '{}' has {} lights, the shader supports at most {}",
                             path.string(), lights.size(), MAX_LIGHTS);

            const auto ambientColor = root.value("ambientColor", scene.ambientColor);

            // Missing keys keep the current camera's values.
            Camera camera = scene.camera;
            const Json jCamera = root.value("camera", Json::object());
            camera.position = jCamera.value("position", camera.position);
            camera.direction = jCamera.value("direction", camera.direction);
            camera.fovDeg = jCamera.value("fov", camera.fovDeg);
            camera.nearPlane = jCamera.value("near", camera.nearPlane);
            camera.farPlane = jCamera.value("far", camera.farPlane);
            if (!camera.sanitize())
                Log::warning("SceneSerializer: '{}': invalid camera (zero direction, or fov / near / far out of "
                             "range), corrected to fov {}, near {}, far {}",
                             path.string(), camera.fovDeg, camera.nearPlane, camera.farPlane);

            // Commit: everything is parsed, nothing below can fail on a bad file.
            // clear() replaces the previous content (addEntity only adds) and keeps the camera.
            scene.clear();
            for (Entity &entity : entities)
            {
                // addEntity keeps the file's id, unless it is missing or already taken.
                const EntityId wanted = entity.id;
                const EntityId id = scene.addEntity(std::move(entity));
                if (wanted != EntityId::Invalid && id != wanted)
                    Log::warning("SceneSerializer: '{}': entity '{}' has the same id as another one, a new one "
                                 "is generated",
                                 path.string(), scene.findEntity(id).name);
            }
            scene.lights = std::move(lights);
            scene.ambientColor = ambientColor;
            scene.camera = camera;
        }
        catch (const Json::exception &e)
        {
            Log::error("SceneSerializer: invalid scene file '{}': {}", path.string(), e.what());
            return false;
        }

        Log::info("Scene loaded from '{}'", path.string());
        return true;
    }
} // namespace SceneSerializer
