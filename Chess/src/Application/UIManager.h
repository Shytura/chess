#pragma once
#include "WindowManager.h"
#include "Graphics/SubTexture.h"
#include "GameStateManager.h"
#include <imgui.h>

class Application; // Forward declaration

class UIManager {
public:
    UIManager() = delete;
    UIManager(WindowManager *windowManager, GameStateManager *gameStateManager);
    ~UIManager();
    
    void Init();
    
    void RenderFrame(const GameStateManager& gameState, bool& rotate, bool& lockRotate);

    void MouseAction(int button, int action);
    

private:
    WindowManager *m_WindowManager;
    GameStateManager *m_GameStateManager;
    std::shared_ptr<SubTexture> m_PieceTextures[12]; // Für alle Schachfiguren

    glm::vec4 m_DarkSquareColour;
    glm::vec4 m_LightSquareColour;
    glm::vec4 m_LegalMoveColour;
    glm::vec4 m_BackgroundColour;
    glm::vec4 m_KingCheckColour;

    bool s_ShowSettingsWindow; // Boolean flag to show/hide the settings window
    bool s_ShowFENWindow;     // Boolean flag to show/hide the FEN window
    bool s_ShowEngineWindow; // Boolean flag to show/hide the engine window
    bool s_ShowGameControlWindow;
    bool s_ShowDatabaseWindow;

    bool m_rotate = false;
    bool m_lockRotate = true;
    
    std::shared_ptr<SubTexture> GetChessSprite(Piece p);

    void BeginFrame();
    void EndFrame();

    ImU32 ToImU32(const glm::vec4& colour);
    
    void RenderChessPanel( GameStateManager gameState, bool& rotate, bool& lockRotate);
    void RenderMainMenu();
    void RenderGameOverDialog(const GameStateManager& gameState);

    void RenderSettingsPanel(bool* show);
    void RenderGameControlPanel(bool* show);
    void RenderDatabasePanel(bool* show);
    PieceType GetPromotionTypeFromPosition(Square square);
};