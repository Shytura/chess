#include "UIManager.h"
#include "Graphics/Renderer.h"
#include <imgui.h>
#include <backends/imgui_impl_glfw.h>
#include <backends/imgui_impl_opengl3.h>
#include <cmath>
#include <GLFW/glfw3.h>
#include <Move.h>
#include "Resources.h"
#include "GameStateManager.h"
#include "WindowManager.h"

#include <glm/glm.hpp>
#include <glm/gtc/type_ptr.hpp>
#include <unistd.h>
#include <libgen.h>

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

UIManager::UIManager(WindowManager *windowManager) {
    m_WindowManager = windowManager;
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
    ImGui_ImplGlfw_InitForOpenGL(m_WindowManager.GetGLFWWindow(), true);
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

void UIManager::RenderChessPanel(const GameStateManager& gameState, bool& rotate, bool& lockRotate) {
    ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2{ 0.0f, 0.0f }); //padding between window border and content set to 0
    ImGui::PushStyleVar(ImGuiStyleVar_WindowMinSize, { 400.f, 400.f });  //Floating window minimum size is 400 x 400 TODO:Fix Not Working

    
   
    
    ImGui::Begin("Chessboard");
    
    Renderer::ClearScreen({0.1f, 0.1f, 0.1f, 1.0f});

    FramebufferSpecification spec = m_ChessViewport->GetSpecification();
    if ((float)spec.Width != m_ChessViewportSize.x || (float)spec.Height != m_ChessViewportSize.y) {//if height or width of chessviewport is different than memberViewPortSize
        m_ChessViewport->Resize((uint32_t)m_ChessViewportSize.x, (uint32_t)m_ChessViewportSize.y); //update values

        // I don't know what to call this variable
        constexpr float temp = 4.5f; //determines of much of the "scene" is visible: larger value = wider "area that is visible" -> board appears smaller. has to be tested I guess.

        float aspectRatio = m_ChessViewportSize.x / m_ChessViewportSize.y; //calculates aspect ratio

        // Resize the coordinates so the chessboard size
        // is the minimumm of the width and the height
        if (aspectRatio <= 1.0f)
            //horizontal "visible space" keeps same, vertical "visible" space increases inverted proportionally to the aspect ratio
            //the thinner (horizontally) the window the larger (vertically) is the space the board is rendered to 
            //board size is not changed on window height change only scaling to the width of the window
            Renderer::UpdateProjectionMatrix(glm::ortho(-temp, temp, -temp / aspectRatio, temp / aspectRatio));
        else
            //vice versa -> board scales only on window height change 
            Renderer::UpdateProjectionMatrix(glm::ortho(-temp * aspectRatio, temp * aspectRatio, -temp, temp));

        // Invert the projection matrix to transform from screen space to world space
        m_CoordinateTransform = glm::inverse(Renderer::GetProjectionMatrix());

        // Scale the transformation matrix to normalize the coordinates
        m_CoordinateTransform = glm::scale(m_CoordinateTransform, { 1 / (m_ChessViewportSize.x * 0.5f), 1 / (m_ChessViewportSize.y * -0.5f), 1.0f });
        
        // Translate the transformation matrix to center the coordinates
        m_CoordinateTransform = glm::translate(m_CoordinateTransform, { m_ChessViewportSize.x * -0.5f, m_ChessViewportSize.y * -0.5f, 0.0f });
    }

    // Render chessboard to framebuffer
    m_ChessViewport->Bind();
    Renderer::ClearScreen(m_BackgroundColour);//fill screen with background color

    ImVec2 parentSize = ImGui::GetWindowSize();
    

    // Draw chess board
    for (int y = 0; y < 8; y++) {
        for (int x = 0; x < 8; x++) {
            const glm::vec4 colour = (x+y) % 2 == 0 ? m_LightSquareColour : m_DarkSquareColour; //every other rect to draw gets the dark/light color respectivly
            Renderer::DrawRect({ -3.5f + x, 3.5f - y, 0.0f }, { 1.0f, 1.0f }, colour); //Draws rects row by row, top to bottom, left to right with position of the rect being in the center of it
        }
    }



    // Draw legal moves (loop through m_LegalMoves bitboard)
    for (BitBoard legalMoves = gameState.GetLegalMoves(); legalMoves; legalMoves &= legalMoves - 1) {//iterate as long as legalMoves is not 0, after one iteration lsb that is set is set to 0 so next lsb that is set is processed.
        Square square = GetSquare(legalMoves); //get Number of Field of legal move
        //int rank = RankOf(square);//get row (0-7)
        //int file = FileOf(square);//get column (0-7)
        //Renderer::DrawRect({ -3.5f + file, -3.5f + rank, 0.0f }, { 1.0f, 1.0f }, m_LegalMoveColour);//Draw rect at position of leagl move
    

        int y = RankOf(square);
        int x = FileOf(square);
        
        glm::vec3 moveCoord = (glm::vec3){ -3.5f + x, -3.5f + y, 0.0f };
        if(rotate) moveCoord *= -1;
        
        Renderer::DrawRect(moveCoord, { 1.0f, 1.0f }, m_LegalMoveColour);//
    }

    //draw check square
    for(int i = 0; i == 0; i++) //soll nur einmal ausführen
    {
        if(m_KingCheck != 0){

            BitBoard kingCheck = m_KingCheck;
            Square square = GetSquare(kingCheck); 
            int y = RankOf(square);
            int x = FileOf(square);
            glm::vec3 moveCoord = (glm::vec3){ -3.5f + x, -3.5f + y, 0.0f };
            if(rotate) moveCoord *= -1;
            Renderer::DrawRect(moveCoord, { 1.0f, 1.0f }, m_KingCheckColour); 
        }
    }

    // Draw pieces 
    for (int y = 0; y < 8; y++) {
        for (int x = 0; x < 8; x++) {
            
            glm::vec3 pieceCoord = {-3.5f + x, -3.5f +y, 0.0f};
            if(rotate) pieceCoord *= -1;
            
            std::shared_ptr<SubTexture> piece = GetChessSprite(m_Board[y*8 + x]); //get corresponding Sprite to Figure sitting on this field
            if (piece && (y*8 + x) != m_SelectedPiece) //if any piece is present on this field(sprite found) AND piece is currently not selected (so Piece is not visible on field while dragging it thus cloning sprite)
                Renderer::DrawRect(pieceCoord, { 1.0f, 1.0f }, piece);//render sprite at location
        }
    }

    // Draw selected piece following the mouse
    if (m_SelectedPiece != INVALID_SQUARE) //if piece selected
        
        //ATTENTION: Problematic Use of m_SelectedPiece. Not Clear what its used for. Is set to INVALID_SQARE once mousebutton relases.
        //BUT: Legal Moves still show. Not clear if piece should stay "selected" after single click. if yes this function has to change.
        //IF NOT: Right Mouse button release should also clear LegalMoves 
        
        //At the moment piece is only "selected" while dragged: Piece sprite is drawn at mouse position, slightly elevated at z-axis
        Renderer::DrawRect({ m_BoardMousePosition.x, m_BoardMousePosition.y, 0.5f }, { 1, 1 }, GetChessSprite(m_Board[m_SelectedPiece]));
    
    if(m_wantsPromotion){
        int x = FileOf(m_PromotionSquare);
        int y = RankOf(m_PromotionSquare);
        std::shared_ptr<SubTexture> promotionOptionsBlack[4] = {GetChessSprite(BlackQueen), GetChessSprite(BlackKnight), GetChessSprite(BlackRook), GetChessSprite(BlackBishop)};
        std::shared_ptr<SubTexture> promotionOptionsWhite[4] = {GetChessSprite(WhiteQueen), GetChessSprite(WhiteKnight), GetChessSprite(WhiteRook), GetChessSprite(WhiteBishop)};

        for(int option=0; option<4; option++){
            glm::vec3 optionCoord = { -3.5f + x, -3.5f + option, 0.0f };
            std::shared_ptr<SubTexture> t  =  promotionOptionsBlack[option];
            
            if(y != 0){
                optionCoord.y *= -1;
                t =  promotionOptionsWhite[option];
            }
            
            if(rotate){
                optionCoord *= -1;
            }
            
            Renderer::DrawRect(optionCoord, {1.0f, 1.0f}, {1.0f, 1.0f, 1.0f, 1.0f});
            Renderer::DrawRect(optionCoord, {1.0f, 1.0f}, t);
            
        } 
    }
    
   

    if (ImGui::IsWindowFocused(ImGuiFocusedFlags_None)){}

    
    
    

    
    Renderer::Flush();

    // Deselect framebuffer to render ImGui to window
    m_ChessViewport->Unbind();




    const auto& board = gameState.GetBoard();
    
    // Größe des Schachbretts berechnen
    ImVec2 panelSize = ImGui::GetContentRegionAvail();
    float boardSize = std::min(panelSize.x, panelSize.y);
    float squareSize = boardSize / 8.0f;
    
    ImVec2 boardPos = ImGui::GetCursorScreenPos();
    
    // Schachbrett zeichnen
    for (int y = 0; y < 8; y++) {
        for (int x = 0; x < 8; x++) {
            const glm::vec4 colour = (x+y) % 2 == 0 ? m_LightSquareColour : m_DarkSquareColour; //every other rect to draw gets the dark/light color respectivly
            Renderer::DrawRect({ -3.5f + x, 3.5f - y, 0.0f }, { 1.0f, 1.0f }, colour); //Draws rects row by row, top to bottom, left to right with position of the rect being in the center of it
        }
    }


    for (int y = 0; y < 8; y++) {
        for (int x = 0; x < 8; x++) {
            
            glm::vec3 pieceCoord = {-3.5f + x, -3.5f +y, 0.0f};
            if(rotate) pieceCoord *= -1;
            
            std::shared_ptr<SubTexture> piece = GetChessSprite(m_Board[y*8 + x]); //get corresponding Sprite to Figure sitting on this field
            if (piece && (y*8 + x) != m_SelectedPiece) //if any piece is present on this field(sprite found) AND piece is currently not selected (so Piece is not visible on field while dragging it thus cloning sprite)
                Renderer::DrawRect(pieceCoord, { 1.0f, 1.0f }, piece);//render sprite at location
        }
    }


    
    // UI-Elemente für Rotation etc.
    ImGui::SetCursorPos(ImVec2(0, boardSize + 10));
    if (ImGui::Checkbox("Brett rotieren", &rotate)) {
        if (lockRotate) {
            // Logik für Board-Rotation
        }
    }
    ImGui::SameLine();
    ImGui::Checkbox("Rotation sperren", &lockRotate);
    
    ImGui::End();
}

