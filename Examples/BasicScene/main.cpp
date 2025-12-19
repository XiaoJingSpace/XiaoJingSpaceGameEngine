#include "BasicScene.h"
#include <Engine/Application/Application.h>

int main(int argc, char* argv[])
{
    // Initialize the engine application
    Engine::Application::Application app;
    
    // Create and run the basic scene
    BasicScene scene;
    
    if (!app.Initialize())
    {
        return -1;
    }
    
    // Set the scene as the active scene
    // Note: This is a placeholder - actual implementation depends on your Application API
    // app.SetScene(&scene);
    
    // Run the main loop
    app.Run();
    
    // Cleanup
    app.Shutdown();
    
    return 0;
}
