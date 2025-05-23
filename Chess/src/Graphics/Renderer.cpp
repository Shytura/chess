#include "Renderer.h"

#include "Buffer.h" // Keep existing includes
#include "Shader.h"
#include "Texture.h" // Make sure Texture is included
#include "VertexArray.h"

#include <algorithm>
#include <array>
#include <memory>
#include <vector> // Might need for textureCoords array if dynamic

#include <glad/glad.h>
#include <glm/gtc/matrix_transform.hpp>

// --- Add necessary includes ---
#include <unordered_map>
#include <stdexcept> // For exceptions if font loading fails

namespace {

    // --- Existing definitions ---
    constexpr size_t maxQuadCount = 1000; // Increased for potentially more text chars
    constexpr size_t maxVertexCount = maxQuadCount * 4;
    constexpr size_t maxIndexCount = maxQuadCount * 6;

    constexpr int32_t maxTextureCount = 32; // Ensure this is >= 1 for the font atlas + white texture

    struct Vertex {
        glm::vec4 Position;
        glm::vec4 Colour;
        glm::vec2 TexCoord;
        float TextureSlot;
    };

    constexpr std::initializer_list<VertexAttribute> s_VertexLayout = {
        { VertexAttribute::Type::Float, 4 },  // Position
        { VertexAttribute::Type::Float, 4 },  // Colour
        { VertexAttribute::Type::Float, 2 },  // Texture coordinates
        { VertexAttribute::Type::Float, 1 },  // Texture ID
    };

    std::unique_ptr<IndexBuffer> s_IndexBuffer;
    std::unique_ptr<Shader> s_Shader;
    std::unique_ptr<VertexBuffer> s_VertexBuffer;
    std::unique_ptr<VertexArray> s_VertexArray;

    Vertex* s_Vertecies = nullptr;
    Vertex* s_NextVertex = nullptr;
    // Use uint32_t for indices consistently
    uint32_t* s_Indicies = nullptr;
    uint32_t* s_NextIndex = nullptr;

    // Track textures in use for the current batch
    std::array<std::shared_ptr<Texture>, maxTextureCount> s_TexturesInBatch;
    uint32_t s_NextTextureSlot = 1;  // Slot 0 reserved for white texture / untextured

    // Base quad vertex positions (centered at origin, 1x1 size)
    constexpr std::array<glm::vec4, 4> s_RectPositions = {
        glm::vec4{ -0.5f, -0.5f, 0.0f, 1.0f }, // Bottom Left
        glm::vec4{  0.5f, -0.5f, 0.0f, 1.0f }, // Bottom Right
        glm::vec4{  0.5f,  0.5f, 0.0f, 1.0f }, // Top Right
        glm::vec4{ -0.5f,  0.5f, 0.0f, 1.0f }, // Top Left
    };

    // Indices for a single quad
    constexpr std::array<uint32_t, 6> s_QuadIndices = { 0, 1, 2, 2, 3, 0 };

    // Default texture coordinates (full texture)
    constexpr std::array<glm::vec2, 4> s_DefaultTextureCoords = {
        glm::vec2{ 0.0f, 0.0f }, // Bottom Left
        glm::vec2{ 1.0f, 0.0f }, // Bottom Right
        glm::vec2{ 1.0f, 1.0f }, // Top Right
        glm::vec2{ 0.0f, 1.0f }, // Top Left
    };

    glm::mat4 s_ProjectionMatrix(1.0f);
    glm::mat4 s_ViewMatrix(1.0f); // Add a view matrix for flexibility

    // --- Font Rendering Data ---
    std::shared_ptr<Texture> s_FontTexture = nullptr;
    // Map: character -> vec4(LeftU, TopV, RightU, BottomV)
    std::unordered_map<char, glm::vec4> s_CharUVs;
    float s_FontAtlasCellWidth = 0.0f;
    float s_FontAtlasCellHeight = 0.0f;


