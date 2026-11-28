#pragma once

#include <cstdint>
#include <string>
#include <unordered_map>
#include <vector>

#include "model.hpp"

enum class ModelHandle : std::uint32_t
{
    Invalid = UINT32_MAX
};

// ModelManager source of the builtin unit cube (see ModelBuilder::cube).
inline constexpr const char *BUILTIN_CUBE = "builtin::cube";

class ModelManager
{
public:
    explicit ModelManager(TextureManager &texMgr);
    ModelHandle load(const std::string &source); // cache par source
    Model &get(ModelHandle h);                   // throw out_of_range
    const std::string &source(ModelHandle h) const;

private:
    TextureManager &texMgr_;
    std::vector<Model> models_;
    std::vector<std::string> sources_;
    std::unordered_map<std::string, ModelHandle> cache_;
};
