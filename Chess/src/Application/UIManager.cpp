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

#include "Application.h"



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

UIManager::UIManager(WindowManager *windowManager, GameStateManager *gameStateManager) {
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

/**
 * @brief Converts a glm::vec4 color to ImU32 format 
 * 
*/
ImU32 UIManager::ToImU32(const glm::vec4& colour) {
    
    return IM_COL32( static_cast<int>(colour.r * 255), static_cast<int>(colour.g * 255), static_cast<int>(colour.b * 255), static_cast<int>(colour.a * 255));
}

void UIManager::RenderChessPanel(GameStateManager gameState, bool& rotate, bool& lockRotate) {
    ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2{ 0.0f, 0.0f }); //padding between window border and content set to 0
    ImGui::PushStyleVar(ImGuiStyleVar_WindowMinSize, { 400.f, 400.f });  //Floating window minimum size is 400 x 400 TODO:Fix Not Working

    
   
    
    ImGui::Begin("Chessboard");
    
    Renderer::ClearScreen({0.1f, 0.1f, 0.1f, 1.0f});
    Application& application = Application::Get();
    FramebufferSpecification spec = application.m_ChessViewport->GetSpecification();
    if ((float)spec.Width != application.m_ChessViewportSize.x || (float)spec.Height != application.m_ChessViewportSize.y) {//if height or width of chessviewport is different than memberViewPortSize
        application.m_ChessViewport->Resize((uint32_t)application.m_ChessViewportSize.x, (uint32_t)application.m_ChessViewportSize.y); //update values

        // I don't know what to call this variable
        constexpr float temp = 4.5f; //determines of much of the "scene" is visible: larger value = wider "area that is visible" -> board appears smaller. has to be tested I guess.

        float aspectRatio = application.m_ChessViewportSize.x / application.m_ChessViewportSize.y; //calculates aspect ratio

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
        application.m_CoordinateTransform = glm::inverse(Renderer::GetProjectionMatrix());

        // Scale the transformation matrix to normalize the coordinates
        application.m_CoordinateTransform = glm::scale(application.m_CoordinateTransform, { 1 / (application.m_ChessViewportSize.x * 0.5f), 1 / (application.m_ChessViewportSize.y * -0.5f), 1.0f });
        
        // Translate the transformation matrix to center the coordinates
        application.m_CoordinateTransform = glm::translate(application.m_CoordinateTransform, { application.m_ChessViewportSize.x * -0.5f, application.m_ChessViewportSize.y * -0.5f, 0.0f });
    }

    // Render chessboard to framebuffer
    application.m_ChessViewport->Bind();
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
        
        BitBoard kingCheck = gameState.GetKingCheck();
        if(kingCheck != 0){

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
            
            std::shared_ptr<SubTexture> piece = GetChessSprite(gameState.GetBoard()[y*8 + x]); //get corresponding Sprite to Figure sitting on this field
            if (piece && (y*8 + x) != gameState.GetSelectedPiece()) //if any piece is present on this field(sprite found) AND piece is currently not selected (so Piece is not visible on field while dragging it thus cloning sprite)
                Renderer::DrawRect(pieceCoord, { 1.0f, 1.0f }, piece);//render sprite at location
        }
    }

    // Draw selected piece following the mouse
    if (gameState.GetSelectedPiece() != INVALID_SQUARE && !gameState.IsInPromotionMode()) //if piece selected
        
        //ATTENTION: Problematic Use of m_SelectedPiece. Not Clear what its used for. Is set to INVALID_SQARE once mousebutton relases.
        //BUT: Legal Moves still show. Not clear if piece should stay "selected" after single click. if yes this function has to change.
        //IF NOT: Right Mouse button release should also clear LegalMoves 
        
        //At the moment piece is only "selected" while dragged: Piece sprite is drawn at mouse position, slightly elevated at z-axis
        Renderer::DrawRect({ application.m_BoardMousePosition.x, application.m_BoardMousePosition.y, 0.5f }, { 1, 1 }, GetChessSprite(gameState.GetBoard()[gameState.GetSelectedPiece()]));
    
    if(gameState.IsInPromotionMode()){//if promotion is active
        int x = FileOf(gameState.m_promotionSquare);
        int y = RankOf(gameState.m_promotionSquare);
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
    application.m_ChessViewport->Unbind();




    /*const auto& board = gameState.GetBoard();
    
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
            
            std::shared_ptr<SubTexture> piece = GetChessSprite(gameState.GetBoard()[y*8 + x]); //get corresponding Sprite to Figure sitting on this field
            if (piece && (y*8 + x) != gameState.GetSelectedPiece()) //if any piece is present on this field(sprite found) AND piece is currently not selected (so Piece is not visible on field while dragging it thus cloning sprite)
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
    
    ImGui::End();*/

    /*
    if(gameState.IsMate()) Mate();
    if(m_staleMate) Stalemate();
    */
    // Get the position of the viewport relative to the panel position
    // (The tab bar pushes it down)
    auto [offsetX, offsetY] = ImGui::GetCursorPos();

    ImVec2 viewportSize = ImGui::GetContentRegionAvail();
    application.m_ChessViewportSize = { viewportSize.x, viewportSize.y };

    ImTextureID texture = (void*)(intptr_t)application.m_ChessViewport->GetColourAttachment();
    int framePadding = 0;
    ImVec4 backgroundColour = ImVec4(0.0f, 0.0f, 0.0f, 1.0f);
    ImVec4 tintColour = ImVec4(1.0f, 1.0f, 1.0f, 1.0f);
    // Using ImageButton instead of Image allows the viewport to
    // not be dragged when it is floating when dragging the pieces
    ImGui::ImageButton(texture, viewportSize, { 0, 1 }, { 1, 0 }, framePadding, backgroundColour, tintColour);

    // Get mouse position on the board
    auto [mouseX, mouseY] = ImGui::GetMousePos();     // Absolute mouse position
    auto [windowX, windowY] = ImGui::GetWindowPos();  // Top-Left corner of window

    glm::vec2 mousePosition = { mouseX, mouseY };
    glm::vec2 viewportPosition = { windowX + offsetX, windowY + offsetY };
    glm::vec2 relativeMousePos = mousePosition - viewportPosition;

    application.m_BoardMousePosition = application.m_CoordinateTransform * glm::vec4{ relativeMousePos.x, relativeMousePos.y, 1.0f, 1.0f };
    
    
    //ImDrawList* drawList = ImGui::GetWindowDrawList();
    //drawList->AddText(ImVec2(100.0f, 100.0f), ImGui::ColorConvertFloat4ToU32(ImVec4(1.0f, 1.0f, 1.0f, 1.0f)), "Your text here");
    

     ImVec2 windowPos = ImGui::GetWindowPos(); // position of whole chessboard-panel
    ImVec2 windowSize = ImGui::GetWindowSize(); // to know the visible size

    ImDrawList* drawList = ImGui::GetWindowDrawList(); // Vordergrund des Tabs
    
    //Beschriftung der Spalten 1 bis 8
    for (int y = 0; y < 8; y++) {
        int x = 0;
        ImU32 color;
        std::string squareLabel;
        glm::vec3 squarePos = {-3.97f + x, 3.5f - y*0.94, 0.0f}; // die squares waren iwie nicht 1 groß sondern kleiner
        glm::vec4 screenPos = Renderer::GetProjectionMatrix() * glm::vec4(squarePos, 1.0f);

        // berechnet die Position von beschrifteten Zeichen relativ zum Fenster
        ImVec2 textPos = ImVec2(
            windowPos.x + ((screenPos.x / screenPos.w * 0.5f + 0.5f) * windowSize.x),
            windowPos.y + ((1.0f - (screenPos.y / screenPos.w * 0.5f + 0.5f)) * windowSize.y)
        );
        

        //für board beschriftung 1 bis 8/8 bis 1
        if(rotate){
                squareLabel = std::to_string(1 + y);
            }else{
                squareLabel = std::to_string(8 - y);
        }
        if (y % 2 == 0) {//gerade
                color = ToImU32(m_DarkSquareColour);
            } else {//ungerade
                color = ToImU32(m_LightSquareColour);
            }
            
            // Text im Vordergrund des Chessboard-Tabs hinzufügen
            drawList->AddText(ImGui::GetFont(), 16.0f, textPos, color , squareLabel.c_str()); 
    }
    

    //Beschriftung der Zeilen a bis h
    for (int x = 0; x < 8; x++) {
        int y = 0;
        ImU32 color;
        std::string squareLabel;
        glm::vec3 squarePos = {-3.2f + x, -3.77f - y, 0.0f}; //die werte sind nach gefühl gemessen
        glm::vec4 screenPos = Renderer::GetProjectionMatrix() * glm::vec4(squarePos, 1.0f);

        // berechnet die Position von beschrifteten Zeichen relativ zum Fenster
        ImVec2 textPos = ImVec2(
            windowPos.x + ((screenPos.x / screenPos.w * 0.5f + 0.5f) * windowSize.x),
            windowPos.y + ((1.0f - (screenPos.y / screenPos.w * 0.5f + 0.5f)) * windowSize.y)
        );

        //für board beschriftung a bis h/ h bis a
        
        if(rotate){
            squareLabel = std::string(1, 'h' - x);
        }else{
            squareLabel = std::string(1, 'a' + x);
        }
        
        //an hellen Feldern --> dunkle Schrift etc
        if (x % 2 == 0) {//gerade
            color = ToImU32(m_LightSquareColour);
        } else {//ungerade
            color = ToImU32(m_DarkSquareColour);
        }

        drawList->AddText(ImGui::GetFont(), 16.0f, textPos, color , squareLabel.c_str()); //fügt Beschriftung hinzu
    }

    ImGui::End();
    ImGui::PopStyleVar(2);
}



