#include "editor/cameraFocus.hpp"

#include <algorithm>
#include <cfloat>
#include <cmath>
#include <optional>

#include <glm/glm.hpp>

#include "core/vertex.hpp"
#include "editor/selection.hpp"
#include "model.hpp"
#include "modelManager.hpp"
#include "scene/camera.hpp"
#include "scene/entity.hpp"
#include "scene/scene.hpp"

namespace
{
    // Distance to a light, the game camera, or an entity without a model.
    constexpr float DEFAULT_DISTANCE = 3.0f;
    // Room around a framed entity: at 1, its bounding sphere touches the top and
    // bottom of the view.
    constexpr float FRAMING_MARGIN = 1.3f;
    // Closest the view gets to a framed entity's center.
    constexpr float MIN_DISTANCE = 0.5f;

    struct Sphere
    {
        glm::vec3 center;
        float radius;
    };

    // Bounding sphere, in world space, of the entity's model as placed by its
    // transform. Nothing if it has no model or no vertices.
    std::optional<Sphere> worldBounds(const Entity &entity, ModelManager &models)
    {
        if (entity.model == ModelHandle::Invalid)
            return std::nullopt;

        // Local bounding box, from the vertices kept on the CPU by each mesh.
        glm::vec3 localMin(FLT_MAX);
        glm::vec3 localMax(-FLT_MAX);
        for (ModelPart &part : models.get(entity.model).parts())
        {
            for (const Vertex &vertex : part.mesh.vertices)
            {
                localMin = glm::min(localMin, vertex.position);
                localMax = glm::max(localMax, vertex.position);
            }
        }
        if (localMin.x > localMax.x)
            return std::nullopt;

        // Its 8 corners in world space give the world bounding box.
        const glm::mat4 model = entity.transform.getModelMatrix();
        glm::vec3 worldMin(FLT_MAX);
        glm::vec3 worldMax(-FLT_MAX);
        for (int i = 0; i < 8; ++i)
        {
            const glm::vec3 corner((i & 1) ? localMax.x : localMin.x, (i & 2) ? localMax.y : localMin.y,
                                   (i & 4) ? localMax.z : localMin.z);
            const glm::vec3 world(model * glm::vec4(corner, 1.0f));
            worldMin = glm::min(worldMin, world);
            worldMax = glm::max(worldMax, world);
        }
        return Sphere{(worldMin + worldMax) * 0.5f, glm::length(worldMax - worldMin) * 0.5f};
    }

    // Distance at which a sphere of `radius` fits in the view's height.
    float framingDistance(const Camera &viewCamera, float radius)
    {
        const float halfFov = glm::radians(viewCamera.fovDeg) * 0.5f;
        const float fitting = radius * FRAMING_MARGIN / std::sin(halfFov);
        // Never so close that the near plane cuts into the sphere.
        return std::max({fitting, radius + viewCamera.nearPlane, MIN_DISTANCE});
    }
} // namespace

bool CameraFocus::focus(Camera &viewCamera, const Scene &scene, ModelManager &models, const Selection &selection)
{
    glm::vec3 target(0.0f);
    float distance = DEFAULT_DISTANCE;

    switch (selection.kind)
    {
    case Selection::Kind::Entity:
    {
        if (selection.index >= scene.entities.size())
            return false;
        const Entity &entity = scene.entities[selection.index];
        if (const std::optional<Sphere> bounds = worldBounds(entity, models))
        {
            target = bounds->center;
            distance = framingDistance(viewCamera, bounds->radius);
        }
        else
        {
            target = entity.transform.position;
        }
        break;
    }
    case Selection::Kind::Light:
        if (selection.index >= scene.lights.size())
            return false;
        target = scene.lights[selection.index].position;
        break;
    case Selection::Kind::Camera:
        target = scene.camera.position;
        break;
    case Selection::Kind::None:
    case Selection::Kind::Scene:
        return false;
    }

    // Same direction, the target in the middle of the view.
    viewCamera.sanitize(); // a usable (normalized) direction
    viewCamera.position = target - viewCamera.direction * distance;
    return true;
}
