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
#include "Networking/NetworkManager.h"
#include "UI/EvaluationGraph.h"

#include <glm/glm.hpp>
#include <glm/gtc/type_ptr.hpp>
#include <unistd.h>
#include <libgen.h>
#include <algorithm>
#include <filesystem>

#include "Graphics/DebugContext.h"
#include "Graphics/Texture.h"
#include "Graphics/Framebuffer.h"
#include "ClockManager.h"

#include "Application.h"

#include "Utility/FileDialog.h"

#include "Enums.h"

#define LIMIT 300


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
    m_Engine = engine;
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
   
    
    // ImGui Font
    ImFontConfig fontConfig;
    fontConfig.FontDataOwnedByAtlas = false;
    void* font = (void*)Resources::Fonts::Roboto::ROBOTO_REGULAR;
    int32_t fontSize = sizeof(Resources::Fonts::Roboto::ROBOTO_REGULAR);
    

    std::filesystem::path projectFolder = Application::Get().m_executablePath;
    m_BackgroundTexture  =  std::make_shared<Texture>(projectFolder /  "resources" / "textures" / "bg.png");
    m_FontSmall = io.Fonts->AddFontFromMemoryTTF(font, fontSize, 16.0f, &fontConfig);
    m_FontMedium = io.Fonts->AddFontFromMemoryTTF(font, fontSize, 20.0f, &fontConfig);
    m_FontLarge = io.Fonts->AddFontFromMemoryTTF(font, fontSize, 24.0f, &fontConfig);
    m_FontXLarge = io.Fonts->AddFontFromMemoryTTF(font, fontSize, 28.0f, &fontConfig);
    
    io.FontDefault = m_FontMedium;
    // ImGui Konfigurationsdatei
    if (!std::filesystem::exists("imgui.ini")){
        ImGui::LoadIniSettingsFromMemory(Resources::DEFAULT_IMGUI_INI);
    }
      
    // Modern Clean Style
    ImGui::StyleColorsClassic();

    ImGuiStyle& style = ImGui::GetStyle();
    
    // Window styling
    style.WindowMenuButtonPosition = ImGuiDir_None;
    style.WindowRounding = 12.0f;
    style.WindowBorderSize = 0.0f;
    style.WindowPadding = ImVec2(20.0f, 20.0f);
    style.WindowMinSize = ImVec2(300.0f, 200.0f);
    
    // Frame styling
    style.FrameRounding = 8.0f;
    style.FrameBorderSize = 0.0f;
    style.FramePadding = ImVec2(12.0f, 8.0f);
    
    // Item styling
    style.ItemSpacing = ImVec2(12.0f, 8.0f);
    style.ItemInnerSpacing = ImVec2(8.0f, 6.0f);
    style.IndentSpacing = 25.0f;
    
    // Button styling
    style.GrabRounding = 6.0f;
    style.GrabMinSize = 12.0f;
    
    // Popup styling
    style.PopupRounding = 10.0f;
    style.PopupBorderSize = 0.0f;
    
    // Child window styling
    style.ChildRounding = 8.0f;
    style.ChildBorderSize = 0.0f;
    
    // Scrollbar styling
    style.ScrollbarRounding = 8.0f;
    style.ScrollbarSize = 14.0f;
    
    // Tab styling
    style.TabRounding = 6.0f;
    
    // Modern color scheme
    ImVec4* colors = style.Colors;
    
    // Background colors
    colors[ImGuiCol_ChildBg] = ImVec4(0.10f, 0.10f, 0.12f, 1.00f);
    colors[ImGuiCol_PopupBg] = ImVec4(0.08f, 0.08f, 0.10f, 0.95f);
    colors[ImGuiCol_FrameBg] = ImVec4(0.16f, 0.16f, 0.18f, 1.00f);
    colors[ImGuiCol_FrameBgHovered] = ImVec4(0.20f, 0.20f, 0.22f, 1.00f);
    colors[ImGuiCol_FrameBgActive] = ImVec4(0.24f, 0.24f, 0.26f, 1.00f);
    
    // Text colors
    colors[ImGuiCol_Text] = ImVec4(0.95f, 0.95f, 0.95f, 1.00f);
    colors[ImGuiCol_TextDisabled] = ImVec4(0.50f, 0.50f, 0.50f, 1.00f);
    
    // Button colors - Modern blue accent
    colors[ImGuiCol_Button] = ImVec4(0.20f, 0.25f, 0.35f, 0.50f);
    colors[ImGuiCol_ButtonHovered] = ImVec4(0.25f, 0.35f, 0.50f, 0.75f);
    colors[ImGuiCol_ButtonActive] = ImVec4(0.30f, 0.45f, 0.65f, 0.50f);

   
    // Header colors
    colors[ImGuiCol_Header] = ImVec4(0.20f, 0.25f, 0.35f, 0.80f);
    colors[ImGuiCol_HeaderHovered] = ImVec4(0.25f, 0.35f, 0.50f, 0.80f);
    colors[ImGuiCol_HeaderActive] = ImVec4(0.30f, 0.45f, 0.65f, 1.00f);
    
    // Separator
    colors[ImGuiCol_Separator] = ImVec4(0.25f, 0.25f, 0.27f, 1.00f);
    colors[ImGuiCol_SeparatorHovered] = ImVec4(0.35f, 0.40f, 0.50f, 1.00f);
    colors[ImGuiCol_SeparatorActive] = ImVec4(0.45f, 0.55f, 0.70f, 1.00f);
    
    // Check mark
    colors[ImGuiCol_CheckMark] = ImVec4(0.45f, 0.70f, 0.95f, 1.00f);
    
    // Slider colors
    colors[ImGuiCol_SliderGrab] = ImVec4(0.45f, 0.70f, 0.95f, 1.00f);
    colors[ImGuiCol_SliderGrabActive] = ImVec4(0.50f, 0.75f, 1.00f, 1.00f);
    
    // Navigation
    colors[ImGuiCol_NavHighlight] = ImVec4(0.45f, 0.70f, 0.95f, 1.00f);
    
    // Platform/Renderer backends
    ImGui_ImplGlfw_InitForOpenGL(m_WindowManager->GetGLFWWindow(), true);
    ImGui_ImplOpenGL3_Init("#version 450");
    
    // Schachfiguren-Texturen laden
    // Load chess pieces texture
    std::shared_ptr<Texture> spriteSheet = std::make_shared<Texture>(Resources::Textures::CHESS_PIECES, sizeof(Resources::Textures::CHESS_PIECES)); // Load the chess pieces texture from resources
    
    // Setup sub-textures for all pieces
    float spriteWidth = 1.0f / 6.0f;   // 6 columns in spritesheet
    float spriteHeight = 1.0f / 2.0f;  // 2 rows (white/black)
    
    const float tileSize = (float)spriteSheet->GetWidth() / 6.0f; // Calculate the size of each tile in the chess pieces texture
    for (int y = 0; y < 2; y++) // Loop through the rows of the spritesheet
        for (int x = 0; x < 6; x++) // Loop through the columns of the chess pieces texture
            m_PieceTextures[y * 6 + x] = std::make_shared<SubTexture>(spriteSheet, glm::vec2(x, y), glm::vec2(tileSize)); // Create a subtexture for each chess piece and store it in the array


    m_DarkSquareColour = HexToColour(0x532A00FF); // Set the color for dark squares on the chessboard
    m_LightSquareColour = HexToColour(0xFFB160FF); // Set the color for light squares on the chessboard
    m_LegalMoveColour = { 1.0f, 0.0f, 1.0f, 0.5f }; // Set the color for legal move indicators
    m_BackgroundColour = { 0.06f, 0.06f, 0.08f, 1.0f }; // Darker, more modern background
    m_KingCheckColour = { 1.0f, 0.0f, 0.0f, 0.5f }; // Set the check color to red

    s_ShowSettingsWindow = false; // Boolean flag to show/hide the settings window
    s_ShowFENWindow = false;      // Boolean flag to show/hide the FEN window
    s_ShowEngineWindow = false;   // Boolean flag to show/hide the engine window
    s_ShowGameControlWindow = false; 
    s_ShowDatabaseWindow = false; //
    //if(m_playAgainstEngine || m_gameStarted) s_ShowGameControlWindow = false;

    m_rotate = false;
    m_lockRotate = true;

    InitializeEvaluationGraph();
    
}

void UIManager::JumpToDatabaseMove(int move_index) {
    if (move_index < 0 || move_index >= m_DatabaseMoveList.size()) return;
    
    m_GameStateManager->Reset();
    
    // play turns to the move index
    for (int i = 0; i <= move_index; i++) {
        const auto& move_data = m_DatabaseMoveList[i];
        
        // UCI move in Square format 
        if (move_data.uci.length() >= 4) {
            std::string from_str = move_data.uci.substr(0, 2);
            std::string to_str = move_data.uci.substr(2, 2);
            
            // Convert string to Square (a1 = 0, b1 = 1, etc.)
            Square from = (from_str[0] - 'a') + (from_str[1] - '1') * 8;
            Square to = (to_str[0] - 'a') + (to_str[1] - '1') * 8;
            
            PieceType promotion = Queen;
            if (move_data.uci.length() == 5) { //check promotion
                char promo_char = move_data.uci[4];
                switch (promo_char) {
                    case 'q': promotion = Queen; break;
                    case 'r': promotion = Rook; break;
                    case 'b': promotion = Bishop; break;
                    case 'n': promotion = Knight; break;
                }
            }
            
            m_GameStateManager->ApplyNetworkMove(from, to, promotion);
        }
    }
    m_GameStateManager->SetCurrentMoveIndex(move_index);
    
    m_CurrentDatabaseMoveIndex = move_index;
    m_RequestMoveListScroll = true;
    
    std::cout << "Board set to position after move " << move_index << ": " << m_DatabaseMoveList[move_index].san << std::endl;
}


void UIManager::InitializeEvaluationGraph() {
    m_EvaluationGraph = std::make_unique<EvaluationGraph>();
    
    m_EvaluationGraph->SetMoveClickCallback([this](int half_move_index) {
        if (half_move_index == 0) {
            // Startposition
            m_GameStateManager->Reset();
            m_GameStateManager->SetCurrentMoveIndex(-1);
            std::cout << "Jump to start position" << std::endl;
        } else {
            // CORRECTED: half_move_index - 1 for half-move list
            int move_index = half_move_index - 1;
            if (move_index < m_DatabaseMoveList.size()) {
                std::cout << "Jump to half-move: " << move_index << " (" << m_DatabaseMoveList[move_index].san << ")" << std::endl;
                JumpToDatabaseMove(move_index);
            }
        }
    });
}



