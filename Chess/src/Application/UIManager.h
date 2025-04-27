#pragma once
#include "WindowManager.h"
#include "Graphics/SubTexture.h"
#include "GameStateManager.h"
#include <imgui.h>

class Application; // Forward declaration

class UIManager {
public:
    UIManager() = delete;
    UIManager(WindowManager *windowManager, GameStateManager *gameStateManager, Engine *engine);
    ~UIManager();
    
    void Init();
    
    void RenderFrame();

    void LeftMouseClick(bool down, Square boardSquare);

    bool IsBoardRotated() const { return m_rotate; }

    void OnSuccessfulMove();

    void EngineUpdate(const Engine::BestContinuation& c);
    
    

private:
    WindowManager *m_WindowManager;
    GameStateManager *m_GameStateManager;
    Engine *m_Engine;
    ClockManager *m_ClockManager;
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

    bool m_EngineAnalyzing = false;

    Engine::BestContinuation m_BestContinuation;
    std::string m_bestContinuationAlgebraicMoves;
    
    std::shared_ptr<SubTexture> GetChessSprite(Piece p);

    void BeginFrame();
    void EndFrame();

    ImU32 ToImU32(const glm::vec4& colour);
    
    void RenderChessPanel();
    void RenderBoard();
    void RenderPieces();
    void RenderPromotionOptions();
    void RenderLabels();


    void RenderMainMenu();
    void RenderGameOverDialog();

    void RenderSettingsPanel(bool* show);
   
    void RenderDatabasePanel(bool* show);
    

    void RenderEnginePanel(bool* show);

    void RenderGameControlPanel(bool* show);
    void RenderNavigationRow();
    void RenderClockRow();
    void RenderRotationRow();

    void RenderFENPanel(bool* show);


    
};