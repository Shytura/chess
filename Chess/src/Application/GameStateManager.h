#pragma once
#include "Chess/Board.h"
#include "Engine/Engine.h"
#include "Chess/Move.h"

class GameStateManager {
public:
    GameStateManager();
    
    void Init();
    void Update(float deltaTime);
    
    void PerformMove(Square start, Square destination, PieceType promotion);
    void BotMove();
    
    const Board& GetBoard() const { return m_Board; }
    Board& GetBoard() { return m_Board; }
    
    bool IsGameOver() const;
    bool IsMate() const { return m_mate; }
    bool IsStaleMate() const { return m_staleMate; }
    bool IsPlayingAgainstEngine() const { return m_playAgainstEngine; }
    void SetPlayAgainstEngine(bool play) { m_playAgainstEngine = play; }
    
    bool IsGameStarted() const { return m_gameStarted; }
    void SetGameStarted(bool started) { m_gameStarted = started; }

    bool IsInPromotionMode();
    void CompletePromotion();
    bool HasSelectedPiece();


    void SelectPiece(Square boardSquare);
    void CancelSelection();
    Square GetBoardSquareFromMousePosition(glm::vec2 point);
    Square GetSelectedPiece();

    bool IsMate();
    bool IsStaleMate();

    BitBoard GetLegalMoves();

    
private:
    Board m_Board;
    Engine *m_Engine;
    
    bool m_playAgainstEngine = false;
    bool m_mate = false;
    bool m_staleMate = false;
    bool m_gameStarted = false;
    Colour m_botColour = Colour::Black;

    BitBoard m_legalMoves = 0;
    Square m_selectedPiece = INVALID_SQUARE;

    std::string m_BoardFEN;
    std::vector<std::string> m_BoardFENprev;
    int m_BoardFENidx;

};