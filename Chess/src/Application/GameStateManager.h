#pragma once
#include "Chess/Board.h"
#include "Engine/Engine.h"
#include "Chess/Move.h"
#include <glm/glm.hpp>
#include <glm/gtc/type_ptr.hpp>
#include "ClockManager.h"
#include "Enums.h"
#include "Database/database.h"
class Application; // Forward declaration

class GameStateManager {
public:
    GameStateManager(Engine* engine);
    ~GameStateManager() = default;
    GameStateManager(const GameStateManager&) = delete;
    
    UIAction Update();

    void SetCurrentMoveIndex(int index);
    int GetCurrentMoveIndexForGraph() const { return m_CurrentMoveIndex; }
   
    void SetCurrentFENForDisplay(const std::string& fen);
    const Board& GetBoard() const { return m_Board; }
    bool IsGameOver() const { return m_mate || m_staleMate || m_timeOut; };
    bool IsMate() const { return m_mate; };
    bool IsStaleMate() const { return m_staleMate; }
    bool IsTimeOut() const { return m_timeOut; }
    void SetMate(bool mate) { m_mate = mate; }
    void SetStaleMate(bool staleMate) { m_staleMate = staleMate; }
    void SetTimeOut(bool timeOut) { m_timeOut = timeOut; }
    
    // Get which player ran out of time (only valid when IsTimeOut() is true)
    bool IsWhiteTimeOut() const { return m_whiteTimeOut; }
    
    bool GetPromotionMode() const { return m_promotionMode; }
    Square GetPromotionSquare() const { return m_promotionSquare; }

    void CancelSelection();

    Square GetBoardSquareFromMousePosition(glm::vec2 point, bool boardRotated) const;
    Square GetSelectedPiece() const { return m_selectedPiece; };


    BitBoard GetLegalMoves() const { return m_legalMoves; }
    BitBoard GetKingCheck() const { return m_KingCheck; }
    bool GetPlayAgainstEngine() const { return m_playAgainstEngine; }
    void SetPlayAgainstEngine(bool playAgainstEngine) { m_playAgainstEngine = playAgainstEngine; }

    void StepForwards();
    void StepBackwards();

    std::string GetCurrentFEN() const { return m_BoardFEN; }
    void SetCurrentFEN(std::string fen);

    void Reset();

    void PrepareQuiz(){
        m_BoardFENprev.pop_back();
    }

    std::pair<int, int> GetRemainingTimes() const;

    void LeftMouseDown(glm::vec2 mousePosition, bool boardRotated);
    bool LeftMouseUp(glm::vec2 mousePosition, bool boardRotated);

    void SetBotDepth(int depth) { m_botDepth = depth; }
    int GetBotDepth() const { return m_botDepth; }

    Colour GetBotColour() const { return m_botColour; }
    void SetBotColour(Colour colour) { m_botColour = colour; }

    bool IsGameStarted() const { return m_gameStarted; }
    void SetGameStarted(bool started) { m_gameStarted = started; }

    int GetMBoardFENidx() const { return m_BoardFENidx; }
    void SetMBoardFENidx(int idx) { m_BoardFENidx = idx; }
    void SetMBoardFENprev(std::vector<std::string> fenvector) { m_BoardFENprev = fenvector; }
    std::vector<std::string> GetMBoardFENprev() const { return m_BoardFENprev; }
    void SetMBoardFEN(std::string fen) { m_BoardFEN = fen; }
    std::string GetMBoardFEN() const { return m_BoardFEN; }

    bool GetEngineAnalyzing() const { return m_EngineAnalyzing; }
    void SetEngineAnalyzing(bool analyzing) { m_EngineAnalyzing = analyzing; }

    bool GetDatabaseGame() const{return m_DatabaseGame;}
    void SetDatabaseGame(bool databaseGame) {m_DatabaseGame = databaseGame;}
    void BeginDatabaseGame(const FullGameData& game_data){
        std::vector<MoveData> moves = game_data.moves;
        Reset();
        for (const MoveData& moveData : moves) {
            AddFENToHistory(moveData.fen_after_move);
        }
        SetFENHistoryIndex(0); // Reset history index to the start

        SetPlayAgainstEngine(false);
        SetGameStarted(true); // Enable game logic to run
        SetEnginePosition(); // Set the initial position from the FEN history
    }
    
    // Quiz mode flag
    bool IsQuizMode() const { return m_isQuizMode; }
    void SetQuizMode(bool isQuiz) { m_isQuizMode = isQuiz; }
    
