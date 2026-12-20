#include "scene/entity.hpp"

#include <charconv>
#include <cstdint>
#include <format>
#include <string>
#include <utility>

#include "utils/jsonCommon.hpp"
#include "utils/log.hpp"

namespace
{
    // Written as 16 hex digits ("00f3a9c01d2e4b7a"): as a JSON number, an id above
    // 2^53 would lose precision in most tools outside C++.
    std::string idToString(EntityId id)
    {
        return std::format("{:016x}", std::to_underlying(id));
    }

    // Invalid if "id" is missing (files older than ids: no warning) or not a valid id
    // (warning). Scene::addEntity then generates a new one.
    EntityId idFromJson(const Json &j, const std::string &entityName)
    {
        const auto it = j.find("id");
        if (it == j.end())
            return EntityId::Invalid;

        if (it->is_string())
        {
            const auto &text = it->get_ref<const std::string &>();
            const char *end = text.data() + text.size();
            std::uint64_t value = 0;
            const auto [ptr, ec] = std::from_chars(text.data(), end, value, 16);
            if (ec == std::errc{} && ptr == end && value != 0)
                return static_cast<EntityId>(value);
        }
        Log::warning("Entity '{}': invalid id {}, a new one is generated", entityName, it->dump());
        return EntityId::Invalid;
    }
} // namespace

// -----------------------------------------------------------------------------
// Serialization
// -----------------------------------------------------------------------------
namespace serialization
{
    Json entityToJson(const Entity &entity, const ModelManager &models)
    {
        Json j = Json::object();
        j["id"] = idToString(entity.id);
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
        entity.id = idFromJson(j, entity.name); // after the name: used by the warning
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
