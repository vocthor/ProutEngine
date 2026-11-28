#include "scene/entity.hpp"

#include <string>

#include "utils/jsonCommon.hpp"
#include "utils/log.hpp"

// -----------------------------------------------------------------------------
// Serialization
// -----------------------------------------------------------------------------
namespace serialization
{
    Json entityToJson(const Entity &entity, const ModelManager &models)
    {
        Json j = Json::object();
        j["name"] = entity.name;
        if (entity.model != ModelHandle::Invalid)
            j["model"] = models.source(entity.model);
        j["transform"] = entity.transform;
        return j;
    }

    Entity entityFromJson(const Json &j, ModelManager &models)
    {
        Entity entity;
        entity.name = j.value("name", std::string{});
        entity.transform = j.value("transform", Transform{});

        if (const auto it = j.find("model"); it != j.end())
        {
            const auto source = it->get<std::string>();
            entity.model = models.load(source);
            // Not fatal: the entity is kept, without a model. It will be saved without one.
            if (entity.model == ModelHandle::Invalid)
                Log::warning("Entity '{}': cannot load model '{}'", entity.name, source);
        }
        return entity;
    }
} // namespace serialization
