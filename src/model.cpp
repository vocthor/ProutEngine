#include "model.hpp"

Model::Model(std::vector<ModelPart> parts)
    : parts_{std::move(parts)}
{
}