UIAction UIManager::Draw(AppState currentAppState) {
    UIAction requestedAction = UIAction::None; // Default: no action




    BeginFrame();
    ImTextureID textureId = (ImTextureID)(intptr_t)m_BackgroundTexture->GetTextureID();
    if(m_BackgroundTexture){
        ImDrawList* background_draw_list = ImGui::GetBackgroundDrawList();
        ImVec2 viewport_pos = ImGui::GetMainViewport()->Pos;
        ImVec2 viewport_size = ImGui::GetMainViewport()->Size;

        background_draw_list->AddImage(
            textureId,
            viewport_pos,
            ImVec2(viewport_pos.x + viewport_size.x, viewport_pos.y + viewport_size.y),
            
            ImVec2(1.0f, 1.0f),
            ImVec2(0.0f, 0.0f),
            IM_COL32_WHITE
        );
    }
    //Renderer::Flush();

    bool show = true;
    const ImGuiViewport* viewport = ImGui::GetMainViewport();
    ImGui::SetNextWindowPos(viewport->WorkPos);
    ImGui::SetNextWindowSize(viewport->WorkSize);
    ImGui::SetNextWindowViewport(viewport->ID);

    ImVec2 window_size = viewport->WorkSize;
    ImFont* responsiveFont = m_FontSmall; // Default
    
    if (window_size.y < 500) {
        responsiveFont = m_FontSmall;  // Small screens
    } else if (window_size.y < 700) {
        responsiveFont = m_FontMedium;  // Large screens  
    } else if (window_size.y < 900) {
        responsiveFont = m_FontLarge; // Very large screens
    } else {
        responsiveFont = m_FontXLarge;
    }

    ImGui::PushFont(responsiveFont);

    // Set window flags for a background/fullscreen window
    ImGuiWindowFlags window_flags =
        ImGuiWindowFlags_NoDecoration |
        ImGuiWindowFlags_NoMove |
        ImGuiWindowFlags_NoResize |
        ImGuiWindowFlags_NoScrollbar |
        ImGuiWindowFlags_NoSavedSettings |
        ImGuiWindowFlags_NoBringToFrontOnFocus |
        ImGuiWindowFlags_NoBackground;
        

    static bool first_time_dock_setup = true;
    // Begin the main application window. We won't allow closing it via a boolean pointer.
    // This window serves as the base layer and handles state-specific content drawing.
    if (ImGui::Begin("##ApplicationMainWindow", nullptr, window_flags))
    {
        
        


        switch (currentAppState)
        {
            case AppState::Initializing: break;
            //case AppState::MainMenu: requestedAction = DrawMainMenu(); break;
            case AppState::PlayMenu: requestedAction = DrawPlay(); break;
            case AppState::PlayLocal: requestedAction = DrawPlayLocal(); break;
            case AppState::PlayLocalHuman: requestedAction = DrawPlayLocalHuman(); break;
            case AppState::PlayLocalEngine: requestedAction = DrawPlayLocalEngine(); break;
            case AppState::PlayNetwork: requestedAction = DrawPlayNetwork(); break;
            case AppState::PlayNetworkHostP2P: requestedAction = DrawPlayNetworkHostP2P(); break;
            case AppState::PlayNetworkHostAnalysis: requestedAction = DrawPlayNetworkHostAnalysis(); break;
            case AppState::PlayNetworkJoin: requestedAction = DrawPlayNetworkJoin(); break;





   
            case AppState::QuizzesScreen: requestedAction = DrawPlayQuizzes(); break;
            case AppState::AnalyzeGamesScreen: requestedAction = DrawAnalyzeGamesMenu(); break;
            case AppState::DatabaseScreen: requestedAction = DrawPlayDatabase(); break;
            case AppState::OptionsScreen: requestedAction = DrawOptionsScreen(); break;
            case AppState::CreditsScreen: requestedAction = DrawCreditsScreen(); break;
            case AppState::InGameDouble:
                    RenderChessPanel( false, 1);
                    RenderChessPanel( true, 2);
                    break;
            case AppState::InGameDoubleNetwork:
                RenderChessPanel( false, 1, true);
                RenderChessPanel(true, 2, true);
                RenderEnginePanel(&show);
                break;
            case AppState::DatabaseGame:
                RenderChessPanel(false, 0, false, true);
                requestedAction =RenderGameControlPanel(&show);
                break;
            case AppState::InGame:
                RenderChessPanel(m_rotate);
                // Check for game over here to potentially change state if needed (could also happen in Application::Run after GSM::Update())
                if (m_GameStateManager->IsGameOver() && currentAppState != AppState::GameOverScreen) {
                    // If game over, the next frame's state will be GameOverScreen (handled in App::HandleUIAction) For this frame, we just finish drawing the InGame UI.
                }
                break;
            case AppState::InGameQuiz:
                RenderChessPanel(m_rotate);
                break;
            case AppState::GameOverScreen:
                //RenderFrame(); // Still show the board? Or a static background?
                requestedAction = DrawGameOverDialog(); // Draw the game over popup
                break;
           
            case AppState::Exiting:break;
            default: ImGui::Text("Unknown App State!"); break;
        }

        if(m_ShowPauseMenu && 
            currentAppState == AppState::InGame ||
            currentAppState == AppState::InGameDouble ||
            currentAppState == AppState::InGameDoubleNetwork ||
            currentAppState == AppState::DatabaseGame
        ){
            UIAction pauseAction = DrawPauseMenu();
            if (pauseAction != UIAction::None) {
                requestedAction = pauseAction; // If the pause menu returns an action, we propagate it
            }
        
        
        }

        ImGui::End(); // End the main application window
    }
    if (m_ShowEvaluationGraph) {
        RenderEvaluationGraphWindow();
    }
    
    
    ImGui::PopFont();

    EndFrame();
    Renderer::Flush();

    return requestedAction; // Return the action detected during drawing
}

void UIManager::RenderEvaluationGraphWindow() {
    if (!m_ShowEvaluationGraph) return;
    
    ImGui::BeginChild("##Evaluation Graph", ImVec2(800, 400), ImGuiWindowFlags_AlwaysAutoResize);
    
    if (!m_DatabaseMoveList.empty()) {
        m_EvaluationGraph->RenderGraph(ImVec2(800, 400));
    } else {
        ImGui::Text("No game loaded for evaluation graph.");
        ImGui::Text("Load a database game to see the evaluation graph.");
    }
    
    ImGui::End();
}


void UIManager::SetCursorForCenteredElement(float element_width, const ImVec2& window_size) {
    float pos_x = (window_size.x - element_width) * 0.5f;
    ImGui::SetCursorPosX(pos_x);
}

UIAction UIManager::DrawPauseMenu(){
    UIAction action = UIAction::None;
    
    ImVec2 window_size = ImGui::GetWindowSize();
    ImVec2 windowPos = ImGui::GetWindowPos();
    ImVec2 popup_size = ImVec2(window_size.x * 0.25f, window_size.y * 0.5f); // Set the size of the popup to 25% of the viewport width and 50% of the height
    //std::cout << popup_size.x << ", " << popup_size.y << std::endl;
    //std::cout << windowPos.x << ", " << windowPos.y << std::endl;
    // Open the popup if menu should be shown and popup isn't already open

    ImVec2 center = ImVec2(windowPos.x + window_size.x * 0.5f, windowPos.y + window_size.y * 0.5f);
    //std::cout << popup_size.x <<", " << popup_size.y << std::endl  

    if (m_ShowPauseMenu && !ImGui::IsPopupOpen("Game Menu")) {
        ImGui::OpenPopup("Pause Menu");
    }
    
    
    ImGui::SetNextWindowPos(center, ImGuiCond_Always, ImVec2(0.5f, 0.5f));
    ImGui::SetNextWindowSize(popup_size, ImGuiCond_Always); // Set the size to 50% of the viewport size

    if (ImGui::BeginPopupModal("Pause Menu", &m_ShowPauseMenu,
        ImGuiWindowFlags_NoResize |
        ImGuiWindowFlags_NoMove |
        ImGuiWindowFlags_NoTitleBar |
        ImGuiWindowFlags_NoScrollbar
    )) {
        
        
        ImVec2 actualSize = ImGui::GetContentRegionAvail(); // Get available space for the popup content

        SetCursorForCenteredElement(ImGui::CalcTextSize("Pause Menu").x, actualSize);
        ImGui::Text("Pause Menu");
        ImGui::Spacing();
        ImGui::Separator();
        
        ImVec2 availspace = ImGui::GetContentRegionAvail();
        
        float button_height = availspace.y / 5.0f; // Set button height to 20% of the available height
        float button_width = actualSize.x * 0.8f;  // 80% of window width
        float button_spacing_y = button_height*0.5f;

        ImGui::Spacing(); // Add some space before the buttons
        ImGui::Spacing(); // Add some space before the buttons

        SetCursorForCenteredElement(button_width, actualSize);
        if (ImGui::Button("Resume", ImVec2(button_width, button_height))){
            action = UIAction::Resume;
            m_ShowPauseMenu = false;
            ImGui::CloseCurrentPopup();
        }
        ImGui::Dummy(ImVec2(1.0f, button_spacing_y));
        
        SetCursorForCenteredElement(button_width, actualSize);
        if (ImGui::Button("Return to Main Menu", ImVec2(button_width, button_height))){
            action = UIAction::Back;
            m_ShowPauseMenu = false;
            ImGui::CloseCurrentPopup();
        }
        ImGui::Dummy(ImVec2(1.0f, button_spacing_y));

        SetCursorForCenteredElement(button_width, actualSize);
        if (ImGui::Button("Exit", ImVec2(button_width, button_height))){
            action = UIAction::Exit;
            m_ShowPauseMenu = false;
            ImGui::CloseCurrentPopup();
        }
        
    
        
        
        ImGui::EndPopup();
    }
    
    return action;
}


UIAction UIManager::DrawMainMenu()
{


    ImVec2 window_size = ImGui::GetWindowSize();
    UIAction requestedAction = UIAction::None;

    // --- Space for Logo (Top Center) ---
    const char* sub_menu_title = "Main Menu";
    ImVec2 title_size = ImGui::CalcTextSize(sub_menu_title);
    SetCursorForCenteredElement(title_size.x, window_size);
    ImGui::SetCursorPosY(ImGui::GetCursorPosY() + 100.0f); // Adjust vertical position
    ImGui::TextUnformatted(sub_menu_title);

    ImGui::Spacing(); ImGui::Spacing(); ImGui::Spacing(); // Add space after title

    // --- Buttons (Centered Horizontally) ---
    float button_width = 250.0f;
    float button_height = 60.0f;
    float button_spacing_y = 15.0f;

    SetCursorForCenteredElement(button_width, window_size);
    if (ImGui::Button("Play", ImVec2(button_width, button_height))) requestedAction = UIAction::Play;
    ImGui::Dummy(ImVec2(1.0f, button_spacing_y));

    SetCursorForCenteredElement(button_width, window_size);
    if (ImGui::Button("Options", ImVec2(button_width, button_height))) requestedAction = UIAction::Options;
    ImGui::Dummy(ImVec2(1.0f, button_spacing_y));

    SetCursorForCenteredElement(button_width, window_size);
    if (ImGui::Button("Credits", ImVec2(button_width, button_height))) requestedAction = UIAction::Credits;
    ImGui::Dummy(ImVec2(1.0f, button_spacing_y));

    SetCursorForCenteredElement(button_width, window_size);
    if (ImGui::Button("Exit", ImVec2(button_width, button_height))) requestedAction = UIAction::ExitApp;

    return requestedAction; // Return the action detected in this screen
}



