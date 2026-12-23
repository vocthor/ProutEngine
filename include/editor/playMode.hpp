#pragma once

#include <optional>

#include "core/engineContext.hpp"
#include "scene/scene.hpp" // std::optional needs the complete type

// ---------------------------------------------------------------------------
// PlayModeController — Play / Pause / Stop of the game inside the editor.
//
// Play saves a copy of the scene; Stop puts it back, so whatever the game or
// the user changed while playing is undone. The restored entities keep their
// IDs: a selected entity is still selected after Stop.
//
// The state is the engine context's simulationState: the layers read it to
// know whether the game runs.
// ---------------------------------------------------------------------------
class PlayModeController
{
public:
    using State = EngineContext::SimulationState;

    explicit PlayModeController(EngineContext &ctx);

    // The Play, Pause and Stop buttons, centered in the main menu bar: call
    // between BeginMainMenuBar and EndMainMenuBar.
    void drawToolbar();

    // Each one does nothing when called from another state than the one named.
    void play(); // Editing -> Playing: saves the scene
    // void pause();  // Playing -> Paused
    // void resume(); // Paused -> Playing
    void stop(); // Playing or Paused -> Editing: restores the saved scene

    bool isEditing() const { return ctx_.simulationState == State::Editing; }

private:
    EngineContext &ctx_;
    std::optional<Scene> snapshot_; // the scene as it was at Play (Scene has no default constructor)
};
