#include "GameStateManager.h"
#include <chrono>
#include <thread>
#include <Chess/Move.h>

#include <glm/glm.hpp>
#include <glm/gtc/type_ptr.hpp>
#include <unistd.h>
#include <libgen.h>
#include "Chess/ChessException.h"

GameStateManager::GameStateManager() : m_Board() {
    // Initialisierung mit Default-Werten
}

void GameStateManager::Init() {
    // Schachbrett in Ausgangszustand versetzen
    m_Board = Board();
    m_mate = false;
    m_staleMate = false;
    m_gameStarted = false;

    m_BoardFEN = Board::StartFen; // Initialize the board FEN string with the starting position
    m_BoardFEN.resize(100); // Resize the FEN string to accommodate up to 100 characters 
    m_BoardFENprev.push_back(m_BoardFEN);
    m_BoardFENidx = 0;
}

void GameStateManager::Update(float deltaTime) {
    // Überprüfen, ob das Spiel vorbei ist
    if (m_gameStarted && !m_mate && !m_staleMate) {
        //m_mate = m_Board.IsMate();
        //m_staleMate = m_Board.IsStaleMate();
        
        // Bot-Zug ausführen, wenn der Spieler gegen den Computer spielt
        // und der Computer am Zug ist
        Colour playerTurn = m_Board.GetPlayerTurn();
        if (m_playAgainstEngine && m_botColour == m_Board.GetPlayerTurn()){
            BotMove();
        }

        
    }
}

void GameStateManager::PerformMove(Square destination, PieceType promotion, Square start ) {
    //if (!m_gameStarted) return;
    
    if(m_promotionMode )destination = m_promotionSquare;


    if ((1ull << destination) & m_legalMoves){
        
        if(GetPieceType(m_Board[m_selectedPiece]) == Pawn && (1ull << destination) & 0xFF000000000000FF && m_promotionMode == false) {
            m_promotionMode = true;
            m_promotionSquare = destination;
        } else {
            if (start == INVALID_SQUARE) start = m_selectedPiece; // Use the selected piece as the default start square
            AlgebraicMove moveResult = m_Board.Move({ start, destination, promotion }); // move piece
            m_mate = (moveResult.Flags >> 7) & 1; //extracts bit that tells if move made a checkmate
            m_staleMate = (moveResult.Flags >> 8) & 1;
        }
    }

    
}

BitBoard GameStateManager::GetLegalMoves() const {
    return m_legalMoves;
}

void GameStateManager::BotMove() {
    // Kleine Verzögerung für besseres "Gefühl"
    std::this_thread::sleep_for(std::chrono::milliseconds(300));
    
    // Engine-Zug berechnen und ausführen
    /*if(m_RunningEngine->m_BestMove != ""){
        std::this_thread::sleep_for(std::chrono::milliseconds(1000));
        
        m_BoardFEN = m_RunningEngine->GetResultingFen(m_BoardFEN, m_RunningEngine->m_BestMove); //bestmove on FEN
        m_Board.FromFEN(m_BoardFEN); //on board
        m_RunningEngine->m_BestMove = "";
    }*/

    
}

bool GameStateManager::IsInPromotionMode()const {return m_promotionMode;}
void GameStateManager::CompletePromotion(){}
bool GameStateManager::HasSelectedPiece() const{
    return m_selectedPiece != INVALID_SQUARE;
}
void GameStateManager::SelectPiece(Square boardSquare){
    m_legalMoves = m_Board.GetPieceLegalMoves(boardSquare);//calculate legal moves for clicked piece
    m_selectedPiece = m_legalMoves == 0 ? INVALID_SQUARE : boardSquare; //in case of no possible legal move of seleceted piece unselect piece else apply selected piece to m_SelectedPiece
}
void GameStateManager::CancelSelection(){
    m_legalMoves = 0;
    m_selectedPiece = INVALID_SQUARE;
    m_promotionMode = false;
    m_promotionSquare = INVALID_SQUARE;
    
}
Square GameStateManager::GetBoardSquareFromMousePosition(glm::vec2 point) const {
    Square selectedSquare = -1;
    if (point.x > -4 && point.x < 4 && point.y > -4 && point.y < 4) {
        Square file = (Square)(point.x + 4.0f); 
        Square rank = (Square)(point.y + 4.0f); 
        selectedSquare = ToSquare('a' + file, '1' + rank);
    }
    return selectedSquare;
}
Square GameStateManager::GetSelectedPiece() const {
    return m_selectedPiece;
}
bool GameStateManager::IsMate() const{
    return m_mate;
}
bool GameStateManager::IsStaleMate() const{
    return m_staleMate;
}


bool GameStateManager::IsGameOver() const {
    return m_mate || m_staleMate;
}

BitBoard GameStateManager::GetKingCheck() const {
    return m_KingCheck;
}