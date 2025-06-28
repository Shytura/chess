#include "GameStateManager.h"
#include <chrono>
#include <thread>
#include <Chess/Move.h>

#include <glm/glm.hpp>
#include <glm/gtc/type_ptr.hpp>
#include <unistd.h>
#include <libgen.h>
#include "Chess/ChessException.h"

#include "Enums.h"
#include "sys/time.h"
#include "ClockManager.h"


#define ENGINE_WAIT_TIME 1000 //ms

GameStateManager::GameStateManager(Engine* engine) {
    m_BoardFEN = Board::StartFen;
    m_BoardFEN.resize(100);
    m_BoardFENprev.push_back(m_BoardFEN);
    m_BoardFENidx = 0;

   
    m_Board = Board();
    m_ClockManager = ClockManager();

    m_Engine = engine;
    //if(m_Engine) m_Engine->SetPosition(m_BoardFEN,m_botDepth);
}



UIAction GameStateManager::Update() {
    
    UIAction action = UIAction::None;

    if(!m_gameStarted) return action;
    
    if(!IsGameOver()){
        // Only update the clock for non-engine games
        if (!m_playAgainstEngine) {
            m_ClockManager.Update();
            
            // Check for timeout
            if (m_ClockManager.GetWhiteTimeRemaining() <= 0) {
                m_timeOut = true;
                m_whiteTimeOut = true;
            } else if (m_ClockManager.GetBlackTimeRemaining() <= 0) {
                m_timeOut = true;
                m_whiteTimeOut = false;
            }
        }

        if (!m_mate && !m_staleMate && !m_timeOut) { //game not over
            if(m_playAgainstEngine && m_botColour == m_Board.GetPlayerTurn()){ //bot turn
                if(m_Engine != nullptr && !m_Engine->m_BestMove.empty()){ // engine available and move ready calculated
                    auto now = std::chrono::steady_clock::now();
                    auto lastSwitch = m_ClockManager.GetLastSwitch();
                    auto elapsedMs = std::chrono::duration_cast<std::chrono::milliseconds>(now - lastSwitch).count();
                    if(elapsedMs > ENGINE_WAIT_TIME) BotMove();
                    //m_mate = m_Board.IsMate()
                    //m_staleMate = m_Board.IsStaleMate()
                }
            } 
        }
    } 

    if(m_mate || m_staleMate || m_timeOut) {
        m_ClockManager.Stop(); // Stop the clock when the game is over
        action = UIAction::GameOver;
    }
    return action;
    
    
}