UIAction UIManager::DrawOptionsScreen() {
    ImVec2 window_size = ImGui::GetWindowSize();
    UIAction requestedAction = UIAction::None;

    // Center the settings panel
    ImVec2 panelSize = {600, 500};
    ImGui::SetCursorPos({(window_size.x - panelSize.x)*0.5f, (window_size.y - panelSize.y)*0.5f});
    ImGui::BeginChild("##OptionsPanel", panelSize, true);

    // Add internal padding
    const float padding = 20.0f;
    ImGui::SetCursorPos({padding, padding});
    ImGui::BeginChild("##OptionsContent", {panelSize.x - 2*padding, panelSize.y - 2*padding}, false);

    // Title
    ImGui::TextColored(ImVec4(1, 1, 0.5f, 1), "Settings & Options");
    ImGui::Separator();
    ImGui::Spacing();

    ImGuiColorEditFlags colourEditFlags = ImGuiColorEditFlags_NoInputs | ImGuiColorEditFlags_NoLabel | ImGuiColorEditFlags_AlphaBar;

    // Header section
    ImGui::PushStyleColor(ImGuiCol_Text, ImVec4(0.45f, 0.70f, 0.95f, 1.00f));
    ImGui::TextUnformatted("Appearance & Themes");
    ImGui::PopStyleColor();
    ImGui::Spacing();

    static int currentTheme = 0;
    static const char* themes[] = { "Dark", "Light", "Classic" };

    // Theme selection with modern styling
    /*ImGui::Text("Interface Theme:");
    ImGui::SameLine(150);
    ImGui::SetNextItemWidth(200);
    if (ImGui::Combo("##Theme", &currentTheme, themes, sizeof(themes) / sizeof(const char*))) {
        switch (currentTheme) {
            case 0: ImGui::StyleColorsDark(); break;
            case 1: ImGui::StyleColorsLight(); break;
            case 2: ImGui::StyleColorsClassic(); break;
        }
        // Reapply our custom styling after theme change
        ImGuiStyle& style = ImGui::GetStyle();
        style.WindowRounding = 12.0f;
        style.FrameRounding = 8.0f;
        style.GrabRounding = 6.0f;
        style.PopupRounding = 10.0f;
        style.ScrollbarRounding = 8.0f;
        style.TabRounding = 6.0f;
    }*/

    ImGui::Spacing();
    ImGui::Separator();
    ImGui::Spacing();

    // Board colors section
    ImGui::PushStyleColor(ImGuiCol_Text, ImVec4(0.45f, 0.70f, 0.95f, 1.00f));
    ImGui::TextUnformatted("Board Appearance");
    ImGui::PopStyleColor();
    ImGui::Spacing();
    /*
    if (ImGui::BeginTable("ColorsTable", 2, ImGuiTableFlags_SizingFixedSame | ImGuiTableFlags_PadOuterX)) {
        ImGui::TableSetupColumn("Label", ImGuiTableColumnFlags_WidthFixed, 180.0f);
        ImGui::TableSetupColumn("Color", ImGuiTableColumnFlags_WidthFixed, 80.0f);

        // Modern color picker rows
        auto RenderColorRow = [&](const char* label, const char* icon, glm::vec4& color) {
            ImGui::TableNextRow();
            ImGui::TableNextColumn();
            ImGui::AlignTextToFramePadding();
            ImGui::Text("%s %s", icon, label);
            ImGui::TableNextColumn();
            ImGui::ColorEdit4(("##" + std::string(label)).c_str(), glm::value_ptr(color), colourEditFlags);
        };

        RenderColorRow("Background", "*", m_BackgroundColour);
        RenderColorRow("Dark Squares", "#", m_DarkSquareColour);
        RenderColorRow("Light Squares", "o", m_LightSquareColour);
        RenderColorRow("Legal Moves", "+", m_LegalMoveColour);
        RenderColorRow("King in Check", "!", m_KingCheckColour);

        ImGui::EndTable();
    }*/

    ImGui::Spacing();
    ImGui::Separator();
    ImGui::Spacing();

    
    ImGui::Text("Demo Mode"); // Label above the switch
    ImGui::SameLine();
    ImGui::Checkbox("##DemoModeSwitch", &m_DemoMode); // The switch itself
 
    ImGui::Spacing();
    ImGui::Separator();
    ImGui::Spacing();

    if(m_DemoMode){
        ImGui::Text("Host"); // Label above the switch
        ImGui::SameLine();
        ImGui::Checkbox("##HostSwitch", &m_DemoHost); // The switch itself
 

    }

    // Action buttons at bottom - position them manually with padding
    float buttonWidth = ImGui::CalcTextSize("Back").x * 1.5f;
    float buttonHeight = ImGui::GetTextLineHeight()*1.5f;

    float contentHeight = panelSize.y - 2*padding;
    ImGui::SetCursorPos({0, contentHeight - buttonHeight});
    
    
    if (ImGui::Button("Back", {buttonWidth, buttonHeight})) {
        requestedAction = UIAction::Back;
    }

    

    


    /*
    ImGui::SameLine();
    
    ImGui::PushStyleColor(ImGuiCol_Button, ImVec4(0.20f, 0.60f, 0.20f, 1.00f));
    ImGui::PushStyleColor(ImGuiCol_ButtonHovered, ImVec4(0.25f, 0.70f, 0.25f, 1.00f));
    ImGui::PushStyleColor(ImGuiCol_ButtonActive, ImVec4(0.30f, 0.80f, 0.30f, 1.00f));
    
    if (ImGui::Button("Apply Settings", {120, 30})) {
        
    }
    
    ImGui::PopStyleColor(3);
    
    ImGui::SameLine();
    
    ImGui::PushStyleColor(ImGuiCol_Button, ImVec4(0.60f, 0.20f, 0.20f, 1.00f));
    ImGui::PushStyleColor(ImGuiCol_ButtonHovered, ImVec4(0.70f, 0.25f, 0.25f, 1.00f));
    ImGui::PushStyleColor(ImGuiCol_ButtonActive, ImVec4(0.80f, 0.30f, 0.30f, 1.00f));
    
    if (ImGui::Button("Reset", {80, 30})) {
        // Reset to defaults - need to add HexToColour function or use hardcoded values
        m_DarkSquareColour = { 0.325f, 0.165f, 0.0f, 1.0f };  // Equivalent to HexToColour(0x532A00FF)
        m_LightSquareColour = { 1.0f, 0.694f, 0.376f, 1.0f }; // Equivalent to HexToColour(0xFFB160FF)
        m_LegalMoveColour = { 1.0f, 0.0f, 1.0f, 0.5f };
        m_BackgroundColour = { 0.06f, 0.06f, 0.08f, 1.0f };
        m_KingCheckColour = { 1.0f, 0.0f, 0.0f, 0.5f };
        currentTheme = 0; // Reset to Dark theme
        ImGui::StyleColorsClassic();
    }
    
    ImGui::PopStyleColor(3);*/

    ImGui::EndChild(); // End content child
    ImGui::EndChild(); // End panel child

    return requestedAction;
}
UIAction UIManager::DrawCreditsScreen() {
    ImVec2 window_size = ImGui::GetWindowSize();
    UIAction requestedAction = UIAction::None;

    // Create a centered panel
    ImVec2 panelSize = {400, 300};
    ImGui::SetCursorPos({(window_size.x - panelSize.x)*0.5f, (window_size.y - panelSize.y)*0.5f});
    ImGui::BeginChild("##CreditsMenu", panelSize, true);
    
    // Add internal padding
    const float padding = 20.0f;
    ImGui::SetCursorPos({padding, padding});
    ImGui::BeginChild("##CreditsContent", {panelSize.x - 2*padding, panelSize.y - 2*padding}, false);
    
    // Title
    ImGui::TextColored(ImVec4(1, 1, 0.5f, 1), "Credits");
    ImGui::Separator();
    ImGui::Spacing();

    // Credits content
    ImGui::Text("Chess Application");
    ImGui::Spacing();
    ImGui::Text("Developed with ImGui, OpenGL & C++");
    ImGui::Spacing();
    ImGui::Separator();
    ImGui::Spacing();
    
    // Add more credits here as needed
    ImGui::Text("Libraries Used:");
    ImGui::BulletText("Dear ImGui - Immediate Mode GUI");
    ImGui::BulletText("OpenGL - Graphics Rendering");
    ImGui::BulletText("GLFW - Window Management");
    ImGui::BulletText("GLM - Mathematics Library");

    // Back button at bottom - position manually with padding
    float contentHeight = panelSize.y - 2*padding;
    ImGui::SetCursorPos({0, contentHeight - 30});
    if (ImGui::Button("Back", {120, 30})) {
        requestedAction = UIAction::Back;
    }

    ImGui::EndChild(); // End content child
    ImGui::EndChild(); // End panel child

    return requestedAction;
}



UIAction UIManager::DrawPlay()
{
    ImVec2 window_size = ImGui::GetWindowSize();
    UIAction requestedAction = UIAction::None;

    // --- Main content (centered title and buttons) ---
    const char* sub_menu_title = "Select Game Mode";
    ImVec2 title_size = ImGui::CalcTextSize(sub_menu_title);

    SetCursorForCenteredElement(title_size.x, window_size);
    ImGui::TextUnformatted(sub_menu_title);

    ImGui::Spacing(); ImGui::Spacing(); ImGui::Spacing();

    float button_width = window_size.x * 0.3f;
    float button_height = window_size.y * 0.1f; // 10% of window height
    float button_spacing_y = window_size.y * 0.05f; // 5% of window height for spacing
    // Calculate number of buttons and spacings dynamically
    int num_buttons = 2; // Local, Network
    if (m_DemoMode) num_buttons = 1; // Only Host or Join
    num_buttons += 2; // Quizzes + Analyze Game always shown

    int num_spacings = num_buttons - 1;

    // Calculate total height of the buttons block
    float buttons_block_height = num_buttons * button_height + num_spacings * button_spacing_y;

    // Center the buttons block (after the title)
    float buttons_start_y = (window_size.y - buttons_block_height) * 0.5f;

    ImGui::SetCursorPosY(buttons_start_y);

    

    

    if(!m_DemoMode){
        SetCursorForCenteredElement(button_width, window_size);
        if (ImGui::Button("Local Game", ImVec2(button_width, button_height))) requestedAction = UIAction::PlayLocal;
        ImGui::Dummy(ImVec2(1.0f, button_spacing_y));

        SetCursorForCenteredElement(button_width, window_size);
        if (ImGui::Button("Network Game", ImVec2(button_width, button_height))) requestedAction = UIAction::PlayNetwork;
        ImGui::Dummy(ImVec2(1.0f, button_spacing_y));
    } else {
        if(m_DemoHost){
            SetCursorForCenteredElement(button_width, window_size);
            if (ImGui::Button("Host Analysis Session", ImVec2(button_width, button_height))) requestedAction = UIAction::PlayNetworkHostAnalysis;
            ImGui::Dummy(ImVec2(1.0f, button_spacing_y));
        } else {
            SetCursorForCenteredElement(button_width, window_size);
            if (ImGui::Button("Join Analysis Session", ImVec2(button_width, button_height))) requestedAction = UIAction::PlayNetworkJoin;
            ImGui::Dummy(ImVec2(1.0f, button_spacing_y));
        }
    }

    SetCursorForCenteredElement(button_width, window_size);
    if (ImGui::Button("Quizzes", ImVec2(button_width, button_height))) requestedAction = UIAction::Quizzes;
    ImGui::Dummy(ImVec2(1.0f, button_spacing_y));

    /*SetCursorForCenteredElement(button_width, window_size);
    if (ImGui::Button("Database", ImVec2(button_width, button_height))) requestedAction = UIAction::DatabaseMenu;
    ImGui::Dummy(ImVec2(1.0f, button_spacing_y));*/


    SetCursorForCenteredElement(button_width, window_size);
    if (ImGui::Button("Analyze Game", ImVec2(button_width, button_height))) requestedAction = UIAction::AnalyzeGames;
    ImGui::Dummy(ImVec2(1.0f, button_spacing_y));  
    
    
    


    // --- Settings Button (Bottom-Left Corner) ---
    ImGui::SetCursorPos(ImVec2(20.0f, window_size.y - 56.0f)); // 20px from left, 20px from bottom
    ImGui::PushStyleVar(ImGuiStyleVar_FrameRounding, 20.0f);
    ImGui::PushStyleVar(ImGuiStyleVar_FramePadding, ImVec2(8.0f, 8.0f));
    float buttonWidth = ImGui::CalcTextSize("Settings").x *1.5f; // Calculate width based on text size
    if (ImGui::Button("Settings", ImVec2(buttonWidth, ImGui::GetTextLineHeight() * 1.5f))) {
        requestedAction = UIAction::Options; // Open settings screen
    }
    ImGui::PopStyleVar(2);

    

    return requestedAction;
}

UIAction UIManager::DrawPlayLocal(){
    ImVec2 window_size = ImGui::GetWindowSize();
    UIAction requestedAction = UIAction::None;

    // Clean centered layout without panels
    const char* sub_menu_title = "Play Local Game";
    ImVec2 title_size = ImGui::CalcTextSize(sub_menu_title);
    SetCursorForCenteredElement(title_size.x, window_size);
    ImGui::SetCursorPosY(ImGui::GetCursorPosY() + 100.0f);
    ImGui::TextUnformatted(sub_menu_title);

    ImGui::Spacing(); ImGui::Spacing(); ImGui::Spacing();

    // Centered buttons - 1/4 of available width with more spacing
    float button_width = window_size.x * 0.25f;  // 25% of window width
    float button_height = 60.0f;
    float button_spacing_y = 30.0f;  // More spacing between buttons

    SetCursorForCenteredElement(button_width, window_size);
    if (ImGui::Button("Engine", ImVec2(button_width, button_height))) requestedAction = UIAction::PlayLocalEngine;
    ImGui::Dummy(ImVec2(1.0f, button_spacing_y));

    SetCursorForCenteredElement(button_width, window_size);
    if (ImGui::Button("Human", ImVec2(button_width, button_height))) requestedAction = UIAction::PlayLocalHuman;
    ImGui::Dummy(ImVec2(1.0f, button_spacing_y * 2.0f));  // Double spacing before Back button

    // Back button - slightly narrower
    float back_button_width = window_size.x * 0.15f;  // 15% of window width
    SetCursorForCenteredElement(back_button_width, window_size);
    if (ImGui::Button("Back", ImVec2(back_button_width, button_height * 0.8f))) requestedAction = UIAction::Back;

    return requestedAction;
}

