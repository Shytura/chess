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

#include <glm/glm.hpp>
#include <glm/gtc/type_ptr.hpp>
#include <unistd.h>
#include <libgen.h>

#include "Graphics/DebugContext.h"
#include "Graphics/Texture.h"
#include "Graphics/Framebuffer.h"
#include "ClockManager.h"



#include "Utility/FileDialog.h"

#include "Enums.h"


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
    io.FontDefault = io.Fonts->AddFontFromMemoryTTF(font, fontSize, 18.0f, &fontConfig);

    // ImGui Konfigurationsdatei
    if (!std::filesystem::exists("imgui.ini")){
        ImGui::LoadIniSettingsFromMemory(Resources::DEFAULT_IMGUI_INI);
    }
      
    // Modern Clean Style
    ImGui::StyleColorsDark();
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
    colors[ImGuiCol_Button] = ImVec4(0.20f, 0.25f, 0.35f, 1.00f);
    colors[ImGuiCol_ButtonHovered] = ImVec4(0.25f, 0.35f, 0.50f, 1.00f);
    colors[ImGuiCol_ButtonActive] = ImVec4(0.30f, 0.45f, 0.65f, 1.00f);
    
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
    m_BackgroundColour = { 0.06f, 0.06f, 0.08f, 1.0f }; // Darker, more modern background
    m_KingCheckColour = { 1.0f, 0.0f, 0.0f, 0.5f }; // Set the check color to red

    s_ShowSettingsWindow = false; // Boolean flag to show/hide the settings window
    s_ShowFENWindow = false;      // Boolean flag to show/hide the FEN window
    s_ShowEngineWindow = false;   // Boolean flag to show/hide the engine window
    s_ShowGameControlWindow = false; 
    s_ShowDatabaseWindow = true; //
    //if(m_playAgainstEngine || m_gameStarted) s_ShowGameControlWindow = false;

    m_rotate = false;
    m_lockRotate = true;
}






UIAction UIManager::Draw(AppState currentAppState) {
    UIAction requestedAction = UIAction::None; // Default: no action

    BeginFrame();

    const ImGuiViewport* viewport = ImGui::GetMainViewport();
    ImGui::SetNextWindowPos(viewport->WorkPos);
    ImGui::SetNextWindowSize(viewport->WorkSize);
    ImGui::SetNextWindowViewport(viewport->ID);

    // Set window flags for a background/fullscreen window
    ImGuiWindowFlags window_flags =
        ImGuiWindowFlags_NoDecoration |
        ImGuiWindowFlags_NoMove |
        ImGuiWindowFlags_NoResize |
        ImGuiWindowFlags_NoScrollbar |
        ImGuiWindowFlags_NoSavedSettings |
        ImGuiWindowFlags_NoBringToFrontOnFocus;
        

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
            case AppState::AnalyzeGamesScreen: requestedAction = DrawPlayAnalysis(); break;
            case AppState::OptionsScreen: requestedAction = DrawOptionsScreen(); break;
            case AppState::CreditsScreen: requestedAction = DrawCreditsScreen(); break;
            case AppState::InGameDouble:
                    RenderChessPanel(false, 1);
                    RenderChessPanel(true, 2);
                    break;
            case AppState::InGame:
                RenderChessPanel(m_rotate, 0);
                // Check for game over here to potentially change state if needed (could also happen in Application::Run after GSM::Update())
                if (m_GameStateManager->IsGameOver() && currentAppState != AppState::GameOverScreen) {
                    // If game over, the next frame's state will be GameOverScreen (handled in App::HandleUIAction) For this frame, we just finish drawing the InGame UI.
                }
                break;
            case AppState::GameOverScreen:
                RenderFrame(); // Still show the board? Or a static background?
                requestedAction = DrawGameOverDialog(); // Draw the game over popup
                break;
           
            case AppState::Exiting:break;
            default: ImGui::Text("Unknown App State!"); break;
        }

        ImGui::End(); // End the main application window
    }

    EndFrame();
    Renderer::Flush();


    // Optional: Draw any windows that should *always* be available regardless of AppState
    // (e.g., a debug console, a global settings panel triggered by a hotkey not a menu button)
    // RenderSettingsPanel(&s_ShowSettingsWindow); // Example: if settings is a persistent toggleable window

    return requestedAction; // Return the action detected during drawing
}



