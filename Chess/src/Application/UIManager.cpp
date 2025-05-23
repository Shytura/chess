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
    io.ConfigFlags |= ImGuiConfigFlags_DockingEnable;
    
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
    colors[ImGuiCol_WindowBg] = ImVec4(0.08f, 0.08f, 0.10f, 1.00f);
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
    s_ShowDatabaseWindow = false;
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
        ImGuiWindowFlags_NoBringToFrontOnFocus | 
        ImGuiWindowFlags_MenuBar ;

    static bool first_time_dock_setup = true;
    // Begin the main application window. We won't allow closing it via a boolean pointer.
    // This window serves as the base layer and handles state-specific content drawing.
    if (ImGui::Begin("##ApplicationMainWindow", nullptr, window_flags))
    {
        
        


        switch (currentAppState)
        {
            case AppState::Initializing: break;
            case AppState::MainMenu: requestedAction = DrawMainMenu(); break;
            case AppState::PlayMenu: requestedAction = DrawPlayMenu(); break;
            case AppState::PlayAgainstEngineScreen : requestedAction = DrawPlayAgainstEngineMenu(); break;
            case AppState::PlayAgainstHumanScreen: requestedAction = DrawPlayAgainstHumanMenu(); break;
            case AppState::PlayAgainstHumanLocalScreen: requestedAction = DrawPlayAgainstHumanLocalMenu(); break;
            case AppState::PlayAgainstHumanNetworkScreen: requestedAction = DrawPlayAgainstHumanNetworkMenu(); break;
            case AppState::HostScreen: requestedAction = DrawHostMenu(); break;
            case AppState::JoinScreen: requestedAction = DrawJoinMenu(); break;
            case AppState::QuizzesScreen: requestedAction = DrawQuizzesMenu(); break;
            case AppState::AnalyzeGamesScreen: requestedAction = DrawAnalyzeGamesMenu(); break;
            case AppState::OptionsScreen: requestedAction = DrawOptionsScreen(); break;
            case AppState::CreditsScreen: requestedAction = DrawCreditsScreen(); break;
            case AppState::InGame:
                RenderFrame(); 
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
    float logo_width = 500.0f;
    float logo_height = 250.0f;
    const char* sub_menu_title = "Main Menu";
    ImVec2 title_size = ImGui::CalcTextSize(sub_menu_title);
    //SetCursorForCenteredElement(logo_width, window_size);
    SetCursorForCenteredElement(title_size.x, window_size);
    ImGui::SetCursorPosY(ImGui::GetCursorPosY() + 100.0f); // Adjust vertical position
    ImGui::TextUnformatted(sub_menu_title);
    //ImGui::Dummy(ImVec2(logo_width, logo_height)); // Placeholder for logo image. Replace with ImGui::Image(...)
    //ImGui::Spacing(); ImGui::Spacing(); ImGui::Spacing(); // Add space after logo area

    ImGui::Spacing(); ImGui::Spacing(); ImGui::Spacing(); // Add space after title

    // --- Buttons (Centered Horizontally) ---
    float button_width = 250.0f;
    float button_height = 60.0f;
    float button_spacing_y = 15.0f;

   
    SetCursorForCenteredElement(button_width, window_size);
    if (ImGui::Button("Play", ImVec2(button_width, button_height))) requestedAction = UIAction::Play; // Report the action
    ImGui::Dummy(ImVec2(1.0f, button_spacing_y)); // Spacing

    SetCursorForCenteredElement(button_width, window_size);
    if (ImGui::Button("Options", ImVec2(button_width, button_height))) requestedAction = UIAction::Options; // Report the action
    ImGui::Dummy(ImVec2(1.0f, button_spacing_y)); // Spacing

    SetCursorForCenteredElement(button_width, window_size);
    if (ImGui::Button("Credits", ImVec2(button_width, button_height))) requestedAction = UIAction::Credits; // Report the action
    ImGui::Dummy(ImVec2(1.0f, button_spacing_y)); // Spacing

    SetCursorForCenteredElement(button_width, window_size);
    if (ImGui::Button("Exit", ImVec2(button_width, button_height))) requestedAction = UIAction::ExitApp; // Report the action
    

    return requestedAction; // Return the action detected in this screen
}


UIAction UIManager::DrawPlayMenu()
{
    ImVec2 window_size = ImGui::GetWindowSize();
    UIAction requestedAction = UIAction::None;

    // --- Optional: Title for the Sub-Menu ---
    const char* sub_menu_title = "Select Game Mode";
    ImVec2 title_size = ImGui::CalcTextSize(sub_menu_title);
    SetCursorForCenteredElement(title_size.x, window_size);
    // Position title a bit lower from the top
    ImGui::SetCursorPosY(ImGui::GetCursorPosY() + 100.0f); // Adjust vertical position
    ImGui::TextUnformatted(sub_menu_title);

    ImGui::Spacing(); ImGui::Spacing(); ImGui::Spacing(); // Add space after title

    // --- Buttons (Centered Horizontally) ---
    float button_width = 250.0f;
    float button_height = 60.0f;
    float button_spacing_y = 15.0f;

   
    SetCursorForCenteredElement(button_width, window_size);
    if (ImGui::Button("Play Against Human", ImVec2(button_width, button_height))) requestedAction = UIAction::PlayAgainstHuman; // Report the action
    
    ImGui::Dummy(ImVec2(1.0f, button_spacing_y)); // Spacing

    SetCursorForCenteredElement(button_width, window_size);
    if (ImGui::Button("Play Against Bot", ImVec2(button_width, button_height))) requestedAction = UIAction::PlayAgainstEngine; // Report the action
    
    ImGui::Dummy(ImVec2(1.0f, button_spacing_y)); // Spacing

    SetCursorForCenteredElement(button_width, window_size);
    if (ImGui::Button("Quizzes", ImVec2(button_width, button_height))) requestedAction = UIAction::Quizzes; // Report the action
    
    ImGui::Dummy(ImVec2(1.0f, button_spacing_y)); // Spacing

    SetCursorForCenteredElement(button_width, window_size);
    if (ImGui::Button("Analyze Games", ImVec2(button_width, button_height))) requestedAction = UIAction::AnalyzeGames; // Report the action
    
    ImGui::Dummy(ImVec2(1.0f, button_spacing_y * 2.0f)); // More space before Back

    SetCursorForCenteredElement(button_width * 0.75f, window_size); // Back button might be smaller
    if (ImGui::Button("Back", ImVec2(button_width * 0.75f, button_height * 0.75f))) requestedAction = UIAction::Back; // Report the action
    

    return requestedAction; // Return the action detected in this screen
}
UIAction UIManager::DrawOptionsScreen() {
    ImVec2 window_size = ImGui::GetWindowSize();
    UIAction requestedAction = UIAction::None;

    ImGui::SetCursorPos({(window_size.x - 200)*0.5f, (window_size.y - 300)*0.5f});
    ImGui::BeginChild("##OptionsMenu", {200, 300}, true);
    ImGui::Text("Options Screen");
    ImGui::Separator();
    // Add your options controls here (sliders, checkboxes etc.)

    if (ImGui::Button("Apply")) {
        requestedAction = UIAction::ApplySettings; // Example action
    }
    ImGui::SameLine();
    if (ImGui::Button("Back")) {
        requestedAction = UIAction::BackFromOptions;
    }

    ImGui::EndChild();

    return requestedAction;
}
UIAction UIManager::DrawCreditsScreen() {
    ImVec2 window_size = ImGui::GetWindowSize();
    UIAction requestedAction = UIAction::None;

    ImGui::SetCursorPos({(window_size.x - 200)*0.5f, (window_size.y - 300)*0.5f});
     ImGui::BeginChild("##CreditsMenu", {200, 300}, true);
    ImGui::Text("Credits Screen");
    ImGui::Separator();
    // Add your credits text here

    if (ImGui::Button("Back")) {
        requestedAction = UIAction::BackFromCredits;
    }

    ImGui::EndChild();

    return requestedAction;
}


UIAction UIManager::DrawPlayAgainstHumanMenu() {
    ImVec2 window_size = ImGui::GetWindowSize();
    UIAction requestedAction = UIAction::None;

    // --- Optional: Title for the Sub-Menu ---
    const char* sub_menu_title = "Select Game Mode";
    ImVec2 title_size = ImGui::CalcTextSize(sub_menu_title);
    SetCursorForCenteredElement(title_size.x, window_size);
    // Position title a bit lower from the top
    ImGui::SetCursorPosY(ImGui::GetCursorPosY() + 100.0f); // Adjust vertical position
    ImGui::TextUnformatted(sub_menu_title);

    ImGui::Spacing(); ImGui::Spacing(); ImGui::Spacing(); // Add space after title

    // --- Buttons (Centered Horizontally) ---
    float button_width = 250.0f;
    float button_height = 60.0f;
    float button_spacing_y = 15.0f;

   
    SetCursorForCenteredElement(button_width, window_size);
    if (ImGui::Button("Local Game", ImVec2(button_width, button_height))) requestedAction = UIAction::LocalGame; // Report the action
    
    ImGui::Dummy(ImVec2(1.0f, button_spacing_y)); // Spacing

    SetCursorForCenteredElement(button_width, window_size);
    if (ImGui::Button("Network Game", ImVec2(button_width, button_height))) requestedAction = UIAction::NetworkGame; // Report the action
    
    ImGui::Dummy(ImVec2(1.0f, button_spacing_y)); // Spacing

    SetCursorForCenteredElement(button_width * 0.75f, window_size); // Back button might be smaller
    if (ImGui::Button("Back", ImVec2(button_width * 0.75f, button_height * 0.75f))) requestedAction = UIAction::Back; // Report the action
    

    return requestedAction; // Return the action detected in this screen
}
UIAction UIManager::DrawPlayAgainstHumanLocalMenu() {
    ImVec2 window_size = ImGui::GetWindowSize();
    UIAction requestedAction = UIAction::None;
    
    // Static variables to store the user's selections
    static char playerWhiteName[32] = "";
    static char playerBlackName[32] = "";

    
    // Create a centered panel with adequate size
    ImVec2 panelSize = {500, 400};
    ImGui::SetCursorPos({(window_size.x - panelSize.x)*0.5f, (window_size.y - panelSize.y)*0.5f});
    ImGui::BeginChild("##PlayOptionsMenu", panelSize, true);
    
    // Title
    ImGui::SetCursorPosY(20);
    ImGui::TextColored(ImVec4(1, 1, 0.5f, 1), "Human vs Human Game");
    ImGui::Separator();
    ImGui::Spacing();
    
    
    ImGui::Text("Player White: ");
    ImGui::SameLine();
    ImGui::InputText("##PlayerWhiteName", playerWhiteName, IM_ARRAYSIZE(playerWhiteName));
    
    ImGui::Separator();
    ImGui::Spacing();

    ImGui::Text("Player Black: ");
    ImGui::SameLine();
    ImGui::InputText("##PlayerBlackName", playerBlackName, IM_ARRAYSIZE(playerBlackName));
    
    

    // Buttons at bottom
    ImGui::SetCursorPos({20, panelSize.y - 50});
    
    if (ImGui::Button("Back", {120, 30})) {
        requestedAction = UIAction::Back;
    }
    
    ImGui::SameLine(panelSize.x - 140);
    if (ImGui::Button("Start Game", {120, 30})) {
        // Store the player settings in member variables for later retrieval
        m_GameStateManager->Reset();
        m_GameStateManager->SetPlayAgainstEngine(false);
        m_lockRotate = false;
        
        requestedAction = UIAction::StartGame; // Add this to Enums.h
    }
    
    ImGui::EndChild();
    
    return requestedAction;
}
UIAction UIManager::DrawPlayAgainstHumanNetworkMenu(){
    ImVec2 window_size = ImGui::GetWindowSize();
    UIAction requestedAction = UIAction::None;

    // --- Optional: Title for the Sub-Menu ---
    const char* sub_menu_title = "Select Game Mode";
    ImVec2 title_size = ImGui::CalcTextSize(sub_menu_title);
    SetCursorForCenteredElement(title_size.x, window_size);
    // Position title a bit lower from the top
    ImGui::SetCursorPosY(ImGui::GetCursorPosY() + 100.0f); // Adjust vertical position
    ImGui::TextUnformatted(sub_menu_title);

    ImGui::Spacing(); ImGui::Spacing(); ImGui::Spacing(); // Add space after title

    // --- Buttons (Centered Horizontally) ---
    float button_width = 250.0f;
    float button_height = 60.0f;
    float button_spacing_y = 15.0f;

   
    SetCursorForCenteredElement(button_width, window_size);
    if (ImGui::Button("Host", ImVec2(button_width, button_height))) requestedAction = UIAction::HostGame; // Report the action
    
    ImGui::Dummy(ImVec2(1.0f, button_spacing_y)); // Spacing

    SetCursorForCenteredElement(button_width, window_size);
    if (ImGui::Button("Client", ImVec2(button_width, button_height))) requestedAction = UIAction::JoinGame; // Report the action
    
    ImGui::Dummy(ImVec2(1.0f, button_spacing_y)); // Spacing

    SetCursorForCenteredElement(button_width * 0.75f, window_size); // Back button might be smaller
    if (ImGui::Button("Back", ImVec2(button_width * 0.75f, button_height * 0.75f))) requestedAction = UIAction::Back; // Report the action
    

    return requestedAction; // Return the action detected in this screen
}
UIAction UIManager::DrawHostMenu(){
    ImVec2 window_size = ImGui::GetWindowSize();
    UIAction requestedAction = UIAction::None;
    
    // Static variables to store network settings
    static char port[16] = "54321";
    static bool serverStarted = false;
    static std::string statusMessage = "";
    static bool statusIsError = false;

    // Store port value for Application access
    m_NetworkPort = std::atoi(port);

    // Create a centered panel
    ImVec2 panelSize = {500, 400};
    ImGui::SetCursorPos({(window_size.x - panelSize.x)*0.5f, (window_size.y - panelSize.y)*0.5f});
    ImGui::BeginChild("##HostGameMenu", panelSize, true);
    
    // Title
    ImGui::SetCursorPosY(20);
    ImGui::TextColored(ImVec4(1, 1, 0.5f, 1), "Host Network Game");
    ImGui::Separator();
    ImGui::Spacing();
    
    // Port input
    ImGui::Text("Port:");
    ImGui::SameLine();
    ImGui::SetNextItemWidth(100);
    ImGui::InputText("##Port", port, IM_ARRAYSIZE(port), ImGuiInputTextFlags_CharsDecimal);
    
    ImGui::Spacing();
    
    // Host/Stop button
    if (!serverStarted) {
        if (ImGui::Button("Start Server", {150, 40})) {
            // Signal to Application to start hosting
            requestedAction = UIAction::StartServer;
            serverStarted = true;
            statusMessage = "Starting server...";
            statusIsError = false;
        }
    } else {
        if (ImGui::Button("Stop Server", {150, 40})) {
            // Signal to Application to stop hosting
            requestedAction = UIAction::StopServer;
            serverStarted = false;
            statusMessage = "Server stopped";
            statusIsError = false;
        }
    }
    
    ImGui::Spacing();
    ImGui::Separator();
    ImGui::Spacing();
    
    // Status display
    ImGui::Text("Status:");
    if (!statusMessage.empty()) {
        ImVec4 color = statusIsError ? ImVec4(1, 0.4f, 0.4f, 1) : ImVec4(0.4f, 1, 0.4f, 1);
        ImGui::TextColored(color, "%s", statusMessage.c_str());
    }
    
    // Show network status from Application
    if (!m_NetworkStatusMessage.empty()) {
        ImVec4 color = m_NetworkStatusIsError ? ImVec4(1, 0.4f, 0.4f, 1) : ImVec4(0.4f, 1, 0.4f, 1);
        ImGui::TextColored(color, "%s", m_NetworkStatusMessage.c_str());
    }
    
    // Connection info when server is running
    if (serverStarted && !statusIsError) {
        ImGui::Spacing();
        ImGui::Text("Server running on port %s", port);
        ImGui::Text("Waiting for client to connect...");
        ImGui::Text("Share this information with your opponent:");
        ImGui::Text("IP: [Your IP Address]");
        ImGui::Text("Port: %s", port);
    }
    
    // Buttons at bottom
    ImGui::SetCursorPos({20, panelSize.y - 50});
    if (ImGui::Button("Back", {120, 30})) {
        if (serverStarted) {
            requestedAction = UIAction::StopServer;
        }
        // Will also need to signal back action
        if (requestedAction == UIAction::None) {
            requestedAction = UIAction::Back;
        }
    }
    
    // Start game button (only when connected)
    // This would be enabled when a client connects
    ImGui::SameLine(panelSize.x - 140);
    ImGui::BeginDisabled(!m_NetworkConnected); // Enable when client connects
    if (ImGui::Button("Start Game", {120, 30})) {
        requestedAction = UIAction::StartNetworkGame;
    }
    ImGui::EndDisabled();
    
    ImGui::EndChild();
    
    return requestedAction;
}

UIAction UIManager::DrawJoinMenu(){
    ImVec2 window_size = ImGui::GetWindowSize();
    UIAction requestedAction = UIAction::None;
    
    // Static variables to store connection settings
    static char ipAddress[64] = "127.0.0.1";
    static char port[16] = "54321";
    static bool connecting = false;
    static bool connected = false;
    static std::string statusMessage = "";
    static bool statusIsError = false;

    // Store values for Application access
    m_NetworkIP = std::string(ipAddress);
    m_NetworkPort = std::atoi(port);

    // Create a centered panel
    ImVec2 panelSize = {500, 400};
    ImGui::SetCursorPos({(window_size.x - panelSize.x)*0.5f, (window_size.y - panelSize.y)*0.5f});
    ImGui::BeginChild("##JoinGameMenu", panelSize, true);
    
    // Title
    ImGui::SetCursorPosY(20);
    ImGui::TextColored(ImVec4(1, 1, 0.5f, 1), "Join Network Game");
    ImGui::Separator();
    ImGui::Spacing();
    
    // IP Address input
    ImGui::Text("Host IP Address:");
    ImGui::SetNextItemWidth(200);
    ImGui::InputText("##IPAddress", ipAddress, IM_ARRAYSIZE(ipAddress));
    
    ImGui::Spacing();
    
    // Port input
    ImGui::Text("Port:");
    ImGui::SameLine();
    ImGui::SetNextItemWidth(100);
    ImGui::InputText("##Port", port, IM_ARRAYSIZE(port), ImGuiInputTextFlags_CharsDecimal);
    
    ImGui::Spacing();
    
    // Connect/Disconnect button
    if (!connected && !connecting) {
        if (ImGui::Button("Connect", {150, 40})) {
            requestedAction = UIAction::ConnectToServer;
            connecting = true;
            statusMessage = "Connecting...";
            statusIsError = false;
        }
    } else if (connecting) {
        ImGui::BeginDisabled();
        ImGui::Button("Connecting...", {150, 40});
        ImGui::EndDisabled();
    } else {
        if (ImGui::Button("Disconnect", {150, 40})) {
            requestedAction = UIAction::DisconnectFromServer;
            connected = false;
            connecting = false;
            statusMessage = "Disconnected";
            statusIsError = false;
        }
    }
    
    ImGui::Spacing();
    ImGui::Separator();
    ImGui::Spacing();
    
    // Status display
    ImGui::Text("Status:");
    if (!statusMessage.empty()) {
        ImVec4 color = statusIsError ? ImVec4(1, 0.4f, 0.4f, 1) : ImVec4(0.4f, 1, 0.4f, 1);
        ImGui::TextColored(color, "%s", statusMessage.c_str());
    }
    
    // Show network status from Application
    if (!m_NetworkStatusMessage.empty()) {
        ImVec4 color = m_NetworkStatusIsError ? ImVec4(1, 0.4f, 0.4f, 1) : ImVec4(0.4f, 1, 0.4f, 1);
        ImGui::TextColored(color, "%s", m_NetworkStatusMessage.c_str());
    }
    
    if (m_NetworkConnected) {
        ImGui::Spacing();
        ImGui::Text("Connected to %s:%s", ipAddress, port);
        ImGui::Text("Waiting for host to start the game...");
    }
    
    // Buttons at bottom
    ImGui::SetCursorPos({20, panelSize.y - 50});
    if (ImGui::Button("Back", {120, 30})) {
        if (connected || connecting) {
            requestedAction = UIAction::DisconnectFromServer;
        }
        if (requestedAction == UIAction::None) {
            requestedAction = UIAction::Back;
        }
    }
    
    // Ready button (only when connected)
    ImGui::SameLine(panelSize.x - 140);
    ImGui::BeginDisabled(!m_NetworkConnected);
    if (ImGui::Button("Start Game", {120, 30})) {
        requestedAction = UIAction::StartNetworkGame;
    }
    ImGui::EndDisabled();
    
    ImGui::EndChild();
    
    return requestedAction;
}
UIAction UIManager::DrawPlayAgainstEngineMenu() {
    ImVec2 window_size = ImGui::GetWindowSize();
    UIAction requestedAction = UIAction::None;
    
    // Static variables to store the user's selections
    
    static int engineDifficulty = 3;  // Default to middle difficulty (1-5)
    static int selectedColor = 0;     // 0 = White, 1 = Black, 2 = Random
    
    // Create a centered panel with adequate size
    ImVec2 panelSize = {400, 400};
    ImGui::SetCursorPos({(window_size.x - panelSize.x)*0.5f, (window_size.y - panelSize.y)*0.5f});
    ImGui::BeginChild("##PlayOptionsMenu", panelSize, true);
    
    // Title
    //ImGui::SeparatorText("Play Options");
    ImGui::Spacing();
    
    // Color selection
    ImGui::Text("Select your color:");
    ImGui::Indent(20);
    
    ImGui::RadioButton("White", &selectedColor, 0);
    ImGui::SameLine(150);
    ImGui::RadioButton("Black", &selectedColor, 1);
    ImGui::SameLine(300);
    ImGui::RadioButton("Random", &selectedColor, 2);
    
    ImGui::Unindent(20);
    ImGui::Spacing();
    ImGui::Separator();
    ImGui::Spacing();
    
    // Engine opponent option
    
    
    // Engine difficulty slider (only shown if playing against engine)
    
    ImGui::Spacing();
    ImGui::Text("Engine depth:");
    ImGui::SliderInt("##EngineDifficulty", &engineDifficulty, 1, 5, "%d");
    
    // Show difficulty level description
    ImGui::SameLine();
    ImGui::TextDisabled("(?)");
    if (ImGui::IsItemHovered()) {
        ImGui::BeginTooltip();
        ImGui::Text("1: Beginner");
        ImGui::Text("3: Intermediate");
        ImGui::Text("5: Advanced");
        ImGui::EndTooltip();
    }
    
    
    ImGui::Spacing();
    ImGui::Separator();
    ImGui::Spacing();
    
    // Additional time control options could be added here
    // ImGui::Text("Time control:");
    // static int timeControl = 0;
    // ImGui::Combo("##TimeControl", &timeControl, "Blitz\0Rapid\0Classical\0\0");
    
    // Buttons at bottom
    ImGui::Spacing();
    ImGui::SetCursorPos({20, panelSize.y - 50});
    
    if (ImGui::Button("Back", {120, 30})) {
        requestedAction = UIAction::Back;
    }
    
    ImGui::SameLine(panelSize.x - 140);
    if (ImGui::Button("Start Game", {120, 30})) {
        // Here you could store the selected options before starting the game
        // m_GameSettings.playAgainstEngine = playAgainstEngine;
        m_GameStateManager->Reset();
        Colour botColour = (selectedColor == 0) ? Colour::Black : Colour::White; //NEED RANDOMIZE
        m_GameStateManager->SetBotColour(botColour);
        m_GameStateManager->SetBotDepth(engineDifficulty);
        m_lockRotate = false;
        m_rotate = (selectedColor == 1); // Rotate the board if the player is black
        m_GameStateManager->SetPlayAgainstEngine(true);
        requestedAction = UIAction::StartGame;
    }
    
    ImGui::EndChild();
    
    return requestedAction;
}
UIAction UIManager::DrawQuizzesMenu() {
    // Placeholder for Quizzes Menu drawing
    ImVec2 window_size = ImGui::GetWindowSize();
    UIAction requestedAction = UIAction::None;

    ImGui::SetCursorPos({(window_size.x - 200)*0.5f, (window_size.y - 300)*0.5f});
    ImGui::BeginChild("##QuizzesMenu", {200, 300}, true);
    ImGui::Text("Quizzes Menu");
    ImGui::Separator();
    // Add your quizzes controls here (e.g., quiz selection)

    if (ImGui::Button("Start Quiz")) requestedAction = UIAction::None; // Example action
    ImGui::SameLine();
    if (ImGui::Button("Back")) requestedAction = UIAction::Back;

    ImGui::EndChild();

    return requestedAction;
}
UIAction UIManager::DrawAnalyzeGamesMenu() {
    // Placeholder for Analyze Games Menu drawing
    ImVec2 window_size = ImGui::GetWindowSize();
    UIAction requestedAction = UIAction::None;

    ImGui::SetCursorPos({(window_size.x - 200)*0.5f, (window_size.y - 300)*0.5f});
    ImGui::BeginChild("##AnalyzeGamesMenu", {200, 300}, true);
    ImGui::Text("Analyze Games Menu");
    ImGui::Separator();
    // Add your analyze games controls here (e.g., game selection)

    if (ImGui::Button("Start Analysis")) requestedAction = UIAction::None; // Example action
    ImGui::SameLine();
    if (ImGui::Button("Back")) requestedAction = UIAction::Back;

    ImGui::EndChild();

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
    RenderChessPanel();
    bool show = true;
    //RenderFENPanel(&show);
    //RenderGameControlPanel(&s_ShowGameControlWindow);
    //RenderFENPanel(&s_ShowFENWindow);
    //RenderDatabasePanel(&s_ShowDatabaseWindow);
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
    if(!m_lockRotate) m_rotate = !m_rotate;
}