UIAction UIManager::DrawPlayNetwork(){
    ImVec2 window_size = ImGui::GetWindowSize();
    UIAction requestedAction = UIAction::None;

    // Clean centered layout without panels
    const char* sub_menu_title = "Play Network Game";
    ImVec2 title_size = ImGui::CalcTextSize(sub_menu_title);
    SetCursorForCenteredElement(title_size.x, window_size);
    ImGui::SetCursorPosY(ImGui::GetCursorPosY() + 100.0f);
    ImGui::TextUnformatted(sub_menu_title);

    ImGui::Spacing(); ImGui::Spacing(); ImGui::Spacing();

    // Centered buttons - 1/4 of available width with more spacing
    float button_width = window_size.x * 0.25f;  // 25% of window width
    float button_height = 60.0f;
    float button_spacing_y = 30.0f;  // More spacing between buttons

    SetCursorForCenteredElement(button_width, window_size);
    if (ImGui::Button("Host P2P Game", ImVec2(button_width, button_height))) requestedAction = UIAction::PlayNetworkHostP2P;
    ImGui::Dummy(ImVec2(1.0f, button_spacing_y));

    SetCursorForCenteredElement(button_width, window_size);
    if (ImGui::Button("Host Analysis Game", ImVec2(button_width, button_height))) requestedAction = UIAction::PlayNetworkHostAnalysis;
    ImGui::Dummy(ImVec2(1.0f, button_spacing_y));

    SetCursorForCenteredElement(button_width, window_size);
    if (ImGui::Button("Join Game", ImVec2(button_width, button_height))) requestedAction = UIAction::PlayNetworkJoin;
    ImGui::Dummy(ImVec2(1.0f, button_spacing_y * 2.0f));  // Doppelter Abstand vor Back-Button

    // Back button - etwas schmaler
    float back_button_width = window_size.x * 0.15f;  // 15% der Fensterbreite
    SetCursorForCenteredElement(back_button_width, window_size);
    if (ImGui::Button("Back", ImVec2(back_button_width, button_height * 0.8f))) requestedAction = UIAction::Back;

    return requestedAction;
}
UIAction UIManager::DrawPlayQuizzes() {
    UIAction requestedAction = UIAction::None;
    ImVec2 window_size = ImGui::GetWindowSize();

    ImVec2 panelSize = {
        window_size.x * 0.9f,
        window_size.y * 0.8f
    };

    ImGui::SetCursorPos({(window_size.x - panelSize.x)*0.5f, (window_size.y - panelSize.y)*0.5f});
    ImGui::BeginChild("##QuizMenu", panelSize, true, ImGuiWindowFlags_NoScrollbar);

    const float padding = panelSize.x * 0.06f;
    float contentWidth = panelSize.x - 2*padding;
    float contentHeight = panelSize.y - 2*padding;
    
    ImGui::SetCursorPos({padding, padding});
    ImGui::BeginChild("##QuizSelect", {contentWidth, contentHeight});

    ImGui::TextColored(ImVec4(1, 1, 0.5f, 1), "Quiz  Selection Menu");
    ImGui::Separator();

    ImVec2 contentRegion = ImGui::GetContentRegionAvail(); 
    ImGui::Spacing(); ImGui::Spacing();
    

    // Single search bar section
    ImVec2 search_size = ImVec2(contentRegion.x, contentRegion.y * 0.1f);
    SetCursorForCenteredElement(search_size.x, contentRegion);

    ImGui::SetNextItemWidth(search_size.x);
    bool searchChanged = ImGui::InputTextWithHint("##GlobalSearch", "Search quizzes...", 
        m_DatabaseFilters.globalSearch, sizeof(m_DatabaseFilters.globalSearch));
    
    if (searchChanged) {
        //printf("Search changed: %s\n", m_DatabaseFilters.globalSearch);
        requestedAction = UIAction::RefreshDatabase;
    }

    m_CachedGameHeaders = Application::Get().GetChessDatabase()->findQuizLimitedSearch(std::string(m_DatabaseFilters.globalSearch), 0, true, LIMIT);

    
  
    ImGui::Spacing(); ImGui::Spacing();

    // Table with scrollable content
    
    ImVec2 table_size = ImVec2(contentRegion.x, contentRegion.y * 0.6f);
    
    ImGui::PushStyleVar(ImGuiStyleVar_CellPadding, ImVec2(12.0f, 8.0f));
    SetCursorForCenteredElement(table_size.x, contentRegion);
    static int selectedRow = -1;
    if (ImGui::BeginTable("QuizTable", 3, 
        ImGuiTableFlags_Borders | 
        ImGuiTableFlags_Resizable | 
        ImGuiTableFlags_ScrollY | 
        ImGuiTableFlags_RowBg |
        ImGuiTableFlags_SizingFixedFit |
        ImGuiTableFlags_Sortable,
        table_size)) {
        
        // Setup columns with sorting
        ImGui::TableSetupColumn("ID", ImGuiTableColumnFlags_WidthFixed | ImGuiTableColumnFlags_DefaultSort, panelSize.x * 0.05f);
        ImGui::TableSetupColumn("Source", ImGuiTableColumnFlags_WidthStretch);
        ImGui::TableSetupColumn("Type", ImGuiTableColumnFlags_WidthStretch);

 
        
        ImGui::TableSetupScrollFreeze(0, 1);
        ImGui::TableHeadersRow();

        // Check for sorting changes
        ImGuiTableSortSpecs* sortSpecs = ImGui::TableGetSortSpecs();
        if (sortSpecs && sortSpecs->SpecsDirty) {
            if (sortSpecs->SpecsCount > 0) {
                const ImGuiTableColumnSortSpecs& spec = sortSpecs->Specs[0];
                m_DatabaseFilters.sortColumn = spec.ColumnIndex;
                m_DatabaseFilters.sortAscending = (spec.SortDirection == ImGuiSortDirection_Ascending);
                printf("Sort changed: column %d, ascending: %s\n", spec.ColumnIndex, spec.SortDirection == ImGuiSortDirection_Ascending ? "true" : "false");
                requestedAction = UIAction::RefreshDatabase;
            }
            sortSpecs->SpecsDirty = false;
        }

        // **DISPLAY THE ACTUAL DATA FROM m_CACHEDATABASEGAMES**
        
        for (int row = 0; row < m_CachedGameHeaders.size(); row++) {
            const auto& game = m_CachedGameHeaders[row];
            
            ImGui::TableNextRow();
            
            // Display the data
            ImGui::TableSetColumnIndex(0);
            float idColumnWidth = ImGui::GetColumnWidth();
            float idTextWidth = ImGui::CalcTextSize(std::to_string(game.game_db_id).c_str()).x;
            ImGui::SetCursorPosX(ImGui::GetCursorPosX() + (idColumnWidth - idTextWidth));
            ImGui::Text("%d", game.game_db_id);
            
            ImGui::TableSetColumnIndex(1);
            ImGui::Text("%s", game.source.c_str());

            ImGui::TableSetColumnIndex(2);
            ImGui::Text("%s", game.quiz_tag.c_str());
            

           
             // Make the entire row selectable
             ImGui::TableSetColumnIndex(0);
             bool isSelected = (selectedRow == row);
             
             if (ImGui::Selectable(("##row" + std::to_string(row)).c_str(), isSelected, 
                 ImGuiSelectableFlags_SpanAllColumns | ImGuiSelectableFlags_AllowItemOverlap)) {
                 selectedRow = row;
                 printf("Selected game ID: %d\n", game.game_db_id);
             }
             
             // Highlight selected row
             if (isSelected) {
                 ImGui::TableSetBgColor(ImGuiTableBgTarget_RowBg0, 
                     ImGui::GetColorU32(ImVec4(0.3f, 0.3f, 0.7f, 0.3f)));
             }
        }

        
        
        ImGui::EndTable();
    }
    ImGui::PopStyleVar(); // Pop the cell padding style

    // Bottom buttons - responsive
    float backButtonWidth = std::max(80.0f, contentWidth * 0.2f);
    float startButtonWidth = std::max(80.0f, contentWidth * 0.2f);
    float backButtonHeight = std::max(25.0f, contentRegion.y * 0.1f);
    float bottomMargin = std::max(5.0f, contentRegion.y * 0.02f);
    float backButtonY = contentHeight - backButtonHeight - bottomMargin;

    ImGui::SetCursorPos({0, backButtonY});
    if (ImGui::Button("Back", {backButtonWidth, backButtonHeight})) {
        requestedAction =  UIAction::Back;
    }
    
    ImGui::SameLine();
    char buffer[LIMIT];
    sprintf(buffer, "Found %zu quizzes\0", m_CachedGameHeaders.size());
    // Display result count
    ImVec2 textsize = ImGui::CalcTextSize(buffer);
    SetCursorForCenteredElement(textsize.x, contentRegion);
    ImGui::Text("%s", buffer);
    ImGui::SameLine();

    bool canStartGame = selectedRow >= 0 && selectedRow < m_CachedGameHeaders.size();
    // Start Game button
    ImGui::SameLine();
    ImGui::SetCursorPosX(contentWidth - startButtonWidth);

    ImGui::BeginDisabled(!canStartGame); // Disable if no name is set
    if (ImGui::Button("Load Quiz", {startButtonWidth, backButtonHeight})) {
       
        m_SelectedDatabaseGameId = m_CachedGameHeaders[selectedRow].game_db_id;
        printf("Loading quiz with ID: %d\n", m_SelectedDatabaseGameId);
        requestedAction = UIAction::StartGame;
    }
    ImGui::EndDisabled(); // End disabled state
   
    



    ImGui::EndChild(); // End content child
    ImGui::EndChild(); // End panel child
    return requestedAction;
}
UIAction UIManager::DrawPlayAnalysis() {
    ImVec2 window_size = ImGui::GetWindowSize();
    UIAction requestedAction = UIAction::None;

    // Clean centered layout without panels
    const char* sub_menu_title = "Analyze Games";
    ImVec2 title_size = ImGui::CalcTextSize(sub_menu_title);
    SetCursorForCenteredElement(title_size.x, window_size);
    ImGui::SetCursorPosY(ImGui::GetCursorPosY() + 100.0f);
    ImGui::TextUnformatted(sub_menu_title);

    ImGui::Spacing(); ImGui::Spacing(); ImGui::Spacing();

    // Add your analyze games controls here
    float button_width = 200.0f;
    float button_height = 45.0f;
    float button_spacing_y = 15.0f;

    SetCursorForCenteredElement(button_width, window_size);
    if (ImGui::Button("Start Analysis", ImVec2(button_width, button_height))) requestedAction = UIAction::None;
    ImGui::Dummy(ImVec2(1.0f, button_spacing_y * 2.0f));

    // Back button
    SetCursorForCenteredElement(button_width * 0.9f, window_size);
    if (ImGui::Button("Back", ImVec2(button_width * 0.9f, button_height))) requestedAction = UIAction::Back;

    return requestedAction;
}