void UIManager::RenderSettingsPanel(bool* show) {
    if (!*show)
        return;

    ImGuiColorEditFlags colourEditFlags = ImGuiColorEditFlags_NoInputs | ImGuiColorEditFlags_NoLabel | ImGuiColorEditFlags_AlphaBar;

    ImGui::Begin("Settings", show);

    static int currentTheme;
    static const char* themes[] = { "Dark", "Light" };

    if (ImGui::BeginTable("ColoursTable", 2, ImGuiTableFlags_SizingFixedSame)) {
        ImGui::TableNextRow();
        ImGui::TableNextColumn();
        ImGui::Text("Theme");
        ImGui::TableNextColumn();
        if (ImGui::Combo("##Theme", &currentTheme, themes, sizeof(themes) / sizeof(const char*))) {
            if (currentTheme == 0)
                ImGui::StyleColorsDark();
            else
                ImGui::StyleColorsLight();
        }

        ImGui::TableNextRow();
        ImGui::TableNextColumn();
        ImGui::Text("Background colour");
        ImGui::TableNextColumn();
        ImGui::ColorEdit4("##Background colour", glm::value_ptr(m_BackgroundColour), colourEditFlags);

        ImGui::TableNextRow();
        ImGui::TableNextColumn();
        ImGui::Text("Dark square colour");
        ImGui::TableNextColumn();
        ImGui::ColorEdit4("##Dark square colour", glm::value_ptr(m_DarkSquareColour), colourEditFlags);

        ImGui::TableNextRow();
        ImGui::TableNextColumn();
        ImGui::Text("Light square colour");
        ImGui::TableNextColumn();
        ImGui::ColorEdit4("##Light square colour", glm::value_ptr(m_LightSquareColour), colourEditFlags);

        ImGui::TableNextRow();
        ImGui::TableNextColumn();
        ImGui::Text("Legal move colour");
        ImGui::TableNextColumn();
        ImGui::ColorEdit4("##Legal move colour", glm::value_ptr(m_LegalMoveColour), colourEditFlags);

        ImGui::TableNextRow();
        ImGui::TableNextColumn();
        ImGui::Text("King check colour");
        ImGui::TableNextColumn();
        ImGui::ColorEdit4("##King check colour", glm::value_ptr(m_KingCheckColour), colourEditFlags);

        ImGui::EndTable();
    }
    ImGui::End();
}
/*
void UIManager::RenderEnginePanel(bool* show) {
    if (!*show)
        return;

    ImGui::Begin("Engine", show);

    static auto s_SelectedEngine = m_Engines.end();

    if(!m_RunningEngine) s_SelectedEngine = m_Engines.end();

    if (s_SelectedEngine == m_Engines.end()) {
        if (ImGui::Button("Create engine")) {
            ImGui::OpenPopup("Create engine");
        }
        ImGui::SameLine();
        if (m_gameStarted && !m_Engines.empty()) ImGui::Text("To play against engine cancel database game.\n");
        

        // Always centre this window when appearing
        ImVec2 centre = ImGui::GetMainViewport()->GetCentre();
        ImGui::SetNextWindowPos(centre, ImGuiCond_Appearing, ImVec2(0.5f, 0.5f));

        if (ImGui::BeginPopupModal("Create engine", nullptr, ImGuiWindowFlags_None)) {
            static char path[255] = { 0 };
            static char name[64] = { 0 };

            ImGui::InputText("path", path, sizeof(path));
            if (ImGui::Button("Select executable")) {
                FileDialog::Open(path, sizeof(path));

                // If the 'name' field is empty, copy the executable name to it
                if (name[0] == '\0')
                    //strcpy_s(name, sizeof(name), std::filesystem::path(path).stem().u8string().c_str());
                    strcpy(name, std::filesystem::path(path).stem().u8string().c_str());
            }

            ImGui::InputText("name", name, sizeof(name));

            if (ImGui::Button("OK", ImVec2(120, 0))) {
                m_Engines.emplace_back(std::pair{ name, path });
                s_SelectedEngine = m_Engines.end();

                // "Reset" the strings for next time popup is opened
                path[0] = '\0';
                name[0] = '\0';
                ImGui::CloseCurrentPopup();
            }

            ImGui::SameLine();

            if (ImGui::Button("Cancel", ImVec2(120, 0))) {
                // "Reset" the strings for next time popup is opened
                path[0] = '\0';
                name[0] = '\0';
                ImGui::CloseCurrentPopup();
            }
            ImGui::EndPopup();
        }

        for (auto it = m_Engines.begin(); it != m_Engines.end();) {
            const std::string& name = it->first;
            const std::filesystem::path& path = it->second;

            ImGui::Separator();
            ImGui::Text("%s", name.c_str());
            ImGui::PushID((int)std::distance(m_Engines.begin(), it));

            if (ImGui::Button("Start engine")) {
                ImGui::PopID();

                try {
                    m_botDepth = 0;
                    //m_BoardFEN = "r1bqkb1r/pppp1ppp/2n2n2/3P4/3Qp3/2N2N2/PPP1PPPP/R1B1KB1R b KQkq - 1 5";
                    m_RunningEngine = Engine::Create(path);
                    m_RunningEngine->SetUpdateCallback([this](const Engine::BestContinuation& c) { OnEngineUpdate(c); });
                    m_RunningEngine->Init();
                    m_RunningEngine->SetPosition(m_BoardFEN,0);

                    s_SelectedEngine = it;
                }
                catch (EngineCreationFailure&) {
                    ImGui::OpenPopup("Failed to create engine");
                }
                catch (EngineNotReady&) {
                    ImGui::OpenPopup("Engine not ready");
                }
            }
            else {
                ImGui::PopID();
            }

            
            if(!m_gameStarted){
                ImGui::SameLine();
                if (ImGui::Button("Play against engine")) {
                    ImGui::OpenPopup("playBot");
                    m_botDepth = 1;
                    
                }
            }
           
            ImGui::SameLine();
            if (ImGui::Button("Delete engine")) {
                it = m_Engines.erase(it);
                s_SelectedEngine = m_Engines.end();
            }
            else {
                ++it;
            }
            
        }
        //play against engine menue
        if (true) {
            
            if (ImGui::BeginPopupModal("playBot", nullptr, ImGuiWindowFlags_None)) {

                ImGui::Text("Select your color:");
                if (ImGui::RadioButton("White", m_botColour == 1)) m_botColour = 1; //bot spielt dann schwarz
                if (ImGui::RadioButton("Black", m_botColour == 0)) m_botColour = 0; 

                ImGui::Separator();
                ImGui::Text("Set bot search depth:");
                ImGui::SliderInt("Depth", &m_botDepth, 1, 25);
                ImGui::Separator();

                if (ImGui::Button("Start Game", ImVec2(120, 0))) {
                    if (s_SelectedEngine == m_Engines.end()) {
                        try {
                            auto& selectedEngine = *m_Engines.begin(); 
                            const std::string& path = selectedEngine.second.string();

                            board.Reset();  // Reset FEN string
                            m_BoardFEN = Board::StartFen;
                            rotate = (m_botColour == 0) ? true : false;
                    
                            
                            m_RunningEngine = Engine::Create(path);
                            m_RunningEngine->SetUpdateCallback([this](const Engine::BestContinuation& c) { OnEngineUpdate(c); });
                            m_RunningEngine->Init();
                            if(m_botColour == 0) m_RunningEngine->SetPosition(m_BoardFEN,m_botDepth);
                            s_SelectedEngine = m_Engines.begin(); 
                        }
                        catch (EngineCreationFailure&) {
                            ImGui::OpenPopup("Failed to create engine");
                        }
                        catch (EngineNotReady&) {
                            ImGui::OpenPopup("Engine not ready");
                        }
                    }
                    m_playAgainstEngine = true;
                    ImGui::CloseCurrentPopup();
                }
                ImGui::SameLine();

                if (ImGui::Button("Cancel", ImVec2(120, 0))) {
                    ImGui::CloseCurrentPopup();
                }
                ImGui::EndPopup();
            }
        }
    } else {
        if (m_RunningEngine->GetThreadException() != nullptr) {
            std::rethrow_exception(m_RunningEngine->GetThreadException());
        }
        ImGui::Text("%s", s_SelectedEngine->first.c_str());

        if (ImGui::Button("Stop engine")) {
            if (m_RunningEngine) {
                m_RunningEngine->Stop();
                m_RunningEngine.reset();
                m_RunningEngine = nullptr;
            } 
            s_SelectedEngine = m_Engines.end();
            m_playAgainstEngine = false;
        } else {
            ImGui::Text("Depth: %i", m_BestContinuation.Depth);

            if (!m_BestContinuation.Mate) {
                float score = (float)m_BestContinuation.Score * 0.01f;
                if (m_Board.GetPlayerTurn() == Black) score *= -1.0f;

                ImGui::Text("Score: %.2f", score);
            } else {
                const char* text = (m_Board.GetPlayerTurn() == White) ? "Score: M%i" : "Score: -M%i";
                if(m_botDepth <= 0) ImGui::Text(text, m_BestContinuation.Score);
            }
            
            if(m_botDepth <= 0){
                ImGui::Text("%s", m_BestContinuationAlgebraicMoves.c_str());
                if (ImGui::Button("Copy to clipboard"))
                    ImGui::SetClipboardText(m_BestContinuationAlgebraicMoves.c_str());

            }
            
        }
    }

    // TODO: ImGui Error message wrapper?
    ImVec2 centre = ImGui::GetMainViewport()->GetCentre();
    ImGui::SetNextWindowPos(centre, ImGuiCond_Appearing, ImVec2(0.5f, 0.5f));

    if (ImGui::BeginPopupModal("Failed to create engine")) {
        if (ImGui::Button("OK"))
            ImGui::CloseCurrentPopup();
        ImGui::EndPopup();
    }

    centre = ImGui::GetMainViewport()->GetCentre();
    ImGui::SetNextWindowPos(centre, ImGuiCond_Appearing, ImVec2(0.5f, 0.5f));

    if (ImGui::BeginPopupModal("Engine not ready")) {
        if (ImGui::Button("OK"))
            ImGui::CloseCurrentPopup();
        ImGui::EndPopup();
    }
    ImGui::End();
}
*/

