#include "OpenGLDescriptorSet.h"
#include "OpenGLBuffer.h"
#include "OpenGLTexture.h"
#include "OpenGLUtils.h"

namespace Engine {
namespace Renderer {
namespace OpenGL {

OpenGLDescriptorSet::OpenGLDescriptorSet() {
}

OpenGLDescriptorSet::~OpenGLDescriptorSet() {
}

void OpenGLDescriptorSet::SetUniformBuffer(uint32_t binding, IBuffer* buffer, size_t offset, size_t range) {
    if (!buffer) {
        m_uniformBuffers.erase(binding);
        return;
    }
    
    UniformBufferBinding bindingInfo;
    bindingInfo.buffer = buffer;
    bindingInfo.offset = offset;
    bindingInfo.range = range;
    m_uniformBuffers[binding] = bindingInfo;
}

void OpenGLDescriptorSet::SetStorageBuffer(uint32_t binding, IBuffer* buffer, size_t offset, size_t range) {
    if (!buffer) {
        m_storageBuffers.erase(binding);
        return;
    }
    
    UniformBufferBinding bindingInfo;
    bindingInfo.buffer = buffer;
    bindingInfo.offset = offset;
    bindingInfo.range = range;
    m_storageBuffers[binding] = bindingInfo;
}

void OpenGLDescriptorSet::SetTexture(uint32_t binding, ITexture* texture, const SamplerDesc* sampler) {
    if (!texture) {
        m_textures.erase(binding);
        return;
    }
    
    TextureBinding bindingInfo;
    bindingInfo.texture = texture;
    if (sampler) {
        bindingInfo.sampler = std::make_unique<SamplerDesc>(*sampler);
    }
    // Use emplace or insert with move to avoid copy assignment
    auto it = m_textures.find(binding);
    if (it != m_textures.end()) {
        it->second = std::move(bindingInfo);
    } else {
        m_textures.emplace(binding, std::move(bindingInfo));
    }
}

void OpenGLDescriptorSet::SetStorageTexture(uint32_t binding, ITexture* texture) {
    if (!texture) {
        m_storageTextures.erase(binding);
        return;
    }
    
    TextureBinding bindingInfo;
    bindingInfo.texture = texture;
    // Use emplace or insert with move to avoid copy assignment
    auto it = m_storageTextures.find(binding);
    if (it != m_storageTextures.end()) {
        it->second = std::move(bindingInfo);
    } else {
        m_storageTextures.emplace(binding, std::move(bindingInfo));
    }
}

void OpenGLDescriptorSet::Bind() const {
    // 绑定 Uniform Buffers
    for (const auto& [binding, info] : m_uniformBuffers) {
        auto* glBuffer = dynamic_cast<OpenGLBuffer*>(info.buffer);
        if (glBuffer) {
            glBindBufferBase(GL_UNIFORM_BUFFER, binding, glBuffer->GetHandle());
        }
    }
    
    // 绑定 Storage Buffers
    for (const auto& [binding, info] : m_storageBuffers) {
        auto* glBuffer = dynamic_cast<OpenGLBuffer*>(info.buffer);
        if (glBuffer) {
            glBindBufferBase(GL_SHADER_STORAGE_BUFFER, binding, glBuffer->GetHandle());
        }
    }
    
    // 绑定纹理
    for (const auto& [binding, info] : m_textures) {
        auto* glTexture = dynamic_cast<OpenGLTexture*>(info.texture);
        if (glTexture) {
            glActiveTexture(GL_TEXTURE0 + binding);
            glBindTexture(glTexture->GetDesc().type == TextureType::TextureCube ? GL_TEXTURE_CUBE_MAP : GL_TEXTURE_2D, 
                         glTexture->GetHandle());
            
            // 应用采样器设置（如果提供）
            if (info.sampler) {
                GLenum target = glTexture->GetDesc().type == TextureType::TextureCube ? GL_TEXTURE_CUBE_MAP : GL_TEXTURE_2D;
                glTexParameteri(target, GL_TEXTURE_MIN_FILTER, ToGLFilterMode(info.sampler->minFilter));
                glTexParameteri(target, GL_TEXTURE_MAG_FILTER, ToGLFilterMode(info.sampler->magFilter));
                glTexParameteri(target, GL_TEXTURE_WRAP_S, ToGLWrapMode(info.sampler->wrapU));
                glTexParameteri(target, GL_TEXTURE_WRAP_T, ToGLWrapMode(info.sampler->wrapV));
            }
        }
    }
    
    // 绑定 Storage Textures
    for (const auto& [binding, info] : m_storageTextures) {
        auto* glTexture = dynamic_cast<OpenGLTexture*>(info.texture);
        if (glTexture) {
            glBindImageTexture(binding, glTexture->GetHandle(), 0, GL_FALSE, 0, GL_READ_WRITE, 
                             ToGLInternalFormat(glTexture->GetDesc().format));
        }
    }
}

} // namespace OpenGL
} // namespace Renderer
} // namespace Engine