void GameStateManager::BotMove() {
    if(!m_Engine) return ;
    std::string bestMove = m_Engine->m_BestMove;
    
    if (bestMove.length() < 4) {
        std::cerr << "Invalid move format received: " << bestMove << std::endl;
        return;
    }
    /*m_BoardFEN = m_Engine->GetResultingFen(m_BoardFEN, bestMove);
    m_Board.FromFEN(m_BoardFEN);

    if(m_BoardFENprev.size() != m_BoardFENidx) m_BoardFENprev.resize(m_BoardFENidx+1); // increase history array
    m_BoardFENprev.push_back(m_BoardFEN); // add current fen to history
    m_BoardFENidx++; // increase index in history array by one*/

    // Extract start and destination squares
    Square start = SquareFromAlgebraic(bestMove.substr(0, 2));
    Square destination = SquareFromAlgebraic(bestMove.substr(2, 2));
    
    // Check for promotion
    PieceType promotion = Queen; // Default promotion piece
    if (bestMove.length() > 4) {
        char promChar = bestMove[4];
        switch(promChar) {
            case 'q': promotion = Queen; break;
            case 'r': promotion = Rook; break;
            case 'b': promotion = Bishop; break;
            case 'n': promotion = Knight; break;
            default: promotion = Queen; break;
        }
    }
    ApplyNetworkMove(start, destination, promotion);

    m_Engine->m_BestMove = ""; //reset best move
    m_KingCheck = m_Board.GetKingCheck(m_Board.GetPlayerTurn()); // Update king check status
}
bool GameStateManager::PerformMove(Square destination, PieceType promotion, Square start ) {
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

            // Store the move for network transmission
            m_lastMove = Move(start, destination, promotion);
            
            AlgebraicMove moveResult = m_Board.Move({ start, destination, promotion }); // move piece
            m_mate = (moveResult.Flags >> 7) & 1; //extracts bit that tells if move made a checkmate
            m_staleMate = (moveResult.Flags >> 8) & 1; //extracts bit that thells if move made a stalemate
            m_BoardFEN = m_Board.ToFEN(); //extract FEN from new Board


            /*
            if(m_BoardFENprev.size() != m_BoardFENidx) m_BoardFENprev.resize(m_BoardFENidx+1); //increase history array
            m_BoardFENprev.push_back(m_BoardFEN); //add current fen to history
            m_BoardFENidx++; //increase index in history array by one*/
            
            //if(!lockRotate) rotate = rotate ? false : true;
            
            m_gameStarted = true; //make game startet if it its not 

  

            // For engine games only timing reference, not a real clock
            if (m_playAgainstEngine) {
                m_ClockManager.SwitchPlayerWithoutTime();
            } else {
                m_ClockManager.Start(); //(start clock if not started; restrutre !!!)
                m_ClockManager.SwitchPlayer();
            }

            return true;
        }
        
    }
    return false;

    
}
void GameStateManager::SelectPiece(Square boardSquare){
    if(m_playAgainstEngine && m_botColour == m_Board.GetPlayerTurn()){
        m_selectedPiece = INVALID_SQUARE;
    }
    else {
        m_legalMoves = m_Board.GetPieceLegalMoves(boardSquare); // calculate legal moves for clicked piece
        m_selectedPiece = m_legalMoves == 0 ? INVALID_SQUARE : boardSquare; // if no legal moves for selected piece unselect piece, else apply selected piece to m_SelectedPiece
    }
}
void GameStateManager::CancelSelection(){
    m_legalMoves = 0;
    m_selectedPiece = INVALID_SQUARE;
    m_promotionMode = false;
    m_promotionSquare = INVALID_SQUARE;
    
}

/*void GameStateManager::SetCurrentFEN(std::string fen) {
    //Reset();
    m_BoardFEN = fen;
    m_BoardFENprev[0] = m_BoardFEN;
    m_Board.FromFEN(m_BoardFEN);
    Colour playerTurn = m_Board.GetPlayerTurn();
    if(playerTurn == Black) m_ClockManager.SwitchPlayer();
}*/
void GameStateManager::SetCurrentFENForDisplay(const std::string& fen) {
    m_currentFENForDisplay = fen;
    m_hasSpecificFENForDisplay = true;
}


Square GameStateManager::GetBoardSquareFromMousePosition(glm::vec2 point, bool boardRotated) const {
    Square selectedSquare = INVALID_SQUARE;
    if (point.x > -4 && point.x < 4 && point.y > -4 && point.y < 4) {
        Square file = (Square)(point.x + 4.0f); 
        Square rank = (Square)(point.y + 4.0f); 
        selectedSquare = ToSquare('a' + file, '1' + rank);
        if(boardRotated) selectedSquare = 63 - selectedSquare;
    }
    
    return selectedSquare;
}

std::pair<int, int> GameStateManager::GetRemainingTimes() const {
    int whiteTime = m_ClockManager.GetWhiteTimeRemaining();
    int blackTime = m_ClockManager.GetBlackTimeRemaining();
    return {whiteTime, blackTime};
}

void GameStateManager::SetCurrentFEN(std::string fen) {
    //Reset();
    m_BoardFEN = fen;
    m_BoardFENprev[0] = m_BoardFEN;
    m_Board.FromFEN(m_BoardFEN);
    Colour playerTurn = m_Board.GetPlayerTurn();
    if(playerTurn == Black) m_ClockManager.SwitchPlayer();
}
void GameStateManager::SetCurrentMoveIndex(int index) {
    m_CurrentMoveIndex = index;
}

