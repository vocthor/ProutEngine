#include "modelManager.hpp"

#include "modelBuilder.hpp"

namespace
{
    Model buildModelFromSource(std::string_view source, TextureManager &texMgr)
    {
        if (source == BUILTIN_CUBE)
            return ModelBuilder::cube({}).build();

        // TODO : to expand if new builtin type appear

        return ModelBuilder::load(source, texMgr).build();
    }
}

ModelManager::ModelManager(TextureManager &texMgr)
    : texMgr_{texMgr}
{
}

ModelHandle ModelManager::load(const std::string &source)
{
    // If already loaded, return the existing handle from cache
    if (auto it = cache_.find(source); it != cache_.end())
        return it->second;

    // If not, create it ...
    Model model = buildModelFromSource(source, texMgr_);
    if (model.parts().empty())
        // If error while creating model
        return ModelHandle::Invalid;

    // .. and store it
    auto handle = static_cast<ModelHandle>(models_.size());
    models_.emplace_back(std::move(model));
    sources_.emplace_back(source);
    cache_.emplace(source, handle);
    return handle;
}

Model &ModelManager::get(ModelHandle handle)
{
    auto index = static_cast<std::uint32_t>(handle);
    if (index >= models_.size())
        throw std::out_of_range("ModelManager::get: invalid handle");
    return models_[index];
}

const std::string &ModelManager::source(ModelHandle handle) const
{
    auto index = static_cast<std::uint32_t>(handle);
    if (index >= sources_.size())
        throw std::out_of_range("ModelManager::source: invalid handle");
    return sources_[index];
}
