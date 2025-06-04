#include "../Application.h" // Stellen Sie sicher, dass Application m_ChessViewport2 etc. hat
#include "Graphics/Renderer.h"
#include <imgui.h>
#include <glm/gtc/matrix_transform.hpp>

// Annahme: In Application.h / .cpp haben Sie etwas Ähnliches hinzugefügt:
// std::shared_ptr<Framebuffer> m_ChessViewport2;
// glm::vec2 m_ChessViewportSize2 = {0.0f, 0.0f};
// Und m_ChessViewport2 wird im Konstruktor von Application initialisiert.

void AdjustViewPortSize2() {
    Application& application = Application::Get();
    // Verwenden Sie den Framebuffer und die Größe des zweiten Viewports
    FramebufferSpecification spec = application.m_ChessViewport2->GetSpecification();
    if ((float)spec.Width != application.m_ChessViewportSize2.x || (float)spec.Height != application.m_ChessViewportSize2.y) {
        application.m_ChessViewport2->Resize((uint32_t)application.m_ChessViewportSize2.x, (uint32_t)application.m_ChessViewportSize2.y);

        constexpr float temp = 4.2f;
        float aspectRatio = application.m_ChessViewportSize2.x / application.m_ChessViewportSize2.y;

        if (aspectRatio <= 1.0f) Renderer::UpdateProjectionMatrix(glm::ortho(-temp, temp, -temp / aspectRatio, temp / aspectRatio));
        else Renderer::UpdateProjectionMatrix(glm::ortho(-temp * aspectRatio, temp * aspectRatio, -temp, temp));

    }
}

void UIManager::RenderChessPanel2() {
    ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2{ 0.0f, 0.0f });
    ImGui::PushStyleVar(ImGuiStyleVar_WindowMinSize, { 400.f, 400.f });

    Application& application = Application::Get();

    ImGui::Begin("Chessboard2_Rotated_View"); // Eindeutiger Name für das zweite Fenster

    // Render chessboard to framebuffer2
    application.m_ChessViewport2->Bind(); // Binden des zweiten Framebuffers
    //Renderer::ClearScreen(m_BackgroundColour);

    AdjustViewPortSize2();

    RenderBoard2();  // Rotiertes Brett zeichnen
    RenderLabels2(); // Rotierte Labels zeichnen
    RenderPieces2(); // Rotierte Figuren zeichnen

    if (m_GameStateManager->GetPromotionMode()) RenderPromotionOptions2(); // Rotierte Promotionsoptionen

    // Keine Mausinteraktion oder Fokusprüfung für dieses Nur-Anzeige-Board nötig
    // if (ImGui::IsWindowFocused(ImGuiFocusedFlags_None)){}

    Renderer::Flush();

    application.m_ChessViewport2->Unbind(); // Unbinden des zweiten Framebuffers

    auto [offsetX, offsetY] = ImGui::GetCursorPos();
    ImVec2 viewportSize = ImGui::GetContentRegionAvail();
    application.m_ChessViewportSize2 = { viewportSize.x, viewportSize.y }; // Größe des zweiten Viewports aktualisieren

    ImGui::ImageButton(
        (void*)(intptr_t)application.m_ChessViewport2->GetColourAttachment(), // Farb-Attachment des zweiten Framebuffers
        viewportSize,
        { 0, 1 }, // UV-Koordinaten für OpenGL-Texturen (Y ist invertiert)
        { 1, 0 },
        0,
        ImVec4(0.0f, 0.0f, 0.0f, 1.0f),
        ImVec4(1.0f, 1.0f, 1.0f, 1.0f)
    );

    // Mauspositionsberechnung für das zweite Board ist nicht erforderlich, da es nur zur Ansicht dient.
    // auto [mouseX, mouseY] = ImGui::GetMousePos();
    // auto [windowX, windowY] = ImGui::GetWindowPos();
    // glm::vec2 mousePosition = { mouseX, mouseY };
    // glm::vec2 viewportPosition = { windowX + offsetX, windowY + offsetY };
    // glm::vec2 relativeMousePos = mousePosition - viewportPosition;
    // application.m_BoardMousePosition2 = application.m_CoordinateTransform2 * glm::vec4{ relativeMousePos.x, relativeMousePos.y, 1.0f, 1.0f };

    ImGui::End();
    ImGui::PopStyleVar(2);
}

void UIManager::RenderLabels2() {
    float scale = 0.2f;
    //Rows
    float x = -4.0f + scale/2;
    float y = -3.0f - scale/2;
    for (int i = 0; i < 8; i++) {
        
        Renderer::DrawChar('1' + i, {x, y, 0.0f}, i%2==0 ? m_DarkSquareColour : m_LightSquareColour, scale);
        y += 1;
    }
    //Columns
    x = -3.0f - scale/2;
    y = -4.0f + scale/2;
    for (int i = 0; i < 8; i++) {
        Renderer::DrawChar('a' + i, {x, y, 0.0f},i%2==0 ? m_DarkSquareColour : m_LightSquareColour, scale);
        x += 1;
    }
}