    // Helper function to get or assign a texture slot for the current batch
    float GetTextureSlot(const std::shared_ptr<Texture>& texture) {
        if (!texture) {
            return 0.0f; // Slot 0 for untextured/white
        }

        // Check if texture is already in the batch
        for (uint32_t i = 1; i < s_NextTextureSlot; ++i) {
            if (s_TexturesInBatch[i] == texture) {
                return static_cast<float>(i);
            }
        }

        // Texture not found, add it if there's space
        if (s_NextTextureSlot >= maxTextureCount) {
            Renderer::Flush(); // Flush if no more slots
            // After flush, slot 1 is available again
        }

        // Assign the next available slot
        float slot = static_cast<float>(s_NextTextureSlot);
        s_TexturesInBatch[s_NextTextureSlot] = texture;
        // No need to Bind here, Flush will handle binding all textures
        s_NextTextureSlot++;
        return slot;
    }

} // End anonymous namespace

// --- Renderer Implementation ---

void Renderer::Init(const glm::mat4& projection, std::string_view vert, std::string_view frag) {
    // Enable OpenGL features
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
    // Consider enabling depth testing if using Z coordinate
    // glEnable(GL_DEPTH_TEST);

    // Create resources
    s_IndexBuffer = std::make_unique<IndexBuffer>(maxIndexCount * sizeof(uint32_t));
    s_Shader = std::make_unique<Shader>(vert.data(), frag.data());
    s_VertexBuffer = std::make_unique<VertexBuffer>(maxVertexCount * sizeof(Vertex));
    s_VertexArray = std::make_unique<VertexArray>(*s_VertexBuffer, s_VertexLayout);

    // Allocate CPU-side buffers
    s_Vertecies = new Vertex[maxVertexCount];
    s_Indicies = new uint32_t[maxIndexCount];

    // Initialize pointers
    s_NextVertex = s_Vertecies;
    s_NextIndex = s_Indicies;

    // Set initial projection and view matrices
    UpdateProjectionMatrix(projection);
    s_ViewMatrix = glm::mat4(1.0f); // Initialize view matrix to identity

    // Create a white texture for untextured geometry (optional but good practice)
    // You might need a Texture constructor that takes raw data
    // uint32_t whiteTextureData = 0xffffffff;
    // s_WhiteTexture = std::make_shared<Texture>(1, 1, &whiteTextureData);
    // s_TexturesInBatch[0] = s_WhiteTexture; // Assign to slot 0 (conceptually)

    s_NextTextureSlot = 1; // Start assigning textures from slot 1

    // Setup texture sampler uniform array in the shader
    s_Shader->Bind(); // Bind shader to set uniforms
    int32_t samplers[maxTextureCount];
    for (int32_t i = 0; i < maxTextureCount; ++i) {
        samplers[i] = i;
    }
    // Ensure your Shader::SetUniform can handle arrays correctly
    // The count might need to be passed if it doesn't deduce from array size
    s_Shader->SetUniform("u_Textures", samplers, maxTextureCount);
}

// Destructor definition (if needed, depends on overall structure)
// If Renderer is just a namespace, this doesn't apply directly,
// resource cleanup happens via smart pointers and Init/Shutdown pattern or RAII class.
// Assuming the original ~Renderer() was meant conceptually for cleanup:
namespace Renderer {
    // This function would be called manually if not using a class structure
    void Shutdown() {
         delete[] s_Vertecies;
         delete[] s_Indicies;
         s_Vertecies = nullptr;
         s_NextVertex = nullptr;
         s_Indicies = nullptr;
         s_NextIndex = nullptr;

         // Smart pointers handle their own resources
         s_IndexBuffer.reset();
         s_Shader.reset();
         s_VertexBuffer.reset();
         s_VertexArray.reset();
         s_FontTexture.reset();
         s_CharUVs.clear();
         for(auto& tex : s_TexturesInBatch) {
             tex.reset();
         }
    }
} // namespace Renderer

const char* Renderer::GetOpenGLVersion() {
    return (const char*)glGetString(GL_VERSION);
}

