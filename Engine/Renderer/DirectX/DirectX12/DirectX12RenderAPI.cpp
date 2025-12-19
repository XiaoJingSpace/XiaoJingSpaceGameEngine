#include "DirectX12RenderAPI.h"
#include "DirectX12Utils.h"
#include "DirectX12Texture.h"
#include "DirectX12Buffer.h"
#include "DirectX12Shader.h"
#include "DirectX12RenderTarget.h"
#include "DirectX12PipelineState.h"
#include "DirectX12DescriptorSet.h"
#include "DirectX12CommandBuffer.h"
#include <iostream>
#include <stdexcept>

#ifdef _WIN32
#include <windows.h>
#include <dxgi1_4.h>
#endif

namespace Engine {
namespace Renderer {
namespace DirectX12 {

DirectX12RenderAPI::DirectX12RenderAPI()
    : m_initialized(false)
    , m_context(nullptr)
    , m_frameIndex(0)
    , m_frameCount(2)
{
    m_frameStats = {};
}

DirectX12RenderAPI::~DirectX12RenderAPI() {
    Shutdown();
}

bool DirectX12RenderAPI::Initialize(RenderBackend backend, void* context) {
    if (m_initialized) return true;
    
    if (backend != RenderBackend::DirectX12) {
        ::std::cerr << "DirectX12RenderAPI: Invalid backend type" << ::std::endl;
        return false;
    }
    
    m_context = context;
    
    try {
        CreateDevice();
        CreateCommandQueue();
        CreateCommandAllocator();
        
        ::std::cout << "DirectX12RenderAPI: Initialized successfully" << ::std::endl;
        m_initialized = true;
        return true;
    } catch (const ::std::exception& e) {
        ::std::cerr << "DirectX12RenderAPI: Initialization failed: " << e.what() << ::std::endl;
        return false;
    }
}

void DirectX12RenderAPI::Shutdown() {
    if (m_commandQueue) {
        m_commandQueue->Signal(nullptr, 0);
    }
    
    m_swapChains.clear();
    
    m_commandAllocator.Reset();
    m_commandQueue.Reset();
    m_swapChain.Reset();
    m_device.Reset();
    
    m_initialized = false;
    m_context = nullptr;
}

void DirectX12RenderAPI::CreateDevice() {
#ifdef _WIN32
    UINT dxgiFactoryFlags = 0;
#ifdef _DEBUG
    ComPtr<ID3D12Debug> debugController;
    if (SUCCEEDED(D3D12GetDebugInterface(IID_PPV_ARGS(&debugController)))) {
        debugController->EnableDebugLayer();
        dxgiFactoryFlags |= DXGI_CREATE_FACTORY_DEBUG;
    }
#endif
    
    ComPtr<IDXGIFactory4> factory;
    CreateDXGIFactory2(dxgiFactoryFlags, IID_PPV_ARGS(&factory));
    
    ComPtr<IDXGIAdapter1> adapter;
    for (UINT adapterIndex = 0; DXGI_ERROR_NOT_FOUND != factory->EnumAdapters1(adapterIndex, &adapter); ++adapterIndex) {
        DXGI_ADAPTER_DESC1 desc;
        adapter->GetDesc1(&desc);
        
        if (desc.Flags & DXGI_ADAPTER_FLAG_SOFTWARE) {
            continue;
        }
        
        if (SUCCEEDED(D3D12CreateDevice(adapter.Get(), D3D_FEATURE_LEVEL_11_0, _uuidof(ID3D12Device), nullptr))) {
            break;
        }
    }
    
    if (FAILED(D3D12CreateDevice(adapter.Get(), D3D_FEATURE_LEVEL_11_0, IID_PPV_ARGS(&m_device)))) {
        throw std::runtime_error("Failed to create D3D12 device!");
    }
#endif
}

void DirectX12RenderAPI::CreateCommandQueue() {
    D3D12_COMMAND_QUEUE_DESC queueDesc = {};
    queueDesc.Flags = D3D12_COMMAND_QUEUE_FLAG_NONE;
    queueDesc.Type = D3D12_COMMAND_LIST_TYPE_DIRECT;
    
    if (FAILED(m_device->CreateCommandQueue(&queueDesc, IID_PPV_ARGS(&m_commandQueue)))) {
        throw std::runtime_error("Failed to create command queue!");
    }
}

void DirectX12RenderAPI::CreateCommandAllocator() {
    if (FAILED(m_device->CreateCommandAllocator(D3D12_COMMAND_LIST_TYPE_DIRECT, IID_PPV_ARGS(&m_commandAllocator)))) {
        throw std::runtime_error("Failed to create command allocator!");
    }
}

void DirectX12RenderAPI::BeginFrame() {
    m_frameStats = {};
}

void DirectX12RenderAPI::EndFrame() {
    m_frameIndex = (m_frameIndex + 1) % m_frameCount;
}

void DirectX12RenderAPI::WaitIdle() {
    if (m_commandQueue) {
        ComPtr<ID3D12Fence> fence;
        m_device->CreateFence(0, D3D12_FENCE_FLAG_NONE, IID_PPV_ARGS(&fence));
        
        UINT64 fenceValue = 1;
        m_commandQueue->Signal(fence.Get(), fenceValue);
        
        if (fence->GetCompletedValue() < fenceValue) {
            HANDLE eventHandle = CreateEvent(nullptr, FALSE, FALSE, nullptr);
            fence->SetEventOnCompletion(fenceValue, eventHandle);
            WaitForSingleObject(eventHandle, INFINITE);
            CloseHandle(eventHandle);
        }
    }
}

std::unique_ptr<ITexture> DirectX12RenderAPI::CreateTexture(const TextureDesc& desc) {
    return std::make_unique<DirectX12Texture>(this, desc);
}

std::unique_ptr<IBuffer> DirectX12RenderAPI::CreateBuffer(const BufferDesc& desc) {
    return std::make_unique<DirectX12Buffer>(this, desc);
}

std::unique_ptr<IShader> DirectX12RenderAPI::CreateShader(const ShaderDesc& desc) {
    return std::make_unique<DirectX12Shader>(this, desc);
}

std::unique_ptr<IRenderTarget> DirectX12RenderAPI::CreateRenderTarget(const RenderTargetDesc& desc) {
    return std::make_unique<DirectX12RenderTarget>(this, desc);
}

std::unique_ptr<IPipelineState> DirectX12RenderAPI::CreatePipelineState(
    IShader* vertexShader,
    IShader* fragmentShader,
    const BlendState& blendState,
    const DepthStencilState& depthStencilState,
    const RasterizerState& rasterizerState)
{
    auto* dx12VertexShader = dynamic_cast<DirectX12Shader*>(vertexShader);
    auto* dx12FragmentShader = dynamic_cast<DirectX12Shader*>(fragmentShader);
    
    return std::make_unique<DirectX12PipelineState>(
        this, dx12VertexShader, dx12FragmentShader,
        blendState, depthStencilState, rasterizerState
    );
}

std::unique_ptr<IDescriptorSet> DirectX12RenderAPI::CreateDescriptorSet() {
    return std::make_unique<DirectX12DescriptorSet>(this);
}

void* DirectX12RenderAPI::CreateSampler(const SamplerDesc& desc) {
    // DirectX 12 采样器在描述符堆中管理
    return nullptr;
}

void DirectX12RenderAPI::DestroySampler(void* sampler) {
    // DirectX 12 采样器在描述符堆中管理
}

std::unique_ptr<ICommandBuffer> DirectX12RenderAPI::CreateCommandBuffer(bool primary) {
    return std::make_unique<DirectX12CommandBuffer>(this, primary);
}

void DirectX12RenderAPI::SubmitCommandBuffer(ICommandBuffer* commandBuffer, void* waitSemaphore, void* signalSemaphore) {
    if (!commandBuffer) return;
    
    auto* dx12CmdBuffer = dynamic_cast<DirectX12CommandBuffer*>(commandBuffer);
    if (!dx12CmdBuffer || !dx12CmdBuffer->IsRecording()) return;
    
    ID3D12CommandList* cmdList = dx12CmdBuffer->GetCommandList();
    m_commandQueue->ExecuteCommandLists(1, &cmdList);
}

void* DirectX12RenderAPI::CreateSwapChain(void* windowHandle, uint32_t width, uint32_t height, bool vsync) {
    SwapChainData swapChainData;
    swapChainData.width = width;
    swapChainData.height = height;
    swapChainData.vsync = vsync;
    
    CreateSwapChainInternal(swapChainData, windowHandle, width, height, vsync);
    
    void* handle = reinterpret_cast<void*>(reinterpret_cast<uintptr_t>(windowHandle));
    m_swapChains[handle] = std::move(swapChainData);
    
    return handle;
}

void DirectX12RenderAPI::DestroySwapChain(void* swapChain) {
    m_swapChains.erase(swapChain);
}

IRenderTarget* DirectX12RenderAPI::GetSwapChainRenderTarget(void* swapChain) {
    auto it = m_swapChains.find(swapChain);
    if (it != m_swapChains.end()) {
        return it->second.renderTargetWrapper.get();
    }
    return nullptr;
}

void DirectX12RenderAPI::PresentSwapChain(void* swapChain) {
    auto it = m_swapChains.find(swapChain);
    if (it != m_swapChains.end() && m_swapChain) {
        m_swapChain->Present(it->second.vsync ? 1 : 0, 0);
    }
}

void DirectX12RenderAPI::ResizeSwapChain(void* swapChain, uint32_t width, uint32_t height) {
    auto it = m_swapChains.find(swapChain);
    if (it != m_swapChains.end()) {
        it->second.width = width;
        it->second.height = height;
        CreateSwapChainInternal(it->second, nullptr, width, height, it->second.vsync);
    }
}

void DirectX12RenderAPI::CreateSwapChainInternal(SwapChainData& swapChainData, void* windowHandle, uint32_t width, uint32_t height, bool vsync) {
#ifdef _WIN32
    // TODO: 完整实现交换链创建
    // 需要创建 DXGI Factory、SwapChain、RTV 描述符堆等
#endif
}

std::string DirectX12RenderAPI::GetGPUName() const {
    if (!m_device) return "Unknown";
    
    // TODO: 查询 GPU 名称
    return "DirectX 12 GPU";
}

std::string DirectX12RenderAPI::GetDriverVersion() const {
    return "DirectX 12.0";
}

uint32_t DirectX12RenderAPI::GetMaxTextureSize() const {
    return 16384; // D3D12 最大纹理尺寸
}

uint32_t DirectX12RenderAPI::GetMaxUniformBufferSize() const {
    return 65536; // D3D12 Constant Buffer 最大 64KB
}

IRenderAPI::FrameStats DirectX12RenderAPI::GetFrameStats() const {
    return m_frameStats;
}

} // namespace DirectX12
} // namespace Renderer
} // namespace Engine