void UIManager::RenderBoard2() {
    // Draw chess board
    for (int y = 0; y < 8; y++) {
        for (int x = 0; x < 8; x++) {
            const glm::vec4 colour = (x+y) % 2 == 0 ? m_LightSquareColour : m_DarkSquareColour; //every other rect to draw gets the dark/light color respectivly
            Renderer::DrawRect({ -3.5f + x, 3.5f - y, 0.0f }, { 1.0f, 1.0f }, colour); //Draws rects row by row, top to bottom, left to right with position of the rect being in the center of it
        }
    }

    // Draw legal moves (loop through m_LegalMoves bitboard) iterate as long as legalMoves is not 0, after one iteration LSB that is set is set to 0 so next LSB that is set is processed.
    /* //not relevant for analysis mode
    for (BitBoard legalMoves = m_GameStateManager->GetLegalMoves(); legalMoves; legalMoves &= legalMoves - 1) {
        Square square = GetSquare(legalMoves);
        glm::vec3 moveCoord = (glm::vec3){ -3.5f + FileOf(square), -3.5f + RankOf(square), 0.0f };
        Renderer::DrawRect(moveCoord, { 1.0f, 1.0f }, m_LegalMoveColour);
    }*/

    //draw check square
    BitBoard kingCheck = m_GameStateManager->GetKingCheck();
    if(kingCheck){
        Square square = GetSquare(kingCheck); 
        glm::vec3 checkCoord = (glm::vec3){ -3.5f + FileOf(square), -3.5f + RankOf(square), 0.0f };
        Renderer::DrawRect(checkCoord, { 1.0f, 1.0f }, m_KingCheckColour); 
    }
}

void UIManager::RenderPieces2() {
    // Draw pieces 
    Application& application = Application::Get();
    for (int y = 0; y < 8; y++) {
        for (int x = 0; x < 8; x++) {
            glm::vec3 pieceCoord = {-3.5f + x, -3.5f +y, 0.0f};
            //if(m_rotate) pieceCoord *= -1;
            std::shared_ptr<SubTexture> piece = GetChessSprite(m_GameStateManager->GetBoard()[y*8 + x]); //get corresponding Sprite to Figure sitting on this field
            if (piece && (y*8 + x) != m_GameStateManager->GetSelectedPiece()) //if piece sprite available and piece not selected
                Renderer::DrawRect(pieceCoord, { 1.0f, 1.0f }, piece);
        }
    }

    // Draw selected piece following the mouse
    /* //not relevant for analysis mode
    if (m_GameStateManager->GetSelectedPiece() != INVALID_SQUARE && !m_GameStateManager->GetPromotionMode()){//if piece selected and no promotion active
        glm::vec3 selectedPieceCoord = {application.m_BoardMousePosition.x, application.m_BoardMousePosition.y, 0.5f}; //position of selected piece is the mouse position
        Square selectedSquare = m_GameStateManager->GetSelectedPiece(); 
        Piece selectedPiece = m_GameStateManager->GetBoard()[selectedSquare];
        std::shared_ptr<SubTexture> selectedPieceSprite = GetChessSprite(selectedPiece); //get corresponding Sprite to Figure sitting on this field
        if(m_rotate) Renderer::DrawRect(-selectedPieceCoord, { 1, 1 }, selectedPieceSprite);
        else{
            Renderer::DrawRect(selectedPieceCoord, { 1, 1 }, selectedPieceSprite);
        }
    }*/  
}

void UIManager::RenderPromotionOptions2() {
    /*int promotion_file = FileOf(m_GameStateManager->GetPromotionSquare()); // 0-7
    int promotion_rank = RankOf(m_GameStateManager->GetPromotionSquare()); // 0 (Schwarz) oder 7 (Weiß)

    std::shared_ptr<SubTexture> promotionOptionsBlack[4] = { GetChessSprite(BlackQueen), GetChessSprite(BlackKnight), GetChessSprite(BlackRook), GetChessSprite(BlackBishop) };
    std::shared_ptr<SubTexture> promotionOptionsWhite[4] = { GetChessSprite(WhiteQueen), GetChessSprite(WhiteKnight), GetChessSprite(WhiteRook), GetChessSprite(WhiteBishop) };

    for (int option_idx = 0; option_idx < 4; option_idx++) {
        // Berechne die Koordinate, als ob das Brett NICHT rotiert wäre.
        // Die Optionen werden typischerweise in einer Spalte auf der Promotionsdatei angezeigt.
        // Y-Koordinate hängt davon ab, ob Weiß oder Schwarz promotet und wie die Optionen angeordnet sind.
        
        glm::vec3 original_option_coord;
        std::shared_ptr<SubTexture> texture_to_draw;

        if (promotion_rank == 7) { // Weiß promotet (auf der 8. Reihe aus Sicht von Weiß)
            // Optionen werden von der 8. Reihe (y=3.5) nach unten gezeichnet (y=3.5, 2.5, 1.5, 0.5)
            original_option_coord = { -3.5f + promotion_file, 3.5f - option_idx, 0.2f }; // z leicht erhöht
            texture_to_draw = promotionOptionsWhite[option_idx];
        } else { // Schwarz promotet (promotion_rank == 0, auf der 1. Reihe aus Sicht von Weiß)
            // Optionen werden von der 1. Reihe (y=-3.5) nach oben gezeichnet (y=-3.5, -2.5, -1.5, -0.5)
            original_option_coord = { -3.5f + promotion_file, -3.5f + option_idx, 0.2f }; // z leicht erhöht
            texture_to_draw = promotionOptionsBlack[option_idx];
        }

        // Jetzt die berechnete "originale" Koordinate für die Rotation negieren.
        glm::vec3 rotated_option_coord = -original_option_coord;
        rotated_option_coord.z = 0.2f; // Z beibehalten oder neu setzen

        // Hintergrund für die Option
        Renderer::DrawRect(rotated_option_coord, { 1.0f, 1.0f }, { 1.0f, 1.0f, 1.0f, 0.7f }); // Leicht transparenter weißer Hintergrund
        // Figur der Option
        Renderer::DrawRect(rotated_option_coord, { 1.0f, 1.0f }, texture_to_draw);
    }*/
}