const glm::mat4& Renderer::GetProjectionMatrix() {
    return s_ProjectionMatrix;
}

// Update MVP uniform (consider separate View matrix later if needed)
void Renderer::UpdateProjectionMatrix(const glm::mat4& projection) {
    s_ProjectionMatrix = projection;
    s_Shader->Bind(); // Bind the shader before setting uniforms
    // Assuming Model matrix is handled per-object via transform parameter
    // If you have a global view matrix:
    // glm::mat4 vp = s_ProjectionMatrix * s_ViewMatrix;
    // s_Shader->SetUniform("u_ViewProjection", vp); // Shader needs u_ViewProjection
    // Or if shader expects MVP directly and model is identity for now:
    s_Shader->SetUniform("u_MVP", s_ProjectionMatrix * s_ViewMatrix * glm::mat4(1.0f));
}

// --- Batching Logic ---

// Helper to start a new batch (reset pointers and texture slots)
void StartBatch() {
    s_NextVertex = s_Vertecies;
    s_NextIndex = s_Indicies;
    s_NextTextureSlot = 1; // Reset texture slot counter (slot 0 is reserved)
    // Clear the texture references for the new batch (except potentially slot 0 if used for white texture)
    for (uint32_t i = 1; i < maxTextureCount; ++i) {
        s_TexturesInBatch[i] = nullptr;
    }
}

void Renderer::Flush() {
    if (s_NextVertex == s_Vertecies) {
        return; // Nothing to flush
    }

    uint64_t vertexCount = s_NextVertex - s_Vertecies;
    uint64_t indexCount = s_NextIndex - s_Indicies;

    // Bind all textures used in this batch to their assigned slots
    for (uint32_t i = 1; i < s_NextTextureSlot; ++i) {
        if (s_TexturesInBatch[i]) {
            s_TexturesInBatch[i]->Bind(i); // Bind texture to slot 'i'
        }
    }

    // Bind VAO, Shader, Buffers
    s_Shader->Bind();
    // Update MVP or ViewProjection uniform if it changes per frame/batch
    // s_Shader->SetUniform("u_MVP", ...); // Or set it once outside the loop if static

    s_VertexArray->Bind();
    s_IndexBuffer->Bind();

    // Upload data for this batch
    s_VertexBuffer->SetData(s_Vertecies, vertexCount * sizeof(Vertex));
    s_IndexBuffer->SetData(s_Indicies, static_cast<uint32_t>(indexCount));

    // Draw
    glDrawElements(GL_TRIANGLES, static_cast<GLsizei>(indexCount), GL_UNSIGNED_INT, nullptr);

    // Reset for the next batch
    StartBatch();
}

// Check if batch needs flushing before adding more vertices/indices
void CheckFlush(size_t verticesToAdd, size_t indicesToAdd) {
     size_t currentVertexCount = s_NextVertex - s_Vertecies;
     size_t currentIndexCount = s_NextIndex - s_Indicies;

    if (currentVertexCount + verticesToAdd > maxVertexCount ||
        currentIndexCount + indicesToAdd > maxIndexCount)
    {
        Renderer::Flush();
    }
     // CheckFlush could also check for texture slot exhaustion if GetTextureSlot didn't handle it
}


// --- DrawRect Overloads ---

void Renderer::DrawRect(const glm::vec3& position, const glm::vec2& size, const glm::vec4& colour) {
    glm::mat4 transform = glm::translate(glm::mat4(1.0f), position)
                        * glm::scale(glm::mat4(1.0f), { size.x, size.y, 1.0f });
    DrawRect(transform, colour);
}

void Renderer::DrawRect(const glm::vec3& position, const glm::vec2& size, const std::shared_ptr<Texture>& texture) {
    glm::mat4 transform = glm::translate(glm::mat4(1.0f), position)
                        * glm::scale(glm::mat4(1.0f), { size.x, size.y, 1.0f });
    // Use default texture coordinates covering the whole texture
    DrawRect(transform, { 1.0f, 1.0f, 1.0f, 1.0f }, texture, s_DefaultTextureCoords.data());
}

