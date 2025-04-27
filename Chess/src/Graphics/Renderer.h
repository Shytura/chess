#pragma once

#include "SubTexture.h"
#include "Texture.h"


#include <glm/glm.hpp>

class Renderer {
public:
    static void Init(const glm::mat4& projection, std::string_view vert, std::string_view frag);

    static const char* GetOpenGLVersion();

    Renderer() = delete;
    Renderer(const Renderer&) = delete;
    Renderer(Renderer&&) = delete;
    ~Renderer();

    Renderer& operator=(const Renderer&) = delete;
    Renderer& operator=(Renderer&&) = delete;

    static const glm::mat4& GetProjectionMatrix();

    /**
     * @brief Updates the projection matrix used by the renderer.
     * 
     * A projection matrix scales coordinates of the chess board so 
     * that it is displayed correctly in the window. This is essential 
     * for ensuring that the rendered scene matches the expected 
     * perspective and dimensions, providing a correct visual representation.
     * 
     * By updating the projection matrix, we can adapt to changes in the 
     * window size or aspect ratio, ensuring that the chess board remains 
     * properly scaled and centered. This is particularly important for 
     * maintaining a consistent user experience across different screen 
     * resolutions and window sizes.
     * 
     * @param projection The new projection matrix to be used.
     */
    static void UpdateProjectionMatrix(const glm::mat4& projection);

    /**
     * @brief Draws a rectangle at specified position with the given size and color.
     * 
     * This function renders a rectangle at the specified position with the given size and colour.
     * 
     * @param position The position of the rectangle's bottom-left corner in 3D space.
     * @param size The width and height of the rectangle.
     * @param colour The colour of the rectangle in RGBA format.
     */
    static void DrawRect(const glm::vec3& position, const glm::vec2& size, const glm::vec4& colour);
    /**
     * @brief Draws a rectangle at the specified position with the given size and texture.
     * 
     * @param position The position of the rectangle in 3D space.
     * @param size The size of the rectangle.
     * @param texture A shared pointer to the texture to be applied to the rectangle.
     */
    static void DrawRect(const glm::vec3& position, const glm::vec2& size, const std::shared_ptr<Texture>& texture);
    
     /**
     * @brief Draws a rectangle at the specified position with the given size and subtexture.
     * 
     * @param position The position of the rectangle in 3D space.
     * @param size The size of the rectangle.
     * @param texture A shared pointer to the subtexture to be applied to the rectangle.
     */
    static void DrawRect(const glm::vec3& position, const glm::vec2& size, const std::shared_ptr<SubTexture>& subTexture);

    /**
     * @brief Draws a rectangle with the specified transformation and color.
     * 
     * This static method renders a rectangle using the provided transformation matrix
     * and color vector. The transformation matrix determines the position, rotation,
     * and scale of the rectangle, while the color vector specifies the color in RGBA format.
     * 
     * @param transform A 4x4 matrix representing the transformation to be applied to the rectangle.
     * @param colour A vector representing the color of the rectangle in RGBA format.
     */
    static void DrawRect(const glm::mat4& transform, const glm::vec4& colour);
    /**
     * @brief Draws a rectangle with the specified transformation, color, texture, and texture coordinates.
     * 
     * @param transform The transformation matrix to apply to the rectangle.
     * @param colour The color to apply to the rectangle.
     * @param texture The texture to apply to the rectangle.
     * @param textureCoords The texture coordinates to apply to the rectangle.
     */
    static void DrawRect(const glm::mat4& transform, const glm::vec4& colour, const std::shared_ptr<Texture>& texture, const glm::vec2* textureCoords);

    /**
     * @brief Flushes the current rendering pipeline.
     * 
     * This function forces the renderer to process all pending commands
     * and clear the current state. It is typically used to ensure that
     * all rendering operations are completed and the output is up-to-date.
     */
    static void Flush();
    
    /**
     * @brief Clears the screen with the specified colour.
     * 
     * This static method fills the entire screen with the given colour.
     * 
     * @param colour The RGBA colour value to clear the screen with. 
     *               Each component should be in the range [0.0, 1.0].
     */
    static void ClearScreen(glm::vec4 colour);

    static void InitFontAtlas(const std::string& fontTexturePath);
    static void DrawChar(char c, const glm::vec3& position, const glm::vec4& color, float scale);
};
