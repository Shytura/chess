#include "UIManager.h"
#include "Graphics/Renderer.h"
#include <imgui.h>
#include <backends/imgui_impl_glfw.h>
#include <backends/imgui_impl_opengl3.h>
#include <cmath>
#include <GLFW/glfw3.h>
#include <Chess/Move.h>
#include "Resources.h"
#include "GameStateManager.h"
#include "WindowManager.h"

#include <glm/glm.hpp>
#include <glm/gtc/type_ptr.hpp>
#include <unistd.h>
#include <libgen.h>

#include "Graphics/DebugContext.h"
#include "Graphics/Texture.h"
#include "Graphics/Framebuffer.h"
#include "ClockManager.h"

#include "Application.h"

#include "Utility/FileDialog.h"


/**
 * @brief Converts a glm::vec4 color to ImU32 format 
 * 
*/
ImU32 UIManager::ToImU32(const glm::vec4& colour) {
    
    return IM_COL32( static_cast<int>(colour.r * 255), static_cast<int>(colour.g * 255), static_cast<int>(colour.b * 255), static_cast<int>(colour.a * 255));
}
/**
 * @brief Converts a hexadecimal color value to a normalized RGBA color.
 *
 * This function takes a 32-bit unsigned integer representing a color in hexadecimal format
 * (0xRRGGBBAA) and converts it to a normalized RGBA color vector.
 *
 * @param colour The hexadecimal color value (0xRRGGBBAA).
 * @return A glm::vec4 containing the normalized RGBA color components.
 */
static glm::vec4 HexToColour(uint32_t colour) {
    static constexpr float normalise = 1.0f / 255.0f;
    uint8_t r = (colour & 0xff000000) >> 24;
    uint8_t g = (colour & 0x00ff0000) >> 16;
    uint8_t b = (colour & 0x0000ff00) >> 8;
    uint8_t a = (colour & 0x000000ff);
    return glm::vec4{ r, g, b, a } * normalise;
}



PieceType UIManager::GetPromotionTypeFromPosition(Square square){
    glm::vec2 chesscoords  =Application::Get().m_BoardMousePosition;
    int rank = chesscoords.y + 4.0f;
    if (rank >= 4) rank = 7-rank;
    PieceType types[] = {Queen, Knight, Rook, Bishop};
    return types[rank]; 
}   

std::shared_ptr<SubTexture> UIManager::GetChessSprite(Piece p) {
    switch (p) {
    case WhitePawn:   return m_PieceTextures[11];
    case WhiteKnight: return m_PieceTextures[9];
    case WhiteBishop: return m_PieceTextures[8];
    case WhiteRook:   return m_PieceTextures[10];
    case WhiteQueen:  return m_PieceTextures[7];
    case WhiteKing:   return m_PieceTextures[6];
    case BlackPawn:   return m_PieceTextures[5];
    case BlackKnight: return m_PieceTextures[3];
    case BlackBishop: return m_PieceTextures[2];
    case BlackRook:   return m_PieceTextures[4];
    case BlackQueen:  return m_PieceTextures[1];
    case BlackKing:   return m_PieceTextures[0];
    case None:        return nullptr;
    }
    
    throw std::runtime_error("Invalid Piece enum!");
}



UIManager::UIManager(WindowManager *windowManager, GameStateManager *gameStateManager, Engine *engine) {
    m_WindowManager = windowManager;
    m_GameStateManager = gameStateManager;
   
}

UIManager::~UIManager() {
    // ImGui bereinigen
    ImGui_ImplOpenGL3_Shutdown();
    ImGui_ImplGlfw_Shutdown();
    ImGui::DestroyContext();
}