// --- Neues Analyse-Menü für Datenbankspiele ---
UIAction UIManager::DrawAnalyzeGamesMenu() {
    UIAction requestedAction = UIAction::None;
    ImVec2 window_size = ImGui::GetWindowSize();

    ImVec2 panelSize = {
        window_size.x * 0.9f,
        window_size.y * 0.8f
    };

    ImGui::SetCursorPos({(window_size.x - panelSize.x)*0.5f, (window_size.y - panelSize.y)*0.5f});
    ImGui::BeginChild("##AnalyzeDatabaseMenu", panelSize, true, ImGuiWindowFlags_NoScrollbar);

    const float padding = panelSize.x * 0.06f;
    float contentWidth = panelSize.x - 2*padding;
    float contentHeight = panelSize.y - 2*padding;
    
    ImGui::SetCursorPos({padding, padding});
    ImGui::BeginChild("##AnalyzeGameSelect", {contentWidth, contentHeight});

    ImGui::TextColored(ImVec4(0.45f, 0.70f, 0.95f, 1), "Analyze Filter");
    ImGui::Separator();
    ImGui::Spacing();

    static int filterType = 0;
    static float evalDiff = 2.5;
    static bool firstLoad = true; // HINZUGEFÜGT: Flag für ersten Aufruf
    
    const char* filterOptions[] = {
        "All Games",
        "Games with Blunder",
        "Games with Comeback",
        "Games with Missed Mate",
        "Perfect Games"
    };
    ImVec2 contentRegion = ImGui::GetContentRegionAvail();
    
    float spacing = ImGui::GetStyle().ItemSpacing.x;
    float totalWidth = contentRegion.x;
    float elementWidth = (totalWidth - spacing) * 0.5f;

    ImGui::SetNextItemWidth(elementWidth);
    bool searchChanged = ImGui::InputTextWithHint("##AnalyzeGlobalSearch", "Search players, results, dates...", 
        m_DatabaseFilters.globalSearch, sizeof(m_DatabaseFilters.globalSearch));

    ImGui::SameLine();
    ImGui::SetNextItemWidth(elementWidth);
    bool filterChanged = ImGui::Combo("##Filter", &filterType, filterOptions, IM_ARRAYSIZE(filterOptions));

    bool sliderChanged = false;
    if (filterType == 1) {
        sliderChanged = ImGui::SliderFloat("Min. eval-difference", &evalDiff, 1.0f, 10.0f, "%.1f");
    }

    auto getDbSortColumn = [](int gui_column) -> int {
        switch (gui_column) {
            case 0: return 0;  // ID -> game_id
            case 1: return 1;  // White Player -> white_player_name  
            case 2: return 2;  // Black Player -> black_player_name
            case 3: return 3;  // Result -> result
            case 4: return 4;  // Date -> date
            default: return 0; 
        }
    };

    // KORRIGIERT: Lade Daten beim ersten Aufruf ODER bei Änderungen
    if (firstLoad || searchChanged || filterChanged || sliderChanged) {
        if (firstLoad) {
            std::cout << "First load of analyze menu - loading all games..." << std::endl;
            firstLoad = false;
        }
        int dbSortColumn = getDbSortColumn(m_DatabaseFilters.sortColumn);
        bool sortAscending = m_DatabaseFilters.sortAscending;


        if (filterType == 0) {
            std::cout << "Loading all games with search term: '" << m_DatabaseFilters.globalSearch << "'" << std::endl;
            m_CachedGameHeaders = Application::Get().GetChessDatabase()->findGamesLimitedSearch(
                std::string(m_DatabaseFilters.globalSearch), dbSortColumn, sortAscending, LIMIT);
        } else if (filterType == 1) {
            std::cout << "Loading games with blunder..." << std::endl;
            m_CachedGameHeaders = Application::Get().GetChessDatabase()->findGamesWithBlunder(
                (float)evalDiff, LIMIT);
        } else if (filterType == 2) {
            std::cout << "Loading games with comeback..." << std::endl;
            m_CachedGameHeaders = Application::Get().GetChessDatabase()->findGamesWithComeback(LIMIT);
        } else if (filterType == 3) {
            std::cout << "Loading games with missed mate..." << std::endl;
            m_CachedGameHeaders = Application::Get().GetChessDatabase()->findGamesWithMissedMate(LIMIT);
        } else if (filterType == 4) {
            std::cout << "Loading perfect games..." << std::endl;
            m_CachedGameHeaders = Application::Get().GetChessDatabase()->findPerfectGames(LIMIT);
        }
    }

    if (searchChanged) {
        requestedAction = UIAction::RefreshDatabase;
    }
   
    ImGui::Spacing();
    
    float backButtonHeight = std::max(25.0f, ImGui::GetTextLineHeight() * 1.5f);
    float bottomMargin = std::max(5.0f, contentRegion.y * 0.02f);
    float buttonRowHeight = backButtonHeight + bottomMargin + ImGui::GetStyle().ItemSpacing.y; // Add spacing if needed


    ImVec2 table_size = ImVec2(contentRegion.x, contentRegion.y * 0.6f);
    ImGui::PushStyleVar(ImGuiStyleVar_CellPadding, ImVec2(12.0f, 8.0f));
    SetCursorForCenteredElement(table_size.x, contentRegion);
    static int selectedRow = -1;
    if (ImGui::BeginTable("AnalyzeDatabaseTable", 5, 
        ImGuiTableFlags_Borders | 
        ImGuiTableFlags_Resizable | 
        ImGuiTableFlags_ScrollY | 
        ImGuiTableFlags_RowBg |
        ImGuiTableFlags_SizingFixedFit |
        ImGuiTableFlags_Sortable,
        table_size)) {
        
        ImGui::TableSetupColumn("ID", ImGuiTableColumnFlags_WidthFixed | ImGuiTableColumnFlags_DefaultSort, panelSize.x * 0.05f);
        ImGui::TableSetupColumn("White Player", ImGuiTableColumnFlags_WidthStretch);
        ImGui::TableSetupColumn("Black Player", ImGuiTableColumnFlags_WidthStretch);
        ImGui::TableSetupColumn("Result", ImGuiTableColumnFlags_WidthFixed, panelSize.x * 0.1f);
        ImGui::TableSetupColumn("Date", ImGuiTableColumnFlags_WidthFixed, panelSize.x* 0.15f);
        ImGui::TableSetupScrollFreeze(0, 1);
        ImGui::TableHeadersRow();

        ImGuiTableSortSpecs* sortSpecs = ImGui::TableGetSortSpecs();
        if (sortSpecs && sortSpecs->SpecsDirty) {
            if (sortSpecs->SpecsCount > 0) {
                const ImGuiTableColumnSortSpecs& spec = sortSpecs->Specs[0];
                
                // Update filter settings
                m_DatabaseFilters.sortColumn = spec.ColumnIndex;
                m_DatabaseFilters.sortAscending = (spec.SortDirection == ImGuiSortDirection_Ascending);
                
                std::cout << "Sort changed: GUI column " << spec.ColumnIndex 
                        << " -> DB column " << getDbSortColumn(spec.ColumnIndex)
                        << ", ascending: " << m_DatabaseFilters.sortAscending << std::endl;
                
                int dbSortColumn = getDbSortColumn(m_DatabaseFilters.sortColumn);
                
                if (filterType == 0) {
                    m_CachedGameHeaders = Application::Get().GetChessDatabase()->findGamesLimitedSearch(
                        "", dbSortColumn, m_DatabaseFilters.sortAscending, LIMIT);
                }
                // Add sorting for other filter types if needed...
            }
            sortSpecs->SpecsDirty = false;
        }
        // Display the actual data from m_CachedGameHeaders
        for (int row = 0; row < m_CachedGameHeaders.size(); row++) {
            const auto& game = m_CachedGameHeaders[row];
            ImGui::TableNextRow();

            ImGui::TableSetColumnIndex(0);
            float idColumnWidth = ImGui::GetColumnWidth();
            float idTextWidth = ImGui::CalcTextSize(std::to_string(game.game_db_id).c_str()).x;
            ImGui::SetCursorPosX(ImGui::GetCursorPosX() + (idColumnWidth - idTextWidth));
            ImGui::Text("%d", game.game_db_id);

            ImGui::TableSetColumnIndex(1);
            ImGui::Text("%s", game.white_player_name.c_str());

            ImGui::TableSetColumnIndex(2);
            ImGui::Text("%s", game.black_player_name.c_str());

            ImGui::TableSetColumnIndex(3);
            float columnWidth = ImGui::GetColumnWidth();
            float textWidth = ImGui::CalcTextSize(game.result.c_str()).x;
            ImGui::SetCursorPosX(ImGui::GetCursorPosX() + (columnWidth - textWidth) * 0.5f);
            ImGui::Text("%s", game.result.c_str());

            ImGui::TableSetColumnIndex(4);
            columnWidth = ImGui::GetColumnWidth();
            textWidth = ImGui::CalcTextSize(game.date.c_str()).x;
            ImGui::SetCursorPosX(ImGui::GetCursorPosX() + (columnWidth - textWidth) * 0.5f);
            ImGui::Text("%s", game.date.c_str());

            
            ImGui::TableSetColumnIndex(0);
            bool isSelected = (selectedRow == row);
            if (ImGui::Selectable(("##analyze_row" + std::to_string(row)).c_str(), isSelected, 
                ImGuiSelectableFlags_SpanAllColumns | ImGuiSelectableFlags_AllowItemOverlap)) {
                selectedRow = row;
            }
            if (isSelected) {
                ImGui::TableSetBgColor(ImGuiTableBgTarget_RowBg0, 
                    ImGui::GetColorU32(ImVec4(0.3f, 0.7f, 0.3f, 0.3f)));
            }
        }
        ImGui::EndTable();
    }
    ImGui::PopStyleVar();

    // Untere Buttons


    float backButtonY = contentHeight - backButtonHeight - bottomMargin;
    float backButtonWidth = std::max(80.0f, ImGui::CalcTextSize("Back").x * 1.5f);

    ImGui::SetCursorPos({0, backButtonY});
    if (ImGui::Button("Back", {backButtonWidth, backButtonHeight})) {
        requestedAction =  UIAction::Back;
    }
    ImGui::SameLine();

    char buffer[LIMIT];
    sprintf(buffer, "Found %zu games\0", m_CachedGameHeaders.size());
    ImVec2 textsize = ImGui::CalcTextSize(buffer);
    SetCursorForCenteredElement(textsize.x, contentRegion);
    ImGui::Text("%s", buffer);
    ImGui::SameLine();

    float analyzeButtonWidth = ImGui::CalcTextSize("Analayze Game").x * 1.5f;
    bool canAnalyze = selectedRow >= 0 && selectedRow < m_CachedGameHeaders.size();
    ImGui::SameLine();
    ImGui::SetCursorPosX(contentWidth - analyzeButtonWidth);

    ImGui::BeginDisabled(!canAnalyze);
    if (ImGui::Button("Analyze Game", {analyzeButtonWidth, backButtonHeight})) {
        m_SelectedDatabaseGameId = m_CachedGameHeaders[selectedRow].game_db_id;
        requestedAction = UIAction::LoadDatabaseGame;
    }
    ImGui::EndDisabled();

    ImGui::EndChild();
    ImGui::EndChild();
    return requestedAction;
}


// --- Deine UIAction UIManager::DrawPlayDatabase() Funktion ---
UIAction UIManager::DrawPlayDatabase() {
    UIAction requestedAction = UIAction::None;
    ImVec2 window_size = ImGui::GetWindowSize();

    ImVec2 panelSize = {
        window_size.x * 0.9f,
        window_size.y * 0.8f
    };

    ImGui::SetCursorPos({(window_size.x - panelSize.x)*0.5f, (window_size.y - panelSize.y)*0.5f});
    ImGui::BeginChild("##DatabaseGameMenu", panelSize, true, ImGuiWindowFlags_NoScrollbar);

    const float padding = panelSize.x * 0.06f;
    float contentWidth = panelSize.x - 2*padding;
    float contentHeight = panelSize.y - 2*padding;
    
    ImGui::SetCursorPos({padding, padding});
    ImGui::BeginChild("##GameSelect", {contentWidth, contentHeight});

    ImGui::TextColored(ImVec4(1, 1, 0.5f, 1), "Database Replay Menu");
    ImGui::Separator();

    ImVec2 contentRegion = ImGui::GetContentRegionAvail(); 
    ImGui::Spacing(); ImGui::Spacing();
    

    // Single search bar section
    ImVec2 search_size = ImVec2(contentRegion.x, contentRegion.y * 0.1f);
    SetCursorForCenteredElement(search_size.x, contentRegion);

    ImGui::SetNextItemWidth(search_size.x);
    bool searchChanged = ImGui::InputTextWithHint("##GlobalSearch", "Search players, results, dates...", 
        m_DatabaseFilters.globalSearch, sizeof(m_DatabaseFilters.globalSearch));
    
    if (searchChanged) {
        //printf("Search changed: %s\n", m_DatabaseFilters.globalSearch);
        requestedAction = UIAction::RefreshDatabase;
    }


    
    ImGui::Spacing(); ImGui::Spacing();

    // Table with scrollable content
    
    ImVec2 table_size = ImVec2(contentRegion.x, contentRegion.y * 0.6f);
    
    ImGui::PushStyleVar(ImGuiStyleVar_CellPadding, ImVec2(12.0f, 8.0f));
    SetCursorForCenteredElement(table_size.x, contentRegion);
    static int selectedRow = -1;
    if (ImGui::BeginTable("DatabaseTable", 7, 
        ImGuiTableFlags_Borders | 
        ImGuiTableFlags_Resizable | 
        ImGuiTableFlags_ScrollY | 
        ImGuiTableFlags_RowBg |
        ImGuiTableFlags_SizingFixedFit |
        ImGuiTableFlags_Sortable,
        table_size)) {
        
        // Setup columns with sorting
        ImGui::TableSetupColumn("ID", ImGuiTableColumnFlags_WidthFixed | ImGuiTableColumnFlags_DefaultSort, panelSize.x * 0.05f);
        ImGui::TableSetupColumn("Source", ImGuiTableColumnFlags_WidthStretch);
        ImGui::TableSetupColumn("White Player", ImGuiTableColumnFlags_WidthStretch);
        ImGui::TableSetupColumn("Black Player", ImGuiTableColumnFlags_WidthStretch);
        ImGui::TableSetupColumn("Events", ImGuiTableColumnFlags_WidthStretch);
        ImGui::TableSetupColumn("Result", ImGuiTableColumnFlags_WidthFixed, panelSize.x * 0.1f);
        ImGui::TableSetupColumn("Date", ImGuiTableColumnFlags_WidthFixed, panelSize.x* 0.15f);
        
        ImGui::TableSetupScrollFreeze(0, 1);
        ImGui::TableHeadersRow();

        // Check for sorting changes
        ImGuiTableSortSpecs* sortSpecs = ImGui::TableGetSortSpecs();
        if (sortSpecs && sortSpecs->SpecsDirty) {
            if (sortSpecs->SpecsCount > 0) {
                const ImGuiTableColumnSortSpecs& spec = sortSpecs->Specs[0];
                m_DatabaseFilters.sortColumn = spec.ColumnIndex;
                m_DatabaseFilters.sortAscending = (spec.SortDirection == ImGuiSortDirection_Ascending);
                printf("Sort changed: column %d, ascending: %s\n", spec.ColumnIndex, spec.SortDirection == ImGuiSortDirection_Ascending ? "true" : "false");
                requestedAction = UIAction::RefreshDatabase;
            }
            sortSpecs->SpecsDirty = false;
        }

        // **DISPLAY THE ACTUAL DATA FROM m_CACHEDATABASEGAMES**
        
        for (int row = 0; row < m_CachedGameHeaders.size(); row++) {
            const auto& game = m_CachedGameHeaders[row];
            
            ImGui::TableNextRow();
            
            // Display the data
            ImGui::TableSetColumnIndex(0);
            float idColumnWidth = ImGui::GetColumnWidth();
            float idTextWidth = ImGui::CalcTextSize(std::to_string(game.game_db_id).c_str()).x;
            ImGui::SetCursorPosX(ImGui::GetCursorPosX() + (idColumnWidth - idTextWidth));
            ImGui::Text("%d", game.game_db_id);
            
            ImGui::TableSetColumnIndex(1);
            ImGui::Text("%s", game.source.c_str());

            ImGui::TableSetColumnIndex(2);
            ImGui::Text("%s", game.white_player_name.c_str());
            
            ImGui::TableSetColumnIndex(3);
            ImGui::Text("%s", game.black_player_name.c_str());

            ImGui::TableSetColumnIndex(4);
            ImGui::Text("%s", game.event.c_str());

            
            ImGui::TableSetColumnIndex(5);
            float columnWidth = ImGui::GetColumnWidth();
            float textWidth = ImGui::CalcTextSize(game.result.c_str()).x;
            ImGui::SetCursorPosX(ImGui::GetCursorPosX() + (columnWidth - textWidth) * 0.5f);
            ImGui::Text("%s", game.result.c_str());
            
            ImGui::TableSetColumnIndex(6);
            columnWidth = ImGui::GetColumnWidth();
            textWidth = ImGui::CalcTextSize(game.date.c_str()).x;
            ImGui::SetCursorPosX(ImGui::GetCursorPosX() + (columnWidth - textWidth) * 0.5f);
            ImGui::Text("%s", game.date.c_str());


           
             // Make the entire row selectable
             ImGui::TableSetColumnIndex(0);
             bool isSelected = (selectedRow == row);
             
             if (ImGui::Selectable(("##row" + std::to_string(row)).c_str(), isSelected, 
                 ImGuiSelectableFlags_SpanAllColumns | ImGuiSelectableFlags_AllowItemOverlap)) {
                 selectedRow = row;
                 printf("Selected game ID: %d\n", game.game_db_id);
             }
             
             // Highlight selected row
             if (isSelected) {
                 ImGui::TableSetBgColor(ImGuiTableBgTarget_RowBg0, 
                     ImGui::GetColorU32(ImVec4(0.3f, 0.3f, 0.7f, 0.3f)));
             }
        }

        
        
        ImGui::EndTable();
    }
    ImGui::PopStyleVar(); // Pop the cell padding style

    // Bottom buttons - responsive
    float backButtonWidth = std::max(80.0f, contentWidth * 0.2f);
    float startButtonWidth = std::max(80.0f, contentWidth * 0.2f);
    float backButtonHeight = std::max(25.0f, contentRegion.y * 0.1f);
    float bottomMargin = std::max(5.0f, contentRegion.y * 0.02f);
    float backButtonY = contentHeight - backButtonHeight - bottomMargin;

    ImGui::SetCursorPos({0, backButtonY});
    if (ImGui::Button("Back", {backButtonWidth, backButtonHeight})) {
        requestedAction =  UIAction::Back;
    }
    
    ImGui::SameLine();
    char buffer[LIMIT];
    sprintf(buffer, "Found %zu games\0", m_CachedGameHeaders.size());
    // Display result count
    ImVec2 textsize = ImGui::CalcTextSize(buffer);
    SetCursorForCenteredElement(textsize.x, contentRegion);
    ImGui::Text("%s", buffer);
    ImGui::SameLine();

    bool canStartGame = selectedRow >= 0 && selectedRow < m_CachedGameHeaders.size();
    // Start Game button
    ImGui::SameLine();
    ImGui::SetCursorPosX(contentWidth - startButtonWidth);

    ImGui::BeginDisabled(!canStartGame); // Disable if no name is set
    if (ImGui::Button("Load Game", {startButtonWidth, backButtonHeight})) {
       
        m_SelectedDatabaseGameId = m_CachedGameHeaders[selectedRow].game_db_id;
        printf("Loading game with ID: %d\n", m_SelectedDatabaseGameId);
        requestedAction = UIAction::LoadDatabaseGame;
    }
    ImGui::EndDisabled(); // End disabled state

    ImGui::EndChild(); // End content child
    ImGui::EndChild(); // End panel child
    return requestedAction;
}

