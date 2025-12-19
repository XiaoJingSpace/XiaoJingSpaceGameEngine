#include "DirectX11RenderAPI.h"
#include "DirectX11Utils.h"
#include "DirectX11Texture.h"
#include "DirectX11Buffer.h"
#include "DirectX11Shader.h"
#include "DirectX11RenderTarget.h"
#include "DirectX11PipelineState.h"
#include "DirectX11DescriptorSet.h"
#include "DirectX11CommandBuffer.h"
#include <iostream>
#include <stdexcept>

#ifdef _WIN32
#include <windows.h>
#endif

namespace Engine {
namespace Renderer {
namespace DirectX11 {

DirectX11RenderAPI::DirectX11RenderAPI()
    : m_initialized(false)
    , m_context(nullptr)
    , m_featureLevel(D3D_FEATURE_LEVEL_11_0)
{
    m_frameStats = {};
}

DirectX11RenderAPI::~DirectX11RenderAPI() {
    Shutdown();
}

bool DirectX11RenderAPI::Initialize(RenderBackend backend, void* context) {
    if (m_initialized) return true;
    
    if (backend != RenderBackend::DirectX11) {
        std::cerr << "DirectX11RenderAPI: Invalid backend type" << std::endl;
        return false;
    }
    
    m_context = context;
    
    // 注意：交换链创建需要窗口句柄，这里简化处理
    // 实际应该在 CreateSwapChain 时创建
    
    std::cout << "DirectX11RenderAPI: Initialized successfully" << std::endl;
    m_initialized = true;
    return true;
}

void DirectX11RenderAPI::Shutdown() {
    m_swapChains.clear();
    
    m_immediateContext.Reset();
    m_swapChain.Reset();
    m_device.Reset();
    
    m_initialized = false;
    m_context = nullptr;
}

void DirectX11RenderAPI::BeginFrame() {
    m_frameStats = {};
}

void DirectX11RenderAPI::EndFrame() {
    // DirectX 11 不需要特殊处理
}

void DirectX11RenderAPI::WaitIdle() {
    if (m_immediateContext) {
        m_immediateContext->Flush();
    }
}

std::unique_ptr<ITexture> DirectX11RenderAPI::CreateTexture(const TextureDesc& desc) {
    return std::make_unique<DirectX11Texture>(this, desc);
}

std::unique_ptr<IBuffer> DirectX11RenderAPI::CreateBuffer(const BufferDesc& desc) {
    return std::make_unique<DirectX11Buffer>(this, desc);
}

std::unique_ptr<IShader> DirectX11RenderAPI::CreateShader(const ShaderDesc& desc) {
    return std::make_unique<DirectX11Shader>(this, desc);
}

std::unique_ptr<IRenderTarget> DirectX11RenderAPI::CreateRenderTarget(const RenderTargetDesc& desc) {
    return std::make_unique<DirectX11RenderTarget>(this, desc);
}

std::unique_ptr<IPipelineState> DirectX11RenderAPI::CreatePipelineState(
    IShader* vertexShader,
    IShader* fragmentShader,
    const BlendState& blendState,
    const DepthStencilState& depthStencilState,
    const RasterizerState& rasterizerState)
{
    auto* dx11VertexShader = dynamic_cast<DirectX11Shader*>(vertexShader);
    auto* dx11FragmentShader = dynamic_cast<DirectX11Shader*>(fragmentShader);
    
    return std::make_unique<DirectX11PipelineState>(
        this, dx11VertexShader, dx11FragmentShader,
        blendState, depthStencilState, rasterizerState
    );
}

std::unique_ptr<IDescriptorSet> DirectX11RenderAPI::CreateDescriptorSet() {
    return std::make_unique<DirectX11DescriptorSet>(this);
}

void* DirectX11RenderAPI::CreateSampler(const SamplerDesc& desc) {
    D3D11_SAMPLER_DESC samplerDesc = {};
    samplerDesc.Filter = ToD3D11Filter(desc.minFilter, desc.magFilter, desc.mipFilter);
    samplerDesc.AddressU = ToD3D11AddressMode(desc.wrapU);
    samplerDesc.AddressV = ToD3D11AddressMode(desc.wrapV);
    samplerDesc.AddressW = ToD3D11AddressMode(desc.wrapW);
    samplerDesc.MipLODBias = desc.lodBias;
    samplerDesc.MaxAnisotropy = desc.anisotropy ? static_cast<UINT>(desc.maxAnisotropy) : 1;
    samplerDesc.ComparisonFunc = ToD3D11ComparisonFunc(desc.compareOp);
    samplerDesc.BorderColor[0] = desc.borderColor[0];
    samplerDesc.BorderColor[1] = desc.borderColor[1];
    samplerDesc.BorderColor[2] = desc.borderColor[2];
    samplerDesc.BorderColor[3] = desc.borderColor[3];
    samplerDesc.MinLOD = desc.minLod;
    samplerDesc.MaxLOD = desc.maxLod;
    
    ComPtr<ID3D11SamplerState> sampler;
    if (SUCCEEDED(m_device->CreateSamplerState(&samplerDesc, sampler.GetAddressOf()))) {
        return sampler.Detach();
    }
    return nullptr;
}

void DirectX11RenderAPI::DestroySampler(void* sampler) {
    if (sampler) {
        reinterpret_cast<ID3D11SamplerState*>(sampler)->Release();
    }
}

std::unique_ptr<ICommandBuffer> DirectX11RenderAPI::CreateCommandBuffer(bool primary) {
    return std::make_unique<DirectX11CommandBuffer>(this, primary);
}

void DirectX11RenderAPI::SubmitCommandBuffer(ICommandBuffer* commandBuffer, void* waitSemaphore, void* signalSemaphore) {
    if (!commandBuffer) return;
    
    auto* dx11CmdBuffer = dynamic_cast<DirectX11CommandBuffer*>(commandBuffer);
    if (!dx11CmdBuffer) return;
    
    // Deferred Context: 完成命令列表并执行
    ComPtr<ID3D11CommandList> commandList = dx11CmdBuffer->Finish();
    if (commandList) {
        m_immediateContext->ExecuteCommandList(commandList.Get(), FALSE);
    }
    // Primary Context 的命令已经立即执行
}

void* DirectX11RenderAPI::CreateSwapChain(void* windowHandle, uint32_t width, uint32_t height, bool vsync) {
    SwapChainData swapChainData;
    swapChainData.width = width;
    swapChainData.height = height;
    swapChainData.vsync = vsync;
    
    CreateDeviceAndSwapChain(windowHandle, width, height, vsync);
    
    void* handle = reinterpret_cast<void*>(reinterpret_cast<uintptr_t>(windowHandle));
    m_swapChains[handle] = std::move(swapChainData);
    
    return handle;
}

void DirectX11RenderAPI::DestroySwapChain(void* swapChain) {
    m_swapChains.erase(swapChain);
}

IRenderTarget* DirectX11RenderAPI::GetSwapChainRenderTarget(void* swapChain) {
    auto it = m_swapChains.find(swapChain);
    if (it != m_swapChains.end()) {
        return it->second.renderTarget.get();
    }
    return nullptr;
}

void DirectX11RenderAPI::PresentSwapChain(void* swapChain) {
    auto it = m_swapChains.find(swapChain);
    if (it != m_swapChains.end() && m_swapChain) {
        m_swapChain->Present(it->second.vsync ? 1 : 0, 0);
    }
}

void DirectX11RenderAPI::ResizeSwapChain(void* swapChain, uint32_t width, uint32_t height) {
    auto it = m_swapChains.find(swapChain);
    if (it != m_swapChains.end()) {
        it->second.width = width;
        it->second.height = height;
        // TODO: 重新创建交换链
    }
}

void DirectX11RenderAPI::CreateDeviceAndSwapChain(void* windowHandle, uint32_t width, uint32_t height, bool vsync) {
#ifdef _WIN32
    HWND hwnd = reinterpret_cast<HWND>(windowHandle);
    if (!hwnd) return;
    
    DXGI_SWAP_CHAIN_DESC swapChainDesc = {};
    swapChainDesc.BufferCount = 2;
    swapChainDesc.BufferDesc.Width = width;
    swapChainDesc.BufferDesc.Height = height;
    swapChainDesc.BufferDesc.Format = DXGI_FORMAT_R8G8B8A8_UNORM;
    swapChainDesc.BufferUsage = DXGI_USAGE_RENDER_TARGET_OUTPUT;
    swapChainDesc.SwapEffect = DXGI_SWAP_EFFECT_FLIP_DISCARD;
    swapChainDesc.OutputWindow = hwnd;
    swapChainDesc.SampleDesc.Count = 1;
    swapChainDesc.Windowed = TRUE;
    
    D3D_FEATURE_LEVEL featureLevels[] = {
        D3D_FEATURE_LEVEL_11_1,
        D3D_FEATURE_LEVEL_11_0,
        D3D_FEATURE_LEVEL_10_1,
        D3D_FEATURE_LEVEL_10_0
    };
    
    UINT createDeviceFlags = 0;
#ifdef _DEBUG
    createDeviceFlags |= D3D11_CREATE_DEVICE_DEBUG;
#endif
    
    ComPtr<IDXGISwapChain> tempSwapChain;
    ComPtr<ID3D11Device> tempDevice;
    ComPtr<ID3D11DeviceContext> tempContext;
    
    HRESULT hr = D3D11CreateDeviceAndSwapChain(
        nullptr,
        D3D_DRIVER_TYPE_HARDWARE,
        nullptr,
        createDeviceFlags,
        featureLevels,
        ARRAYSIZE(featureLevels),
        D3D11_SDK_VERSION,
        &swapChainDesc,
        tempSwapChain.GetAddressOf(),
        tempDevice.GetAddressOf(),
        &m_featureLevel,
        tempContext.GetAddressOf()
    );
    
    if (FAILED(hr)) {
        std::cerr << "Failed to create D3D11 device and swap chain!" << std::endl;
        return;
    }
    
    tempDevice.As(&m_device);
    tempContext.As(&m_immediateContext);
    tempSwapChain.As(&m_swapChain);
#endif
}

std::string DirectX11RenderAPI::GetGPUName() const {
    if (!m_device) return "Unknown";
    
    ComPtr<IDXGIDevice> dxgiDevice;
    if (FAILED(m_device.As(&dxgiDevice))) {
        return "Unknown";
    }
    
    ComPtr<IDXGIAdapter> adapter;
    if (FAILED(dxgiDevice->GetAdapter(adapter.GetAddressOf()))) {
        return "Unknown";
    }
    
    DXGI_ADAPTER_DESC desc;
    if (FAILED(adapter->GetDesc(&desc))) {
        return "Unknown";
    }
    
#ifdef _WIN32
    char name[256];
    WideCharToMultiByte(CP_UTF8, 0, desc.Description, -1, name, sizeof(name), nullptr, nullptr);
    return std::string(name);
#else
    return "Unknown";
#endif
}

std::string DirectX11RenderAPI::GetDriverVersion() const {
    return "DirectX 11.0";
}

uint32_t DirectX11RenderAPI::GetMaxTextureSize() const {
    if (!m_device) return 0;
    
    D3D11_FEATURE_DATA_D3D11_OPTIONS options;
    if (SUCCEEDED(m_device->CheckFeatureSupport(D3D11_FEATURE_D3D11_OPTIONS, &options, sizeof(options)))) {
        return 16384; // D3D11 最大纹理尺寸
    }
    return 8192;
}

uint32_t DirectX11RenderAPI::GetMaxUniformBufferSize() const {
    return 65536; // D3D11 Constant Buffer 最大 64KB
}

IRenderAPI::FrameStats DirectX11RenderAPI::GetFrameStats() const {
    return m_frameStats;
}

} // namespace DirectX11
} // namespace Renderer
} // namespace Engine