void UIManager::RenderMainMenu(const GameStateManager& gameState) {
    //Fullscreen stuff
    const ImGuiViewport* viewport = ImGui::GetMainViewport();
    ImGui::SetNextWindowPos(viewport->WorkPos);
    ImGui::SetNextWindowSize(viewport->WorkSize);
    ImGui::SetNextWindowViewport(viewport->ID);
    ImGui::PushStyleVar(ImGuiStyleVar_WindowRounding, 0.0f);
    ImGui::PushStyleVar(ImGuiStyleVar_WindowBorderSize, 0.0f);

    // We are using the ImGuiWindowFlags_NoDocking flag to make the parent window not dockable into,
    // because it would be confusing to have two docking targets within each others.
    ImGuiWindowFlags window_flags = ImGuiWindowFlags_MenuBar | ImGuiWindowFlags_NoDocking;
    window_flags |= ImGuiWindowFlags_NoTitleBar | ImGuiWindowFlags_NoCollapse | ImGuiWindowFlags_NoResize;
    window_flags |= ImGuiWindowFlags_NoMove | ImGuiWindowFlags_NoBringToFrontOnFocus | ImGuiWindowFlags_NoNavFocus;

    // When using ImGuiDockNodeFlags_PassthruCentralNode, DockSpace() will render our background
    // and handle the pass-thru hole, so we ask Begin() to not render a background.
    window_flags |= ImGuiWindowFlags_NoBackground;

    // Important: note that we proceed even if Begin() returns false (aka window is collapsed).
    // This is because we want to keep our DockSpace() active. If a DockSpace() is inactive,
    // all active windows docked into it will lose their parent and become undocked.
    // We cannot preserve the docking relationship between an active window and an inactive docking, otherwise
    // any change of dockspace/settings would lead to windows being stuck in limbo and never being visible.
    ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(0.0f, 0.0f));
    ImGui::Begin("DockSpace Demo", nullptr, window_flags);
    ImGui::PopStyleVar();
    ImGui::PopStyleVar(2);

    // Submit the DockSpace
    static ImGuiDockNodeFlags dockspaceFlags = ImGuiDockNodeFlags_PassthruCentralNode;
    ImGuiID dockspaceID = ImGui::GetID("MyDockSpace");
    ImGui::DockSpace(dockspaceID, ImVec2(0.0f, 0.0f), dockspaceFlags);
    
    if (ImGui::BeginMenuBar()) {
        if (ImGui::BeginMenu("File")) {
            ImGui::MenuItem("New");

            ImGui::Separator();

            if (ImGui::MenuItem("Quit"))
                //shouldquit

            ImGui::EndMenu();
        }
        else if (ImGui::BeginMenu("View")) {
            if (ImGui::MenuItem("Colours")) { s_ShowSettingsWindow = true; }
            if (ImGui::MenuItem("FEN"))     { s_ShowFENWindow     = true; }
            if (ImGui::MenuItem("Engine"))  { s_ShowEngineWindow  = true; }
            if (ImGui::MenuItem("GameControl")) { s_ShowGameControlWindow = true;}
            if (ImGui::MenuItem("Database")) { s_ShowDatabaseWindow = true;}
            
            ImGui::EndMenu();
        }
        else if (ImGui::BeginMenu("About")) {
            ImGui::Text("OpenGL Version: %s", Renderer::GetOpenGLVersion());
            ImGui::EndMenu();
        }
        
        ImGui::EndMenuBar();
    }
    ImGui::End();
}

