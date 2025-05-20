#include "Texture.h"

#define STB_IMAGE_IMPLEMENTATION
#include <stb_image.h>

#include <glad/glad.h>


GLsizei CalculateMipmapLevels(GLsizei width, GLsizei height) {
    return 1 + static_cast<GLsizei>(std::floor(std::log2(std::max(width, height))));
}
Texture::Texture(int32_t width, int32_t height) : m_Width(width), m_Height(height) {
    GLsizei levels = CalculateMipmapLevels(m_Width, m_Height);

    glCreateTextures(GL_TEXTURE_2D, 1, &m_TextureID);
    // Allocate storage for all mipmap levels
    glTextureStorage2D(m_TextureID, levels, GL_RGBA8, m_Width, m_Height);

    // Use DSA for parameters
    glTextureParameteri(m_TextureID, GL_TEXTURE_MIN_FILTER, GL_LINEAR_MIPMAP_LINEAR); // Mipmapped min filter
    glTextureParameteri(m_TextureID, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    glTextureParameteri(m_TextureID, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
    glTextureParameteri(m_TextureID, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
}

Texture::Texture(const uint8_t* data, int32_t width, int32_t height) : m_Width(width), m_Height(height) {
    GLsizei levels = CalculateMipmapLevels(m_Width, m_Height);

    glCreateTextures(GL_TEXTURE_2D, 1, &m_TextureID);
    glTextureStorage2D(m_TextureID, levels, GL_RGBA8, m_Width, m_Height); // Allocate for all levels

    glTextureParameteri(m_TextureID, GL_TEXTURE_MIN_FILTER, GL_LINEAR_MIPMAP_LINEAR);
    glTextureParameteri(m_TextureID, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    glTextureParameteri(m_TextureID, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
    glTextureParameteri(m_TextureID, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);

    if (data) {
        glTextureSubImage2D(m_TextureID, 0, 0, 0, m_Width, m_Height, GL_RGBA, GL_UNSIGNED_BYTE, data);
        glGenerateTextureMipmap(m_TextureID); // Generate mipmaps AFTER uploading base level data
    }
}

Texture::Texture(const std::filesystem::path& image) {
    stbi_set_flip_vertically_on_load(1);
    uint8_t* data = stbi_load(image.u8string().c_str(), &m_Width, &m_Height, &m_BBP, 4);

    if (!data) {
        // Handle error: throw exception, log, set a default error texture, etc.
        // For now, let's just prevent a crash if load fails.
        // You'll need to decide on proper error handling.
        m_TextureID = 0; m_Width = 0; m_Height = 0;
        // std::cerr << "Failed to load texture: " << image << std::endl;
        return;
    }
    GLsizei levels = CalculateMipmapLevels(m_Width, m_Height);


    glCreateTextures(GL_TEXTURE_2D, 1, &m_TextureID);
    glTextureStorage2D(m_TextureID, levels, GL_RGBA8, m_Width, m_Height);

    glTextureParameteri(m_TextureID, GL_TEXTURE_MIN_FILTER, GL_LINEAR_MIPMAP_LINEAR);
    glTextureParameteri(m_TextureID, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    glTextureParameteri(m_TextureID, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
    glTextureParameteri(m_TextureID, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);

    glTextureSubImage2D(m_TextureID, 0, 0, 0, m_Width, m_Height, GL_RGBA, GL_UNSIGNED_BYTE, data);
    glGenerateTextureMipmap(m_TextureID); 
    stbi_image_free(data);
}

Texture::Texture(const uint8_t* pngData, size_t size) {
    stbi_set_flip_vertically_on_load(1);
    uint8_t* data = stbi_load_from_memory(pngData, (int)size, &m_Width, &m_Height, &m_BBP, 4);

    if (!data) {
        m_TextureID = 0; m_Width = 0; m_Height = 0;
        // std::cerr << "Failed to load texture from memory." << std::endl;
        return;
    }

    GLsizei levels = CalculateMipmapLevels(m_Width, m_Height);

    glCreateTextures(GL_TEXTURE_2D, 1, &m_TextureID);
    glTextureStorage2D(m_TextureID, levels, GL_RGBA8, m_Width, m_Height);

    glTextureParameteri(m_TextureID, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
    glTextureParameteri(m_TextureID, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    glTextureParameteri(m_TextureID, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
    glTextureParameteri(m_TextureID, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);

    glTextureSubImage2D(m_TextureID, 0, 0, 0, m_Width, m_Height, GL_RGBA, GL_UNSIGNED_BYTE, data);
    glGenerateTextureMipmap(m_TextureID); // Generate mipmaps

    stbi_image_free(data);
}

Texture::~Texture() {
    glDeleteTextures(1, &m_TextureID);
}

void Texture::Bind(uint32_t slot) {
    m_Slot = slot;
    glBindTextureUnit(slot, m_TextureID);
}

void Texture::SetData(void* data) {
    glTextureSubImage2D(m_TextureID, 0, 0, 0, m_Width, m_Height, GL_RGBA, GL_UNSIGNED_BYTE, data);
}
