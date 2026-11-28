#pragma once

#include <cstddef>

#include <glm/glm.hpp>
#include <json.hpp>

#include "utils/jsonFwd.hpp"

// -----------------------------------------------------------------------------
// Full JSON support: the complete nlohmann/json header + glm serializers.
//
// Heavy (~25k lines): include it ONLY from .cpp files that implement or run
// serialization, never from a header. Headers use "utils/jsonFwd.hpp".
// -----------------------------------------------------------------------------

// -----------------------------------------------------------------------------
// glm::vecN <-> [x, y, ...]
// glm is a third-party namespace: we specialize adl_serializer instead of adding
// to_json/from_json to glm::. Covers vec2, vec3 and vec4.
// Always include this header before serializing a glm vector.
// -----------------------------------------------------------------------------
namespace nlohmann
{
    template <glm::length_t L>
    struct adl_serializer<glm::vec<L, float, glm::defaultp>>
    {
        static void to_json(Json &j, const glm::vec<L, float, glm::defaultp> &v)
        {
            j = Json::array();
            for (glm::length_t i = 0; i < L; ++i)
                j.push_back(v[i]);
        }

        // Throws Json::exception if j is not an array or has fewer than L elements.
        static void from_json(const Json &j, glm::vec<L, float, glm::defaultp> &v)
        {
            for (glm::length_t i = 0; i < L; ++i)
                j.at(static_cast<std::size_t>(i)).get_to(v[i]);
        }
    };
} // namespace nlohmann
