#pragma once
#include "WindowManager.h"
#include "Graphics/SubTexture.h"
#include "GameStateManager.h"
#include <imgui.h>
#include "Enums.h"
#include "GameSettings.h"
#include "../Database/database.h"
#include "UI/EvaluationGraph.h"
//#include "Application.h"

class Application; // Forward declaration

class UIManager {
public:
    UIManager() = delete;
    UIManager(WindowManager *windowManager, GameStateManager *gameStateManager, Engine *engine);
    ~UIManager();
    
    struct Comment {
        std::string text;
        std::string source; 
    };

    struct MoveDisplayData {
        int move_db_id;
        std::string san;
        double eval_difference;
        std::vector<Comment> comments;
    };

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
    
    UIAction DrawPlayDatabase(); // Function for DB replay UI
    void RenderDatabasePanel(bool* p_open); // Panel for searching/loading DB games
    void InitializeDatabasePanel();

    // Method called by DatabasePanel when a game is loaded
    void NotifyGameLoadedFromDatabase(const FullGameData& game_data);
    // Method to end database replay
    void EndDatabaseReplay();
    

    void ResetNetworkState() {
        m_ServerStartedP2P = false;
        m_ServerStartedAnalysis = false;
        m_NetworkStatusMessage.clear();
        m_NetworkStatusIsError = false;
        m_NetworkConnected = false;
        m_ConnectedClients.clear();
        
        
    }

    void ResetPlayerSettings(){
        strncpy(m_PendingGameSettings.nettworkAddress, "127.0.0.1\0", sizeof(m_PendingGameSettings.nettworkAddress));
        strncpy(m_PendingGameSettings.networkPort, "12345\0", sizeof(m_PendingGameSettings.networkPort));
        strncpy(m_PendingGameSettings.m_LocalPlayerName, "\0", sizeof(m_PendingGameSettings.m_LocalPlayerName));
        strncpy(m_PendingGameSettings.m_LocalOpponentName, "\0", sizeof(m_PendingGameSettings.m_LocalOpponentName));

    }

    


    void SetNetworkStatus(bool connected, const std::string& message, bool isError = false) {
        m_NetworkConnected = connected;
        m_NetworkStatusMessage = message;
        m_NetworkStatusIsError = isError;
    }
    void SetConnectedClients(const std::vector<std::string>& clients){
        m_ConnectedClients = clients;
        m_NetworkConnected = !clients.empty(); // If there are clients, we are connected
    }

    void SetClockTimes(int whiteTime, int blackTime) {
        m_ClockWhiteTime = whiteTime;
        m_ClockBlackTime = blackTime;
    }

    // Public access to network settings
    std::string m_NetworkIP = "";
    int m_NetworkPort = 54321;

    GameSettings* GetPendingGameSettings() { return &m_PendingGameSettings; }
    
    void TogglePauseMenu() {
        m_ShowPauseMenu = !m_ShowPauseMenu;
    }

  

    struct DatabaseFilters {
        char globalSearch[128] = "";  // Single search field for all columns
        int sortColumn = 0;
        bool sortAscending = true;
    };

    void SetDatabaseGames(const std::vector<GameHeader>& games);
    const DatabaseFilters& GetDatabaseFilters() const { return m_DatabaseFilters; }
    int GetSelectedDatabaseGameId() const { return m_SelectedDatabaseGameId; }
    void ClearSelectedDatabaseGame() { m_SelectedDatabaseGameId = -1; }

    std::optional<CommentData> GetLastComment() {
        int currentHistoryIdx = m_GameStateManager->GetCurrentMoveIndex();
        int currentMove = currentHistoryIdx - 1;
        if (currentMove >= 0 && currentMove < m_DatabaseMoveList.size()) {
            if (m_DatabaseMoveList[currentMove].comments.size() > 0) {
                return m_DatabaseMoveList[currentMove].comments.back();
            }
        }
        return std::nullopt; // No comment available
    }
    void ShowEvaluationGraph() { m_ShowEvaluationGraph = true; }
    void RenderEvaluationGraphWindow();
    void InitializeEvaluationGraph();

    bool IsDemoMode() const {
        return m_DemoMode;
    }

private:
    

    std::unique_ptr<EvaluationGraph> m_EvaluationGraph;
    bool m_ShowEvaluationGraph = false;
    void JumpToDatabaseMove(int move_index);
    int m_CurrentDatabaseMoveIndex = -1;
    bool m_RequestMoveListScroll = false;

    std::shared_ptr<Texture> m_BackgroundTexture; // Background texture for UI
    WindowManager *m_WindowManager;
    GameStateManager *m_GameStateManager;
    Engine *m_Engine;
    ClockManager *m_ClockManager;
 
    std::shared_ptr<SubTexture> m_PieceTextures[12]; // For all chess pieces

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
    
    bool m_ServerStartedP2P = false;
    bool m_ServerStartedAnalysis = false;
    char m_NetworkPortBuffer[16] = "54321";
    char m_NetworkPortBufferAnalysis[16] = "12345";

    GameSettings m_PendingGameSettings;
   

    Engine::BestContinuation m_BestContinuation;
    std::string m_bestContinuationAlgebraicMoves;

    // Networking state variables for UI
    bool m_NetworkConnected = false;
    std::string m_NetworkStatusMessage = "";
    bool m_NetworkStatusIsError = false;
    std::vector<std::string> m_ConnectedClients;

    //Clock state variables for UI
    int m_ClockWhiteTime = 0; // Time in ms for white player
    int m_ClockBlackTime = 0; // Time in ms for black player
    
    // Separate server status that should never be overwritten
    //std::string m_ServerStatusMessage = "";
    //bool m_ServerStatusIsError = false;

    bool m_ShowPauseMenu = false; // Flag to show/hide the pause menu
    

    DatabaseFilters m_DatabaseFilters;
    std::vector<GameHeader> m_CachedGameHeaders;
    int m_SelectedDatabaseGameId = -1;

    // Current database game information
    std::optional<GameHeader> m_CurrentDatabaseGame;
    
    // Move list for database games
    std::vector<MoveData> m_DatabaseMoveList;
    

    UIAction DrawPauseMenu();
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
    
    void RenderChessPanel( bool rotate,  int panelMode = 0,bool reducedHeight = false, bool reducedWidth = false);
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
   
    //void RenderDatabasePanel(bool* show);
    

    void RenderEnginePanel(bool* show);

    UIAction RenderGameControlPanel(bool* show);
    void RenderNavigationRow(bool *showGraph = nullptr); // Renders the navigation row with buttons for undo, redo, etc.
    void RenderClockRow();
    void RenderRotationRow();
    void RenderGameInfo(); // Renders current database game information
    void RenderMoveList(); // Renders the move list for database games

    void RenderFENPanel(bool* show);

    char m_LocalPlayerName[32] = "";     // Used in local human vs human (for one player)
    char m_LocalOpponentName[32] = "";   // Used in local human vs human (for other player)
    char m_NetworkDisplayName[32] = "";  // Your name shown in network games
    char m_ConnectedPlayerName[32] = "";

    
    bool m_DemoMode = false; // Flag to enable demo mode for testing
    bool m_DemoHost = false; // Flag to enable demo host mode for testing

    
};