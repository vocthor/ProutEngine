#pragma once

#include <filesystem>

class Scene;
class ModelManager;
class TextureManager;

inline constexpr const char *DEFAULT_SCENE_PATH = "resources/scenes/default.json";

// -----------------------------------------------------------------------------
// SceneSerializer — saves / loads a Scene as a JSON file.
//
// Value types (glm vectors, Transform, Light) serialize themselves.
// This module handles what needs context:
//   - asset references: ModelHandle / TextureHandle <-> source paths,
//   - the camera, the file itself and the format version.
// -----------------------------------------------------------------------------
namespace SceneSerializer
{
    // Writes the scene to `path`, creating parent directories if needed.
    // On failure: logs the error, returns false, and leaves any existing file intact.
    bool save(const Scene &scene,
              const std::filesystem::path &path,
              const ModelManager &models,
              const TextureManager &textures);

    // Replaces the scene content (entities, lights, ambient, camera) with the file's.
    // On failure: logs the error, returns false, and leaves the scene untouched.
    bool load(Scene &scene,
              const std::filesystem::path &path,
              ModelManager &models,
              TextureManager &textures);
} // namespace SceneSerializer