void UIManager::RenderDatabasePanel(bool* p_open) {
    if (!*p_open) {
        //m_db_needs_list_refresh = true; // Setze für den nächsten Öffnungsversuch zurück
        return;
    }

    ImGui::Begin("Datenbank-Browser", p_open);

    /*ChessDatabase* db_instance = nullptr;
    try {
        Application& app = Application::Get(); // Holt die Referenz
        db_instance = app.GetChessDatabase();  // Ruft die Getter-Methode aus Application auf
    } catch (const std::exception& e) {
        ImGui::TextColored(ImVec4(1.0f, 0.0f, 0.0f, 1.0f), "FEHLER: Application-Instanz nicht verfügbar!");
        ImGui::TextWrapped("Details: %s", e.what());
        ImGui::End();
        return;
    }

    if (!db_instance) {
        ImGui::TextColored(ImVec4(1.0f, 0.0f, 0.0f, 1.0f), "FEHLER: Datenbankverbindung nicht verfügbar!");
        ImGui::TextWrapped("Stellen Sie sicher, dass die Datenbank-Datei korrekt initialisiert wurde.");
        ImGui::End();
        return;
    }

    // UI-Elemente für Filter (verwendet UIManager-Member m_db_filter_white etc.)
    ImGui::Text("Spiele suchen:");
    ImGui::InputText("Weiß##DBFilter", m_db_filter_white, IM_ARRAYSIZE(m_db_filter_white));
    ImGui::SameLine();
    ImGui::InputText("Schwarz##DBFilter", m_db_filter_black, IM_ARRAYSIZE(m_db_filter_black));
    ImGui::InputText("Event##DBFilter", m_db_filter_event, IM_ARRAYSIZE(m_db_filter_event));
    ImGui::SameLine();
    ImGui::InputText("ECO##DBFilter", m_db_filter_eco, IM_ARRAYSIZE(m_db_filter_eco));

    if (ImGui::Button("Suchen##DBFilter") || m_db_needs_list_refresh) {
        std::cout << "Suche Spiele mit Filtern: W='" << m_db_filter_white
                  << "', B='" << m_db_filter_black << "', E='" << m_db_filter_event
                  << "', ECO='" << m_db_filter_eco << "'" << std::endl;

        m_db_game_list_cache = db_instance->findGames(
            m_db_filter_white,
            m_db_filter_black,
            m_db_filter_event,
            m_db_filter_eco,
            100 // Limit der Ergebnisse
        );
        m_db_selected_game_idx = -1;
        m_db_needs_list_refresh = false;
        if (m_db_game_list_cache.empty()) {
            // Erwäge hier ein ImGui-Popup statt std::cout
            std::cout << "Keine Spiele für die aktuellen Filter gefunden." << std::endl;
            // this->ShowModalPopup("Suche", "Keine Spiele für die Filter gefunden.");
        } else {
            std::cout << m_db_game_list_cache.size() << " Spiele gefunden." << std::endl;
        }
    }
    ImGui::Separator();

    ImGui::Text("Gefundene Spiele: %zu", m_db_game_list_cache.size());

    float list_height = ImGui::GetContentRegionAvail().y - ImGui::GetFrameHeightWithSpacing() * 2.5f;
    if (list_height < ImGui::GetTextLineHeightWithSpacing() * 5) list_height = ImGui::GetTextLineHeightWithSpacing() * 5;

    if (ImGui::BeginListBox("##DBGameList", ImVec2(-FLT_MIN, list_height))) {
        for (int i = 0; i < m_db_game_list_cache.size(); ++i) {
            const auto& header = m_db_game_list_cache[i];
            std::stringstream ss;
            ss << "#" << header.game_db_id << ": "
               << header.white_player_name << " (" << (header.white_elo ? std::to_string(*header.white_elo) : "----") << ") vs "
               << header.black_player_name << " (" << (header.black_elo ? std::to_string(*header.black_elo) : "----") << ") "
               << "[" << header.result << "]";
            if (header.event != "Unknown" && !header.event.empty()) ss << " - " << header.event;
            if (!header.eco_code.empty() && header.eco_code != "?") ss << " (" << header.eco_code << ")";

            if (ImGui::Selectable(ss.str().c_str(), m_db_selected_game_idx == i)) {
                m_db_selected_game_idx = i;
            }
            if (ImGui::IsItemHovered()) {
                ImGui::BeginTooltip();
                ImGui::Text("ID: %d", header.game_db_id);
                ImGui::Text("Event: %s, Ort: %s, Runde: %s", header.event.c_str(), header.site.c_str(), header.round.c_str());
                ImGui::EndTooltip();
            }
        }
        ImGui::EndListBox();
    }

    if (m_db_selected_game_idx != -1 && m_db_selected_game_idx < m_db_game_list_cache.size()) {
        if (ImGui::Button("Ausgewähltes Spiel laden und abspielen", ImVec2(-FLT_MIN, 0))) {
            int game_to_load_id = m_db_game_list_cache[m_db_selected_game_idx].game_db_id;
            std::cout << "Versuche Spiel zu laden, ID: " << game_to_load_id << std::endl;
            std::optional<FullGameData> game_data_opt = db_instance->loadFullGame(game_to_load_id);
            //std::optional<FullGameData> game_data_opt;

           
            if (game_data_opt) {
                std::cout << "Spiel ID " << game_to_load_id << " erfolgreich geladen." << std::endl;
                this->NotifyGameLoadedFromDatabase(*game_data_opt);
            } else {
                std::cerr << "UIManager: Fehler beim Laden von Spiel ID " << game_to_load_id << std::endl;
                // this->ShowModalPopup("Fehler", "Spiel konnte nicht geladen werden.", true);
            }
        }
    } else {
        ImGui::BeginDisabled();
        ImGui::Button("Ausgewähltes Spiel laden und abspielen", ImVec2(-FLT_MIN, 0));
        ImGui::EndDisabled();
    }*/
    ImGui::End();
}

void UIManager::SetDatabaseGames(const std::vector<GameHeader>& games) {
    m_CachedGameHeaders = games;
}