/*std::string formatTime(std::chrono::milliseconds timeLeft) {
    int minutes = std::chrono::duration_cast<std::chrono::minutes>(timeLeft).count();
    int seconds = std::chrono::duration_cast<std::chrono::seconds>(timeLeft).count() % 60;
    std::ostringstream timeStream;
    timeStream << std::setfill('0') << std::setw(2) << minutes << ":"<< std::setfill('0') << std::setw(2) << seconds;
    return timeStream.str();
}*/


void UIManager::RenderGameControlPanel(bool* show) {
    if (!*show)
        return;

    ImGui::Begin("GameControl", show);

    

    if(ImGui::BeginTable("ControlsTable", 2, ImGuiTableFlags_SizingFixedFit)){
        ImGui::TableNextRow();
        ImGui::TableNextColumn();

        if (ImGui::Button("<-")){
            //m_Board.FromFEN("rnbqkbnr/ppp1p1pp/5p2/3p4/1P2P3/8/P1PP1PPP/RNBQKBNR w KQkq - 0 3\0");
            int* FENidx = &(m_GameStateManager->m_BoardFENidx);
            if(*FENidx> 0){
                std::string prevFEN = m_GameStateManager->m_BoardFENprev[*FENidx-=1];
                m_GameStateManager->m_Board.FromFEN(prevFEN);
                m_GameStateManager->m_BoardFEN = prevFEN;
                //*FENidx-=1;
            }
        }
        
        if (ImGui::IsItemHovered()) {
            ImGui::BeginTooltip();
            ImGui::Text("backward");
            ImGui::EndTooltip();
        }
        ImGui::TableNextColumn();

        if (ImGui::Button("->")) {
            if(m_GameStateManager->m_BoardFENidx < m_GameStateManager->m_BoardFENprev.size()-1){
                m_GameStateManager->m_Board.FromFEN(m_GameStateManager->m_BoardFENprev[m_GameStateManager->m_BoardFENidx=+1]);
            }
        }
        if (ImGui::IsItemHovered()) {
            ImGui::BeginTooltip();
            ImGui::Text("forward");
            ImGui::EndTooltip();
        }
        ImGui::EndTable();
    }
    ImGui::Separator();
    ImGui::Text("Chess Clock");

    // Verbleibende Zeit für beide Spieler anzeigen
    
    //ImGui::Text("White: %s", formatTime(m_WhiteTimeLeft).c_str());
    //ImGui::Text("Black: %s", formatTime(m_BlackTimeLeft).c_str());

    ImGui::Separator();

    if(ImGui::BeginTable("Rotation", 2, ImGuiTableFlags_SizingFixedFit)) {
        ImGui::TableNextRow();
        ImGui::TableNextColumn();
        if (ImGui::Button("rotate")) {
            m_rotate = m_rotate ? false : true;
        }
        if (ImGui::IsItemHovered()) {
            ImGui::BeginTooltip();
            ImGui::Text("rotates the chessboard");
            ImGui::EndTooltip();
        }
        ImGui::TableNextColumn();
        if (ImGui::Button(m_lockRotate ? "    locked" : "unlocked")) {
           m_lockRotate = m_lockRotate ? false : true;
        }
        if (ImGui::IsItemHovered()) {
            ImGui::BeginTooltip();
            ImGui::Text("automatic rotation");
            ImGui::EndTooltip();
        }
        ImGui::EndTable();
    }
    ImGui::End();
}