void UIManager::Init() {
    // ImGui initialisieren
    IMGUI_CHECKVERSION();
    ImGui::CreateContext();
    ImGuiIO& io = ImGui::GetIO();
    io.ConfigFlags |= ImGuiConfigFlags_NavEnableKeyboard;
    io.ConfigFlags |= ImGuiConfigFlags_DockingEnable;
    
    // ImGui Font
    ImFontConfig fontConfig; // Create a font configuration object
    fontConfig.FontDataOwnedByAtlas = false; // Specify that the font data is not owned by the ImGui font atlas
    void* font = (void*)Resources::Fonts::Roboto::ROBOTO_REGULAR; // Get a pointer to the Roboto Regular font data
    int32_t fontSize = sizeof(Resources::Fonts::Roboto::ROBOTO_REGULAR); // Get the size of the Roboto Regular font data
    io.FontDefault = io.Fonts->AddFontFromMemoryTTF(font, fontSize, 20.0f, &fontConfig); // Add the font to ImGui and set it as the default font

    // ImGui Konfigurationsdatei
    if (!std::filesystem::exists("imgui.ini")){
        // If the settings file does not exist, load default settings from memory
        ImGui::LoadIniSettingsFromMemory(Resources::DEFAULT_IMGUI_INI);
    }
      

    // ImGui Style
    ImGui::StyleColorsDark();
    ImGuiStyle& style = ImGui::GetStyle();
    style.WindowMenuButtonPosition = ImGuiDir_None; // Remove the menu button from the window title bar
    style.GrabRounding = 4.0f; // Set the rounding radius for grab corners
    style.WindowRounding = 4.0f; // Set the rounding radius for window corners
    style.FrameRounding = 4.0f; // Set the rounding radius for frame corners
    style.WindowBorderSize = 0.0f; // Set the border size for windows to 0 (no border)
    style.PopupBorderSize = 0.0f; // Set the border size for popups to 0 (no border)
    style.ChildBorderSize = 0.0f; // Set the border size for child windows to 0 (no border)
    style.WindowMinSize = { 200.0f, 200.0f }; // Set the minimum size for windows
    
    // Platform/Renderer backends
    ImGui_ImplGlfw_InitForOpenGL(m_WindowManager->GetGLFWWindow(), true);
    ImGui_ImplOpenGL3_Init("#version 450");
    
    // Schachfiguren-Texturen laden
    // Angenommen, es gibt eine Funktion zum Laden von Texturen
    std::shared_ptr<Texture> spriteSheet = std::make_shared<Texture>(Resources::Textures::CHESS_PIECES, sizeof(Resources::Textures::CHESS_PIECES)); // Load the chess pieces texture from resources
    
    // SubTexturen für alle Figuren einrichten
    float spriteWidth = 1.0f / 6.0f;   // 6 Spalten im Spritesheet
    float spriteHeight = 1.0f / 2.0f;  // 2 Zeilen (weiß/schwarz)
    
    const float tileSize = (float)spriteSheet->GetWidth() / 6.0f; // Calculate the size of each tile in the chess pieces texture
    for (int y = 0; y < 2; y++) // Loop through the rows of the spritesheet
        for (int x = 0; x < 6; x++) // Loop through the columns of the chess pieces texture
            m_PieceTextures[y * 6 + x] = std::make_shared<SubTexture>(spriteSheet, glm::vec2(x, y), glm::vec2(tileSize)); // Create a subtexture for each chess piece and store it in the array


    m_DarkSquareColour = HexToColour(0x532A00FF); // Set the color for dark squares on the chessboard
    m_LightSquareColour = HexToColour(0xFFB160FF); // Set the color for light squares on the chessboard
    m_LegalMoveColour = { 1.0f, 0.0f, 1.0f, 0.5f }; // Set the color for legal move indicators
    m_BackgroundColour = { 0.2f, 0.2f, 0.2f, 1.0f }; // Set the background color for the application
    m_KingCheckColour = { 1.0f, 0.0f, 0.0f, 0.5f }; // Set the check color to red

    s_ShowSettingsWindow = true; // Boolean flag to show/hide the settings window
    s_ShowFENWindow = true;      // Boolean flag to show/hide the FEN window
    s_ShowEngineWindow = true;   // Boolean flag to show/hide the engine window
    s_ShowGameControlWindow = true; 
    s_ShowDatabaseWindow = true;
    //if(m_playAgainstEngine || m_gameStarted) s_ShowGameControlWindow = false;

    m_WindowManager->SetMouseButtonCallback([this](int button, int action) {
        MouseAction(button, action);
    });
}



void UIManager::BeginFrame() {
    ImGui_ImplOpenGL3_NewFrame();
    ImGui_ImplGlfw_NewFrame();
    ImGui::NewFrame();
}

void UIManager::EndFrame() {
    ImGui::Render();
    ImGui_ImplOpenGL3_RenderDrawData(ImGui::GetDrawData());
}

void UIManager::RenderFrame(){
    
    
    BeginFrame();
    
    RenderMainMenu();
    RenderChessPanel();
    RenderGameControlPanel(&s_ShowGameControlWindow);
    RenderFENPanel(&s_ShowFENWindow);
    RenderDatabasePanel(&s_ShowDatabaseWindow);
    RenderSettingsPanel(&s_ShowSettingsWindow);
    RenderEnginePanel(&s_ShowEngineWindow);
   
   
    RenderGameOverDialog();
    EndFrame();

    Renderer::Flush();
}


void UIManager::EngineUpdate(const Engine::BestContinuation& c){
    Application& application = Application::Get();
    application.m_BestContinuation = c;

    Board moveTranslator(m_GameStateManager->GetBoard());

    std::ostringstream continuationText;
    for (LongAlgebraicMove m : application.m_BestContinuation.Continuation)
        continuationText << m.ToString() <<  " ";  

    application.m_BestContinuationAlgebraicMoves = continuationText.str();
}

void UIManager::MouseAction(int button, int action) {
    Square boardSquare = m_GameStateManager->GetBoardSquareFromMousePosition(Application::Get().m_BoardMousePosition);
    if(m_rotate && boardSquare!=INVALID_SQUARE) boardSquare = 63 - boardSquare;
    if(button == GLFW_MOUSE_BUTTON_LEFT){
        if (action == GLFW_PRESS){
            PieceType promotionType = Queen;
            if (m_GameStateManager->m_promotionMode) {
                promotionType = GetPromotionTypeFromPosition(boardSquare);
                m_GameStateManager->PerformMove(boardSquare,promotionType); //currently dirty fix TODO
                m_GameStateManager->CancelSelection();
                if(!m_lockRotate) m_rotate = !m_rotate;
            }else {
                m_GameStateManager->SelectPiece(boardSquare);
            }
            
            
        }
        else if (action == GLFW_RELEASE)
        {
            bool movePerformed = m_GameStateManager->PerformMove(boardSquare);
            if(!m_GameStateManager->m_promotionMode){
                m_GameStateManager->CancelSelection();
                if(!m_lockRotate && movePerformed) m_rotate = !m_rotate;
            }
            
            
        }
        
    } else if (button == GLFW_MOUSE_BUTTON_RIGHT) {
        m_GameStateManager->CancelSelection();
    }
}

