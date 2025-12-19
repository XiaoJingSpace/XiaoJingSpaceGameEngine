#pragma once

#include "../../RenderAPI.h"
#include <d3d11.h>
#include <dxgi.h>

namespace Engine {
namespace Renderer {
namespace DirectX11 {

/**
 * DirectX 11 工具函数
 */

// ============================================================================
// 格式转换
// ============================================================================

DXGI_FORMAT ToDXGIFormat(TextureFormat format);
D3D11_USAGE ToD3D11Usage(BufferUsage usage);
UINT ToD3D11BindFlags(TextureUsage usage);
D3D11_COMPARISON_FUNC ToD3D11ComparisonFunc(CompareOp op);
D3D11_BLEND ToD3D11Blend(BlendFactor factor);
D3D11_BLEND_OP ToD3D11BlendOp(BlendOp op);
D3D11_CULL_MODE ToD3D11CullMode(CullMode mode);
D3D11_FILL_MODE ToD3D11FillMode(PolygonMode mode);
D3D11_FILTER ToD3D11Filter(FilterMode minFilter, FilterMode magFilter, FilterMode mipFilter);
D3D11_TEXTURE_ADDRESS_MODE ToD3D11AddressMode(WrapMode mode);
D3D_PRIMITIVE_TOPOLOGY ToD3D11PrimitiveTopology(PrimitiveType type);

} // namespace DirectX11
} // namespace Renderer
} // namespace Engine
