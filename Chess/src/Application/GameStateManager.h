#pragma once
#include "Chess/Board.h"
#include "Engine/Engine.h"
#include "Chess/Move.h"
#include <glm/glm.hpp>
#include <glm/gtc/type_ptr.hpp>
#include "ClockManager.h"
class Application; // Forward declaration

class GameStateManager {
public:
    GameStateManager(Engine* engine);
    ~GameStateManager() = default;
    GameStateManager(const GameStateManager&) = delete;
    
    
    void Init();
    void Update(float deltaTime);
    
    bool PerformMove(Square destination = INVALID_SQUARE, PieceType promotion = Queen, Square start = INVALID_SQUARE);
    void BotMove();
    
    const Board& GetBoard() const { return m_Board; }
    

    
    bool IsGameOver() const;
    bool IsMate() const;
    bool IsStaleMate() const;
    bool IsPlayingAgainstEngine() const { return m_playAgainstEngine; }
    void SetPlayAgainstEngine(bool play) { m_playAgainstEngine = play; }
    
    bool IsGameStarted() const { return m_gameStarted; }
    void SetGameStarted(bool started) { m_gameStarted = started; }

    


    void SelectPiece(Square boardSquare);
    void CancelSelection();
    Square GetBoardSquareFromMousePosition(glm::vec2 point, bool boardRotated) const;
    Square GetSelectedPiece() const;


    Colour GetCurrentPlayer() const;


    BitBoard GetLegalMoves() const;
    BitBoard GetKingCheck() const;

    void StepForwards();
    void StepBackwards();

    std::string GetCurrentFEN();
    void SetCurrentFEN(std::string fen);

    void Reset();

    std::pair<int, int> GetRemainingTimes() const;

    bool m_promotionMode = false;
    Square m_promotionSquare = INVALID_SQUARE;

    Board m_Board;

    std::string m_BoardFEN;
    std::vector<std::string> m_BoardFENprev;
    int m_BoardFENidx;
    bool m_gameStarted = false;
    BitBoard m_KingCheck = 0;

    bool m_playAgainstEngine = false;


    Colour m_botColour = Colour::Black;
    int m_botDepth = 1;

    /**
     * @return If move was performed with click or release
     */
    void LeftMouseDown(glm::vec2 mousePosition, bool boardRotated);
    bool LeftMouseUp(glm::vec2 mousePosition, bool boardRotated);
private:
    
    Engine *m_Engine;
    
    
    
    ClockManager m_ClockManager;
    
    bool m_mate = false;
    bool m_staleMate = false;
   
    

    BitBoard m_legalMoves = 0;
    
    Square m_selectedPiece = INVALID_SQUARE;

    

};