void UIManager::RenderGameOverDialog(const GameStateManager& gameState) {
    if (gameState.IsGameOver()) {
        ImGui::OpenPopup("Spiel beendet");
        
        ImVec2 center = ImGui::GetMainViewport()->GetCenter();
        ImGui::SetNextWindowPos(center, ImGuiCond_Appearing, ImVec2(0.5f, 0.5f));
        
        if (ImGui::BeginPopupModal("Spiel beendet", NULL, ImGuiWindowFlags_AlwaysAutoResize)) {
            if (gameState.IsMate()) {
                ImGui::Text("Schachmatt! %s hat gewonnen.", 
                           gameState.GetBoard().GetPlayerTurn() == Colour::White ? "Schwarz" : "Weiß");
            } else {
                ImGui::Text("Patt! Das Spiel endet unentschieden.");
            }
            
            if (ImGui::Button("Neues Spiel")) {
                // Kann hier nicht direkt aufgerufen werden, da gameState const ist
                ImGui::CloseCurrentPopup();
            }
            ImGui::SameLine();
            if (ImGui::Button("Schließen")) {
                ImGui::CloseCurrentPopup();
            }
            
            ImGui::EndPopup();
        }
    }
}

void UIManager::RenderFrame(const GameStateManager& gameState, bool& rotate, bool& lockRotate){
    
    
    BeginFrame();
    RenderMainMenu(gameState);
    RenderChessPanel(gameState, rotate, lockRotate);
    RenderGameOverDialog(gameState);
    EndFrame();

    Renderer::Flush();
}