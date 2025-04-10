#pragma once
#include "WindowManager.h"
#include "Graphics/SubTexture.h"

class UIManager {
public:
    UIManager(WindowManager *windowManager);
    ~UIManager();
    
    void Init();
    
    void RenderFrame(const GameStateManager& gameState, bool& rotate, bool& lockRotate);

private:
    WindowManager *m_WindowManager;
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
    

    void BeginFrame();
    void EndFrame();
    
    void RenderChessPanel(const GameStateManager& gameState, bool& rotate, bool& lockRotate);
    void RenderMainMenu(const GameStateManager& gameState);
    void RenderGameOverDialog(const GameStateManager& gameState);
};