// Enums.h
#pragma once

// Application's logical states (Managed by Application)
enum class AppState
{
    Initializing,   // App is starting, loading resources etc.
    MainMenu,       // Showing the main menu
    GameSubMenu,  // Showing the "Play/Analyze/Quiz" menu
    InGame,         // Actively playing or viewing a game/analysis
    OptionsScreen,  // Showing options
    CreditsScreen,  // Showing credits
    GameOverScreen, // Showing the game over dialog (could be a sub-state of InGame too)
    Exiting,        // App is shutting down
    Analyzing
};

// Actions initiated by the UI (Reported by UIManager)
enum class UIAction
{
    None,             // No action requested this frame
    StartGame,        // From MainMenu, requests transition to GameSubMenu
    Options,          // From MainMenu, requests transition to OptionsScreen
    Credits,          // From MainMenu, requests transition to CreditsScreen
    ExitApp,          // From MainMenu or potentially other exit buttons

    // Actions from GameSubMenu
    SelectPlay,       // From GameSubMenu, requests transition to InGame (Player vs Player/Engine)
    SelectAnalyze,    // From GameSubMenu, requests transition to InGame (Analysis mode)
    SelectQuiz,       // From GameSubMenu, requests transition to a Quiz state (if you add one)
    BackToMainMenu,   // From GameSubMenu or other screens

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

    // Actions from other screens (Options, Credits etc.)
    BackFromOptions,
    BackFromCredits,
    ApplySettings, // Example from Options
    CloseGameOverDialog, // From GameOverScreen dialog

    UndoMove,
    RedoMove,
    NewGame
};