#pragma once
#include "WindowManager.h"
#include "Graphics/SubTexture.h"
#include "GameStateManager.h"
#include <imgui.h>
#include "Enums.h"

class Application; // Forward declaration

class UIManager {
public:
    UIManager() = delete;
    UIManager(WindowManager *windowManager, GameStateManager *gameStateManager, Engine *engine);
    ~UIManager();
    
    void Init();
    
    void RenderFrame();

    UIAction Draw(AppState currentAppState);

    void LeftMouseClick(bool down, Square boardSquare);

    bool IsBoardRotated() const { return m_rotate; }
    
    void SetBoardRotation(bool rotate) { m_rotate = rotate; }

    void OnSuccessfulMove();

    void EngineUpdate(const Engine::BestContinuation& c);


    void ShowSettingsPanel(bool show) { s_ShowSettingsWindow = show; }
    void ShowFENPanel(bool show) { s_ShowFENWindow = show; }
    void ShowEnginePanel(bool show) { s_ShowEngineWindow = show; }
    void ShowGameControlPanel(bool show) { s_ShowGameControlWindow = show; }
    void ShowDatabasePanel(bool show) { s_ShowDatabaseWindow = show; }
    
    // Network status update methods
    void UpdateNetworkStatus(const std::string& message, bool isError) {
        m_NetworkStatusMessage = message;
        m_NetworkStatusIsError = isError;
    }
    
    // Separate method for server status that should never be overwritten
    void UpdateServerStatus(const std::string& message, bool isError) {
        m_ServerStatusMessage = message;
        m_ServerStatusIsError = isError;
    }
    
    void SetNetworkConnected(bool connected) {
        m_NetworkConnected = connected;
    }
    
    // Set NetworkManager reference (called after construction)
    void SetNetworkManager(class NetworkManager* networkManager) {
        m_NetworkManager = networkManager;
    }

    // Public access to network settings
    std::string m_NetworkIP = "";
    int m_NetworkPort = 54321;
    
private:
    WindowManager *m_WindowManager;
    GameStateManager *m_GameStateManager;
    Engine *m_Engine;
    ClockManager *m_ClockManager;
    class NetworkManager *m_NetworkManager = nullptr; // Reference to NetworkManager for getting client IP

    std::shared_ptr<SubTexture> m_PieceTextures[12]; // Für alle Schachfiguren

    glm::vec4 m_DarkSquareColour;
    glm::vec4 m_LightSquareColour;
    glm::vec4 m_LegalMoveColour;
    glm::vec4 m_BackgroundColour;
    glm::vec4 m_KingCheckColour;

    bool s_ShowSettingsWindow = false; // Boolean flag to show/hide the settings window
    bool s_ShowFENWindow = false;     // Boolean flag to show/hide the FEN window
    bool s_ShowEngineWindow = false; // Boolean flag to show/hide the engine window
    bool s_ShowGameControlWindow = false;
    bool s_ShowDatabaseWindow = false;

    bool m_rotate = false;
    bool m_lockRotate = true;

    ImFont* m_FontSmall;   // 14px
    ImFont* m_FontMedium;  // 18px
    ImFont* m_FontLarge;   // 24px
    ImFont* m_FontXLarge;  // 32px
    
   

    Engine::BestContinuation m_BestContinuation;
    std::string m_bestContinuationAlgebraicMoves;

    // Networking state variables for UI
    bool m_NetworkConnected = false;
    std::string m_NetworkStatusMessage = "";
    bool m_NetworkStatusIsError = false;
    
    // Separate server status that should never be overwritten
    std::string m_ServerStatusMessage = "";
    bool m_ServerStatusIsError = false;

    
    //main menu 
    UIAction DrawMainMenu();      // Draws the main menu screen, returns action

    //draw functions of the main menu
    
    UIAction DrawOptionsScreen(); // Draws the options screen, returns action
    UIAction DrawCreditsScreen(); // Draws the credits screen, returns action

    //DRAW FUNCTION OF THE PLAY MENU
    UIAction DrawPlay(); // Draws the game mode selection screen, returns action
    UIAction DrawPlayLocal();
    UIAction DrawPlayLocalHuman();
    UIAction DrawPlayLocalEngine(); // Draws the play against engine options
    UIAction DrawPlayNetwork();

    UIAction DrawPlayNetworkHostP2P();
    UIAction DrawPlayNetworkHostAnalysis();
    UIAction DrawPlayNetworkJoin();
    UIAction DrawPlayAnalysis();
    UIAction DrawPlayQuizzes();

    UIAction DrawPlayAgainstHumanLocalMenu();
    UIAction DrawPlayAgainstHumanNetworkMenu();
    UIAction DrawHostMenu(); // Draws the host game screen
    UIAction DrawJoinMenu(); // Draws the join game screen
   
    UIAction DrawQuizzesMenu(); // Draws the quizzes options
    UIAction DrawAnalyzeGamesMenu(); // Draws the analyze games options


    void RenderGameUI();          // Draws the chessboard, clocks, panels etc when InGame
    void DrawLoadingScreen();     // Draws a loading screen
    UIAction DrawGameOverDialog();    // Draws the game over popup/dialog

    
    std::shared_ptr<SubTexture> GetChessSprite(Piece p);

    void BeginFrame();
    void EndFrame();


     // Helper method for centering buttons/elements
    void SetCursorForCenteredElement(float element_width, const ImVec2& window_size);
    ImU32 ToImU32(const glm::vec4& colour);

    void RenderHomeMenu();
    
    void RenderChessPanel( bool rotate,  int panelMode = 0,bool reducedHeight = false);
    void RenderBoard(bool rotate = false);
    void RenderPieces(bool rotate = false);
    void RenderPromotionOptions(bool rotate = false);
    void RenderLabels(bool rotate = false);

    void RenderChessPanel2();
    void RenderBoard2();
    void RenderPieces2();
    void RenderPromotionOptions2();
    void RenderLabels2();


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