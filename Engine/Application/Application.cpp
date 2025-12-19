#include "Application.h"
#include "../Renderer/RenderAPI.h"
#include "../Platform/PlatformManager.h"
#include "../Core/Log.h"
#include "../Systems/Input/Input.h"
#include "../Systems/Input/InputManager.h"
#include "../Systems/Audio/AudioManager.h"
#include "../Systems/Rendering/RenderSystem.h"
#include "../Scripting/MonoRuntime.h"
#include "../Scripting/DotNetRuntime.h"
#include <cassert>
#include <iostream>
#include <filesystem>

namespace Engine {

static Application* s_instance = nullptr;

Application::Application() {
    assert(s_instance == nullptr && "Application instance already exists");
    s_instance = this;
}

Application::~Application() {
    Shutdown();
    s_instance = nullptr;
}

Application& Application::Get() {
    assert(s_instance != nullptr && "Application instance not created");
    return *s_instance;
}

bool Application::Initialize() {
    if (m_initialized) {
        return true;
    }
    
    Core::Log::Info("Initializing Application...");
    
    // Initialize platform layer
    if (!Platform::PlatformManager::GetInstance().Initialize()) {
        Core::Log::Error("Failed to initialize platform layer");
        return false;
    }
    
    auto* platform = Platform::PlatformManager::GetInstance().GetPlatform();
    if (!platform) {
        Core::Log::Error("Failed to get platform instance");
        return false;
    }
    
    m_startTime = platform->GetTime();
    m_lastTime = m_startTime;
    
    // Initialize subsystems
    InitializeSubsystems();
    
    m_initialized = true;
    std::cout << "Application initialized successfully" << std::endl;
    
    return true;
}

void Application::InitializeSubsystems() {
    // Create window
    m_window = std::make_unique<Window>();
    Window::WindowDesc windowDesc;
    windowDesc.title = "XiaoJing Space Game Engine";
    windowDesc.width = 1920;
    windowDesc.height = 1080;
    windowDesc.resizable = true;
    windowDesc.vsync = true;
    
    if (!m_window->Create(windowDesc)) {
        Core::Log::Error("Failed to create window");
        return;
    }
    
    Core::Log::InfoFmt("Window created: %dx%d", windowDesc.width, windowDesc.height);
    
    // Initialize render API
    m_renderAPI = Renderer::CreateRenderAPI(m_renderBackend);
    if (!m_renderAPI) {
        Core::Log::Error("Failed to create render API");
        return;
    }
    
    // Initialize render API with window handle
    void* windowHandle = m_window->GetNativeHandle();
    if (!m_renderAPI->Initialize(m_renderBackend, windowHandle)) {
        Core::Log::Error("Failed to initialize render API");
        return;
    }
    
    // Create swap chain
    m_swapChain = m_renderAPI->CreateSwapChain(
        windowHandle,
        m_window->GetWidth(),
        m_window->GetHeight(),
        true  // vsync
    );
    if (!m_swapChain) {
        Core::Log::Error("Failed to create swap chain");
        return;
    }
    
    const char* backendName = (m_renderBackend == Renderer::RenderBackend::OpenGL ? "OpenGL" : "Unknown");
    Core::Log::InfoFmt("Render API initialized: %s", backendName);
    
    // Initialize ImGui renderer
    m_imguiRenderer = std::make_unique<UI::ImGuiRenderer>();
    if (!m_imguiRenderer->Initialize(m_renderAPI.get(), windowHandle)) {
        Core::Log::Error("Failed to initialize ImGui renderer");
        return;
    }
    
    // Update ImGui display size
    m_imguiRenderer->UpdateDisplaySize(m_window->GetWidth(), m_window->GetHeight());
    
    // Initialize Editor UI
    m_editorUI = std::make_unique<UI::EditorUI>();
    m_editorUI->Initialize();
    
    // Initialize input system
    Systems::Input::Input::Initialize();
    
    // Initialize audio system
    Systems::Audio::AudioManager::GetInstance().Initialize();
    
    // Initialize logging system
    Core::Log::Initialize(&m_editorUI->GetConsolePanel());
    
    // Create default scene
    m_scene = std::make_unique<Scene>("Main Scene");
    
    // Register RenderSystem in scene's ECS world
    auto renderSystem = std::make_shared<Systems::Rendering::RenderSystem>();
    m_scene->GetWorld()->RegisterSystem(renderSystem);
    
    // Set scene in editor UI
    m_editorUI->SetCurrentScene(m_scene.get());
    
    // Log initialization success
    Core::Log::Info("Application initialized successfully");
    
    // Initialize physics world
    Systems::Physics::PhysicsWorldConfig physicsConfig;
    physicsConfig.gravity = Math::Vector3d(0.0, -9.81, 0.0);
    physicsConfig.fixedTimeStep = 1.0 / 60.0;
    m_physicsWorld = std::make_unique<Systems::Physics::PhysicsWorld>(physicsConfig);
    m_physicsWorld->Initialize();
    m_physicsWorld->SetScene(m_scene.get());
    
    // Initialize fixed update manager
    FixedUpdateManager::Initialize(0.02f);  // 50Hz
    
    // Initialize C# scripting runtime
    InitializeScripting();
    
    Core::Log::Info("All subsystems initialized");
}

void Application::Run() {
    if (!m_initialized) {
        std::cerr << "Application not initialized. Call Initialize() first." << std::endl;
        return;
    }
    
    m_running = true;
    MainLoop();
}

void Application::MainLoop() {
    auto* platform = Platform::PlatformManager::GetInstance().GetPlatform();
    
    while (m_running && !m_window->ShouldClose()) {
        // Handle events
        HandleEvents();
        
        // Calculate delta time
        double currentTime = platform->GetTime();
        float deltaTime = static_cast<float>(currentTime - m_lastTime);
        m_lastTime = currentTime;
        
        // Clamp delta time to prevent large spikes
        if (deltaTime > 0.1f) {
            deltaTime = 0.1f;
        }
        
        // Update ImGui display size if window was resized
        if (m_imguiRenderer && m_window) {
            uint32_t width, height;
            m_window->GetSize(width, height);
            m_imguiRenderer->UpdateDisplaySize(width, height);
        }
        
        // Get play/pause state from toolbar
        bool isPlaying = m_editorUI && m_editorUI->GetToolbar().IsPlaying();
        bool isPaused = m_editorUI && m_editorUI->GetToolbar().IsPaused();
        
        // Update time manager
        float realtimeSinceStartup = static_cast<float>(currentTime - m_startTime);
        TimeManager::Update(deltaTime, realtimeSinceStartup);
        
        // Only update game logic when playing and not paused
        if (isPlaying && !isPaused) {
            // Fixed update (physics)
            while (FixedUpdateManager::Update(deltaTime)) {
                float fixedDeltaTime = FixedUpdateManager::GetFixedDeltaTime();
                if (m_scene) {
                    m_scene->FixedUpdate(fixedDeltaTime);
                }
                if (m_physicsWorld) {
                    m_physicsWorld->StepSimulation(fixedDeltaTime);
                }
            }
            
            // Update scene
            if (m_scene) {
                m_scene->Update(deltaTime);
            }
            
            // Late update
            if (m_scene) {
                m_scene->LateUpdate(deltaTime);
            }
        }
        
        // Render
        Render();
        
        // OnGUI (for MonoBehaviour OnGUI callbacks)
        if (m_scene) {
            m_scene->OnGUI();
        }
    }
}

void Application::Update(float deltaTime) {
    // Update logic is handled in MainLoop
    // This method can be used for additional update logic if needed
}

void Application::Render() {
    if (!m_renderAPI) {
        return;
    }
    
    // Begin frame
    m_renderAPI->BeginFrame();
    
    // Get swap chain render target
    auto* renderTarget = m_renderAPI->GetSwapChainRenderTarget(m_swapChain);
    
    if (renderTarget) {
        // Clear render target
        Renderer::ClearValue clearValue;
        clearValue.color[0] = 0.2f;
        clearValue.color[1] = 0.3f;
        clearValue.color[2] = 0.4f;
        clearValue.color[3] = 1.0f;
        clearValue.depth = 1.0f;
        
        // Create command buffer
        auto commandBuffer = m_renderAPI->CreateCommandBuffer(true);
        if (commandBuffer) {
            commandBuffer->Begin();
            
            // Set render target
            commandBuffer->SetRenderTarget(renderTarget);
            
            // Clear
            commandBuffer->ClearRenderTarget(
                renderTarget,
                Renderer::ClearFlags::Color | Renderer::ClearFlags::Depth,
                clearValue
            );
            
            // Set viewport
            Renderer::Viewport viewport;
            viewport.x = 0.0f;
            viewport.y = 0.0f;
            viewport.width = static_cast<float>(m_window->GetWidth());
            viewport.height = static_cast<float>(m_window->GetHeight());
            viewport.minDepth = 0.0f;
            viewport.maxDepth = 1.0f;
            commandBuffer->SetViewport(viewport);
            
            // Render scene objects
            if (m_scene) {
                auto* renderSystem = GetRenderSystem();
                if (renderSystem) {
                    renderSystem->Render(); // Render to swap chain
                }
            }
            
            // Render UI elements
            if (m_scene) {
                // Get UI render system from scene's ECS world
                // For now, UI rendering is handled by CanvasRenderer components directly
                // A full implementation would have a UIRenderSystem registered in the ECS world
            }
            
            commandBuffer->End();
            m_renderAPI->SubmitCommandBuffer(commandBuffer.get());
        }
    }
    
    // Begin ImGui frame
    if (m_imguiRenderer) {
        m_imguiRenderer->NewFrame();
    }
    
    // Update input system
    Systems::Input::Input::Update();
    Systems::Input::InputManager::GetInstance().UpdateFromImGui();
    
    // Render editor UI (ImGui)
    if (m_editorUI) {
        m_editorUI->Render();
    }
    
    // Render ImGui draw data
    if (m_imguiRenderer) {
        m_imguiRenderer->Render();
    }
    
    // End frame and present
    m_renderAPI->EndFrame();
    m_renderAPI->PresentSwapChain(m_swapChain);
}

void Application::HandleEvents() {
    if (m_window) {
        m_window->PollEvents();
    }
}

void Application::InitializeScripting() {
    // Determine C# DLL path
    std::filesystem::path exePath = std::filesystem::current_path();
    std::filesystem::path dllPath = exePath / "Engine.dll";
    
    // Try alternative paths
    if (!std::filesystem::exists(dllPath)) {
        dllPath = exePath / "bin" / "Debug" / "Engine.dll";
    }
    if (!std::filesystem::exists(dllPath)) {
        dllPath = exePath / "bin" / "Release" / "Engine.dll";
    }
    
    if (std::filesystem::exists(dllPath)) {
        std::string dllPathStr = dllPath.string();
        
        // Try to initialize Mono runtime first, fallback to .NET Hosting API
        if (Scripting::MonoRuntime::Initialize(dllPathStr)) {
            Core::Log::InfoFmt("C# scripting runtime initialized (Mono): %s", dllPathStr.c_str());
        } else if (Scripting::DotNetRuntime::Initialize(dllPathStr)) {
            Core::Log::InfoFmt("C# scripting runtime initialized (.NET Hosting): %s", dllPathStr.c_str());
        } else {
            Core::Log::Warning("Failed to initialize C# scripting runtime - scripts will not run");
            Core::Log::Warning("Please ensure Mono or .NET SDK is installed");
        }
    } else {
        Core::Log::WarningFmt("C# assembly not found at: %s - scripts will not run", dllPath.string().c_str());
        Core::Log::Warning("Please build the C# project first: dotnet build Scripts/Engine/Engine.csproj");
    }
}

void Application::Shutdown() {
    if (!m_initialized) {
        return;
    }
    
    std::cout << "Shutting down Application..." << std::endl;
    
    // Shutdown physics world
    if (m_physicsWorld) {
        m_physicsWorld->Shutdown();
        m_physicsWorld.reset();
    }
    
    // Shutdown logging system
    Core::Log::Shutdown();
    
    // Shutdown audio system
    Systems::Audio::AudioManager::GetInstance().Shutdown();
    
    // Shutdown input system
    Systems::Input::Input::Shutdown();
    
    // Shutdown scripting runtime
    Scripting::MonoRuntime::Shutdown();
    Scripting::DotNetRuntime::Shutdown();
    
    // Shutdown editor UI
    if (m_editorUI) {
        m_editorUI->Shutdown();
        m_editorUI.reset();
    }
    
    // Shutdown ImGui renderer
    if (m_imguiRenderer) {
        m_imguiRenderer->Shutdown();
        m_imguiRenderer.reset();
    }
    
    // Destroy scene
    m_scene.reset();
    
    // Shutdown render API
    if (m_renderAPI) {
        // Destroy swap chain
        if (m_swapChain) {
            m_renderAPI->DestroySwapChain(m_swapChain);
            m_swapChain = nullptr;
        }
        
        m_renderAPI->Shutdown();
        m_renderAPI.reset();
    }
    
    // Destroy window
    if (m_window) {
        m_window->Destroy();
        m_window.reset();
    }
    
    // Shutdown platform
    Platform::PlatformManager::GetInstance().Shutdown();
    
    m_initialized = false;
    m_running = false;
    
    std::cout << "Application shut down" << std::endl;
}

void Application::SetScene(std::unique_ptr<Scene> scene) {
    m_scene = std::move(scene);
    if (m_editorUI && m_scene) {
        m_editorUI->SetCurrentScene(m_scene.get());
    }
    if (m_physicsWorld && m_scene) {
        m_physicsWorld->SetScene(m_scene.get());
    }
    
    // Register RenderSystem in new scene's ECS world
    if (m_scene) {
        auto renderSystem = std::make_shared<Systems::Rendering::RenderSystem>();
        m_scene->GetWorld()->RegisterSystem(renderSystem);
    }
}

Systems::Rendering::RenderSystem* Application::GetRenderSystem() {
    if (!m_scene) {
        return nullptr;
    }
    
    // Find RenderSystem in scene's ECS world
    auto* world = m_scene->GetWorld();
    if (!world) {
        return nullptr;
    }
    
    // Get all systems and find RenderSystem
    const auto& systems = world->GetAllSystems();
    for (const auto& system : systems) {
        auto* renderSystem = dynamic_cast<Systems::Rendering::RenderSystem*>(system.get());
        if (renderSystem) {
            return renderSystem;
        }
    }
    
    return nullptr;
}

} // namespace Engine
