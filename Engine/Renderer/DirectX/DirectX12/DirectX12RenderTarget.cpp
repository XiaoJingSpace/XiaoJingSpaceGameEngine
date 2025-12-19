#include "DirectX12RenderTarget.h"
#include "DirectX12RenderAPI.h"
#include "DirectX12Texture.h"
#include "DirectX12Utils.h"

namespace Engine {
namespace Renderer {
namespace DirectX12 {

DirectX12RenderTarget::DirectX12RenderTarget(DirectX12RenderAPI* api, const RenderTargetDesc& desc)
    : m_api(api)
    , m_desc(desc)
    , m_dsvHandle{}
{
    // TODO: 创建 RTV 和 DSV 描述符堆
    // 这里简化处理
}

DirectX12RenderTarget::~DirectX12RenderTarget() {
}

ITexture* DirectX12RenderTarget::GetColorTexture(uint32_t index) {
    if (index >= m_colorTextures.size()) return nullptr;
    return m_colorTextures[index].get();
}

ITexture* DirectX12RenderTarget::GetDepthTexture() {
    return m_depthTexture.get();
}

} // namespace DirectX12
} // namespace Renderer
} // namespace Engine
