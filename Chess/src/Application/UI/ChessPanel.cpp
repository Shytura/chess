#include "../Application.h"

#include "Graphics/Renderer.h"

#include <imgui.h>

#include <glm/gtc/matrix_transform.hpp>


void AdjustViewPortSize(){
    Application& application = Application::Get();
    FramebufferSpecification spec = application.m_ChessViewport->GetSpecification();
    if ((float)spec.Width != application.m_ChessViewportSize.x || (float)spec.Height != application.m_ChessViewportSize.y) {//if height or width of chessviewport is different than memberViewPortSize
        application.m_ChessViewport->Resize((uint32_t)application.m_ChessViewportSize.x, (uint32_t)application.m_ChessViewportSize.y); //update values

        // I don't know what to call this variable
        constexpr float temp = 4.5f; //determines of much of the "scene" is visible: larger value = wider "area that is visible" -> board appears smaller. has to be tested I guess.

        float aspectRatio = application.m_ChessViewportSize.x / application.m_ChessViewportSize.y; //calculates aspect ratio

        if (aspectRatio <= 1.0f) Renderer::UpdateProjectionMatrix(glm::ortho(-temp, temp, -temp / aspectRatio, temp / aspectRatio)); //horizontal "visible space" keeps same, vertical "visible" space increases inverted proportionally to aspect ratio
        else Renderer::UpdateProjectionMatrix(glm::ortho(-temp * aspectRatio, temp * aspectRatio, -temp, temp));  //vice versa -> board scales only on window height change 

      
        application.m_CoordinateTransform = glm::inverse(Renderer::GetProjectionMatrix());// Invert the projection matrix to transform from screen space to world space
        application.m_CoordinateTransform = glm::scale(application.m_CoordinateTransform, { 1 / (application.m_ChessViewportSize.x * 0.5f), 1 / (application.m_ChessViewportSize.y * -0.5f), 1.0f }); // Scale the transformation matrix to normalize the coordinates
        application.m_CoordinateTransform = glm::translate(application.m_CoordinateTransform, { application.m_ChessViewportSize.x * -0.5f, application.m_ChessViewportSize.y * -0.5f, 0.0f });  // Translate the transformation matrix to center the coordinates
    }

   
}

void UIManager::RenderChessPanel(  bool rotate, int panelMode, bool reducedHeight ) {
    //ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2{ 0.0f, 0.0f }); //padding between window border and content set to 0
    //ImGui::PushStyleVar(ImGuiStyleVar_WindowMinSize, { 400.f, 400.f });  //Floating window minimum size is 400 x 400 TODO:Fix Not Working
    ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(0.0f, 0.0f));     // Window border to content
ImGui::PushStyleVar(ImGuiStyleVar_ItemSpacing, ImVec2(0.0f, 0.0f));       // Between UI elements
ImGui::PushStyleVar(ImGuiStyleVar_FramePadding, ImVec2(0.0f, 0.0f));      // Inside frames/buttons
ImGui::PushStyleVar(ImGuiStyleVar_WindowBorderSize, 0.0f);
    
    Application& application = Application::Get();
    std::string title = rotate ? "Chessboard (Rotated)" : "Chessboard (Normal)";
    
    // Use different framebuffers for each panel
    std::shared_ptr<Framebuffer> currentViewport = rotate ? application.m_ChessViewportRotated : application.m_ChessViewport;

    ImGuiViewport* viewport = ImGui::GetMainViewport();

    // Calculate position and size based on panel mode
    ImVec2 windowPos;
    ImVec2 windowSize;
    
    float heightFactor = reducedHeight ? 0.66f : 1.0f; // Factor to adjust height based on reducedHeight flag

    switch(panelMode) {
        case 1: // Left half
            windowPos = ImVec2(viewport->WorkPos.x, viewport->WorkPos.y);
            windowSize = ImVec2(viewport->WorkSize.x * 0.5f, viewport->WorkSize.y * heightFactor);
            break;
        case 2: // Right half
            windowPos = ImVec2(viewport->WorkPos.x + viewport->WorkSize.x * 0.5f, viewport->WorkPos.y);
            windowSize = ImVec2(viewport->WorkSize.x * 0.5f, viewport->WorkSize.y * heightFactor);
            break;
        default: // Fullscreen (case 0)
            windowPos = viewport->WorkPos;
            windowSize = viewport->WorkSize;
            rotate = m_rotate; //game rotation 
            break;
    }
    
    ImGui::SetNextWindowPos(windowPos);
    ImGui::SetNextWindowSize(windowSize);

    ImGuiWindowFlags windowFlags = ImGuiWindowFlags_NoTitleBar | 
                                   ImGuiWindowFlags_NoMove | 
                                   ImGuiWindowFlags_NoResize | 
                                   ImGuiWindowFlags_NoCollapse |
                                   ImGuiWindowFlags_NoBackground;
    
    
    ImGui::Begin(title.c_str(),nullptr,windowFlags);
    bool windowFocused = ImGui::IsWindowFocused() || ImGui::IsWindowHovered();
    //Renderer::ClearScreen({0.1f, 0.1f, 0.1f, 1.0f});
    // Render chessboard to framebuffer


    std::string leftText;
    if(panelMode == 1) // Left half
        leftText = m_LocalPlayerName; // Player name for left half
    else if(panelMode == 2) // Right half
        leftText = m_LocalOpponentName; // Player name for right half
    else // Fullscreen
        leftText=  m_LocalPlayerName;
