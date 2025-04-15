#include "../Application.h"

#include "Graphics/Renderer.h"

#include <imgui.h>

#include <glm/gtc/matrix_transform.hpp>


void UIManager::RenderChessPanel() {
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
    for (BitBoard legalMoves = m_GameStateManager->GetLegalMoves(); legalMoves; legalMoves &= legalMoves - 1) {//iterate as long as legalMoves is not 0, after one iteration lsb that is set is set to 0 so next lsb that is set is processed.
        Square square = GetSquare(legalMoves); //get Number of Field of legal move
        //int rank = RankOf(square);//get row (0-7)
        //int file = FileOf(square);//get column (0-7)
        //Renderer::DrawRect({ -3.5f + file, -3.5f + rank, 0.0f }, { 1.0f, 1.0f }, m_LegalMoveColour);//Draw rect at position of leagl move
    

        int y = RankOf(square);
        int x = FileOf(square);
        
        glm::vec3 moveCoord = (glm::vec3){ -3.5f + x, -3.5f + y, 0.0f };
        if(m_rotate) moveCoord *= -1;
        
        Renderer::DrawRect(moveCoord, { 1.0f, 1.0f }, m_LegalMoveColour);//
    }

    //draw check square
    for(int i = 0; i == 0; i++) //soll nur einmal ausführen
    {
        
        BitBoard kingCheck = m_GameStateManager->GetKingCheck();
        if(kingCheck != 0){

            Square square = GetSquare(kingCheck); 
            int y = RankOf(square);
            int x = FileOf(square);
            glm::vec3 moveCoord = (glm::vec3){ -3.5f + x, -3.5f + y, 0.0f };
            if(m_rotate) moveCoord *= -1;
            Renderer::DrawRect(moveCoord, { 1.0f, 1.0f }, m_KingCheckColour); 
        }
    }

    // Draw pieces 
    for (int y = 0; y < 8; y++) {
        for (int x = 0; x < 8; x++) {
            
            glm::vec3 pieceCoord = {-3.5f + x, -3.5f +y, 0.0f};
            if(m_rotate) pieceCoord *= -1;
            
            std::shared_ptr<SubTexture> piece = GetChessSprite(m_GameStateManager->GetBoard()[y*8 + x]); //get corresponding Sprite to Figure sitting on this field
            if (piece && (y*8 + x) != m_GameStateManager->GetSelectedPiece()) //if any piece is present on this field(sprite found) AND piece is currently not selected (so Piece is not visible on field while dragging it thus cloning sprite)
                Renderer::DrawRect(pieceCoord, { 1.0f, 1.0f }, piece);//render sprite at location
        }
    }

    // Draw selected piece following the mouse
    if (m_GameStateManager->GetSelectedPiece() != INVALID_SQUARE && !m_GameStateManager->m_promotionMode) //if piece selected
        
        //ATTENTION: Problematic Use of m_SelectedPiece. Not Clear what its used for. Is set to INVALID_SQARE once mousebutton relases.
        //BUT: Legal Moves still show. Not clear if piece should stay "selected" after single click. if yes this function has to change.
        //IF NOT: Right Mouse button release should also clear LegalMoves 
        
        //At the moment piece is only "selected" while dragged: Piece sprite is drawn at mouse position, slightly elevated at z-axis
        Renderer::DrawRect({ application.m_BoardMousePosition.x, application.m_BoardMousePosition.y, 0.5f }, { 1, 1 }, GetChessSprite(m_GameStateManager->GetBoard()[m_GameStateManager->GetSelectedPiece()]));
    
    if(m_GameStateManager->m_promotionMode){//if promotion is active
        int x = FileOf(m_GameStateManager->m_promotionSquare);
        int y = RankOf(m_GameStateManager->m_promotionSquare);
        std::shared_ptr<SubTexture> promotionOptionsBlack[4] = {GetChessSprite(BlackQueen), GetChessSprite(BlackKnight), GetChessSprite(BlackRook), GetChessSprite(BlackBishop)};
        std::shared_ptr<SubTexture> promotionOptionsWhite[4] = {GetChessSprite(WhiteQueen), GetChessSprite(WhiteKnight), GetChessSprite(WhiteRook), GetChessSprite(WhiteBishop)};

        for(int option=0; option<4; option++){
            glm::vec3 optionCoord = { -3.5f + x, -3.5f + option, 0.0f };
            std::shared_ptr<SubTexture> t  =  promotionOptionsBlack[option];
            
            if(y != 0){
                optionCoord.y *= -1;
                t =  promotionOptionsWhite[option];
            }
            
            if(m_rotate){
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
        if(m_rotate){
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
        
        if(m_rotate){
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
































/**
 * @brief Converts a glm::vec4 color to ImU32 format 
 * 
*/
/*ImU32 Application::ToImU32(const glm::vec4& colour) {
    
    return IM_COL32( static_cast<int>(colour.r * 255), static_cast<int>(colour.g * 255), static_cast<int>(colour.b * 255), static_cast<int>(colour.a * 255));
}*/
/**
 * @brief Renders the chessboard and its components to the screen.
 * 
 * This function performs the following tasks:
 * - Clears the screen with a specified background color.
 * - Resizes the framebuffer according to the viewport size.
 * - Updates the projection matrix based on the aspect ratio of the viewport.
 * - Transforms ImGui mouse coordinates to OpenGL coordinates.
 * - Binds the framebuffer for rendering.
 * - Draws the chessboard squares.
 * - Highlights legal moves on the chessboard.
 * - Draws the chess pieces on the board.
 * - Draws the selected piece following the mouse cursor.
 * - Flushes the renderer to ensure all drawing commands are executed.
 * - Unbinds the framebuffer to allow ImGui rendering to the window.
 */
/*void Application::RenderBoard() {
    Renderer::ClearScreen({ 0.0f, 0.0f, 0.0f, 1.0f }); //Clears Screen with black color with full opacity
    
    
    //on window creation/resize update memberViewportSpecs according to real windowsize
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
    for (BitBoard legalMoves = m_LegalMoves; legalMoves; legalMoves &= legalMoves - 1) {//iterate as long as legalMoves is not 0, after one iteration lsb that is set is set to 0 so next lsb that is set is processed.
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


}*/

//UI Stuff. Will get documented later on.
/*void Application::RenderChessPanel() {
    
    
    ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2{ 0.0f, 0.0f }); //padding between window border and content set to 0
    ImGui::PushStyleVar(ImGuiStyleVar_WindowMinSize, { 400.f, 400.f });  //Floating window minimum size is 400 x 400 TODO:Fix Not Working

    ImGui::Begin("Chessboard"); //Push window to stack with name Chessboard
    
    

    RenderBoard();
    
    if(m_mate) Mate();
    if(m_staleMate) Stalemate();

    // Get the position of the viewport relative to the panel position
    // (The tab bar pushes it down)
    auto [offsetX, offsetY] = ImGui::GetCursorPos();

    ImVec2 viewportSize = ImGui::GetContentRegionAvail();
    m_ChessViewportSize = { viewportSize.x, viewportSize.y };

    ImTextureID texture = (void*)(intptr_t)m_ChessViewport->GetColourAttachment();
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

    m_BoardMousePosition = m_CoordinateTransform * glm::vec4{ relativeMousePos.x, relativeMousePos.y, 1.0f, 1.0f };
    
    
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
}*/
