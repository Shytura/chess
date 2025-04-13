#pragma once
#include "Chess/Board.h"
#include "Engine/Engine.h"
#include "Chess/Move.h"
#include <glm/glm.hpp>
#include <glm/gtc/type_ptr.hpp>

class GameStateManager {
public:
    GameStateManager();
    
    
    void Init();
    void Update(float deltaTime);
    
    void PerformMove(Square destination = INVALID_SQUARE, PieceType promotion = Queen, Square start = INVALID_SQUARE);
    void BotMove();
    
    const Board& GetBoard() const { return m_Board; }
    

    
    bool IsGameOver() const;
    bool IsMate() const;
    bool IsStaleMate() const;
    bool IsPlayingAgainstEngine() const { return m_playAgainstEngine; }
    void SetPlayAgainstEngine(bool play) { m_playAgainstEngine = play; }
    
    bool IsGameStarted() const { return m_gameStarted; }
    void SetGameStarted(bool started) { m_gameStarted = started; }

    bool IsInPromotionMode() const;
    void CompletePromotion();
    bool HasSelectedPiece() const;


    void SelectPiece(Square boardSquare);
    void CancelSelection();
    Square GetBoardSquareFromMousePosition(glm::vec2 point) const;
    Square GetSelectedPiece() const;



    BitBoard GetLegalMoves() const;
    BitBoard GetKingCheck() const;

    bool m_promotionMode = false;
    Square m_promotionSquare = INVALID_SQUARE;

    Board m_Board;

    std::string m_BoardFEN;
    std::vector<std::string> m_BoardFENprev;
    int m_BoardFENidx;
private:
    
    Engine *m_Engine;
    
    

    bool m_playAgainstEngine = false;
    bool m_mate = false;
    bool m_staleMate = false;
    bool m_gameStarted = false;
    Colour m_botColour = Colour::Black;

    BitBoard m_legalMoves = 0;
    BitBoard m_KingCheck = 0;
    Square m_selectedPiece = INVALID_SQUARE;

    

};