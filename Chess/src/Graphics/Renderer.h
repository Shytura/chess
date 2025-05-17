// Renderer.h
#pragma once

#include <memory>
#include <string>
#include <string_view>
#include <unordered_map> // Include for map

#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>

#include "Texture.h"     // Assuming Texture.h exists
#include "SubTexture.h"  // Assuming SubTexture.h exists

// Forward declarations if needed (if Texture/SubTexture are in the same namespace)
// class Texture;
// class SubTexture;

namespace Renderer {

    /**
     * @brief Initializes the renderer.
     * Must be called before any drawing operations.
     * @param projection The projection matrix to use.
     * @param vert Path or source for the vertex shader.
     * @param frag Path or source for the fragment shader.
     */
    void Init(const glm::mat4& projection, std::string_view vert, std::string_view frag);

    /**
     * @brief Cleans up renderer resources.
     * Consider using RAII (unique_ptr) to manage resources automatically instead of manual cleanup.
     * The current destructor handles heap allocations, smart pointers handle the rest.
     */
    // No explicit Shutdown needed if using smart pointers correctly,
    // but the destructor handles the raw arrays.
    // void Shutdown(); // Optional

    // Destructor provided in the original code handles raw arrays
    // ~Renderer(); // This seems wrong for a namespace, maybe make Renderer a class?
                  // Assuming the original code meant this conceptually or it's managed elsewhere.

    /**
     * @brief Gets the current OpenGL version string.
     */
    const char* GetOpenGLVersion();

    /**
     * @brief Gets the current projection matrix.
     */
    const glm::mat4& GetProjectionMatrix();

    /**
     * @brief Updates the projection matrix used by the renderer.
     * @param projection The new projection matrix.
     */
    void UpdateProjectionMatrix(const glm::mat4& projection);

    /**
     * @brief Clears the screen with the specified colour.
     * @param colour The clear colour (RGBA).
     */
    void ClearScreen(glm::vec4 colour = { 0.1f, 0.1f, 0.1f, 1.0f });

    /**
     * @brief Flushes the current batch of draw calls.
     * Sends queued geometry to the GPU. Automatically called when the batch is full.
     */
    void Flush();

    /**
     * @brief Draws a solid coloured rectangle.
     * @param position The center position of the rectangle (x, y, z).
     * @param size The width and height of the rectangle.
     * @param colour The colour of the rectangle (RGBA).
     */
    void DrawRect(const glm::vec3& position, const glm::vec2& size, const glm::vec4& colour);

    /**
     * @brief Draws a textured rectangle.
     * @param position The center position of the rectangle (x, y, z).
     * @param size The width and height of the rectangle.
     * @param texture The texture to apply.
     */
    void DrawRect(const glm::vec3& position, const glm::vec2& size, const std::shared_ptr<Texture>& texture);

    /**
     * @brief Draws a rectangle using a sub-region of a texture.
     * @param position The center position of the rectangle (x, y, z).
     * @param size The width and height of the rectangle.
     * @param subTexture The sub-texture region to use.
     */
    void DrawRect(const glm::vec3& position, const glm::vec2& size, const std::shared_ptr<SubTexture>& subTexture);


    /**
     * @brief Draws a solid coloured rectangle using a transformation matrix.
     * @param transform The transformation matrix (includes position, rotation, scale).
     * @param colour The colour of the rectangle (RGBA).
     */
    void DrawRect(const glm::mat4& transform, const glm::vec4& colour);

    /**
     * @brief Draws a textured rectangle using a transformation matrix and custom texture coordinates.
     * @param transform The transformation matrix.
     * @param colour The tint colour (RGBA). Multiplied with texture colour.
     * @param texture The texture to apply.
     * @param textureCoords Pointer to an array of 4 glm::vec2 texture coordinates (bottom-left, bottom-right, top-right, top-left).
     */
    void DrawRect(const glm::mat4& transform, const glm::vec4& colour, const std::shared_ptr<Texture>& texture, const glm::vec2* textureCoords);

    // --- Text Rendering Additions ---

    /**
     * @brief Initializes the font atlas for text rendering.
     * @param fontTexturePath Path to the font atlas texture image.
     * @param gridWidth Number of glyphs horizontally in the atlas grid.
     * @param gridHeight Number of glyphs vertically in the atlas grid.
     * @param characters A string containing all characters in the atlas, in grid order (left-to-right, top-to-bottom).
     */
    void InitFontAtlas(const uint8_t* atlasData, size_t atlasDataSize, int gridWidth, int gridHeight, const std::string& characters);

    /**
     * @brief Draws a single character.
     * Requires InitFontAtlas to be called first.
     * @param c The character to draw.
     * @param position The bottom-left position of the character quad.
     * @param color The color/tint of the character.
     * @param scale The size multiplier for the character (default character quad is 1x1).
     */
    void DrawChar(char c, const glm::vec3& position, const glm::vec4& color, float scale = 1.0f);

    /**
     * @brief Draws a string of text.
     * Requires InitFontAtlas to be called first.
     * @param text The string to draw.
     * @param position The bottom-left position of the first character.
     * @param color The color/tint of the text.
     * @param scale The size multiplier for the characters.
     * @param kerning Spacing adjustment between characters (can be negative). Default assumes monospaced based on scale.
     */
    void DrawString(const std::string& text, glm::vec3 position, const glm::vec4& color, float scale = 1.0f, float kerning = 0.0f);


} // namespace Renderer