void GameStateManager::StepBackwards() {
    //m_Board.FromFEN("rnbqkbnr/ppp1p1pp/5p2/3p4/1P2P3/8/P1PP1PPP/RNBQKBNR w KQkq - 0 3\0");
    if(m_BoardFENidx> 0){
        std::string prevFEN = m_BoardFENprev[m_BoardFENidx-=1];
        m_BoardFEN = prevFEN;
        m_Board.FromFEN(m_BoardFEN);
        
        // Recalculate game state flags after position restoration
        m_mate = !m_Board.HasLegalMoves(m_Board.GetPlayerTurn()) && 
                 (m_Board.GetKingCheck(m_Board.GetPlayerTurn()) != 0);
        m_staleMate = !m_Board.HasLegalMoves(m_Board.GetPlayerTurn()) && 
                      (m_Board.GetKingCheck(m_Board.GetPlayerTurn()) == 0);
        m_KingCheck = m_Board.GetKingCheck(m_Board.GetPlayerTurn());
        
        // Clear any active selections and promotion mode
        CancelSelection();
        if (m_CurrentMoveIndex > 0) {
            m_CurrentMoveIndex--;
        }
        
        //*FENidx-=1;
    }
    /*if(m_Engine){
        m_Engine->SetPosition(m_BoardFEN, m_botDepth);
    }*/
}
void GameStateManager::StepForwards() {
    if(m_BoardFENidx < m_BoardFENprev.size()-1){
        std::string nextFEN = m_BoardFENprev[m_BoardFENidx+=1];
        m_Board.FromFEN(nextFEN);
        m_BoardFEN = nextFEN;
        
        // Recalculate game state flags after position restoration
        m_mate = !m_Board.HasLegalMoves(m_Board.GetPlayerTurn()) && 
                 (m_Board.GetKingCheck(m_Board.GetPlayerTurn()) != 0);
        m_staleMate = !m_Board.HasLegalMoves(m_Board.GetPlayerTurn()) && 
                      (m_Board.GetKingCheck(m_Board.GetPlayerTurn()) == 0);
        m_KingCheck = m_Board.GetKingCheck(m_Board.GetPlayerTurn());
        
        // Clear any active selections and promotion mode
        CancelSelection();
        if (m_CurrentMoveIndex >= 0) {
            m_CurrentMoveIndex++;
        }
    }
    /*if(m_Engine){
        m_Engine->SetPosition(m_BoardFEN, m_botDepth);
    }*/
}

bool GameStateManager::LeftMouseUp(glm::vec2 mousePosition, bool boardRotated) {
    Square clickedSquare = GetBoardSquareFromMousePosition(mousePosition, false);

    bool movePerformed = false;
    if(clickedSquare != INVALID_SQUARE){
        PieceType promotionType = Queen;
        if(m_promotionMode){
            if(clickedSquare%8 != m_promotionSquare%8 || (m_promotionSquare <= 31 && clickedSquare > 31) || (m_promotionSquare > 31 && clickedSquare <= 31)){
                CancelSelection();
                return false;
                
            }
            
            int rank = mousePosition.y + 4.0f;
            if (rank >= 4) rank = 7-rank;
            PieceType types[] = {Queen, Knight, Rook, Bishop};
            promotionType = types[rank]; 
        }
        movePerformed = PerformMove(clickedSquare,promotionType);
        m_KingCheck = m_Board.GetKingCheck(m_Board.GetPlayerTurn()); // Update king check status
    }else {
        CancelSelection();
    }
    if (!movePerformed && !m_promotionMode || movePerformed){
        CancelSelection(); // cancel selection if move was performed or no move was performed while not in promotion mode
    };
    return movePerformed;
}
void GameStateManager::LeftMouseDown(glm::vec2 mousePosition, bool boardRotated) {
    if (m_playAgainstEngine && m_botColour == m_Board.GetPlayerTurn()) {
        CancelSelection(); // Cannot select bot's pieces
        return;
    }
    
    Square clickedSquare = GetBoardSquareFromMousePosition(mousePosition, false);
    if(clickedSquare != INVALID_SQUARE){
        if(!m_promotionMode){
            // Backup state before selecting piece in quiz mode
            if (m_isQuizMode) {
                BackupQuizState();
            }
            SelectPiece(clickedSquare);
        }
    } else {
        CancelSelection();
    }
}