    // Network game methods
    Move GetLastMove() const { return m_lastMove; }
    MoveData ApplyNetworkMove(Square start, Square destination, PieceType promotion = Queen);

    void SetPlayerColor(bool isWhite) { m_PlayerIsWhite = isWhite; }
    bool IsPlayerWhite() const { return m_PlayerIsWhite; }

    ClockManager* GetClockManager() { return &m_ClockManager; }

    void SetEnginePosition(int depth = 0);

    // Move list methods for UI display
    const std::vector<std::string>& GetMoveList() const { return m_moveList; }
    int GetCurrentMoveIndex() const { return m_BoardFENidx; }
    void ClearMoveList() { m_moveList.clear(); }

    void AddFENToHistory(const std::string& fen) {
        m_BoardFENprev.push_back(fen);
        m_BoardFENidx = static_cast<int>(m_BoardFENprev.size()) - 1;
    }
    void SetFENHistoryIndex(int idx) {
        if (idx >= 0 && idx < static_cast<int>(m_BoardFENprev.size())) {
            m_BoardFENidx = idx;
            m_BoardFEN = m_BoardFENprev[m_BoardFENidx];
            m_Board.FromFEN(m_BoardFEN);
            
            // Recalculate game state flags after position restoration
            m_mate = !m_Board.HasLegalMoves(m_Board.GetPlayerTurn()) && 
                     (m_Board.GetKingCheck(m_Board.GetPlayerTurn()) != 0);
            m_staleMate = !m_Board.HasLegalMoves(m_Board.GetPlayerTurn()) && 
                          (m_Board.GetKingCheck(m_Board.GetPlayerTurn()) == 0);
            m_KingCheck = m_Board.GetKingCheck(m_Board.GetPlayerTurn());
            
            // Clear any active selections and promotion mode
            CancelSelection();
        }
    }

    bool IsFenCorrect();
    

    Colour GetCurrentPlayer(){return m_Board.GetPlayerTurn();};
    // Quiz mode state management
    void BackupQuizState() {
        m_quizBackupFEN = m_BoardFEN;
        m_quizBackupMate = m_mate;
        m_quizBackupStaleMate = m_staleMate;
        m_quizBackupKingCheck = m_KingCheck;
    }
    
    void RestoreQuizState() {
        m_BoardFEN = m_quizBackupFEN;
        m_Board.FromFEN(m_BoardFEN);
        m_mate = m_quizBackupMate;
        m_staleMate = m_quizBackupStaleMate;
        m_KingCheck = m_quizBackupKingCheck;
        CancelSelection();
    }
private:
    void BotMove();

    bool PerformMove(Square destination = INVALID_SQUARE, PieceType promotion = Queen, Square start = INVALID_SQUARE);
    
    void SelectPiece(Square boardSquare);

    bool m_PlayerIsWhite = true; // Default: spieler ist White

    Engine *m_Engine;
    Board m_Board;
    ClockManager m_ClockManager;
    int m_CurrentMoveIndex = -1;
    
    bool m_gameStarted = false;

    bool m_playAgainstEngine = false;
    bool m_EngineAnalyzing = false;
    bool m_DatabaseGame = false;
    bool m_isQuizMode = false;
    Colour m_botColour = Colour::Black;
    int m_botDepth = 0;
    
    Square m_selectedPiece = INVALID_SQUARE;
    bool m_promotionMode = false;
    Square m_promotionSquare = INVALID_SQUARE;
    
    std::string m_BoardFEN;
    std::vector<std::string> m_BoardFENprev;
    int m_BoardFENidx = 0;
    
    bool m_mate = false;
    bool m_staleMate = false;
    bool m_timeOut = false;
    bool m_whiteTimeOut = false; // true if white ran out of time, false if black ran out of time
   
    BitBoard m_legalMoves = 0;
    BitBoard m_KingCheck = 0;

    Move m_lastMove;
    std::string m_currentFENForDisplay;         // <<< NEUE MEMBER-VARIABLE
    bool m_hasSpecificFENForDisplay = false;    // <<< NEUER FLAG
    
    // Move list for UI display (algebraic notation)
    std::vector<std::string> m_moveList;
    
    // Quiz mode backup for undo functionality
    std::string m_quizBackupFEN;
    bool m_quizBackupMate = false;
    bool m_quizBackupStaleMate = false;
    BitBoard m_quizBackupKingCheck = 0;
    
    

};