void UIManager::SetCursorForCenteredElement(float element_width, const ImVec2& window_size) {
    float pos_x = (window_size.x - element_width) * 0.5f;
    ImGui::SetCursorPosX(pos_x);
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
    ImGui::Text("Interface Theme:");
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
    }

    ImGui::Spacing();
    ImGui::Separator();
    ImGui::Spacing();

    // Board colors section
    ImGui::PushStyleColor(ImGuiCol_Text, ImVec4(0.45f, 0.70f, 0.95f, 1.00f));
    ImGui::TextUnformatted("Board Appearance");
    ImGui::PopStyleColor();
    ImGui::Spacing();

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
    }

    ImGui::Spacing();
    ImGui::Separator();
    ImGui::Spacing();

    // Action buttons at bottom - position them manually with padding
    float contentHeight = panelSize.y - 2*padding;
    ImGui::SetCursorPos({0, contentHeight - 30});
    
    if (ImGui::Button("Back", {120, 30})) {
        requestedAction = UIAction::Back;
    }
    
    ImGui::SameLine();
    
    ImGui::PushStyleColor(ImGuiCol_Button, ImVec4(0.20f, 0.60f, 0.20f, 1.00f));
    ImGui::PushStyleColor(ImGuiCol_ButtonHovered, ImVec4(0.25f, 0.70f, 0.25f, 1.00f));
    ImGui::PushStyleColor(ImGuiCol_ButtonActive, ImVec4(0.30f, 0.80f, 0.30f, 1.00f));
    
    if (ImGui::Button("Apply Settings", {120, 30})) {
        requestedAction = UIAction::ApplySettings;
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
        ImGui::StyleColorsDark();
    }
    
    ImGui::PopStyleColor(3);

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

    // Clean centered layout without panels
    const char* sub_menu_title = "Select Game Mode";
    ImVec2 title_size = ImGui::CalcTextSize(sub_menu_title);
    SetCursorForCenteredElement(title_size.x, window_size);
    ImGui::SetCursorPosY(ImGui::GetCursorPosY() + 100.0f);
    ImGui::TextUnformatted(sub_menu_title);

    ImGui::Spacing(); ImGui::Spacing(); ImGui::Spacing();

    // Centered buttons
    float button_width = 250.0f;
    float button_height = 60.0f;
    float button_spacing_y = 15.0f;

    SetCursorForCenteredElement(button_width, window_size);
    if (ImGui::Button("Local", ImVec2(button_width, button_height))) requestedAction = UIAction::PlayLocal;
    ImGui::Dummy(ImVec2(1.0f, button_spacing_y));

    SetCursorForCenteredElement(button_width, window_size);
    if (ImGui::Button("Network", ImVec2(button_width, button_height))) requestedAction = UIAction::PlayNetwork;
    ImGui::Dummy(ImVec2(1.0f, button_spacing_y));

    SetCursorForCenteredElement(button_width, window_size);
    if (ImGui::Button("Quizzes", ImVec2(button_width, button_height))) requestedAction = UIAction::Quizzes;
    ImGui::Dummy(ImVec2(1.0f, button_spacing_y));

    SetCursorForCenteredElement(button_width, window_size);
    if (ImGui::Button("Analyze Games", ImVec2(button_width, button_height))) requestedAction = UIAction::AnalyzeGames;
    ImGui::Dummy(ImVec2(1.0f, button_spacing_y * 2.0f));

    // Back button
    SetCursorForCenteredElement(button_width * 0.75f, window_size);
    if (ImGui::Button("Back", ImVec2(button_width * 0.75f, button_height * 0.75f))) requestedAction = UIAction::Back;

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

    // Centered buttons
    float button_width = 250.0f;
    float button_height = 60.0f;
    float button_spacing_y = 15.0f;

    SetCursorForCenteredElement(button_width, window_size);
    if (ImGui::Button("Engine", ImVec2(button_width, button_height))) requestedAction = UIAction::PlayLocalEngine;
    ImGui::Dummy(ImVec2(1.0f, button_spacing_y));

    SetCursorForCenteredElement(button_width, window_size);
    if (ImGui::Button("Human", ImVec2(button_width, button_height))) requestedAction = UIAction::PlayLocalHuman;
    ImGui::Dummy(ImVec2(1.0f, button_spacing_y * 2.0f));

    // Back button
    SetCursorForCenteredElement(button_width * 0.75f, window_size);
    if (ImGui::Button("Back", ImVec2(button_width * 0.75f, button_height * 0.75f))) requestedAction = UIAction::Back;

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

    // Centered buttons
    float button_width = 250.0f;
    float button_height = 60.0f;
    float button_spacing_y = 15.0f;

    SetCursorForCenteredElement(button_width, window_size);
    if (ImGui::Button("Host P2P Game", ImVec2(button_width, button_height))) requestedAction = UIAction::PlayNetworkHostP2P;
    ImGui::Dummy(ImVec2(1.0f, button_spacing_y));

    SetCursorForCenteredElement(button_width, window_size);
    if (ImGui::Button("Host Analysis Game", ImVec2(button_width, button_height))) requestedAction = UIAction::PlayNetworkHostAnalysis;
    ImGui::Dummy(ImVec2(1.0f, button_spacing_y));

    SetCursorForCenteredElement(button_width, window_size);
    if (ImGui::Button("Join Game", ImVec2(button_width, button_height))) requestedAction = UIAction::PlayNetworkJoin;
    ImGui::Dummy(ImVec2(1.0f, button_spacing_y * 2.0f));

    // Back button
    SetCursorForCenteredElement(button_width * 0.75f, window_size);
    if (ImGui::Button("Back", ImVec2(button_width * 0.75f, button_height * 0.75f))) requestedAction = UIAction::Back;

    return requestedAction;
}
UIAction UIManager::DrawPlayQuizzes() {
    ImVec2 window_size = ImGui::GetWindowSize();
    UIAction requestedAction = UIAction::None;

    // Clean centered layout without panels
    const char* sub_menu_title = "Quizzes";
    ImVec2 title_size = ImGui::CalcTextSize(sub_menu_title);
    SetCursorForCenteredElement(title_size.x, window_size);
    ImGui::SetCursorPosY(ImGui::GetCursorPosY() + 100.0f);
    ImGui::TextUnformatted(sub_menu_title);

    ImGui::Spacing(); ImGui::Spacing(); ImGui::Spacing();

    // Add your quizzes controls here
    float button_width = 200.0f;
    float button_height = 45.0f;
    float button_spacing_y = 15.0f;

    SetCursorForCenteredElement(button_width, window_size);
    if (ImGui::Button("Start Quiz", ImVec2(button_width, button_height))) requestedAction = UIAction::None;
    ImGui::Dummy(ImVec2(1.0f, button_spacing_y * 2.0f));

    // Back button
    SetCursorForCenteredElement(button_width * 0.9f, window_size);
    if (ImGui::Button("Back", ImVec2(button_width * 0.9f, button_height))) requestedAction = UIAction::Back;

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



UIAction UIManager::DrawPlayLocalHuman() {
    ImVec2 window_size = ImGui::GetWindowSize();
    UIAction requestedAction = UIAction::None;
    
    // Static variables to store the user's selections
    static char playerWhiteName[32] = "";
    static char playerBlackName[32] = "";

    // Create a centered panel with adequate size
    ImVec2 panelSize = {500, 400};
    ImGui::SetCursorPos({(window_size.x - panelSize.x)*0.5f, (window_size.y - panelSize.y)*0.5f});
    ImGui::BeginChild("##PlayOptionsMenu", panelSize, true);
    
    // Add internal padding
    const float padding = 20.0f;
    ImGui::SetCursorPos({padding, padding});
    ImGui::BeginChild("##LocalGameContent", {panelSize.x - 2*padding, panelSize.y - 2*padding}, false);
    
    // Title
    ImGui::TextColored(ImVec4(1, 1, 0.5f, 1), "Human vs Human Game");
    ImGui::Separator();
    ImGui::Spacing();
    
    // Player name inputs
    ImGui::Text("Player White: ");
    ImGui::SameLine();
    ImGui::InputText("##PlayerWhiteName", playerWhiteName, IM_ARRAYSIZE(playerWhiteName));
    
    ImGui::Separator();
    ImGui::Spacing();

    ImGui::Text("Player Black: ");
    ImGui::SameLine();
    ImGui::InputText("##PlayerBlackName", playerBlackName, IM_ARRAYSIZE(playerBlackName));
    
    ImGui::Spacing();
    ImGui::Separator();
    ImGui::Spacing();

    // Buttons at bottom - position manually with padding
    float contentHeight = panelSize.y - 2*padding;
    ImGui::SetCursorPos({0, contentHeight - 30});
    
    if (ImGui::Button("Back", {120, 30})) {
        requestedAction = UIAction::Back;
    }
    
    ImGui::SameLine();
    ImGui::SetCursorPosX(ImGui::GetContentRegionAvail().x - 120);
    if (ImGui::Button("Start Game", {120, 30})) {
        m_GameStateManager->Reset();
        m_GameStateManager->SetPlayAgainstEngine(false);
        m_lockRotate = false;
        
        requestedAction = UIAction::StartGame;
    }
    
    ImGui::EndChild(); // End content child
    ImGui::EndChild(); // End panel child
    
    return requestedAction;
}
UIAction UIManager::DrawPlayLocalEngine(){
    ImVec2 window_size = ImGui::GetWindowSize();
    UIAction requestedAction = UIAction::None;
    
    // Static variables to store the user's selections
    static int engineDifficulty = 3;  // Default to middle difficulty (1-5)
    static int selectedColor = 0;     // 0 = White, 1 = Black, 2 = Random
    
    // Create a centered panel with adequate size - increased width and height
    ImVec2 panelSize = {550, 450}; // Increased from {400, 400}
    ImGui::SetCursorPos({(window_size.x - panelSize.x)*0.5f, (window_size.y - panelSize.y)*0.5f});
    ImGui::BeginChild("##PlayOptionsMenu", panelSize, true);
    
    // Add internal padding
    const float padding = 20.0f;
    ImGui::SetCursorPos({padding, padding});
    ImGui::BeginChild("##BotGameContent", {panelSize.x - 2*padding, panelSize.y - 2*padding}, false);
    
    // Title
    ImGui::TextColored(ImVec4(1, 1, 0.5f, 1), "Play Against Bot");
    ImGui::Separator();
    ImGui::Spacing();
    
    // Color selection - evenly distributed across full width
    ImGui::Text("Select your color:");
    ImGui::Spacing();
    
    // Calculate available width for radio buttons
    float availableWidth = panelSize.x - 2*padding;
    
    // Use a table to evenly distribute the radio buttons with proper alignment
    if (ImGui::BeginTable("##ColorSelection", 3, ImGuiTableFlags_SizingStretchSame | ImGuiTableFlags_NoClip)) {
        ImGui::TableNextRow();
        
        // White (left aligned)
        ImGui::TableNextColumn();
        ImGui::RadioButton("White", &selectedColor, 0);
        
        // Black (center aligned)
        ImGui::TableNextColumn();
        float blackTextWidth = ImGui::CalcTextSize("Black").x + ImGui::GetFrameHeight() + ImGui::GetStyle().ItemInnerSpacing.x;
        ImGui::SetCursorPosX(ImGui::GetCursorPosX() + (ImGui::GetContentRegionAvail().x - blackTextWidth) * 0.5f);
        ImGui::RadioButton("Black", &selectedColor, 1);
        
        // Random (right aligned)
        ImGui::TableNextColumn();
        float randomTextWidth = ImGui::CalcTextSize("Random").x + ImGui::GetFrameHeight() + ImGui::GetStyle().ItemInnerSpacing.x;
        ImGui::SetCursorPosX(ImGui::GetCursorPosX() + ImGui::GetContentRegionAvail().x - randomTextWidth);
        ImGui::RadioButton("Random", &selectedColor, 2);
        
        ImGui::EndTable();
    }
    
    ImGui::Spacing();
    ImGui::Separator();
    ImGui::Spacing();
    
    // Engine difficulty slider - full width of the panel
    ImGui::Text("Engine depth:");
    float sliderWidth = panelSize.x - 2*padding; // Full width minus padding
    ImGui::SetNextItemWidth(sliderWidth);
    ImGui::SliderInt("##EngineDifficulty", &engineDifficulty, 1, 5, "%d");
    
    // Show difficulty level descriptions evenly distributed across full width
    if (ImGui::BeginTable("##DifficultyLabels", 5, ImGuiTableFlags_SizingStretchSame | ImGuiTableFlags_NoClip)) {
        ImGui::TableNextRow();
        
        // Level 1: Beginner (left aligned)
        ImGui::TableNextColumn();
        ImGui::TextDisabled("1: Beginner");
        
        // Level 2 (left-center aligned)
        ImGui::TableNextColumn();
        const char* level2Text = "2: Easy";
        float level2Width = ImGui::CalcTextSize(level2Text).x;
        ImGui::SetCursorPosX(ImGui::GetCursorPosX() + (ImGui::GetContentRegionAvail().x - level2Width) * 0.5f);
        ImGui::TextDisabled("%s",level2Text);
        
        // Level 3: Intermediate (center aligned)
        ImGui::TableNextColumn();
        const char* intermediateText = "3: Intermediate";
        float intermediateWidth = ImGui::CalcTextSize(intermediateText).x;
        ImGui::SetCursorPosX(ImGui::GetCursorPosX() + (ImGui::GetContentRegionAvail().x - intermediateWidth) * 0.5f);
        ImGui::TextDisabled("%s",intermediateText);
        
        // Level 4 (right-center aligned)
        ImGui::TableNextColumn();
        const char* level4Text = "4: Hard";
        float level4Width = ImGui::CalcTextSize(level4Text).x;
        ImGui::SetCursorPosX(ImGui::GetCursorPosX() + (ImGui::GetContentRegionAvail().x - level4Width) * 0.5f);
        ImGui::TextDisabled("%s",level4Text);
        
        // Level 5: Advanced (right aligned)
        ImGui::TableNextColumn();
        const char* advancedText = "5: Advanced";
        float advancedWidth = ImGui::CalcTextSize(advancedText).x;
        ImGui::SetCursorPosX(ImGui::GetCursorPosX() + ImGui::GetContentRegionAvail().x - advancedWidth);
        ImGui::TextDisabled("%s",advancedText);
        
        ImGui::EndTable();
    }
    
    ImGui::Spacing();
    ImGui::Separator();
    ImGui::Spacing();
    
    // Buttons at bottom - position manually with proper spacing
    float contentHeight = panelSize.y - 2*padding;
    ImGui::SetCursorPos({0, contentHeight - 30});
    
    if (ImGui::Button("Back", {120, 30})) {
        requestedAction = UIAction::Back;
    }
    
    // Proper spacing for Start Game button - use content region instead of panel size
    ImGui::SameLine();
    availableWidth = ImGui::GetContentRegionAvail().x;
    float startGameButtonWidth = 120.0f;
    ImGui::SetCursorPosX(ImGui::GetCursorPosX() + availableWidth - startGameButtonWidth);
    if (ImGui::Button("Start Game", {startGameButtonWidth, 30})) {
        m_GameStateManager->Reset();
        Colour botColour = (selectedColor == 0) ? Colour::Black : Colour::White; //NEED RANDOMIZE
        m_GameStateManager->SetBotColour(botColour);
        m_GameStateManager->SetBotDepth(engineDifficulty);
        m_lockRotate = true;
        m_rotate = (selectedColor == 1); // Rotate the board if the player is black
        m_GameStateManager->SetPlayAgainstEngine(true);
        m_GameStateManager->SetGameStarted(true); // FIX: Enable game logic to run
        requestedAction = UIAction::StartGame;
    }
    
    ImGui::EndChild(); // End content child
    ImGui::EndChild(); // End panel child
    
    return requestedAction;
}



UIAction UIManager::DrawPlayNetworkHostP2P(){
    ImVec2 window_size = ImGui::GetWindowSize();
    UIAction requestedAction = UIAction::None;
    
    // Static variables to store network settings
    static char port[16] = "54321";
    static bool serverStarted = false;
    static std::string statusMessage = "";
    static bool statusIsError = false;

    // Store port value for Application access
    m_NetworkPort = std::atoi(port);

    // Create a smaller centered panel
    ImVec2 panelSize = {350, 400};
    ImGui::SetCursorPos({(window_size.x - panelSize.x)*0.5f, (window_size.y - panelSize.y)*0.5f});
    ImGui::BeginChild("##HostGameMenu", panelSize, true);
    
    // Add internal padding
    const float padding = 20.0f;
    float contentWidth = panelSize.x - 2*padding;
    ImGui::SetCursorPos({padding, padding});
    ImGui::BeginChild("##HostContent", {contentWidth, panelSize.y - 2*padding}, false);
    
    // Title
    ImGui::TextColored(ImVec4(1, 1, 0.5f, 1), "Host Network Game");
    ImGui::Separator();
    ImGui::Spacing();
    
    // Use a table for consistent alignment
    if (ImGui::BeginTable("##HostInputTable", 2, ImGuiTableFlags_SizingFixedFit)) {
        ImGui::TableSetupColumn("Label", ImGuiTableColumnFlags_WidthFixed, 120.0f);
        ImGui::TableSetupColumn("Input", ImGuiTableColumnFlags_WidthStretch);
        
        // Port input row
        ImGui::TableNextRow();
        ImGui::TableNextColumn();
        ImGui::AlignTextToFramePadding();
        ImGui::Text("Port:");
        ImGui::TableNextColumn();
        ImGui::SetNextItemWidth(-1); // Use full available column width
        ImGui::InputText("##Port", port, IM_ARRAYSIZE(port), ImGuiInputTextFlags_CharsDecimal);
        
        ImGui::EndTable();
    }
    
    ImGui::Spacing();
    
    // Host/Stop button - spans full content width
    if (!serverStarted) {
        if (ImGui::Button("Start Server", {contentWidth, 40})) {
            requestedAction = UIAction::StartServerP2P;
            serverStarted = true;
            statusMessage = "Starting server...";
            statusIsError = false;
        }
    } else {
        if (ImGui::Button("Stop Server", {contentWidth, 40})) {
            requestedAction = UIAction::StopServer;
            serverStarted = false;
            statusMessage = "Server stopped";
            statusIsError = false;
        }
    }
    
    ImGui::Spacing();
    ImGui::Separator();
    ImGui::Spacing();
    
    // Calculate available height for status area (leave more space for buttons at bottom)
    float contentHeight = panelSize.y - 2*padding;
    float buttonAreaHeight = 60.0f; // Increased from 50px for more breathing room
    float currentY = ImGui::GetCursorPosY();
    float availableStatusHeight = contentHeight - currentY - buttonAreaHeight;
    
    // Status display with constrained height - only show scrollbar when needed
    ImGui::Text("Status:");
    ImGui::BeginChild("##StatusArea", {contentWidth, availableStatusHeight}, false, ImGuiWindowFlags_None);
    
    // Add top padding
    ImGui::Dummy(ImVec2(0.0f, 8.0f));
    
    // Server status display - use separate server and connection status
    if (!serverStarted) {
        ImGui::TextColored(ImVec4(1, 0.4f, 0.4f, 1), "Server stopped");
    } else {
        // Always show server status if we have it (this never gets overwritten)
        if (!m_ServerStatusMessage.empty()) {
            ImVec4 serverColor = m_ServerStatusIsError ? ImVec4(1, 0.4f, 0.4f, 1) : ImVec4(0.4f, 1, 0.4f, 1);
            ImGui::TextColored(serverColor, "%s", m_ServerStatusMessage.c_str());
        } else {
            // Fallback if no server status yet
            ImGui::Text("Server starting...");
        }
        
        // Always show connection status on second line when server is started
        if (m_NetworkConnected) {
            if (m_NetworkManager && m_NetworkManager->isServer()) {
                std::vector<std::string> clientIPs = m_NetworkManager->getConnectedClientIPs();
                if (!clientIPs.empty()) {
                   for(const std::string& ip : clientIPs) {
                        ImGui::TextColored(ImVec4(0.4f, 1, 0.4f, 1), "Connected client: %s", ip.c_str());
                    }
                } else {
                    ImGui::TextColored(ImVec4(0.4f, 1, 0.4f, 1), "Connected to client");
                }
            }
        } else {
            // This should now properly display in RED when disconnected
            ImGui::TextColored(ImVec4(1, 0.4f, 0.4f, 1), "Disconnected");
        }
    }
    
    // Show additional network error messages if any
    if (!m_NetworkStatusMessage.empty() && m_NetworkStatusIsError) {
        ImVec4 color = ImVec4(1, 0.4f, 0.4f, 1);
        ImGui::TextColored(color, "%s", m_NetworkStatusMessage.c_str());
    }
    

    
    // Add bottom padding
    ImGui::Dummy(ImVec2(0.0f, 8.0f));
    
    ImGui::EndChild(); // End status area
    
    // Buttons at bottom - position manually with padding
    ImGui::SetCursorPos({0, contentHeight - 30});
    if (ImGui::Button("Back", {120, 30})) {
        // Always send Back action - let Application handle server cleanup
        requestedAction = UIAction::Back;
        // Update local UI state for immediate feedback
        if (serverStarted) {
            serverStarted = false;
            statusMessage = "Server stopped";
            statusIsError = false;
        }
    }
    
    // Start game button positioned at the rightmost edge
    ImGui::SameLine();
    float startButtonWidth = 120.0f;
    ImGui::SetCursorPosX(contentWidth - startButtonWidth);
    ImGui::BeginDisabled(!m_NetworkConnected);
    if (ImGui::Button("Start Game", {startButtonWidth, 30})) {
        requestedAction = UIAction::StartNetworkGame;
    }
    ImGui::EndDisabled();
    
    ImGui::EndChild(); // End content child
    ImGui::EndChild(); // End panel child
    
    return requestedAction;
}

UIAction UIManager::DrawPlayNetworkHostAnalysis(){
    ImVec2 window_size = ImGui::GetWindowSize();
    UIAction requestedAction = UIAction::None;
    
    // Static variables to store network settings
    static char port[16] = "12345";
    static bool serverStarted = false;
    static std::string statusMessage = "";
    static bool statusIsError = false;

    // Store port value for Application access
    m_NetworkPort = std::atoi(port);

    // Create a smaller centered panel
    ImVec2 panelSize = {350, 400};
    ImGui::SetCursorPos({(window_size.x - panelSize.x)*0.5f, (window_size.y - panelSize.y)*0.5f});
    ImGui::BeginChild("##HostGameMenu", panelSize, true);
    
    // Add internal padding
    const float padding = 20.0f;
    float contentWidth = panelSize.x - 2*padding;
    ImGui::SetCursorPos({padding, padding});
    ImGui::BeginChild("##HostContent", {contentWidth, panelSize.y - 2*padding}, false);
    
    // Title
    ImGui::TextColored(ImVec4(1, 1, 0.5f, 1), "Host Network Game");
    ImGui::Separator();
    ImGui::Spacing();
    
    // Use a table for consistent alignment
    if (ImGui::BeginTable("##HostInputTable", 2, ImGuiTableFlags_SizingFixedFit)) {
        ImGui::TableSetupColumn("Label", ImGuiTableColumnFlags_WidthFixed, 120.0f);
        ImGui::TableSetupColumn("Input", ImGuiTableColumnFlags_WidthStretch);
        
        // Port input row
        ImGui::TableNextRow();
        ImGui::TableNextColumn();
        ImGui::AlignTextToFramePadding();
        ImGui::Text("Port:");
        ImGui::TableNextColumn();
        ImGui::SetNextItemWidth(-1); // Use full available column width
        ImGui::InputText("##Port", port, IM_ARRAYSIZE(port), ImGuiInputTextFlags_CharsDecimal);
        
        ImGui::EndTable();
    }
    
    ImGui::Spacing();
    
    // Host/Stop button - spans full content width
    if (!serverStarted) {
        if (ImGui::Button("Start Server", {contentWidth, 40})) {
            requestedAction = UIAction::StartServerAnalysis;
            serverStarted = true;
            statusMessage = "Starting server...";
            statusIsError = false;
        }
    } else {
        if (ImGui::Button("Stop Server", {contentWidth, 40})) {
            requestedAction = UIAction::StopServer;
            serverStarted = false;
            statusMessage = "Server stopped";
            statusIsError = false;
        }
    }
    
    ImGui::Spacing();
    ImGui::Separator();
    ImGui::Spacing();
    
    // Calculate available height for status area (leave more space for buttons at bottom)
    float contentHeight = panelSize.y - 2*padding;
    float buttonAreaHeight = 60.0f; // Increased from 50px for more breathing room
    float currentY = ImGui::GetCursorPosY();
    float availableStatusHeight = contentHeight - currentY - buttonAreaHeight;
    
    // Status display with constrained height - only show scrollbar when needed
    ImGui::Text("Status:");
    ImGui::BeginChild("##StatusArea", {contentWidth, availableStatusHeight}, false, ImGuiWindowFlags_None);
    
    // Add top padding
    ImGui::Dummy(ImVec2(0.0f, 8.0f));
    
    // Server status display - use separate server and connection status
    if (!serverStarted) {
        ImGui::TextColored(ImVec4(1, 0.4f, 0.4f, 1), "Server stopped");
    } else {
        // Always show server status if we have it (this never gets overwritten)
        if (!m_ServerStatusMessage.empty()) {
            ImVec4 serverColor = m_ServerStatusIsError ? ImVec4(1, 0.4f, 0.4f, 1) : ImVec4(0.4f, 1, 0.4f, 1);
            ImGui::TextColored(serverColor, "%s", m_ServerStatusMessage.c_str());
        } else {
            // Fallback if no server status yet
            ImGui::Text("Server starting...");
        }
        ///NEW ANALYSIS/////
        ImGui::Separator();
        std::vector<std::string> connectedIPs;
        if (m_NetworkManager) {
            connectedIPs = m_NetworkManager->getConnectedClientIPs();
        }
        ImGui::Text("White: ");
        ImGui::SameLine();
        if (!connectedIPs.empty()) {
            ImGui::TextColored(ImVec4(0.4f, 1, 0.4f, 1), "%s", connectedIPs[0].c_str());
        } else {
            ImGui::TextColored(ImVec4(0.7f, 0.7f, 0.7f, 1), "[waiting for player]");
        }

        // Black player row (second connected player)
        ImGui::Text("Black: ");
        ImGui::SameLine();
        if (connectedIPs.size() >= 2) {
            ImGui::TextColored(ImVec4(0.4f, 1, 0.4f, 1), "%s", connectedIPs[1].c_str());
        } else {
            ImGui::TextColored(ImVec4(0.7f, 0.7f, 0.7f, 1), "[waiting for player]");
        }

        // Always show connection status on second line when server is started
        if (m_NetworkConnected) {
            if (m_NetworkManager && m_NetworkManager->isServer()) {
                std::vector<std::string> clientIPs = m_NetworkManager->getConnectedClientIPs();
                if (!clientIPs.empty()) {
                   for (const auto& clientIP : clientIPs) {
                        ImGui::TextColored(ImVec4(0.4f, 1, 0.4f, 1), "Connected to %s", clientIP.c_str());
                    }
                } else {
                    ImGui::TextColored(ImVec4(0.4f, 1, 0.4f, 1), "Connected to client");
                }
            }
        } else {
            // This should now properly display in RED when disconnected
            ImGui::TextColored(ImVec4(1, 0.4f, 0.4f, 1), "Disconnected");
        }
    }
    
    // Show additional network error messages if any
    if (!m_NetworkStatusMessage.empty() && m_NetworkStatusIsError) {
        ImVec4 color = ImVec4(1, 0.4f, 0.4f, 1);
        ImGui::TextColored(color, "%s", m_NetworkStatusMessage.c_str());
    }
    

    
    // Add bottom padding
    ImGui::Dummy(ImVec2(0.0f, 8.0f));
    
    ImGui::EndChild(); // End status area
    
    // Buttons at bottom - position manually with padding
    ImGui::SetCursorPos({0, contentHeight - 30});
    if (ImGui::Button("Back", {120, 30})) {
        // Always send Back action - let Application handle server cleanup
        requestedAction = UIAction::Back;
        // Update local UI state for immediate feedback
        if (serverStarted) {
            serverStarted = false;
            statusMessage = "Server stopped";
            statusIsError = false;
        }
    }
    
    // Start game button positioned at the rightmost edge
    ImGui::SameLine();
    float startButtonWidth = 120.0f;
    ImGui::SetCursorPosX(contentWidth - startButtonWidth);
    bool canStartGame = m_NetworkManager && m_NetworkManager->getConnectedClientIPs().size()==2;
    ImGui::BeginDisabled(!canStartGame);
    if (ImGui::Button("Start Game", {startButtonWidth, 30})) {
        requestedAction = UIAction::StartNetworkGame;
    }
    ImGui::EndDisabled();
    
    ImGui::EndChild(); // End content child
    ImGui::EndChild(); // End panel child
    
    return requestedAction;
}

UIAction UIManager::DrawPlayNetworkJoin(){
    ImVec2 window_size = ImGui::GetWindowSize();
    UIAction requestedAction = UIAction::None;
    
    // Static variables to store connection settings
    static char ipAddress[64] = "127.0.0.1";
    static char port[16] = "54321";

    // Store values for Application access
    m_NetworkIP = std::string(ipAddress);
    m_NetworkPort = std::atoi(port);

    // Create a smaller centered panel to match host menu
    ImVec2 panelSize = {380, 400};
    ImGui::SetCursorPos({(window_size.x - panelSize.x)*0.5f, (window_size.y - panelSize.y)*0.5f});
    ImGui::BeginChild("##JoinGameMenu", panelSize, true);
    
    // Add internal padding
    const float padding = 20.0f;
    float contentWidth = panelSize.x - 2*padding;
    ImGui::SetCursorPos({padding, padding});
    ImGui::BeginChild("##JoinContent", {contentWidth, panelSize.y - 2*padding}, false);
    
    // Title
    ImGui::TextColored(ImVec4(1, 1, 0.5f, 1), "Join Network Game");
    ImGui::Separator();
    ImGui::Spacing();
    
    // Use a table for consistent alignment
    if (ImGui::BeginTable("##JoinInputTable", 2, ImGuiTableFlags_SizingFixedFit)) {
        ImGui::TableSetupColumn("Label", ImGuiTableColumnFlags_WidthFixed, 120.0f);
        ImGui::TableSetupColumn("Input", ImGuiTableColumnFlags_WidthStretch);
        
        // IP Address input row
        ImGui::TableNextRow();
        ImGui::TableNextColumn();
        ImGui::AlignTextToFramePadding();
        ImGui::Text("Host IP Address:");
        ImGui::TableNextColumn();
        ImGui::SetNextItemWidth(-1); // Use full available column width
        ImGui::InputText("##IPAddress", ipAddress, IM_ARRAYSIZE(ipAddress));
        
        // Port input row
        ImGui::TableNextRow();
        ImGui::TableNextColumn();
        ImGui::AlignTextToFramePadding();
        ImGui::Text("Port:");
        ImGui::TableNextColumn();
        ImGui::SetNextItemWidth(-1); // Use full available column width
        ImGui::InputText("##Port", port, IM_ARRAYSIZE(port), ImGuiInputTextFlags_CharsDecimal);
        
        ImGui::EndTable();
    }
    
    ImGui::Spacing();
    
    // Connect/Disconnect button - spans full content width
    if (!m_NetworkConnected) {
        if (ImGui::Button("Connect", {contentWidth, 40})) {
            requestedAction = UIAction::ConnectToServer;
        }
    } else {
        if (ImGui::Button("Disconnect", {contentWidth, 40})) {
            requestedAction = UIAction::DisconnectFromServer;
        }
    }
    
    ImGui::Spacing();
    ImGui::Separator();
    ImGui::Spacing();
    
    // Calculate available height for status area (leave more space for buttons at bottom)
    float contentHeight = panelSize.y - 2*padding;
    float buttonAreaHeight = 60.0f; // Increased from 50px for more breathing room
    float currentY = ImGui::GetCursorPosY();
    float availableStatusHeight = contentHeight - currentY - buttonAreaHeight;
    
    // Status display with constrained height - only show scrollbar when needed
    ImGui::Text("Status:");
    ImGui::BeginChild("##StatusArea", {contentWidth, availableStatusHeight}, false, ImGuiWindowFlags_None);
    
    // Add top padding
    ImGui::Dummy(ImVec2(0.0f, 8.0f));
    
    // Client connection status display - use the same approach as host menu
    if (!m_NetworkConnected) {
        // Check if we have a connecting status message (but not "Connected")
        if (!m_NetworkStatusMessage.empty() && !m_NetworkStatusIsError && 
            (m_NetworkStatusMessage.find("Connecting") != std::string::npos && 
             m_NetworkStatusMessage.find("Connected") == std::string::npos)) {
            ImGui::TextColored(ImVec4(1, 1, 0, 1), "Connecting...");
        } else {
            ImGui::TextColored(ImVec4(1, 0.4f, 0.4f, 1), "Disconnected");
        }
    } else {
        // Connected - show green status with IP
        if (m_NetworkManager && !m_NetworkManager->isServer()) {
            ImGui::TextColored(ImVec4(0.4f, 1, 0.4f, 1), "Connected to %s", ipAddress);
        } else {
            ImGui::TextColored(ImVec4(0.4f, 1, 0.4f, 1), "Connected");
        }
    }
    
    // Show additional network status from Application if there are errors
    if (!m_NetworkStatusMessage.empty() && m_NetworkStatusIsError) {
        ImVec4 color = ImVec4(1, 0.4f, 0.4f, 1);
        ImGui::TextColored(color, "%s", m_NetworkStatusMessage.c_str());
    }
    
    
    // Add bottom padding
    ImGui::Dummy(ImVec2(0.0f, 8.0f));
    
    ImGui::EndChild(); // End status area
    
    // Buttons at bottom - position manually with padding
    ImGui::SetCursorPos({0, contentHeight - 30});
    if (ImGui::Button("Back", {120, 30})) {
        // Always send Back action - let Application handle client cleanup
        requestedAction = UIAction::Back;
    }
    
    // Start game button positioned at the rightmost edge
    ImGui::SameLine();
    float startButtonWidth = 120.0f;
    ImGui::SetCursorPosX(contentWidth - startButtonWidth);
    ImGui::BeginDisabled(!m_NetworkConnected);
    if (ImGui::Button("Start Game", {startButtonWidth, 30})) {
        requestedAction = UIAction::StartNetworkGame;
    }
    ImGui::EndDisabled();
    
    ImGui::EndChild(); // End content child
    ImGui::EndChild(); // End panel child
    
    return requestedAction;
}



UIAction UIManager::DrawGameOverDialog() {
    // Query GameStateManager to get game over status and winner/reason
    bool isMate = m_GameStateManager->IsMate();
    bool isStalemate = m_GameStateManager->IsGameOver() && !isMate; // Simple way to check stalemate if not mate

    const char* popup_title = nullptr;
    if (isMate) {
       // Determine winner based on who's turn it is when mate is detected
       // This logic might need refinement depending on how GSM reports winner
       Colour playerTurn = m_GameStateManager->GetBoard().GetPlayerTurn(); // Player *to move* is checkmated
       popup_title = (playerTurn == Colour::White) ? "Black Wins (Checkmate)!" : "White Wins (Checkmate)!";
    } else if (isStalemate) {
       popup_title = "Stalemate!";
    }

    if (popup_title) {
        // Always try to open the popup if game over and title is set.
        // ImGui will handle showing it only once or when relevant.
        ImGui::OpenPopup(popup_title);
    }

    // Center the popup
    ImVec2 center = ImGui::GetMainViewport()->GetCenter();
    ImGui::SetNextWindowPos(center, ImGuiCond_Appearing, ImVec2(0.5f, 0.5f));

    if (ImGui::BeginPopupModal(popup_title, NULL, ImGuiWindowFlags_AlwaysAutoResize)) {
        // Add more details about the game result here if needed
        ImGui::Text("Game Over!");
        ImGui::Separator();

        // Add buttons
        if (ImGui::Button("Return to Main Menu", ImVec2(150, 0))) {
            // This button requests an action that will be handled by Application
            ImGui::CloseCurrentPopup();
            // The action will cause AppState to change in HandleUIAction
            // The game state will be reset by Application when transitioning away
            ImGui::EndPopup(); // End popup before returning
            return UIAction::BackToMainMenu; // Request action to return to main menu
        }
        // Optional: Add a "Play Again" button
        // if (ImGui::Button("Play Again", ...)) {
        //    ImGui::CloseCurrentPopup();
        //    ImGui::EndPopup();
        //    return UIAction::SelectPlay; // Request action to start a new game (might need more specific action)
        // }

        ImGui::EndPopup();
    }
    // No action returned if the dialog isn't open or a button wasn't clicked
    return UIAction::None; // Return None if no action from the dialog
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

    
    
    //BeginFrame();
    //RenderHomeMenu();
    //RenderMainMenu();
    //RenderChessPanel(false);
    RenderChessPanel(false, 1);
    RenderChessPanel(true, 2);
    //RenderChessPanel();
    //RenderChessPanel2();
    
    bool show = true;
    //RenderFENPanel(&show);
    //RenderGameControlPanel(&s_ShowGameControlWindow);
    //RenderFENPanel(&s_ShowFENWindow);
    //
    //RenderSettingsPanel(&s_ShowSettingsWindow);
    //RenderEnginePanel(&s_ShowEngineWindow);
   
   
    //RenderGameOverDialog();
    //EndFrame();

    //Renderer::Flush();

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