void Renderer::DrawRect(const glm::vec3& position, const glm::vec2& size, const std::shared_ptr<SubTexture>& subTexture) {
     if (!subTexture || !subTexture->GetTexture()) return; // Safety check

    glm::mat4 transform = glm::translate(glm::mat4(1.0f), position)
                        * glm::scale(glm::mat4(1.0f), { size.x, size.y, 1.0f });

    DrawRect(transform, { 1.0f, 1.0f, 1.0f, 1.0f }, subTexture->GetTexture(), subTexture->GetTextureCoordinates());
}


void Renderer::DrawRect(const glm::mat4& transform, const glm::vec4& colour) {
    // Draw an untextured rectangle (using texture slot 0)
    CheckFlush(4, 6); // Check if flush is needed before adding

    float textureSlot = 0.0f; // Slot 0 for solid color (assuming shader handles slot 0 as untextured or white)
    size_t vertexCountBefore = s_NextVertex - s_Vertecies;

    for (size_t i = 0; i < 4; i++) {
        s_NextVertex->Position = transform * s_RectPositions[i];
        s_NextVertex->Colour = colour;
        s_NextVertex->TexCoord = s_DefaultTextureCoords[i]; // Can use defaults, won't be sampled if slot 0 is white
        s_NextVertex->TextureSlot = textureSlot;
        s_NextVertex++;
    }

    for (size_t i = 0; i < 6; i++) {
        *s_NextIndex = static_cast<uint32_t>(vertexCountBefore + s_QuadIndices[i]);
        s_NextIndex++;
    }
}

void Renderer::DrawRect(const glm::mat4& transform, const glm::vec4& colour, const std::shared_ptr<Texture>& texture, const glm::vec2* textureCoords) {
    if (!texture) { // Fallback to solid color if texture is null
        DrawRect(transform, colour);
        return;
    }

    CheckFlush(4, 6); // Check if flush is needed

    float textureSlot = GetTextureSlot(texture);
    // If GetTextureSlot caused a flush, need to re-evaluate textureSlot
    // The GetTextureSlot helper handles flushing if slots are full.

    size_t vertexCountBefore = s_NextVertex - s_Vertecies;

    for (size_t i = 0; i < 4; i++) {
        s_NextVertex->Position = transform * s_RectPositions[i];
        s_NextVertex->Colour = colour; // Apply tint
        s_NextVertex->TexCoord = textureCoords[i];
        s_NextVertex->TextureSlot = textureSlot;
        s_NextVertex++;
    }

    for (size_t i = 0; i < 6; i++) {
        *s_NextIndex = static_cast<uint32_t>(vertexCountBefore + s_QuadIndices[i]);
        s_NextIndex++;
    }
}

void Renderer::ClearScreen(glm::vec4 colour) {
    glClearColor(colour.r, colour.g, colour.b, colour.a);
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT); // Also clear depth buffer if depth testing is enabled
}


// --- Font Rendering Implementation ---

