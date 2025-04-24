#include "GameStateManager.h"
#include <chrono>
#include <thread>
#include <Chess/Move.h>

#include <glm/glm.hpp>
#include <glm/gtc/type_ptr.hpp>
#include <unistd.h>
#include <libgen.h>
#include "Chess/ChessException.h"

#include "sys/time.h"
#include "ClockManager.h"
#include "Application.h"

GameStateManager::GameStateManager(Engine* engine) {
    // Initialisierung mit Default-Werten
    m_gameStarted = false;

    m_botColour = Black;
    m_botDepth = 10;
    m_playAgainstEngine = false;

    m_selectedPiece = INVALID_SQUARE;
    m_promotionMode = false;
    
    m_mate = false;
    m_staleMate = false;

    m_BoardFEN = Board::StartFen;
    m_BoardFEN.resize(100); // Resize the FEN string to accommodate up to 100 characters 
    m_BoardFENprev.push_back(m_BoardFEN);
    m_BoardFENidx = 0;

    m_Engine = engine;
    m_Board = Board();
    m_ClockManager = ClockManager();

    
}


void GameStateManager::Init() {
}

void GameStateManager::Update(float deltaTime) {
    // Überprüfen, ob das Spiel vorbei ist
    
    m_ClockManager.Update();
    if (!m_mate && !m_staleMate) {
        Colour playerTurn = m_Board.GetPlayerTurn();
        if (m_playAgainstEngine){//spieler spielt gegen engine
            if(m_botColour == playerTurn){ //engine am zug
                if(m_Engine != nullptr && !m_Engine->m_BestMove.empty()){ //zugberechnung abgeschlossen
                    BotMove();
                }
            }
        }

        
    }
}

bool GameStateManager::PerformMove(Square destination, PieceType promotion, Square start ) {
    //if (!m_gameStarted) return;
    
    if(m_promotionMode )destination = m_promotionSquare;


    if ((1ull << destination) & m_legalMoves){
        
        if(
            GetPieceType(m_Board[m_selectedPiece]) == Pawn && //moving piece is a pawn
            (1ull << destination) & 0xFF000000000000FF && //pawn moved to base line
            m_promotionMode == false 
        ){
            m_promotionMode = true; //promotion mode activated (piece can be selected)
            m_promotionSquare = destination; //storing current destination
        } else {
            
            if (start == INVALID_SQUARE) start = m_selectedPiece; // Use the selected piece as the default start square

            AlgebraicMove moveResult = m_Board.Move({ start, destination, promotion }); // move piece
            m_mate = (moveResult.Flags >> 7) & 1; //extracts bit that tells if move made a checkmate
            m_staleMate = (moveResult.Flags >> 8) & 1; //extracts bit that thells if move made a stalemate
            m_BoardFEN = m_Board.ToFEN(); //extract FEN from new Board

            if(m_BoardFENprev.size() != m_BoardFENidx) m_BoardFENprev.resize(m_BoardFENidx+1); //increase history array
            m_BoardFENprev.push_back(m_BoardFEN); //add current fen to history
            m_BoardFENidx++; //increase index in history array by one
            
            //if(!lockRotate) rotate = rotate ? false : true;
            
            m_gameStarted = true; //make game startet if it its not 

            if (m_Engine) {
                m_Engine->SetPosition(m_BoardFEN, m_botDepth);
            }


            m_ClockManager.Start(); //(start clock if not started; restrutre !!!)
            m_ClockManager.SwitchPlayer();

            return true;
        }
        
    }
    return false;

    
}

BitBoard GameStateManager::GetLegalMoves() const {
    return m_legalMoves;
}

Colour GameStateManager::GetCurrentPlayer() const {
    return m_BoardFENidx%2 == 0 ? White : Black;
}


