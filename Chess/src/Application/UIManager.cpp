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
        ImGuiWindowFlags_NoDecoration ;
        ImGuiWindowFlags_NoMove |
        ImGuiWindowFlags_NoResize |
        ImGuiWindowFlags_NoScrollbar |
        ImGuiWindowFlags_NoSavedSettings |
        ImGuiWindowFlags_NoBringToFrontOnFocus;

    
    // Begin the main application window. We won't allow closing it via a boolean pointer.
    // This window serves as the base layer and handles state-specific content drawing.
    if (ImGui::Begin("##ApplicationMainWindow", nullptr, window_flags))
    {
        // --- Draw the content based on the current application state ---
        
        switch (currentAppState)
        {
            case AppState::MainMenu:
                requestedAction = DrawMainMenu(); // Call specific drawing function
                break;
            case AppState::GameSubMenu:
                requestedAction = DrawGameSubMenu(); // Call specific drawing function
                break;
            case AppState::OptionsScreen:
                requestedAction = DrawOptionsScreen(); // Need to implement this
                break;
            case AppState::CreditsScreen:
                requestedAction = DrawCreditsScreen(); // Need to implement this
                break;
            case AppState::InGame:
                
                RenderFrame(); // Draw the game board and panels. Actions within game UI might be handled differently or return specific actions.
                // Check for game over here to potentially change state if needed
                // This check could also happen in Application::Run after GSM::Update()
                 if (m_GameStateManager->IsGameOver() && currentAppState != AppState::GameOverScreen) {
                     // If game over, the next frame's state will be GameOverScreen (handled in App::HandleUIAction)
                     // For this frame, we just finish drawing the InGame UI.
                 }
                break;
            case AppState::GameOverScreen:
                 RenderFrame(); // Still show the board? Or a static background?
                 requestedAction = DrawGameOverDialog(); // Draw the game over popup
                 break;
            case AppState::Initializing:
                 //DrawLoadingScreen(); // Draw a loading screen
                 break;
            case AppState::Exiting:
                 // Draw a saving/exiting message if needed
                 break;
            default:
                // Handle unexpected states or draw a debug message
                ImGui::Text("Unknown App State!");
                break;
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

    SetCursorForCenteredElement(logo_width, window_size);
    // Placeholder for logo image. Replace with ImGui::Image(...) in a real app.
    // If you have a texture: ImGui::Image(m_LogoTexture->GetTextureID(), ImVec2(logo_width, logo_height));
    ImGui::Dummy(ImVec2(logo_width, logo_height));
    // Optional: Add a text label as a placeholder if no image
    ImVec2 text_size = ImGui::CalcTextSize("Your Game Logo");
     ImGui::SetCursorPos(ImVec2(
         (window_size.x - text_size.x) * 0.5f, // Center text horizontally
         ImGui::GetCursorPosY() - logo_height - text_size.y/2.0f + ImGui::GetStyle().FramePadding.y // Position vertically within dummy space
    ));
    ImGui::TextUnformatted("Your Game Logo");


    ImGui::Spacing(); ImGui::Spacing(); ImGui::Spacing(); // Add space after logo area

    // --- Buttons (Centered Horizontally) ---
    float button_width = 250.0f;
    float button_height = 60.0f;
    float button_spacing_y = 15.0f;

    // --- Button 1: Start Game ---
    SetCursorForCenteredElement(button_width, window_size);
    if (ImGui::Button("Start Game", ImVec2(button_width, button_height)))
    {
        requestedAction = UIAction::StartGame; // Report the action
    }
    ImGui::Dummy(ImVec2(1.0f, button_spacing_y)); // Spacing

    // --- Button 2: Options ---
    SetCursorForCenteredElement(button_width, window_size);
    if (ImGui::Button("Options", ImVec2(button_width, button_height)))
    {
         requestedAction = UIAction::Options; // Report the action
    }
    ImGui::Dummy(ImVec2(1.0f, button_spacing_y)); // Spacing

    // --- Button 3: Credits ---
    SetCursorForCenteredElement(button_width, window_size);
    if (ImGui::Button("Credits", ImVec2(button_width, button_height)))
    {
         requestedAction = UIAction::Credits; // Report the action
    }
    ImGui::Dummy(ImVec2(1.0f, button_spacing_y)); // Spacing

    // --- Button 4: Exit ---
    SetCursorForCenteredElement(button_width, window_size);
    if (ImGui::Button("Exit", ImVec2(button_width, button_height)))
    {
        requestedAction = UIAction::ExitApp; // Report the action
    }

    return requestedAction; // Return the action detected in this screen
}


UIAction UIManager::DrawGameSubMenu()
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

    // --- Button 1: Play ---
    SetCursorForCenteredElement(button_width, window_size);
    if (ImGui::Button("Play", ImVec2(button_width, button_height)))
    {
        requestedAction = UIAction::SelectPlay; // Report the action
    }
    ImGui::Dummy(ImVec2(1.0f, button_spacing_y)); // Spacing

    // --- Button 2: Analyze ---
    SetCursorForCenteredElement(button_width, window_size);
    if (ImGui::Button("Analyze", ImVec2(button_width, button_height)))
    {
         requestedAction = UIAction::SelectAnalyze; // Report the action
    }
    ImGui::Dummy(ImVec2(1.0f, button_spacing_y)); // Spacing

    // --- Button 3: Quiz ---
    SetCursorForCenteredElement(button_width, window_size);
    if (ImGui::Button("Quiz", ImVec2(button_width, button_height)))
    {
            requestedAction = UIAction::SelectQuiz; // Report the action
    }
    ImGui::Dummy(ImVec2(1.0f, button_spacing_y * 2.0f)); // More space before Back

    // --- Button 4: Back ---
     SetCursorForCenteredElement(button_width * 0.75f, window_size); // Back button might be smaller
     if (ImGui::Button("Back", ImVec2(button_width * 0.75f, button_height * 0.75f)))
    {
        requestedAction = UIAction::BackToMainMenu; // Report the action
    }

    return requestedAction; // Return the action detected in this screen
}


// Placeholder for Options Screen drawing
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


// Placeholder for Credits Screen drawing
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
    RenderGameControlPanel(&s_ShowGameControlWindow);
    RenderFENPanel(&s_ShowFENWindow);
    RenderDatabasePanel(&s_ShowDatabaseWindow);
    RenderSettingsPanel(&s_ShowSettingsWindow);
    RenderEnginePanel(&s_ShowEngineWindow);
   
   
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
    if(!m_lockRotate) m_rotate != m_rotate;
}