void GameStateManager::SetEnginePosition(int depth){
    m_Engine->SetPosition(m_BoardFEN,depth);
}


void GameStateManager::Reset(){
    m_Board.Reset();  // Reset FEN string
    m_BoardFEN = Board::StartFen;
    m_KingCheck = 0; //reset
    m_mate = false; // Reset mate flag
    m_staleMate = false; // Reset stalemate flag
    m_timeOut = false; // Reset timeout flag
    m_whiteTimeOut = false; // Reset white timeout flag
    if (m_Engine){
        m_Engine->Stop();
        //m_Engine->SetPosition(m_BoardFEN,0);
    }
        
        
    m_BoardFENprev.clear();
    m_BoardFENprev.push_back(m_BoardFEN);
    m_BoardFENidx = 0;
    m_gameStarted = false;
    m_playAgainstEngine = false;
    m_EngineAnalyzing = false;
    m_isQuizMode = false; // Reset quiz mode

    m_ClockManager.Reset();
    
}

MoveData GameStateManager::ApplyNetworkMove(Square start, Square destination, PieceType promotion) {
    // This method applies a move received from the network
    MoveData move;
    if (start == INVALID_SQUARE || destination == INVALID_SQUARE) {
        return move;
    }
    
    Engine::BestContinuation bestContinuation;
    
    if(m_Engine){
        bestContinuation =  m_Engine->GetBestContinuation();
    }
    float currentEval = bestContinuation.Score;
    if(bestContinuation.Mate) {
        if(currentEval > 0) {
            currentEval =  10.0f + (100.0f / currentEval);
        } else {
            currentEval = -10.0f - (100.0f / currentEval);
        }
    
    }else {
        currentEval /= 100.0f; // Convert centipawns to pawns
    }
    
    currentEval = std::round(currentEval*100.0f) / 100.0f;// Round to 2 decimal places


    // Store the move for potential use later
    m_lastMove = Move(start, destination, promotion);
    

    // Perform the move directly without checking for selection
    AlgebraicMove moveResult = m_Board.Move({ start, destination, promotion });
    
    
    // Update game state
    m_mate = (moveResult.Flags >> 7) & 1; // Check for checkmate
    m_staleMate = (moveResult.Flags >> 8) & 1; // Check for stalemate
    m_BoardFEN = m_Board.ToFEN();
    
    // Update move history
    if (m_BoardFENprev.size() != m_BoardFENidx) {
        m_BoardFENprev.resize(m_BoardFENidx + 1);
    }
    m_BoardFENprev.push_back(m_BoardFEN);
    m_BoardFENidx++;
    
    // Start/update the game clock
    m_gameStarted = true;
    m_ClockManager.Start();
    m_ClockManager.SwitchPlayer();
    
    // Update the engine if available
    if (m_Engine) {
        //m_Engine->SetPosition(m_BoardFEN, m_botDepth);
    }
    m_KingCheck = m_Board.GetKingCheck(m_Board.GetPlayerTurn()); // Update king check status
    // Clear any selections
    CancelSelection();

    //AFTER THE MOVE IS PERFORMED, STORE THE MOVE DATA WITH NEW FEN, IDX ETC.

    move.san = moveResult.ToString();// Get the first 4 characters of the SAN move
    move.uci = m_lastMove.ToString().substr(0, 4); // Get the first 4 characters of the UCI move
    move.fen_after_move = m_BoardFEN; // Store the FEN after
    move.move_number_in_game = (m_BoardFENidx+1)/2; // Store the current move number in the game
    move.played_by_white = (m_Board.GetPlayerTurn() == Black); // Determine if the move was played by white
    move.eval_score_before_move = currentEval;
    move.eval_score_after_move = 0.0f; // Store the evaluation score after the move
    move.eval_difference = 0.0f; // Store the evaluation difference
        
    return move;

}

bool GameStateManager::IsFenCorrect(){
    if(m_BoardFENidx+1 >= m_BoardFENprev.size()) return false;
    return std::strcmp(m_BoardFEN.c_str(), m_BoardFENprev[m_BoardFENidx+1].c_str()) == 0;
}