int time = rotate ? m_ClockBlackTime : m_ClockWhiteTime; // Time text based on rotation

int totalSeconds = time / 1000;
int minutes = totalSeconds / 60;
int seconds = totalSeconds % 60;

// Format as MM:SS with leading zeros
char timeBuffer[6];
snprintf(timeBuffer, sizeof(timeBuffer), "%02d:%02d", minutes, seconds);
std::string timeText = std::string(timeBuffer);

ImVec2 vps = ImGui::GetContentRegionAvail();

// Get the current projection matrix from the renderer
glm::mat4 projMatrix = Renderer::GetProjectionMatrix();

// Extract world bounds from the projection matrix
float worldLeft = -1.0f / projMatrix[0][0];
float worldRight = 1.0f / projMatrix[0][0];
float worldTop = 1.0f / projMatrix[1][1];
float worldBottom = -1.0f / projMatrix[1][1];

// Chessboard actual edges
float chessboardLeftWorld = -4.0f;
float chessboardRightWorld = 4.0f;
float chessboardTopWorld = 4.0f;    // Top edge of board  
float chessboardBottomWorld = -4.0f; // Bottom edge of board

// Convert chessboard top to screen coordinates (ImGui Y=0 is at top)
float chessboardTopScreen = ((worldTop - chessboardTopWorld) / (worldTop - worldBottom)) * vps.y;
float chessboardLeftScreen = ((chessboardLeftWorld - worldLeft) / (worldRight - worldLeft)) * vps.x;
float chessboardRightScreen = ((chessboardRightWorld - worldLeft) / (worldRight - worldLeft)) * vps.x;
float chessboardBottomScreen = ((chessboardBottomWorld - worldBottom) / (worldTop - worldBottom)) * vps.y;
// The margin above the board (between window top and board top)
float margin = chessboardTopScreen;

// Use this margin for text padding
ImGui::SetCursorPosY(ImGui::GetCursorPosY() + chessboardBottomScreen);
ImGui::SetCursorPosX(chessboardLeftScreen);
ImGui::Text(leftText.c_str());

float rightTextWidth = ImGui::CalcTextSize(timeText.c_str()).x;
ImGui::SameLine(chessboardRightScreen - rightTextWidth);
ImGui::Text(timeText.c_str());


    





    currentViewport->Bind();
    Renderer::ClearScreen(m_BackgroundColour);//fill screen with background color
    
    auto [offsetX, offsetY] = ImGui::GetCursorPos();
    ImVec2 viewportSize = ImGui::GetContentRegionAvail();

    ImVec2 boardSize = ImVec2(viewportSize.x, viewportSize.y- ImGui::GetTextLineHeight());
    glm::vec2 originalViewportSize = application.m_ChessViewportSize;
    application.m_ChessViewportSize = { boardSize.x, boardSize.y };
    //ImVec2 parentSize = ImGui::GetWindowSize();
    AdjustViewPortSize();

    
    RenderBoard(rotate);
    RenderLabels(rotate);
    RenderPieces(rotate);
    if(m_GameStateManager->GetPromotionMode()) RenderPromotionOptions(rotate);

    Renderer::Flush();
    currentViewport->Unbind(); // Unbind the framebuffer after rendering

    // Deselect framebuffer to render ImGui to window
    
    
    // (The tab bar pushes it down)
   

    // Using ImageButton instead of Image allows the viewport to
    // not be dragged when it is floating when dragging the pieces
    ImGui::ImageButton(
        (void*)(intptr_t)currentViewport->GetColourAttachment(),
        boardSize,
        { 0, 1 },
        { 1, 0 },
        0,
        ImVec4(0.0f, 0.0f, 0.0f, 1.0f),
        ImVec4(1.0f, 1.0f, 1.0f, 1.0f)
    );

    if(windowFocused){
        // Get mouse position on the board
        auto [mouseX, mouseY] = ImGui::GetMousePos();// Absolute mouse position
        auto [windowX, windowY] = ImGui::GetWindowPos();//Top-Left corner of window

        glm::vec2 mousePosition = { mouseX, mouseY };
        glm::vec2 viewportPosition = { windowX + offsetX, windowY + offsetY };
        glm::vec2 relativeMousePos = mousePosition - viewportPosition;

        glm::vec4 boardPos = application.m_CoordinateTransform * glm::vec4{ relativeMousePos.x, relativeMousePos.y, 1.0f, 1.0f };
        if(rotate){
            boardPos.x = -boardPos.x;
            boardPos.y = -boardPos.y;
        }
        application.m_BoardMousePosition = boardPos;
    }
    
    
    application.m_ChessViewportSize = originalViewportSize; // Reset viewport size to original after rendering
    
    
    ImGui::End();
    ImGui::PopStyleVar(4); 
    //ImGui::PopStyleVar(2);
}




