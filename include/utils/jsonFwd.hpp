#pragma once

#include <cstdint>
#include <string>
#include <vector>

#include <json_fwd.hpp>

// -----------------------------------------------------------------------------
// Json — the JSON type used by every engine file format (declaration only).
//
// Include this light header (~270 lines) from domain headers that only DECLARE
// serialization functions. Their .cpp DEFINES them and includes
// "utils/jsonCommon.hpp", which pulls the full nlohmann/json header (~25k lines).
//
// Differences with nlohmann::json:
//   - ordered_map: keys keep their insertion order ("version" first, fields in
//     declaration order) instead of being sorted alphabetically.
//   - float numbers: the engine only stores floats. With the default double,
//     0.1f is written 0.10000000149011612; with float it is written 0.1 and
//     reads back to the exact same value.
// -----------------------------------------------------------------------------
using Json = nlohmann::basic_json<nlohmann::ordered_map, std::vector, std::string, bool,
                                  std::int64_t, std::uint64_t, float>;
