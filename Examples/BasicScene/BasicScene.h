#pragma once

#include <Engine/Core/Scene/Scene.h>
#include <Engine/Core/GameObject/GameObject.h>
#include <memory>

/**
 * @brief Basic scene example demonstrating engine usage
 * 
 * This example shows:
 * - Creating a scene
 * - Creating game objects
 * - Basic component usage
 */
class BasicScene
{
public:
    BasicScene();
    ~BasicScene();
    
    void Initialize();
    void Update(double deltaTime);
    void Shutdown();
    
private:
    std::unique_ptr<Engine::Core::Scene> m_scene;
    
    // Example game objects
    Engine::Core::GameObject* m_cameraObject;
    Engine::Core::GameObject* m_lightObject;
    Engine::Core::GameObject* m_cubeObject;
    
    void CreateCamera();
    void CreateLight();
    void CreateCube();
};