std::vector<std::string> g_List1 = { //not very stylish but simple
    "rnbqkbnr/pppppppp/8/8/8/8/PPPPPPPP/RNBQKBNR w KQkq - 0 1",
    "rnbqkbnr/pppppppp/8/8/2P5/8/PP1PPPPP/RNBQKBNR b KQkq c3 0 1",
    "rnbqkbnr/pppp1ppp/4p3/8/2P5/8/PP1PPPPP/RNBQKBNR w KQkq - 0 2",
    "rnbqkbnr/pppp1ppp/4p3/8/2P5/6P1/PP1PPP1P/RNBQKBNR b KQkq - 0 2",
    "rnbqkbnr/ppp2ppp/4p3/3p4/2P5/6P1/PP1PPP1P/RNBQKBNR w KQkq d6 0 3",
    "rnbqkbnr/ppp2ppp/4p3/3p4/2P5/6P1/PP1PPPBP/RNBQK1NR b KQkq - 1 3",
    "rnbqkb1r/ppp2ppp/4pn2/3p4/2P5/6P1/PP1PPPBP/RNBQK1NR w KQkq - 2 4",
    "rnbqkb1r/ppp2ppp/4pn2/3p4/2P5/5NP1/PP1PPPBP/RNBQK2R b KQkq - 3 4",
    "rnbqkb1r/ppp2ppp/4pn2/8/2Pp4/5NP1/PP1PPPBP/RNBQK2R w KQkq - 0 5",
    "rnbqkb1r/ppp2ppp/4pn2/8/2Pp4/5NP1/PP1PPPBP/RNBQ1RK1 b kq - 1 5",
    "r1bqkb1r/ppp2ppp/2n1pn2/8/2Pp4/5NP1/PP1PPPBP/RNBQ1RK1 w kq - 2 6",
    "r1bqkb1r/ppp2ppp/2n1pn2/8/2Pp4/4PNP1/PP1P1PBP/RNBQ1RK1 b kq - 0 6",
    "r1bqk2r/ppp1bppp/2n1pn2/8/2Pp4/4PNP1/PP1P1PBP/RNBQ1RK1 w kq - 1 7",
    "r1bqk2r/ppp1bppp/2n1pn2/8/2Pp4/3PPNP1/PP3PBP/RNBQ1RK1 b kq - 0 7",
    "r1bqk2r/ppp1bppp/2n1pn2/8/2P5/3PpNP1/PP3PBP/RNBQ1RK1 w kq - 0 8",
    "r1bqk2r/ppp1bppp/2n1pn2/8/2P5/3PBNP1/PP3PBP/RN1Q1RK1 b kq - 0 8",
    "r1bqk2r/ppp1bppp/2n2n2/4p3/2P5/3PBNP1/PP3PBP/RN1Q1RK1 w kq - 0 9",
    "r1bqk2r/ppp1bppp/2n2n2/4p3/2P5/2NPBNP1/PP3PBP/R2Q1RK1 b kq - 1 9",
    "r1bq1rk1/ppp1bppp/2n2n2/4p3/2P5/2NPBNP1/PP3PBP/R2Q1RK1 w - - 2 10",
    "r1bq1rk1/ppp1bppp/2n2n2/4p3/2P5/2NPBNP1/PP3PBP/R2QR1K1 b - - 3 10",
    "r1bq1rk1/ppp1bpp1/2n2n1p/4p3/2P5/2NPBNP1/PP3PBP/R2QR1K1 w - - 0 11",
    "r1bq1rk1/ppp1bpp1/2n2n1p/4p3/2P5/P1NPBNP1/1P3PBP/R2QR1K1 b - - 0 11",
    "r1bq1rk1/1pp1bpp1/2n2n1p/p3p3/2P5/P1NPBNP1/1P3PBP/R2QR1K1 w - a6 0 12",
    "r1bq1rk1/1pp1bpp1/2n2n1p/p3p3/2P5/P1NPBNPP/1P3PB1/R2QR1K1 b - - 0 12",
    "r2q1rk1/1pp1bpp1/2n1bn1p/p3p3/2P5/P1NPBNPP/1P3PB1/R2QR1K1 w - - 1 13",
    "r2q1rk1/1pp1bpp1/2n1bn1p/p3p3/2P5/P1NPBNPP/1P3PBK/R2QR3 b - - 2 13",
    "1r1q1rk1/1pp1bpp1/2n1bn1p/p3p3/2P5/P1NPBNPP/1P3PBK/R2QR3 w - - 3 14",
    "1r1q1rk1/1pp1bpp1/2n1bn1p/p3p3/2P5/P1NPBNPP/1PQ2PBK/R3R3 b - - 4 14",
    "1r1qr1k1/1pp1bpp1/2n1bn1p/p3p3/2P5/P1NPBNPP/1PQ2PBK/R3R3 w - - 5 15",
    "1r1qr1k1/1pp1bpp1/2n1bn1p/pN2p3/2P5/P2PBNPP/1PQ2PBK/R3R3 b - - 6 15",
    "1r1qr1k1/1pp1bpp1/2n2n1p/pN2pb2/2P5/P2PBNPP/1PQ2PBK/R3R3 w - - 7 16",
    "1r1qr1k1/1pp1bpp1/2n2n1p/pN2pb2/2P5/P2PBNPP/1PQ2PBK/3RR3 b - - 8 16",
    "1r1qr1k1/1ppnbpp1/2n4p/pN2pb2/2P5/P2PBNPP/1PQ2PBK/3RR3 w - - 9 17",
    "1r1qr1k1/1ppnbpp1/2n4p/pN2pb2/2P5/P2PBNPP/1P1Q1PBK/3RR3 b - - 10 17",
    "1r1qr1k1/1ppnbpp1/2n3bp/pN2p3/2P5/P2PBNPP/1P1Q1PBK/3RR3 w - - 11 18",
    "1r1qr1k1/1ppnbpp1/2n3bp/pN2p3/2PP4/P3BNPP/1P1Q1PBK/3RR3 b - - 0 18",
    "1r1qr1k1/1ppnbpp1/2n3bp/pN6/2PPp3/P3BNPP/1P1Q1PBK/3RR3 w - - 0 19",
    "1r1qr1k1/1ppnbpp1/2n3bp/pN6/2PPp3/P3B1PP/1P1Q1PBK/3RR1N1 b - - 1 19",
    "1r1qr1k1/1pp1bpp1/1nn3bp/pN6/2PPp3/P3B1PP/1P1Q1PBK/3RR1N1 w - - 2 20",
    "1r1qr1k1/1pp1bpp1/1nn3bp/pN6/2PPp3/P1Q1B1PP/1P3PBK/3RR1N1 b - - 3 20",
    "1r1qr1k1/1pp2pp1/1nn2bbp/pN6/2PPp3/P1Q1B1PP/1P3PBK/3RR1N1 w - - 4 21",
    "1r1qr1k1/1pp2pp1/1nn2bbp/pN6/2PPp3/P3B1PP/1PQ2PBK/3RR1N1 b - - 5 21",
    "1r1qr1k1/1pp2pp1/1nn2bbp/1N6/p1PPp3/P3B1PP/1PQ2PBK/3RR1N1 w - - 0 22",
    "1r1qr1k1/1pp2pp1/1nn2bbp/1N6/p1PPp3/P3B1PP/1PQ1NPBK/3RR3 b - - 1 22",
    "1r1qr1k1/1pp2pp1/1nn3bp/1N4b1/p1PPp3/P3B1PP/1PQ1NPBK/3RR3 w - - 2 23",
    "1r1qr1k1/1pp2pp1/1nn3bp/1N4b1/p1PPpN2/P3B1PP/1PQ2PBK/3RR3 b - - 3 23",
    "1r1qr1k1/1pp2pp1/1nn3bp/1N6/p1PPpb2/P3B1PP/1PQ2PBK/3RR3 w - - 0 24",
    "1r1qr1k1/1pp2pp1/1nn3bp/1N6/p1PPpB2/P5PP/1PQ2PBK/3RR3 b - - 0 24",
    "2rqr1k1/1pp2pp1/1nn3bp/1N6/p1PPpB2/P5PP/1PQ2PBK/3RR3 w - - 1 25",
    "2rqr1k1/1pp2pp1/1nn3bp/1N6/p1PPpB2/P1Q3PP/1P3PBK/3RR3 b - - 2 25",
    "1nrqr1k1/1pp2pp1/1n4bp/1N6/p1PPpB2/P1Q3PP/1P3PBK/3RR3 w - - 3 26",
    "1nrqr1k1/1pp2pp1/1n4bp/1N1P4/p1P1pB2/P1Q3PP/1P3PBK/3RR3 b - - 0 26",
    "1nr1r1k1/1ppq1pp1/1n4bp/1N1P4/p1P1pB2/P1Q3PP/1P3PBK/3RR3 w - - 1 27",
    "1nr1r1k1/1ppq1pp1/1n1P2bp/1N6/p1P1pB2/P1Q3PP/1P3PBK/3RR3 b - - 0 27",
    "1nr1r1k1/1p1q1pp1/1n1P2bp/1Np5/p1P1pB2/P1Q3PP/1P3PBK/3RR3 w - c6 0 28",
    "1nr1r1k1/1pNq1pp1/1n1P2bp/2p5/p1P1pB2/P1Q3PP/1P3PBK/3RR3 b - - 1 28",
    "1nr2rk1/1pNq1pp1/1n1P2bp/2p5/p1P1pB2/P1Q3PP/1P3PBK/3RR3 w - - 2 29",
    "1nr2rk1/1pNq1pp1/1n1P2bp/2p5/p1P1BB2/P1Q3PP/1P3P1K/3RR3 b - - 0 29",
    "2r2rk1/1pNq1pp1/1nnP2bp/2p5/p1P1BB2/P1Q3PP/1P3P1K/3RR3 w - - 1 30",
    "2r2rk1/1pNq1pp1/1nnP2bp/2p5/p1P2B2/P1Q3PP/1P3PBK/3RR3 b - - 2 30",
    "3r1rk1/1pNq1pp1/1nnP2bp/2p5/p1P2B2/P1Q3PP/1P3PBK/3RR3 w - - 3 31",
    "3r1rk1/1p1q1pp1/1nnP2bp/2pN4/p1P2B2/P1Q3PP/1P3PBK/3RR3 b - - 4 31",
    "3r1rk1/1p1q1pp1/2nP2bp/2pn4/p1P2B2/P1Q3PP/1P3PBK/3RR3 w - - 0 32",
    "3r1rk1/1p1q1pp1/2nP2bp/2pP4/p4B2/P1Q3PP/1P3PBK/3RR3 b - - 0 32",
    "1n1r1rk1/1p1q1pp1/3P2bp/2pP4/p4B2/P1Q3PP/1P3PBK/3RR3 w - - 1 33",
    "1n1r1rk1/1p1q1pp1/3P2bp/2QP4/p4B2/P5PP/1P3PBK/3RR3 b - - 0 33",
    "1nr2rk1/1p1q1pp1/3P2bp/2QP4/p4B2/P5PP/1P3PBK/3RR3 w - - 1 34",
    "1nr2rk1/1p1q1pp1/3P2bp/3P4/p2Q1B2/P5PP/1P3PBK/3RR3 b - - 2 34",
    "2r2rk1/1p1q1pp1/n2P2bp/3P4/p2Q1B2/P5PP/1P3PBK/3RR3 w - - 3 35",
    "2r2rk1/1p1qRpp1/n2P2bp/3P4/p2Q1B2/P5PP/1P3PBK/3R4 b - - 4 35",
    "2r2rk1/1p2Rpp1/n2P2bp/1q1P4/p2Q1B2/P5PP/1P3PBK/3R4 w - - 5 36",
    "2r2rk1/1p1PRpp1/n5bp/1q1P4/p2Q1B2/P5PP/1P3PBK/3R4 b - - 0 36",
    "5rk1/1p1PRpp1/n5bp/1q1P4/p1rQ1B2/P5PP/1P3PBK/3R4 w - - 1 37",
    "5rk1/1p1PRpp1/n5bp/1q1P4/p1r2B2/P3Q1PP/1P3PBK/3R4 b - - 2 37",
    "5rk1/1p1PRpp1/n5bp/1q1P4/p4B2/P3Q1PP/1Pr2PBK/3R4 w - - 3 38",
    "5rk1/1p1PRpp1/n2B2bp/1q1P4/p7/P3Q1PP/1Pr2PBK/3R4 b - - 4 38",
    "5rk1/1p1PR1p1/n2B1pbp/1q1P4/p7/P3Q1PP/1Pr2PBK/3R4 w - - 0 39",
    "5rk1/1p1P2R1/n2B1pbp/1q1P4/p7/P3Q1PP/1Pr2PBK/3R4 b - - 0 39"};