UIAction UIManager::DrawPlayLocalHuman() {
    // Static variables to store the user's selections
    //static char playerWhiteName[32] = "";
    //static char playerBlackName[32] = "";
    UIAction action = UIAction::None;
    // Responsive panel sizing (gleich wie andere Panels)
    ImVec2 window_size = ImGui::GetWindowSize();
    ImVec2 panelSize = {
        window_size.x * 0.9f,
        window_size.y * 0.8f
    };
    
    // Center panel
    ImGui::SetCursorPos({(window_size.x - panelSize.x)*0.5f, (window_size.y - panelSize.y)*0.5f});
    ImGui::BeginChild("##PlayOptionsMenu", panelSize, true, ImGuiWindowFlags_NoScrollbar);
    
    // Content with responsive padding
    const float padding = panelSize.x * 0.06f;
    float contentWidth = panelSize.x - 2*padding;
    float contentHeight = panelSize.y - 2*padding;
    
    ImGui::SetCursorPos({padding, padding});
    ImGui::BeginChild("##LocalGameContent", {contentWidth, contentHeight});
    
    // Title
    ImGui::TextColored(ImVec4(1, 1, 0.5f, 1), "Human vs Human Game");
    ImGui::Separator();
    ImGui::Spacing();
    

    float labelWidth = ImGui::CalcTextSize("Player White:").x + ImGui::GetStyle().ItemSpacing.x;


    // Player name inputs
    ImGui::Text("Player White:");
    ImGui::SameLine(labelWidth);
    ImGui::SetNextItemWidth(contentWidth -labelWidth);
    ImGui::InputText("##PlayerWhiteName", m_PendingGameSettings.m_LocalPlayerName, IM_ARRAYSIZE(m_PendingGameSettings.m_LocalPlayerName));
    
    ImGui::Spacing();
    
    ImGui::Text("Player Black:");
    ImGui::SameLine(labelWidth);
    ImGui::SetNextItemWidth(contentWidth - labelWidth);
    ImGui::InputText("##PlayerBlackName", m_PendingGameSettings.m_LocalOpponentName, IM_ARRAYSIZE(m_PendingGameSettings.m_LocalOpponentName));
    
    ImGui::Spacing();
    ImGui::Separator();
    ImGui::Spacing();

   

    // Bottom buttons - responsive
    float backButtonWidth = std::max(80.0f, contentWidth * 0.2f);
    float startButtonWidth = std::max(100.0f, contentWidth * 0.25f);
    float backButtonHeight = panelSize.y * 0.08f;
    float bottomMargin = std::max(5.0f, panelSize.y * 0.02f);
    float backButtonY = contentHeight - backButtonHeight - bottomMargin;

    ImGui::SetCursorPos({0, backButtonY});
    if (ImGui::Button("Back", {backButtonWidth, backButtonHeight})) {
        action =  UIAction::Back;
    }
    
    bool canConnect = strlen(m_PendingGameSettings.m_LocalPlayerName) > 0 && strlen(m_PendingGameSettings.m_LocalOpponentName) > 0;
    // Start Game button
    ImGui::SameLine();
    ImGui::SetCursorPosX(contentWidth - startButtonWidth);
    ImGui::BeginDisabled(!canConnect); // Disable if no name is set
    
    if (ImGui::Button("Start Game", {startButtonWidth, backButtonHeight})) {
        m_lockRotate = false;
        action =  UIAction::StartGame;
    }
    ImGui::EndDisabled(); // End disabled state
    
    ImGui::EndChild(); // End content child
    ImGui::EndChild(); // End panel child
    
    return action;
}
UIAction UIManager::DrawPlayLocalEngine(){

    UIAction action = UIAction::None;
    // Responsive panel sizing (gleich wie andere Panels)
    ImVec2 window_size = ImGui::GetWindowSize();
    ImVec2 panelSize = {
        window_size.x * 0.9f,
        window_size.y * 0.8f
    };
    
    // Center panel
    ImGui::SetCursorPos({(window_size.x - panelSize.x)*0.5f, (window_size.y - panelSize.y)*0.5f});
    ImGui::BeginChild("##PlayOptionsMenu", panelSize, true, ImGuiWindowFlags_NoScrollbar);
    
    // Content with responsive padding
    const float padding = panelSize.x * 0.06f;
    float contentWidth = panelSize.x - 2*padding;
    float contentHeight = panelSize.y - 2*padding;
    
    ImGui::SetCursorPos({padding, padding});
    ImGui::BeginChild("##BotGameContent", {contentWidth, contentHeight});
    
    // Title
    ImGui::TextColored(ImVec4(1, 1, 0.5f, 1), "Play Against Bot");
    ImGui::Separator();
    ImGui::Spacing();
    

    float labelWidth = ImGui::CalcTextSize("Select your color:").x + ImGui::GetStyle().ItemSpacing.x;

    // Color selection section
    ImGui::Text("Select your color:");
    ImGui::SameLine(labelWidth);
    
    ImGui::SetNextItemWidth(contentWidth - labelWidth);
    const char* colorOptions[] = {"White", "Black", "Random"};
    ImGui::Combo("##ColorChoice", &m_PendingGameSettings.selectedColor, colorOptions, 3);
    ImGui::Spacing();

    ImGui::Text("Your Name:");
    ImGui::SameLine(labelWidth);
    ImGui::SetNextItemWidth(contentWidth - labelWidth);
    ImGui::InputText("##PlayerName", m_PendingGameSettings.m_LocalPlayerName, IM_ARRAYSIZE(m_PendingGameSettings.m_LocalPlayerName));
    


    ImGui::Spacing();
    ImGui::Separator();
    ImGui::Spacing();
    
    // Engine difficulty section
    ImGui::Text("Engine depth:");
    ImGui::SetNextItemWidth(contentWidth);
    ImGui::SliderInt("##EngineDifficulty", &m_PendingGameSettings.engineDifficulty, 1, 5, "%d");
    ImGui::Spacing();
    
    // Difficulty labels - responsive
    float labelSpacing = contentWidth / 5.0f;
    ImGui::TextDisabled("1: Beginner");
    ImGui::SameLine(labelSpacing);
    ImGui::TextDisabled("2: Easy");
    ImGui::SameLine(2 * labelSpacing);
    ImGui::TextDisabled("3: Intermediate");
    ImGui::SameLine(3 * labelSpacing);
    ImGui::TextDisabled("4: Hard");
    ImGui::SameLine(4 * labelSpacing);
    ImGui::TextDisabled("5: Advanced");
    
    ImGui::Spacing();
    ImGui::Separator();
    ImGui::Spacing();
    
    // Bottom buttons - responsive
    float backButtonWidth = std::max(80.0f, contentWidth * 0.2f);
    float startButtonWidth = std::max(100.0f, contentWidth * 0.25f);
    float backButtonHeight = std::max(25.0f, panelSize.y * 0.08f);
    float bottomMargin = std::max(5.0f, panelSize.y * 0.02f);
    float backButtonY = contentHeight - backButtonHeight - bottomMargin;

    ImGui::SetCursorPos({0, backButtonY});
    if (ImGui::Button("Back", {backButtonWidth, backButtonHeight})) {
        action = UIAction::Back;
    }
    
    bool canStartGame = strlen(m_PendingGameSettings.m_LocalPlayerName) > 0;

    // Start Game button
    ImGui::SameLine();
    ImGui::SetCursorPosX(contentWidth - startButtonWidth);
    ImGui::BeginDisabled(!canStartGame); // Disable if no name is set
        if (ImGui::Button("Start Game", {startButtonWidth, backButtonHeight})) {
            m_lockRotate = true;
            //m_rotate = (m_PendingGameSettings.selectedColor == 1); // Rotate the board if the player is black
            action =  UIAction::StartGame;
        }
    ImGui::EndDisabled(); // End disabled state
    
    ImGui::EndChild();
    ImGui::EndChild();
    
    return action;
}



UIAction UIManager::DrawPlayNetworkHostP2P(){
    
    
    //m_NetworkPort = std::atoi(m_NetworkPortBuffer);

    // Responsive panel sizing (gleich wie HostAnalysis)
    ImVec2 window_size = ImGui::GetWindowSize();
    ImVec2 panelSize = {
        window_size.x * 0.9f,
        window_size.y * 0.8f
    };
    
    // Center panel
    ImGui::SetCursorPos({(window_size.x - panelSize.x)*0.5f, (window_size.y - panelSize.y)*0.5f});
    ImGui::BeginChild("##HostGameMenu", panelSize, true, ImGuiWindowFlags_NoScrollbar);
    
    // Content with responsive padding
    const float padding = panelSize.x * 0.06f;
    float contentWidth = panelSize.x - 2*padding;
    float contentHeight = panelSize.y - 2*padding;
    
    ImGui::SetCursorPos({padding, padding});
    ImGui::BeginChild("##Content", {contentWidth, contentHeight});
    
    // Title
    ImGui::TextColored(ImVec4(1, 1, 0.5f, 1), "Host P2P Game");
    ImGui::Separator();
    ImGui::Spacing();
    
    int labelWidth = ImGui::CalcTextSize("Your Name:").x + ImGui::GetStyle().ItemSpacing.x;

    // Port input
    ImGui::Text("Port:");
    ImGui::SameLine(labelWidth);
    ImGui::SetNextItemWidth(contentWidth - labelWidth);
    ImGui::InputText("##Port", m_PendingGameSettings.networkPort, 6, ImGuiInputTextFlags_CharsDecimal);
    ImGui::Spacing();

    ImGui::Text("Your Name:");
    ImGui::SameLine(labelWidth);
    ImGui::SetNextItemWidth(contentWidth - labelWidth);
    ImGui::InputText("##PlayerName", m_PendingGameSettings.m_LocalPlayerName, IM_ARRAYSIZE(m_PendingGameSettings.m_LocalPlayerName));
    ImGui::Spacing();
    // Server control button
    bool canStartServer = strlen(m_PendingGameSettings.m_LocalPlayerName) > 0 && atoi(m_PendingGameSettings.networkPort) > 0;

    UIAction action = UIAction::None;
    float buttonHeight = std::max(30.0f, panelSize.y * 0.1f);
    
    if (!m_ServerStartedP2P) {
        ImGui::BeginDisabled(!canStartServer); // Disable if no name or port is set
        if (ImGui::Button("Start Server", {contentWidth, buttonHeight})) {
            action = UIAction::StartServerP2P;
            m_ServerStartedP2P = true;
        }
        ImGui::EndDisabled(); // End disabled state
    } else {
        if (ImGui::Button("Stop Server", {contentWidth, buttonHeight})) {
            action = UIAction::StopServer;
            m_ServerStartedP2P = false;
        }
    }
    ImGui::Spacing();
    
    // Status section - USE DISPLAY DATA ONLY
    if (!m_ServerStartedP2P) {
        ImGui::TextColored(ImVec4(0.7f, 0.7f, 0.7f, 1), "Server stopped");
    } else {
        // Server status
        if (!m_NetworkStatusMessage.empty()) {
            ImVec4 serverColor = m_NetworkStatusIsError ? 
                ImVec4(1, 0.4f, 0.4f, 1) : ImVec4(0.4f, 1, 0.4f, 1);
            ImGui::TextColored(serverColor, "%s", m_NetworkStatusMessage.c_str());
        } else {
            ImGui::TextColored(ImVec4(1, 1, 0, 1), "Starting server...");
        }
        
        // Client connection status - USE DISPLAY DATA ONLY
        ImGui::Text("Client: ");
        ImGui::SameLine();
        if (m_ServerStartedP2P) {
            if (!m_ConnectedClients.empty()) {
                ImGui::TextColored(ImVec4(0.4f, 1, 0.4f, 1), "%s connected", m_ConnectedClients[0].c_str());
            } else {
                ImGui::TextColored(ImVec4(0.7f, 0.7f, 0.7f, 1), "[waiting...]");
            }
        } else {
            ImGui::TextColored(ImVec4(0.7f, 0.7f, 0.7f, 1), "Not connected");
        }
    }
    
    // Error messages
    if (!m_NetworkStatusMessage.empty() && m_NetworkStatusIsError) {
        ImGui::TextColored(ImVec4(1, 0.4f, 0.4f, 1), "⚠ %s", m_NetworkStatusMessage.c_str());
    }
    
    // Bottom buttons - responsive wie HostAnalysis
    float backButtonWidth = std::max(80.0f, contentWidth * 0.2f);
    float startButtonWidth = std::max(100.0f, contentWidth * 0.2f);
    float backButtonHeight = std::max(25.0f, panelSize.y * 0.1f);
    float bottomMargin = std::max(5.0f, panelSize.y * 0.02f);
    float backButtonY = contentHeight - backButtonHeight - bottomMargin;

    ImGui::SetCursorPos({0, backButtonY});
    if (ImGui::Button("Back", {backButtonWidth, backButtonHeight})) {
        if (m_ServerStartedP2P) {
            m_ServerStartedP2P = false;
        }
        action = UIAction::Back;
    }

    // Start Game button - USE DISPLAY DATA ONLY
    ImGui::SameLine();
    ImGui::SetCursorPosX(contentWidth - startButtonWidth);
    bool canStartGame = m_ConnectedClients.size() == 1; // Use display data instead of NetworkManager
    ImGui::BeginDisabled(!canStartGame);
    if (ImGui::Button("Start Game", {startButtonWidth, backButtonHeight})) {
        action = UIAction::StartNetworkGame;
    }
    ImGui::EndDisabled();
    
    ImGui::EndChild();
    ImGui::EndChild();
    
    return action;
}


