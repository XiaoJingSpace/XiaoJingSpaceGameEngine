#include "BasicScene.h"
#include <Engine/Core/Scene/Scene.h>
#include <Engine/Core/GameObject/GameObject.h>
#include <Engine/Core/Math/Vector3d.h>
#include <Engine/Core/Math/Quaterniond.h>
#include <iostream>

using namespace Engine::Core;
using namespace Engine::Math;

BasicScene::BasicScene()
    : m_scene(nullptr)
    , m_cameraObject(nullptr)
    , m_lightObject(nullptr)
    , m_cubeObject(nullptr)
{
}

BasicScene::~BasicScene()
{
    Shutdown();
}

void BasicScene::Initialize()
{
    // Create a new scene
    m_scene = std::make_unique<Scene>();
    
    std::cout << "BasicScene: Initializing..." << std::endl;
    
    // Create game objects
    CreateCamera();
    CreateLight();
    CreateCube();
    
    std::cout << "BasicScene: Initialization complete!" << std::endl;
}

void BasicScene::Update(double deltaTime)
{
    // Update scene logic here
    // Example: Rotate the cube
    if (m_cubeObject)
    {
        // This is a placeholder - actual transform rotation depends on your GameObject API
        // Transform* transform = m_cubeObject->GetComponent<Transform>();
        // if (transform)
        // {
        //     Vector3d rotation = transform->GetRotation();
        //     rotation.y += deltaTime * 45.0; // Rotate 45 degrees per second
        //     transform->SetRotation(rotation);
        // }
    }
}

void BasicScene::Shutdown()
{
    // Cleanup game objects
    m_cubeObject = nullptr;
    m_lightObject = nullptr;
    m_cameraObject = nullptr;
    
    // Cleanup scene
    m_scene.reset();
    
    std::cout << "BasicScene: Shutdown complete!" << std::endl;
}

void BasicScene::CreateCamera()
{
    std::cout << "BasicScene: Creating camera..." << std::endl;
    
    // Create camera game object
    // Note: Actual API depends on your GameObject implementation
    // m_cameraObject = m_scene->CreateGameObject("MainCamera");
    // 
    // // Add camera component
    // Camera* camera = m_cameraObject->AddComponent<Camera>();
    // camera->SetFieldOfView(60.0);
    // camera->SetNearPlane(0.1);
    // camera->SetFarPlane(1000.0);
    // 
    // // Set camera position
    // Transform* transform = m_cameraObject->GetComponent<Transform>();
    // transform->SetPosition(Vector3d(0.0, 5.0, -10.0));
    // transform->SetRotation(Quaterniond::lookRotation(Vector3d(0.0, 0.0, 1.0), Vector3d::up));
}

void BasicScene::CreateLight()
{
    std::cout << "BasicScene: Creating light..." << std::endl;
    
    // Create light game object
    // Note: Actual API depends on your GameObject implementation
    // m_lightObject = m_scene->CreateGameObject("DirectionalLight");
    // 
    // // Add light component
    // Light* light = m_lightObject->AddComponent<Light>();
    // light->SetType(LightType::Directional);
    // light->SetColor(Vector3d(1.0, 1.0, 1.0));
    // light->SetIntensity(1.0);
    // 
    // // Set light rotation
    // Transform* transform = m_lightObject->GetComponent<Transform>();
    // transform->SetRotation(Quaterniond::fromEulerAngles(Vector3d(45.0, -30.0, 0.0)));
}

void BasicScene::CreateCube()
{
    std::cout << "BasicScene: Creating cube..." << std::endl;
    
    // Create cube game object
    // Note: Actual API depends on your GameObject implementation
    // m_cubeObject = m_scene->CreateGameObject("Cube");
    // 
    // // Add mesh renderer component
    // MeshRenderer* renderer = m_cubeObject->AddComponent<MeshRenderer>();
    // renderer->SetMesh(GetCubeMesh()); // You would need to create or load a cube mesh
    // renderer->SetMaterial(GetDefaultMaterial()); // You would need to create a default material
    // 
    // // Set cube position
    // Transform* transform = m_cubeObject->GetComponent<Transform>();
    // transform->SetPosition(Vector3d(0.0, 0.0, 0.0));
    // transform->SetRotation(Quaterniond::identity);
    // transform->SetScale(Vector3d(1.0, 1.0, 1.0));
}