void Application::RenderDatabasePanel(bool *show) {
    //static bool gameStarted = false;

    if (!*show)
        return;

    ImGui::Begin("Database", show); //big database

    if (!m_gameStarted) {

        if (ImGui::Button("List 1")) {
            m_BoardFENprev.clear();
            m_BoardFENidx = 0;
            m_Board.Reset();
            m_BoardFEN = Board::StartFen;
            m_BoardFENprev = g_List1;
            m_gameStarted = true;
            m_KingCheck = 0;


            if (m_RunningEngine) {
                m_RunningEngine->Stop();
                m_RunningEngine.reset();
                m_RunningEngine = nullptr;
            } 
            //s_SelectedEngine = m_Engines.end();
            m_playAgainstEngine = false;

        }
        if (ImGui::IsItemHovered()) {
            ImGui::BeginTooltip();
            ImGui::Text("Ding vs. Gukesh");
            ImGui::EndTooltip();
        }
    }else {

        ImGui::Text("Ding Liren (w) vs. Gukesh Dommaraju (b)");
        ImGui::TableNextColumn();
        ImGui::Text("FIDE World Championship 2024 Singapur Game 12");
        ImGui::Separator();

        if (ImGui::BeginTable("Game", 2, ImGuiTableFlags_SizingFixedFit)) {
            ImGui::TableNextRow();
            ImGui::TableNextColumn();
            if (ImGui::Button("<-")) {
                if (m_BoardFENidx > 0) {
                    std::string prevFEN = m_BoardFENprev[m_BoardFENidx-1];
                    m_Board.FromFEN(prevFEN);
                    m_BoardFEN = prevFEN;
                    if (m_RunningEngine)
                        m_RunningEngine->SetPosition(prevFEN, 0);
                    m_BoardFENidx -= 1;
                }
            }
            if (ImGui::IsItemHovered()) {
                    ImGui::BeginTooltip();
                    ImGui::Text("backward");
                    ImGui::EndTooltip();
            }
            ImGui::TableNextColumn();
            if (ImGui::Button("->")) {
                if (m_BoardFENidx < m_BoardFENprev.size() - 1) {
                    m_Board.FromFEN(m_BoardFENprev[m_BoardFENidx + 1]);
                    if (m_RunningEngine)
                        m_RunningEngine->SetPosition(m_BoardFENprev[m_BoardFENidx + 1], 0);
                    m_BoardFENidx += 1;
                }
            }
            if (ImGui::IsItemHovered()) {
                    ImGui::BeginTooltip();
                    ImGui::Text("forward");
                    ImGui::EndTooltip();
            }
            ImGui::EndTable();
        }
        ImGui::Separator();
        ImGui::TableNextColumn();
        if (ImGui::Button("Cancel")) {
            m_gameStarted = false;
        }
    }
    ImGui::End();
}



