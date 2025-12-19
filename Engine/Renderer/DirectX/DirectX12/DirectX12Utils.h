#pragma once

#include "../../RenderAPI.h"
#include <d3d12.h>
#include <dxgi.h>

namespace Engine {
namespace Renderer {
namespace DirectX12 {

/**
 * DirectX 12 工具函数
 */

// ============================================================================
// 格式转换
// ============================================================================

DXGI_FORMAT ToDXGIFormat(TextureFormat format);
D3D12_RESOURCE_STATES ToD3D12ResourceState(TextureUsage usage);
D3D12_HEAP_TYPE ToD3D12HeapType(BufferUsage usage);
D3D12_COMPARISON_FUNC ToD3D12ComparisonFunc(CompareOp op);
D3D12_BLEND ToD3D12Blend(BlendFactor factor);
D3D12_BLEND_OP ToD3D12BlendOp(BlendOp op);
D3D12_CULL_MODE ToD3D12CullMode(CullMode mode);
D3D12_FILL_MODE ToD3D12FillMode(PolygonMode mode);
D3D12_FILTER ToD3D12Filter(FilterMode minFilter, FilterMode magFilter, FilterMode mipFilter);
D3D12_TEXTURE_ADDRESS_MODE ToD3D12AddressMode(WrapMode mode);
D3D_PRIMITIVE_TOPOLOGY ToD3D12PrimitiveTopology(PrimitiveType type);
uint32_t GetFormatBytesPerPixel(TextureFormat format);

} // namespace DirectX12
} // namespace Renderer
} // namespace Engine
