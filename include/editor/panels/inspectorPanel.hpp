#pragma once

#include <string>

class Scene;
class ModelManager;

// ---------------------------------------------------------------------------
// InspectorPanel — "Inspector" window: FPS, scene settings, camera, entities
// and lights. Entities and lights can be added, duplicated, removed and edited.
// ---------------------------------------------------------------------------
class InspectorPanel
{
public:
    void draw(Scene &scene, ModelManager &models);

private:
    void drawSceneSection(Scene &scene);
    void drawEntitiesSection(Scene &scene, ModelManager &models);
    void drawLightsSection(Scene &scene);

    int selectedEntity_ = -1;

    std::string modelPathInput_; // "Add Model" text field
    std::string addModelError_;  // shown under that field when loading failed

    int newLightTypeIndex_ = 1; // LightType of the next "Add Light" (1 = POINT)
};