void UIManager::RenderMainMenu() {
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
    RenderMainMenu();
    RenderChessPanel(gameState, rotate, lockRotate);
    RenderSettingsPanel(&s_ShowSettingsWindow);
    //RenderEnginePanel(&s_ShowEngineWindow);
    RenderGameControlPanel(&s_ShowGameControlWindow);
    RenderDatabasePanel(&s_ShowDatabaseWindow);
    RenderGameOverDialog(gameState);
    EndFrame();

    Renderer::Flush();
}

void UIManager::MouseAction(int button, int action) {
    Square boardSquare = m_GameStateManager->GetBoardSquareFromMousePosition(Application::Get().m_BoardMousePosition);
    if(button == GLFW_MOUSE_BUTTON_LEFT){
        if (action == GLFW_PRESS){
            PieceType promotionType = Queen;
            if (m_GameStateManager->IsInPromotionMode()) {
                promotionType = GetPromotionTypeFromPosition(boardSquare);
                m_GameStateManager->PerformMove(boardSquare,promotionType); //currently dirty fix TODO
                m_GameStateManager->CancelSelection();
            }else {
                m_GameStateManager->SelectPiece(boardSquare);
            }
            
            
        }
        else if (action == GLFW_RELEASE)
        {
            m_GameStateManager->PerformMove(boardSquare);
            if(!m_GameStateManager->IsInPromotionMode()){
                m_GameStateManager->CancelSelection();
            }
            
            
        }
        
    } else if (button == GLFW_MOUSE_BUTTON_RIGHT) {
        m_GameStateManager->CancelSelection();
    }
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