UIAction UIManager::DrawPlayNetworkHostAnalysis(){

    
    //m_NetworkPort = std::atoi(m_NetworkPortBufferAnalysis);

    // Responsive panel sizing
    ImVec2 window_size = ImGui::GetWindowSize();
    ImVec2 panelSize = {
        window_size.x * 0.9f,
        window_size.y * 0.8f
    };
    
    // Center panel
    ImGui::SetCursorPos({(window_size.x - panelSize.x)*0.5f, (window_size.y - panelSize.y)*0.5f});
    ImGui::BeginChild("##HostAnalysisMenu", panelSize, true, ImGuiWindowFlags_NoScrollbar);
    
    // Content with responsive padding
    const float padding = panelSize.x * 0.06f;
    float contentWidth = panelSize.x - 2*padding;
    float contentHeight = panelSize.y - 2*padding;
    
    ImGui::SetCursorPos({padding, padding});
    ImGui::BeginChild("##Content", {contentWidth, contentHeight});
    
    // Title
    ImGui::TextColored(ImVec4(1, 1, 0.5f, 1), "Host Analysis Game");
    ImGui::Separator();
    ImGui::Spacing();
    
    // Port input
    ImGui::Text("Port:");
    ImGui::SameLine();
    ImGui::SetNextItemWidth(contentWidth);
    ImGui::InputText("##Port", m_PendingGameSettings.networkPort, 6, ImGuiInputTextFlags_CharsDecimal);
    ImGui::Spacing();

    ImGui::Text("Time Control (Minutes):");
    ImGui::SetNextItemWidth(contentWidth);
    ImGui::SliderInt("##TimeControl", &m_PendingGameSettings.minutes, 1, 10, "%d");
    ImGui::Spacing();
    
    ImGui::Separator();
    ImGui::Spacing();

    // Server control button
    UIAction action = UIAction::None;
    float buttonHeight = std::max(30.0f, panelSize.y * 0.1f);
    
    if (!m_ServerStartedAnalysis) {
        if (ImGui::Button("Start Server", {contentWidth, buttonHeight})) {
            action = UIAction::StartServerAnalysis;
            m_ServerStartedAnalysis = true;
        }
    } else {
        if (ImGui::Button("Stop Server", {contentWidth, buttonHeight})) {
            action = UIAction::StopServer;
            m_ServerStartedAnalysis = false;
        }
    }
    ImGui::Spacing();
    
    // Status section - USE DISPLAY DATA ONLY
    if (!m_ServerStartedAnalysis) {
        ImGui::TextColored(ImVec4(0.7f, 0.7f, 0.7f, 1), "Server stopped");
    } else {
        // Server status
        if (!m_NetworkStatusMessage.empty()) {
            ImVec4 serverColor = m_NetworkStatusIsError ? 
                ImVec4(1, 0.4f, 0.4f, 1) : ImVec4(0.4f, 1, 0.4f, 1);
            ImGui::TextColored(serverColor, "%s", m_NetworkStatusMessage.c_str());
        } else {
            ImGui::TextColored(ImVec4(1, 1, 0, 1), "Starting server...");
        }
        
        // Player connection status - USE DISPLAY DATA ONLY
        ImGui::Text("Players: ");
        ImGui::SameLine();
        if (m_ConnectedClients.size() >= 2) {
            ImGui::TextColored(ImVec4(0.4f, 1, 0.4f, 1), "2/2 connected");
        } else if (m_ConnectedClients.size() == 1) {
            ImGui::TextColored(ImVec4(1, 1, 0, 1), "1/2 connected");
        } else {
            ImGui::TextColored(ImVec4(0.7f, 0.7f, 0.7f, 1), "0/2 connected");
        }
    }
    
    // Error messages
    if (!m_NetworkStatusMessage.empty() && m_NetworkStatusIsError) {
        ImGui::TextColored(ImVec4(1, 0.4f, 0.4f, 1), "⚠ %s", m_NetworkStatusMessage.c_str());
    }
    
    // Bottom buttons - responsive
    float backButtonWidth = std::max(80.0f, contentWidth * 0.2f);
    float startButtonWidth = std::max(100.0f, contentWidth * 0.2f);
    float backButtonHeight = std::max(25.0f, panelSize.y * 0.1f);
    float bottomMargin = std::max(5.0f, panelSize.y * 0.02f);
    float backButtonY = contentHeight - backButtonHeight - bottomMargin;

    ImGui::SetCursorPos({0, backButtonY});
    if (ImGui::Button("Back", {backButtonWidth, backButtonHeight})) {
        if (m_ServerStartedAnalysis) {
            m_ServerStartedAnalysis = false;
        }
        action = UIAction::Back;
        if(m_DemoMode) action = UIAction::Play;
    }

    // Start Game button - USE DISPLAY DATA ONLY
    ImGui::SameLine();
    ImGui::SetCursorPosX(contentWidth - startButtonWidth);
    bool canStartGame = m_ConnectedClients.size() >= 2; // Use display data instead of NetworkManager
    ImGui::BeginDisabled(!canStartGame);
    if (ImGui::Button("Start Game", {startButtonWidth, backButtonHeight})) {
        action = UIAction::StartNetworkGame;
    }
    ImGui::EndDisabled();
    
    ImGui::EndChild();
    ImGui::EndChild();
    
    return action;
}



UIAction UIManager::DrawPlayNetworkJoin(){
    //static char ipAddress[64] = "127.0.0.1";
    //static char port[16] = "54321";

    // Store values for Application access
    //m_NetworkIP = std::string(ipAddress);
    //m_NetworkPort = std::atoi(port);

    // Responsive panel sizing (gleich wie andere Panels)
    ImVec2 window_size = ImGui::GetWindowSize();
    ImVec2 panelSize = {
        window_size.x * 0.9f,
        window_size.y * 0.8f
    };
    
    // Center panel
    ImGui::SetCursorPos({(window_size.x - panelSize.x)*0.5f, (window_size.y - panelSize.y)*0.5f});
    ImGui::BeginChild("##JoinGameMenu", panelSize, true, ImGuiWindowFlags_NoScrollbar);
    
    // Content with responsive padding
    const float padding = panelSize.x * 0.06f;
    float contentWidth = panelSize.x - 2*padding;
    float contentHeight = panelSize.y - 2*padding;
    
    ImGui::SetCursorPos({padding, padding});
    ImGui::BeginChild("##Content", {contentWidth, contentHeight});
    
    // Title
    ImGui::TextColored(ImVec4(1, 1, 0.5f, 1), "Join Network Game");
    ImGui::Separator();
    ImGui::Spacing();
    
    int labelWidth = ImGui::CalcTextSize("Your Name:").x + ImGui::GetStyle().ItemSpacing.x;

    // Input fields
    ImGui::Text("Host:");
    ImGui::SameLine(labelWidth);
    ImGui::SetNextItemWidth(contentWidth - labelWidth);
    ImGui::InputText("##IPAddress", m_PendingGameSettings.nettworkAddress, 16);
    ImGui::Spacing();

    ImGui::Text("Port:");
    ImGui::SameLine(labelWidth);
    ImGui::SetNextItemWidth(contentWidth - labelWidth);
    ImGui::InputText("##Port", m_PendingGameSettings.networkPort, 6, ImGuiInputTextFlags_CharsDecimal);
    ImGui::Spacing();

    ImGui::Text("Your Name:");
    ImGui::SameLine(labelWidth);
    ImGui::SetNextItemWidth(contentWidth - labelWidth);
    ImGui::InputText("##PlayerName", m_PendingGameSettings.m_LocalPlayerName, IM_ARRAYSIZE(m_PendingGameSettings.m_LocalPlayerName));
    ImGui::Spacing();
    
    // Connect/Disconnect button
    UIAction action = UIAction::None;
    float buttonHeight = std::max(30.0f, panelSize.y * 0.1f);
    
    bool canConnect = strlen(m_PendingGameSettings.m_LocalPlayerName) > 0;
    if (!m_NetworkConnected) {
        if(!m_NetworkStatusMessage.empty() && !m_NetworkStatusIsError && 
            m_NetworkStatusMessage.find("Connecting") != std::string::npos
        ){
            if (ImGui::Button("Stop", {contentWidth, buttonHeight})) {
                action = UIAction::DisconnectFromServer;
            }
        }else {
            ImGui::BeginDisabled(!canConnect);
            if (ImGui::Button("Connect", {contentWidth, buttonHeight})) {
                action = UIAction::ConnectToServer;
            }
            ImGui::EndDisabled();
        }
        
    } else {
        if (ImGui::Button("Disconnect", {contentWidth, buttonHeight})) {
            action = UIAction::DisconnectFromServer;
        }
    }
    ImGui::Spacing();
    
    // Status section
 
    if (!m_NetworkConnected) {
        if (!canConnect){
            ImGui::TextColored(ImVec4(0.7f, 0.7f, 0.7f, 1), "Please enter your name to connect");
        }
        else if (!m_NetworkStatusMessage.empty() && !m_NetworkStatusIsError && 
            m_NetworkStatusMessage.find("Connecting") != std::string::npos) {
            ImGui::TextColored(ImVec4(1, 1, 0, 1), "Connecting...");
        } else {
            ImGui::TextColored(ImVec4(0.7f, 0.7f, 0.7f, 1), "Not connected");
        }
    } else {
        ImGui::TextColored(ImVec4(0.4f, 1, 0.4f, 1), "Connected to %s", m_PendingGameSettings.nettworkAddress);
    }
    
    // Error messages
    if (!m_NetworkStatusMessage.empty() && m_NetworkStatusIsError) {
        ImGui::TextColored(ImVec4(1, 0.4f, 0.4f, 1), "⚠ %s", m_NetworkStatusMessage.c_str());
    }
    
    // Bottom buttons - responsive
    float backButtonWidth = std::max(80.0f, contentWidth * 0.2f);
    float backButtonHeight = std::max(25.0f, panelSize.y * 0.1f);
    float bottomMargin = std::max(5.0f, panelSize.y * 0.02f);
    float backButtonY = contentHeight - backButtonHeight - bottomMargin;

    ImGui::SetCursorPos({0, backButtonY});
    if (ImGui::Button("Back", {backButtonWidth, backButtonHeight})) {
        m_NetworkStatusMessage.clear(); // Clear status when leaving
        action = UIAction::Back;
        if(m_DemoMode) action = UIAction::Play;
        
    }
    
    ImGui::EndChild();
    ImGui::EndChild();
    
    return action;
}



UIAction UIManager::DrawGameOverDialog() {
    // Query GameStateManager to get game over status and winner/reason
    bool isMate = m_GameStateManager->IsMate();
    bool isStalemate = m_GameStateManager->IsStaleMate();
    bool isTimeOut = m_GameStateManager->IsTimeOut();
    UIAction action = UIAction::None;
    const char* popup_title = "Game Over!";
    
    if (isMate) {
       // Determine winner based on who's turn it is when mate is detected
       // The player whose turn it is when mate is detected is the one who got checkmated
       Colour playerTurn = m_GameStateManager->GetBoard().GetPlayerTurn(); // Player *to move* is checkmated
       popup_title = (playerTurn == Colour::White) ? "Checkmate! (Black Wins)" : "Checkmate! (White Wins)";
    } else if (isStalemate) {
       popup_title = "Stalemate!";
    } else if (isTimeOut) {
       // For timeout, the player who ran out of time loses
       bool whiteTimeOut = m_GameStateManager->IsWhiteTimeOut();
       popup_title = whiteTimeOut ? "Time Out! (Black Wins)" : "Time Out! (White Wins)";
    }

    ImGui::OpenPopup(popup_title);
    
    const char *buttonText = "Return to Main Menu.";
    ImVec2 textSize = ImGui::CalcTextSize(buttonText);

    // Center the popup
    ImVec2 center = ImGui::GetMainViewport()->GetCenter();
    ImVec2 window_size = ImGui::GetWindowSize();
    float popupwidth = std::max(textSize.x * 1.5f * 1.1f, window_size.x * 0.25f);
    
    ImGui::SetNextWindowPos(center, ImGuiCond_Always, ImVec2(0.5f, 0.5f));
    ImGui::SetNextWindowSize(ImVec2(popupwidth, window_size.y*0.25f), ImGuiCond_Always);

    ImGui::PushStyleVar(ImGuiStyleVar_WindowTitleAlign, ImVec2(0.5f, 0.5f));
    // Open the popup modal
    if (ImGui::BeginPopupModal(popup_title, NULL, ImGuiWindowFlags_AlwaysAutoResize)) {
        // Add more details about the game result here if needed
        
        ImVec2 spaceAvailable = ImGui::GetContentRegionAvail();
        spaceAvailable.x = popupwidth;
        
        SetCursorForCenteredElement(textSize.x*1.5f, spaceAvailable);
        ImGui::SetCursorPosY(ImGui::GetCursorPosY() + spaceAvailable.y/2 - textSize.y*1.0f); // Center vertically
        // Add buttons
        if (ImGui::Button(buttonText, ImVec2(textSize.x*1.5f, textSize.y*2.0f))) {
            // This button requests an action that will be handled by Application
            ImGui::CloseCurrentPopup();
            // The action will cause AppState to change in HandleUIAction
            // The game state will be reset by Application when transitioning away
            //ImGui::EndPopup(); // End popup before returning
            action =  UIAction::Back; // Request action to return to main menu
        }

        ImGui::EndPopup();
    }
    ImGui::PopStyleVar(); // Pop the style variable for window title alignment
    // No action returned if the dialog isn't open or a button wasn't clicked
    return action; // Return None if no action from the dialog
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

}


void UIManager::EngineUpdate(const Engine::BestContinuation& c){
    /*Application& application = Application::Get();
    application.m_BestContinuation = c;

    //Board moveTranslator(m_GameStateManager->GetBoard());

    std::ostringstream continuationText;
    for (LongAlgebraicMove m : application.m_BestContinuation.Continuation)
        continuationText << m.ToString() <<  " ";  

    application.m_BestContinuationAlgebraicMoves = continuationText.str();*/
    m_BestContinuation = c;
    std::ostringstream continuationText;
    for (LongAlgebraicMove m : c.Continuation)
        continuationText << m.ToString() <<  " ";
    m_bestContinuationAlgebraicMoves = continuationText.str();
}

void UIManager::OnSuccessfulMove() {
    //if(!m_lockRotate) m_rotate = !m_rotate;
}


