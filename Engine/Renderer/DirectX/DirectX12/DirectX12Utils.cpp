#include "DirectX12Utils.h"

namespace Engine {
namespace Renderer {
namespace DirectX12 {

DXGI_FORMAT ToDXGIFormat(TextureFormat format) {
    switch (format) {
        case TextureFormat::R8_UNORM: return DXGI_FORMAT_R8_UNORM;
        case TextureFormat::R8_SNORM: return DXGI_FORMAT_R8_SNORM;
        case TextureFormat::R8_UINT: return DXGI_FORMAT_R8_UINT;
        case TextureFormat::R8_SINT: return DXGI_FORMAT_R8_SINT;
        case TextureFormat::RG8_UNORM: return DXGI_FORMAT_R8G8_UNORM;
        case TextureFormat::RG8_SNORM: return DXGI_FORMAT_R8G8_SNORM;
        case TextureFormat::RG16_UNORM: return DXGI_FORMAT_R16G16_UNORM;
        case TextureFormat::RG16_SNORM: return DXGI_FORMAT_R16G16_SNORM;
        case TextureFormat::RG16_FLOAT: return DXGI_FORMAT_R16G16_FLOAT;
        case TextureFormat::RGB8_UNORM: return DXGI_FORMAT_R8G8B8A8_UNORM;
        case TextureFormat::RGB8_SRGB: return DXGI_FORMAT_R8G8B8A8_UNORM_SRGB;
        case TextureFormat::RGBA8_UNORM: return DXGI_FORMAT_R8G8B8A8_UNORM;
        case TextureFormat::RGBA8_SRGB: return DXGI_FORMAT_R8G8B8A8_UNORM_SRGB;
        case TextureFormat::RGBA16_FLOAT: return DXGI_FORMAT_R16G16B16A16_FLOAT;
        case TextureFormat::RG32_FLOAT: return DXGI_FORMAT_R32G32_FLOAT;
        case TextureFormat::RGBA32_FLOAT: return DXGI_FORMAT_R32G32B32A32_FLOAT;
        case TextureFormat::D16_UNORM: return DXGI_FORMAT_D16_UNORM;
        case TextureFormat::D24_UNORM_S8_UINT: return DXGI_FORMAT_D24_UNORM_S8_UINT;
        case TextureFormat::D32_FLOAT: return DXGI_FORMAT_D32_FLOAT;
        case TextureFormat::D32_FLOAT_S8_UINT: return DXGI_FORMAT_D32_FLOAT_S8X24_UINT; // DirectX 12 uses 32+8+24 format
        case TextureFormat::BC1_UNORM: return DXGI_FORMAT_BC1_UNORM;
        case TextureFormat::BC1_SRGB: return DXGI_FORMAT_BC1_UNORM_SRGB;
        case TextureFormat::BC2_UNORM: return DXGI_FORMAT_BC2_UNORM;
        case TextureFormat::BC2_SRGB: return DXGI_FORMAT_BC2_UNORM_SRGB;
        case TextureFormat::BC3_UNORM: return DXGI_FORMAT_BC3_UNORM;
        case TextureFormat::BC3_SRGB: return DXGI_FORMAT_BC3_UNORM_SRGB;
        case TextureFormat::BC4_UNORM: return DXGI_FORMAT_BC4_UNORM;
        case TextureFormat::BC5_UNORM: return DXGI_FORMAT_BC5_UNORM;
        case TextureFormat::BC7_UNORM: return DXGI_FORMAT_BC7_UNORM;
        case TextureFormat::BC7_SRGB: return DXGI_FORMAT_BC7_UNORM_SRGB;
        default: return DXGI_FORMAT_R8G8B8A8_UNORM;
    }
}

D3D12_RESOURCE_STATES ToD3D12ResourceState(TextureUsage usage) {
    D3D12_RESOURCE_STATES state = D3D12_RESOURCE_STATE_COMMON;
    uint32_t usageFlags = static_cast<uint32_t>(usage);
    if (usageFlags & static_cast<uint32_t>(TextureUsage::RenderTarget)) state |= D3D12_RESOURCE_STATE_RENDER_TARGET;
    if (usageFlags & static_cast<uint32_t>(TextureUsage::DepthStencil)) state |= D3D12_RESOURCE_STATE_DEPTH_WRITE;
    if (usageFlags & static_cast<uint32_t>(TextureUsage::Sampled)) state |= D3D12_RESOURCE_STATE_PIXEL_SHADER_RESOURCE;
    if (usageFlags & static_cast<uint32_t>(TextureUsage::Storage)) state |= D3D12_RESOURCE_STATE_UNORDERED_ACCESS;
    return state;
}

D3D12_HEAP_TYPE ToD3D12HeapType(BufferUsage usage) {
    uint32_t usageFlags = static_cast<uint32_t>(usage);
    if (usageFlags & static_cast<uint32_t>(BufferUsage::Mapped)) {
        return D3D12_HEAP_TYPE_UPLOAD;
    }
    return D3D12_HEAP_TYPE_DEFAULT;
}

D3D12_COMPARISON_FUNC ToD3D12ComparisonFunc(CompareOp op) {
    switch (op) {
        case CompareOp::Never: return D3D12_COMPARISON_FUNC_NEVER;
        case CompareOp::Less: return D3D12_COMPARISON_FUNC_LESS;
        case CompareOp::Equal: return D3D12_COMPARISON_FUNC_EQUAL;
        case CompareOp::LessOrEqual: return D3D12_COMPARISON_FUNC_LESS_EQUAL;
        case CompareOp::Greater: return D3D12_COMPARISON_FUNC_GREATER;
        case CompareOp::NotEqual: return D3D12_COMPARISON_FUNC_NOT_EQUAL;
        case CompareOp::GreaterOrEqual: return D3D12_COMPARISON_FUNC_GREATER_EQUAL;
        case CompareOp::Always: return D3D12_COMPARISON_FUNC_ALWAYS;
        default: return D3D12_COMPARISON_FUNC_LESS;
    }
}

D3D12_BLEND ToD3D12Blend(BlendFactor factor) {
    switch (factor) {
        case BlendFactor::Zero: return D3D12_BLEND_ZERO;
        case BlendFactor::One: return D3D12_BLEND_ONE;
        case BlendFactor::SrcColor: return D3D12_BLEND_SRC_COLOR;
        case BlendFactor::OneMinusSrcColor: return D3D12_BLEND_INV_SRC_COLOR;
        case BlendFactor::DstColor: return D3D12_BLEND_DEST_COLOR;
        case BlendFactor::OneMinusDstColor: return D3D12_BLEND_INV_DEST_COLOR;
        case BlendFactor::SrcAlpha: return D3D12_BLEND_SRC_ALPHA;
        case BlendFactor::OneMinusSrcAlpha: return D3D12_BLEND_INV_SRC_ALPHA;
        case BlendFactor::DstAlpha: return D3D12_BLEND_DEST_ALPHA;
        case BlendFactor::OneMinusDstAlpha: return D3D12_BLEND_INV_DEST_ALPHA;
        default: return D3D12_BLEND_ONE;
    }
}

D3D12_BLEND_OP ToD3D12BlendOp(BlendOp op) {
    switch (op) {
        case BlendOp::Add: return D3D12_BLEND_OP_ADD;
        case BlendOp::Subtract: return D3D12_BLEND_OP_SUBTRACT;
        case BlendOp::ReverseSubtract: return D3D12_BLEND_OP_REV_SUBTRACT;
        case BlendOp::Min: return D3D12_BLEND_OP_MIN;
        case BlendOp::Max: return D3D12_BLEND_OP_MAX;
        default: return D3D12_BLEND_OP_ADD;
    }
}

D3D12_CULL_MODE ToD3D12CullMode(CullMode mode) {
    switch (mode) {
        case CullMode::None: return D3D12_CULL_MODE_NONE;
        case CullMode::Front: return D3D12_CULL_MODE_FRONT;
        case CullMode::Back: return D3D12_CULL_MODE_BACK;
        case CullMode::FrontAndBack: return D3D12_CULL_MODE_NONE;
        default: return D3D12_CULL_MODE_BACK;
    }
}

D3D12_FILL_MODE ToD3D12FillMode(PolygonMode mode) {
    switch (mode) {
        case PolygonMode::Fill: return D3D12_FILL_MODE_SOLID;
        case PolygonMode::Line: return D3D12_FILL_MODE_WIREFRAME;
        case PolygonMode::Point: return D3D12_FILL_MODE_SOLID;
        default: return D3D12_FILL_MODE_SOLID;
    }
}

D3D12_FILTER ToD3D12Filter(FilterMode minFilter, FilterMode magFilter, FilterMode mipFilter) {
    if (minFilter == FilterMode::Nearest && magFilter == FilterMode::Nearest && mipFilter == FilterMode::Nearest) {
        return D3D12_FILTER_MIN_MAG_MIP_POINT;
    } else if (minFilter == FilterMode::Linear && magFilter == FilterMode::Linear && mipFilter == FilterMode::Linear) {
        return D3D12_FILTER_MIN_MAG_MIP_LINEAR;
    } else {
        return D3D12_FILTER_MIN_MAG_LINEAR_MIP_POINT;
    }
}

D3D12_TEXTURE_ADDRESS_MODE ToD3D12AddressMode(WrapMode mode) {
    switch (mode) {
        case WrapMode::Repeat: return D3D12_TEXTURE_ADDRESS_MODE_WRAP;
        case WrapMode::ClampToEdge: return D3D12_TEXTURE_ADDRESS_MODE_CLAMP;
        case WrapMode::ClampToBorder: return D3D12_TEXTURE_ADDRESS_MODE_BORDER;
        case WrapMode::MirroredRepeat: return D3D12_TEXTURE_ADDRESS_MODE_MIRROR;
        default: return D3D12_TEXTURE_ADDRESS_MODE_WRAP;
    }
}

D3D_PRIMITIVE_TOPOLOGY ToD3D12PrimitiveTopology(PrimitiveType type) {
    switch (type) {
        case PrimitiveType::Points: return D3D_PRIMITIVE_TOPOLOGY_POINTLIST;
        case PrimitiveType::Lines: return D3D_PRIMITIVE_TOPOLOGY_LINELIST;
        case PrimitiveType::LineStrip: return D3D_PRIMITIVE_TOPOLOGY_LINESTRIP;
        case PrimitiveType::Triangles: return D3D_PRIMITIVE_TOPOLOGY_TRIANGLELIST;
        case PrimitiveType::TriangleStrip: return D3D_PRIMITIVE_TOPOLOGY_TRIANGLESTRIP;
        case PrimitiveType::TriangleFan: return D3D_PRIMITIVE_TOPOLOGY_TRIANGLELIST;
        default: return D3D_PRIMITIVE_TOPOLOGY_TRIANGLELIST;
    }
}

uint32_t GetFormatBytesPerPixel(TextureFormat format) {
    switch (format) {
        case TextureFormat::R8_UNORM:
        case TextureFormat::R8_SNORM:
        case TextureFormat::R8_UINT:
        case TextureFormat::R8_SINT:
            return 1;
        case TextureFormat::RG8_UNORM:
        case TextureFormat::RG8_SNORM:
        case TextureFormat::RG16_UNORM:
        case TextureFormat::RG16_SNORM:
        case TextureFormat::RG16_FLOAT:
            return 2;
        case TextureFormat::RGB8_UNORM:
        case TextureFormat::RGB8_SRGB:
            return 3;
        case TextureFormat::RGBA8_UNORM:
        case TextureFormat::RGBA8_SRGB:
        case TextureFormat::RGBA16_FLOAT:
            return 4;
        case TextureFormat::RG32_FLOAT:
            return 8;
        case TextureFormat::RGBA32_FLOAT:
            return 16;
        case TextureFormat::D16_UNORM:
            return 2;
        case TextureFormat::D24_UNORM_S8_UINT:
        case TextureFormat::D32_FLOAT:
            return 4;
        case TextureFormat::D32_FLOAT_S8_UINT:
            return 5; // 32-bit depth + 8-bit stencil
        case TextureFormat::BC1_UNORM:
        case TextureFormat::BC1_SRGB:
        case TextureFormat::BC4_UNORM:
            return 0; // Compressed formats - bytes per pixel varies
        case TextureFormat::BC2_UNORM:
        case TextureFormat::BC2_SRGB:
        case TextureFormat::BC3_UNORM:
        case TextureFormat::BC3_SRGB:
        case TextureFormat::BC5_UNORM:
        case TextureFormat::BC7_UNORM:
        case TextureFormat::BC7_SRGB:
            return 0; // Compressed formats - bytes per pixel varies
        default:
            return 4; // Default to RGBA8
    }
}

} // namespace DirectX12
} // namespace Renderer
} // namespace Engine