void UIManager::RenderLabels(bool rotate){
    float scale = 0.2f;
    //Rows
    int multiplier = rotate ? -1 : 1; //if board is rotated, rows are inverted
    float x = (-4.0f + scale/2) * multiplier;
    float y = (-3.0f - scale/2) * multiplier;
    for (int i = 0; i < 8; i++) {
        Renderer::DrawChar('1' + i, {x, y, 0.0f}, i%2==0 ? m_LightSquareColour : m_DarkSquareColour, scale);
        y += multiplier;
    }

    //Columns
    x = (-3.0f - scale/2)* multiplier;
    y = (-4.0f + scale/2) * multiplier;
    for (int i = 0; i < 8; i++) {
        Renderer::DrawChar('a' + i, {x, y, 0.0f},i%2==0 ? m_LightSquareColour : m_DarkSquareColour, scale);
        x += multiplier;
    }
  
}
void UIManager::RenderBoard(bool rotate){
    // Draw chess board
    for (int y = 0; y < 8; y++) {
        for (int x = 0; x < 8; x++) {
            const glm::vec4 colour = (x+y) % 2 == 0 ? m_LightSquareColour : m_DarkSquareColour; //every other rect to draw gets the dark/light color respectivly
            Renderer::DrawRect({ -3.5f + x, 3.5f - y, 0.0f }, { 1.0f, 1.0f }, colour); //Draws rects row by row, top to bottom, left to right with position of the rect being in the center of it
        }
    }
    

    // Draw legal moves (loop through m_LegalMoves bitboard) iterate as long as legalMoves is not 0, after one iteration LSB that is set is set to 0 so next LSB that is set is processed.
    for (BitBoard legalMoves = m_GameStateManager->GetLegalMoves(); legalMoves; legalMoves &= legalMoves - 1) {
        Square square = GetSquare(legalMoves);
        glm::vec3 moveCoord = (glm::vec3){ -3.5f + FileOf(square), -3.5f + RankOf(square), 0.0f };
        if(rotate) moveCoord *= -1;
        Renderer::DrawRect(moveCoord, { 1.0f, 1.0f }, m_LegalMoveColour);
    }
   

    //draw check square
    BitBoard kingCheck = m_GameStateManager->GetKingCheck();
    if(kingCheck){
        Square square = GetSquare(kingCheck); 
        glm::vec3 checkCoord = (glm::vec3){ -3.5f + FileOf(square), -3.5f + RankOf(square), 0.0f };
        if(rotate) checkCoord *= -1;
        Renderer::DrawRect(checkCoord, { 1.0f, 1.0f }, m_KingCheckColour); 
    }
}
void UIManager::RenderPieces(bool rotate){
    // Draw pieces 
    Application& application = Application::Get();
    for (int y = 0; y < 8; y++) {
        for (int x = 0; x < 8; x++) {
            glm::vec3 pieceCoord = {-3.5f + x, -3.5f +y, 0.0f};
            if(rotate) pieceCoord *= -1;
            std::shared_ptr<SubTexture> piece = GetChessSprite(m_GameStateManager->GetBoard()[y*8 + x]); //get corresponding Sprite to Figure sitting on this field
            if (piece && (y*8 + x) != m_GameStateManager->GetSelectedPiece()) //if piece sprite available and piece not selected
                Renderer::DrawRect(pieceCoord, { 1.0f, 1.0f }, piece);
        }
    }

    // Draw selected piece following the mouse
    if (m_GameStateManager->GetSelectedPiece() != INVALID_SQUARE && !m_GameStateManager->GetPromotionMode()){//if piece selected and no promotion active
        glm::vec3 selectedPieceCoord = {application.m_BoardMousePosition.x, application.m_BoardMousePosition.y, 0.5f}; //position of selected piece is the mouse position
        if(rotate) selectedPieceCoord *= -1;
        Square selectedSquare = m_GameStateManager->GetSelectedPiece(); 
        Piece selectedPiece = m_GameStateManager->GetBoard()[selectedSquare];
        std::shared_ptr<SubTexture> selectedPieceSprite = GetChessSprite(selectedPiece); //get corresponding Sprite to Figure sitting on this field
        Renderer::DrawRect(selectedPieceCoord, { 1, 1 }, selectedPieceSprite);
    } 
}
void UIManager::RenderPromotionOptions(bool rotate){
    int x = FileOf(m_GameStateManager->GetPromotionSquare());
    int y = RankOf(m_GameStateManager->GetPromotionSquare());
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