#include "RenderAPI.h"
#include "OpenGL/OpenGLRenderAPI.h"
#ifdef VULKAN_AVAILABLE
#include "Vulkan/VulkanRenderAPI.h"
#endif
#ifdef DIRECTX_AVAILABLE
#include "DirectX/DirectX11/DirectX11RenderAPI.h"
#include "DirectX/DirectX12/DirectX12RenderAPI.h"
#endif

namespace Engine {
namespace Renderer {

std::unique_ptr<IRenderAPI> CreateRenderAPI(RenderBackend backend) {
    switch (backend) {
        case RenderBackend::OpenGL:
            return std::make_unique<OpenGL::OpenGLRenderAPI>();
#ifdef VULKAN_AVAILABLE
        case RenderBackend::Vulkan:
            return std::make_unique<Vulkan::VulkanRenderAPI>();
#endif
#ifdef DIRECTX_AVAILABLE
        case RenderBackend::DirectX11:
            return std::make_unique<DirectX11::DirectX11RenderAPI>();
        case RenderBackend::DirectX12:
            return std::make_unique<DirectX12::DirectX12RenderAPI>();
#endif
        default:
            return nullptr;
    }
}

} // namespace Renderer
} // namespace Engine
