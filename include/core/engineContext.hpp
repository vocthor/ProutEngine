#pragma once

class Window;
class Timer;
class InputManager;
class Scene;
class Renderer;
class TextureManager;
class ModelManager;
class RenderTarget;
class Camera;

// ---------------------------------------------------------------------------
// EngineContext — services owned by Application and shared with every Layer.
// ---------------------------------------------------------------------------
struct EngineContext
{
    Window &window;
    Timer &timer;
    InputManager &inputManager;
    TextureManager &textureManager;
    ModelManager &modelManager;
    /** The main scene containing all entities and lights. Needs to be shared between game and editor. */
    Scene &scene;
    Renderer &renderer;
    /** The render target where the scene will be drawn. Can be either the screen or an offscreen buffer. Never null. */
    RenderTarget *renderTarget;
    /** The camera the scene is drawn from. Defaults to the scene's (game) camera; the editor points it at its own
     *  camera, so navigating the viewport never moves the game camera. Never null. */
    Camera *renderCamera;

    enum class SimulationState
    {
        Editing,
        // Paused,
        Playing
    } simulationState = SimulationState::Playing;
};