void GameStateManager::BotMove() {
    // Kleine Verzögerung für besseres "Gefühl"
    
    
    //std::this_thread::sleep_for(std::chrono::milliseconds(300));

    
    auto now = std::chrono::steady_clock::now();
    auto lastSwitch = m_ClockManager.GetLastSwitch();
    auto elapsedMs = std::chrono::duration_cast<std::chrono::milliseconds>(now - lastSwitch).count();
    
    // Engine-Zug berechnen und ausführen

    if(elapsedMs > 500){
        std::string bestMove = m_Engine->m_BestMove;
        if(!bestMove.empty()){
            //std::this_thread::sleep_for(std::chrono::milliseconds(1000));
            std::cout << "Botmove called and bestmove not empty!!!!";
            m_BoardFEN = m_Engine->GetResultingFen(m_BoardFEN, bestMove); //bestmove on FEN
            m_Board.FromFEN(m_BoardFEN); //on board
    
            if(m_BoardFENprev.size() != m_BoardFENidx) m_BoardFENprev.resize(m_BoardFENidx+1); //increase history array
            m_BoardFENprev.push_back(m_BoardFEN); //add current fen to history
            m_BoardFENidx++; //increase index in history array by one
    
            m_Engine->m_BestMove = "";
        
    
        }
    }
    

    
}

void GameStateManager::SelectPiece(Square boardSquare){
    if((m_playAgainstEngine && m_botColour == GetCurrentPlayer())){
        m_selectedPiece = INVALID_SQUARE;
    }
    else {
        m_legalMoves = m_Board.GetPieceLegalMoves(boardSquare);//calculate legal moves for clicked piece
        m_selectedPiece = m_legalMoves == 0 ? INVALID_SQUARE : boardSquare; //in case of no possible legal move of seleceted piece unselect piece else apply selected piece to m_SelectedPiece
    }
}
void GameStateManager::CancelSelection(){
    m_legalMoves = 0;
    m_selectedPiece = INVALID_SQUARE;
    m_promotionMode = false;
    m_promotionSquare = INVALID_SQUARE;
    
}
Square GameStateManager::GetBoardSquareFromMousePosition(glm::vec2 point) const {
    Square selectedSquare = INVALID_SQUARE;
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

void GameStateManager::StepBackwards() {
    //m_Board.FromFEN("rnbqkbnr/ppp1p1pp/5p2/3p4/1P2P3/8/P1PP1PPP/RNBQKBNR w KQkq - 0 3\0");
    if(m_BoardFENidx> 0){
        std::string prevFEN = m_BoardFENprev[m_BoardFENidx-=1];
        m_BoardFEN = prevFEN;
        m_Board.FromFEN(m_BoardFEN);
        
        //*FENidx-=1;
    }
}

void GameStateManager::StepForwards() {
    if(m_BoardFENidx < m_BoardFENprev.size()-1){
        std::string nextFEN = m_BoardFENprev[m_BoardFENidx+=1];
        m_Board.FromFEN(nextFEN);
        m_BoardFEN = nextFEN;
    }
}

std::string GameStateManager::GetCurrentFEN() {
    return m_BoardFEN;
}

void GameStateManager::SetCurrentFEN(std::string fen) {
    Reset();
    m_BoardFEN = fen;
    m_BoardFENprev[0] = m_BoardFEN;
    m_Board.FromFEN(m_BoardFEN);
    Colour playerTurn = m_Board.GetPlayerTurn();
    if(playerTurn == Black) m_ClockManager.SwitchPlayer();

    //m_BoardFENprev.push_back(m_BoardFEN);
    //m_BoardFENidx++;
}

void GameStateManager::Reset(){
    m_Board.Reset();  // Reset FEN string
    m_BoardFEN = Board::StartFen;
    m_KingCheck = 0; //reset
    if (m_Engine){
        m_Engine->Stop();
        m_Engine->SetPosition(m_BoardFEN,0);
    }
        
        
    m_BoardFENprev.clear();
    m_BoardFENprev.push_back(m_BoardFEN);
    m_BoardFENidx = 0;
    m_gameStarted = false;
    m_playAgainstEngine = false;

    m_ClockManager.Reset();
    
}

std::pair<int, int> GameStateManager::GetRemainingTimes() const {
    int whiteTime = m_ClockManager.GetWhiteTimeRemaining();
    int blackTime = m_ClockManager.GetBlackTimeRemaining();
    return {whiteTime, blackTime};
}