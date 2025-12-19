#include "Engine/Application/Application.h"
#include <iostream>
#include <exception>

int main(int argc, char* argv[]) {
    try {
        // Create application instance
        Engine::Application app;
        
        // Initialize application
        if (!app.Initialize()) {
            std::cerr << "Failed to initialize application" << std::endl;
            return 1;
        }
        
        // Run main loop
        app.Run();
        
        // Shutdown is called automatically in destructor
        return 0;
    }
    catch (const std::exception& e) {
        std::cerr << "Exception: " << e.what() << std::endl;
        return 1;
    }
    catch (...) {
        std::cerr << "Unknown exception occurred" << std::endl;
        return 1;
    }
}