void Renderer::InitFontAtlas(const uint8_t* atlasData, size_t atlasDataSize, int gridWidth, int gridHeight, const std::string& characters) {
    if (gridWidth <= 0 || gridHeight <= 0) {
         throw std::runtime_error("Font atlas grid dimensions must be positive.");
    }

    s_FontTexture = std::make_shared<Texture>(atlasData, atlasDataSize);
    if (!s_FontTexture) { // Add IsLoaded() or similar to Texture
        throw std::runtime_error("Failed to load font atlas texture from embedded data!");
    }

    s_CharUVs.clear();
    s_FontAtlasCellWidth = 1.0f / static_cast<float>(gridWidth);
    s_FontAtlasCellHeight = 1.0f / static_cast<float>(gridHeight);

    int charIndex = 0;
    for (int y = 0; y < gridHeight; ++y) {
        for (int x = 0; x < gridWidth; ++x) {
            if (charIndex >= characters.length()) {
                break; // Stop if we run out of characters for the grid size
            }

            char c = characters[charIndex++];

            // Calculate UV coordinates (assuming texture origin 0,0 is bottom-left)
            float u_min = static_cast<float>(x) * s_FontAtlasCellWidth;
            float u_max = u_min + s_FontAtlasCellWidth;


            float v_min = static_cast<float>(gridHeight - 1 - y) * s_FontAtlasCellHeight;
            float v_max    = v_min + s_FontAtlasCellHeight;

            // Store as: LeftU, TopV, RightU, BottomV
            // Note: OpenGL UVs often have (0,0) bottom-left. If your image editor/loader
            // has (0,0) top-left, you might need to flip V coordinates during loading
            // or calculation here. Assuming Texture class handles loading consistently
            // with OpenGL (0,0 at bottom-left).
             s_CharUVs[c] = glm::vec4(u_min, v_max, u_max, v_min); // L, T, R, B (using Top=v_max, Bottom=v_min)
             // If V needs flipping (e.g., 0,0 is top-left in image):
             // float v_top = static_cast<float>(y) * s_FontAtlasCellHeight;
             // float v_bottom = v_top + s_FontAtlasCellHeight;
             // s_CharUVs[c] = glm::vec4(u_min, v_top, u_max, v_bottom); // L, T, R, B

        }
         if (charIndex >= characters.length()) break;
    }
}

void Renderer::DrawChar(char c, const glm::vec3& position, const glm::vec4& color, float scale) {
    if (!s_FontTexture) {
        // Log Error: Font atlas not initialized
        return;
    }

    auto it = s_CharUVs.find(c);
    if (it == s_CharUVs.end()) {
        // Character not found in atlas, maybe draw a default '?' or skip
        it = s_CharUVs.find('?'); // Try fallback
        if (it == s_CharUVs.end()) return; // Skip if '?' not found either
    }

    // Get the UV coordinates for this character (Left, Top, Right, Bottom)
    glm::vec4 uv = it->second;

    // Define the texture coordinates for the quad's vertices
    // Matches s_RectPositions order: BL, BR, TR, TL
    glm::vec2 charTexCoords[4] = {
        { uv.x, uv.w }, // Bottom Left (LeftU, BottomV)
        { uv.z, uv.w }, // Bottom Right (RightU, BottomV)
        { uv.z, uv.y }, // Top Right (RightU, TopV)
        { uv.x, uv.y }  // Top Left (LeftU, TopV)
    };

    // Calculate transform:
    // 1. Scale the 1x1 quad
    // 2. Translate so the *bottom-left* corner is at 'position'
    //    (Our base quad is centered, so translate by position + half scaled size)
    glm::vec3 centerOffset = { scale * 0.5f, scale * 0.5f, 0.0f };
    glm::mat4 transform = glm::translate(glm::mat4(1.0f), position)
                        * glm::scale(glm::mat4(1.0f), { scale, scale, 1.0f });

    // Draw the character using the textured quad function
    DrawRect(transform, color, s_FontTexture, charTexCoords);
    //DrawRect(position, {scale, scale}, color);
}

void Renderer::DrawString(const std::string& text, glm::vec3 position, const glm::vec4& color, float scale, float kerning) {
     if (!s_FontTexture) return; // Need font atlas

     glm::vec3 currentPos = position;
     kerning = -(scale*0.3);
     float advance = scale + kerning; // Horizontal distance to move for the next char

     for (char c : text) {
         if (c == '\n') {
             // Handle newline
             currentPos.x = position.x; // Reset X
             currentPos.y -= scale; // Move down by one line (adjust line height if needed)
                                     // Use -= if Y is up, += if Y is down
         } else if (c == '\t') {
             // Handle tab (e.g., advance by 4 spaces)
             currentPos.x += advance * 4.0f;
         } else if (c == ' ') {
            // Handle space
            currentPos.x += advance;
         }
         else {
             // Drawable character
             DrawChar(c, currentPos, color, scale);
             currentPos.x += advance; // Move cursor to the right
         }
     }
}