// Enums.h
#pragma once

// Application's logical states (Managed by Application)
enum class AppState
{
    Initializing,   // App is starting, loading resources etc.
    MainMenu,       // Showing the main menu
    PlayMenu,  // Showing the "Play/Analyze/Quiz" menu
    PlayLocal,
    OptionsScreen,  // Showing options
    CreditsScreen,  // Showing credits
    Exiting,        // App is shutting down
    PlayLocalHuman, // Showing options for playing against another human
    PlayAgainstHumanLocalScreen, // Showing options for local game
    PlayAgainstHumanNetworkScreen, // Showing options for network game
    HostScreen, // Showing options for hosting a game
    JoinScreen, // Showing options for joining a game
    PlayLocalEngine, // Showing options for playing against the engine
    QuizzesScreen,       // Showing options for quizzes
    AnalyzeGamesScreen,  // Showing options for analyzing games
    DatabaseScreen,
    PlayOptions,  // Showing options for playing (e.g., against engine, time controls)
    InGame,         // Actively playing or viewing a game/analysis
    InGameDouble,
    InGameDoubleNetwork,
    GameOverScreen, // Showing the game over dialog (could be a sub-state of InGame too)
    
    Analyzing,
    PlayNetwork,
    PlayNetworkHostP2P,
    PlayNetworkHostAnalysis,
    PlayNetworkJoin,
    DatabaseGame,
    InGameQuiz
};

// Actions initiated by the UI (Reported by UIManager)
enum class UIAction
{
    Back,
    None,             // No action requested this frame
    Play,        // From MainMenu, requests transition to GameModeMenu
    Options,          // From MainMenu, requests transition to OptionsScreen
    Credits,          // From MainMenu, requests transition to CreditsScreen
    ExitApp,          // From MainMenu or potentially other exit buttons

    // Actions from GameModeMenu
    PlayAgainstHuman,       // From GameModeMenu, requests transition to InGame (Player vs Player/Engine)
    PlayAgainstEngine,      // From GameModeMenu, requests transition to InGame (Player vs Engine)
    AnalyzeGames,    // From GameModeMenu, requests transition to InGame (Analysis mode)
    Quizzes,       // From GameModeMenu, requests transition to a Quiz state (if you add one)
    BackToMainMenu,   // From GameModeMenu or other screens
    DatabaseMenu,
    AnalyzeMenu, 

    // Actions within InGame (could be reported by UI like buttons)
    // NewGame, UndoMove, RedoMove, SaveGame, LoadGame etc.
    // These might also be handled via input directly sent to GameStateManager
    // Depending on whether they are triggered by dedicated UI buttons or gameplay input.
    // Let's add a few examples:
    BackFromGame,    // Example: A 'Quit' button in the game UI
    ShowSettings,    // Example: A button in game UI to toggle settings panel
    ShowFEN,
    ShowEngine,
    ShowGameControl,
    ShowDatabase,
    StartGame,
     
   

    // Actions from other screens (Options, Credits etc.)
    BackFromOptions,
    BackFromCredits,
    ApplySettings, // Example from Options
    CloseGameOverDialog, // From GameOverScreen dialog

    UndoMove,
    RedoMove,
    NewGame,

    LocalGame,
    NetworkGame,

    HostGame,
    JoinGame,

    // Networking actions
    StartServerP2P,
    StartServerAnalysis,
    StopServer,
    ConnectToServer,
    DisconnectFromServer,
    StartNetworkGame,

    PlayLocalHuman,
    PlayLocalEngine,

    PlayNetworkHostP2P,
    PlayNetworkHostAnalysis,
    PlayNetworkJoin,
    PlayLocal,
    PlayNetwork,
    Exit,
    Resume,
    GameOver,

    RefreshDatabase,
    LoadDatabaseGame,
    SaveComment
};