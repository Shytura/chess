#include "Application.h"
#include "Resources.h"
#include "Chess/Board.h"
#include "Graphics/DebugContext.h"
#include "Graphics/Renderer.h"
#include "Graphics/Texture.h"
#include "../Networking/NetworkManager.h"

#include <glad/glad.h>
#include <GLFW/glfw3.h>

#include <imgui.h>
#include <backends/imgui_impl_glfw.h>
#include <backends/imgui_impl_opengl3.h>

#include <iostream>

#include <glm/glm.hpp>
#include <glm/gtc/type_ptr.hpp>
#include <unistd.h>
#include <libgen.h>

#ifdef _WIN32
#include <windows.h>
#endif

#include "WindowManager.h"
#include "UIManager.h"
#include "GameStateManager.h"
#include "ClockManager.h"

#include <stdio.h>
#include <sqlite3.h>
#include "GameSettings.h"







Application* Application::s_Instance = nullptr; 

Application::Application(uint32_t width, uint32_t height, const std::string& name){
    if (!s_Instance) s_Instance = this;


    m_WindowManager = std::make_unique<WindowManager>(width, height, name);
    if (!m_WindowManager) {
        std::cout << "Could not initialize GLFW!\n"; //Failed to init GLFW
        return;
    }
    
    m_WindowManager->SetMouseButtonCallback([this](int button, int action) {
        OnMouseButton(button, action, 0);
    });

    m_WindowManager->SetKeyCallback([this](int key, int scancode, int action, int mods) {
        OnKeyPressed(key, scancode, action, mods);
    });


    char exePath[PATH_MAX];
    #ifdef _WIN32
        // Windows implementation
        DWORD length = GetModuleFileNameA(NULL, exePath, PATH_MAX);
        
        if (length != 0 && length < PATH_MAX) {
            m_executablePath = std::filesystem::path(std::string(exePath, length));
            // Go to parent directory of executable
            m_executablePath = m_executablePath.parent_path().parent_path()/"Chess";
        } else {
            std::cerr << "Warning: Could not determine executable path on Windows\n";
            m_executablePath = std::filesystem::current_path();
        }
    #else
        ssize_t count = readlink("/proc/self/exe", exePath, PATH_MAX);
        if (count != -1) {
            m_executablePath = std::filesystem::path(std::string(exePath, count));
            // Go to parent directory of executable
            m_executablePath = m_executablePath.parent_path().parent_path();
        } else {
            std::cerr << "Warning: Could not determine executable path\n";
            m_executablePath = std::filesystem::current_path();
        }
    
    #endif






    InitializeEngine();

    m_ChessViewportSize = glm::vec2(width, height);  
    m_ChessViewportSize2 = glm::vec2(width, height);
    Renderer::Init(
        glm::ortho(
            0.0f, (float)width,
            0.0f, (float)height
        ),
        Resources::Shaders::VERTEX_SHADER,
        Resources::Shaders::FRAGMENT_SHADER
    );
    
    Renderer::InitFontAtlas(
        Resources::Fontatlas::font_atlas_png,
        sizeof(Resources::Fontatlas::font_atlas_png),
        10,
        10,
        "0123456789abcdefghijklmnopqrstuvwxyzABCDEFGHIJKLMNOPQRSTUVWXYZ .,:;!?\"(){}<>_+-*/\\~=#$%&'@^äöüßÄÖÜ"
    );
    #ifdef _WIN32
    try {
        std::filesystem::path db_fs_path = m_executablePath /"src/Application/chess.db"; // Create as filesystem::path

        // Convert to std::string (UTF-8 preferred) before passing to ChessDatabase
        std::string db_path_for_constructor = db_fs_path.u8string(); // or .string()

        m_chess_db = std::make_unique<ChessDatabase>(db_path_for_constructor); // Pass std::string
        std::cout << "Database '" << db_path_for_constructor << "' successfully initialized." << std::endl;

    } catch (const std::runtime_error& e) {
        std::cerr << "ERROR initializing database: " << e.what() << std::endl;
        m_chess_db = nullptr; // Important for error cases
    } catch (...) {
        std::cerr << "Unknown ERROR initializing database." << std::endl;
        m_chess_db = nullptr;
    }
    #else
    try {
        const std::filesystem::path db_filename = m_executablePath / "src" / "Application" / "chess.db"; // Your database filename

        // You can also specify a path here, e.g. "data/chess_games.db"
        // Make sure the directory exists or SQLite can create it.
        m_chess_db = std::make_unique<ChessDatabase>(db_filename);
        std::cout << "Database '" << db_filename << "' successfully initialized." << std::endl;
    } catch (const std::runtime_error& e) {
        std::cerr << "ERROR initializing database: " << e.what() << std::endl;
        m_chess_db = nullptr; // Important for error cases
    } catch (...) {
        std::cerr << "Unknown ERROR initializing database." << std::endl;
        m_chess_db = nullptr;
    }
    #endif


    m_GameState = std::make_unique<GameStateManager>(m_Engine.get());
    m_UI = std::make_unique<UIManager>(m_WindowManager.get(), m_GameState.get(), m_Engine.get());
    m_UI->Init();
    if(m_UI && m_chess_db) {
        m_UI->SetDatabaseGames(m_chess_db->findGames("", "", "", "", 100));

    } else {
        std::cerr << "UIManager or ChessDatabase not initialized properly!" << std::endl;
    }

    settings = m_UI->GetPendingGameSettings();
    

    // Initialize NetworkManager
    m_NetworkManager = std::make_unique<NetworkManager>();
    if (!NetworkManager::initializeENet()) {
        std::cerr << "Failed to initialize ENet for networking\n";
        m_NetworkManager = nullptr;
    } else {
        // Set up network callbacks
        if (m_NetworkManager) {
            m_NetworkManager->onMoveReceived = [this](const std::string& moveStr) {
                std::cout << "Received move from opponent: " << moveStr << std::endl;
                
                // Parse the move string (format like "e2e4" or "e7e8q" for promotion)
                if (moveStr.length() < 4) {
                    std::cerr << "Invalid move format received: " << moveStr << std::endl;
                }
                
                // Extract start and destination squares
                Square start = SquareFromAlgebraic(moveStr.substr(0, 2));
                Square destination = SquareFromAlgebraic(moveStr.substr(2, 2));
                
                // Check for promotion
                PieceType promotion = Queen; // Default promotion piece
                if (moveStr.length() > 4) {
                    char promChar = moveStr[4];
                    switch(promChar) {
                        case 'q': promotion = Queen; break;
                        case 'r': promotion = Rook; break;
                        case 'b': promotion = Bishop; break;
                        case 'n': promotion = Knight; break;
                        default: promotion = Queen; break;
                    }
                }
                
                // Apply the move to the game state
                if (start != INVALID_SQUARE && destination != INVALID_SQUARE) {
                    MoveData move = m_GameState->ApplyNetworkMove(start, destination, promotion);

                    
                    if(m_AppState == AppState::InGameDoubleNetwork){
                        m_GameState->SetEnginePosition();
                        int  gameID = m_NetworkManager->GetCurrentNetworkGameID();
                        if( gameID == -1 || move.san.empty()) {
                            std::cerr << "Network game ID is not set!" << std::endl;
                            return;
                        }
                        int move_id = m_chess_db->createMove(gameID, move);
                        
                        if (move_id == -1) {
                            std::cerr << "Failed to create move in database for game ID: " << gameID << std::endl;
                        } else {
                            std::cout << "Move created in database with ID: " << move_id << std::endl;
                            if(m_previousMoveId != -1) {
                                m_chess_db->updateEvalAfterMoveById(m_previousMoveId, move.eval_score_before_move);
                            }
                            m_previousMoveId = move_id; // Update previous move ID for next move
                            
                        }
                    }
                } else {
                    std::cerr << "Invalid squares in move: " << moveStr << std::endl;
                    return;
                }
            };
            
            m_NetworkManager->onStatusUpdate = [this](const std::string& message, bool isError) {
                std::cout << "Network status: " << message << std::endl;
                // Update UI status - use server status for server messages, regular status for client messages
                if (m_UI) {
                    m_UI->SetNetworkStatus(m_NetworkManager->isConnected(), message, isError);
                }
            };
            
            m_NetworkManager->onConnected = [this]() {
                std::cout << "Network connected!" << std::endl;
                // Update UI connection state
                if (m_UI) {
                    // Update connected clients if server
                    if (m_NetworkManager->isServer()) {
                        std::vector<std::string> clients = m_NetworkManager->getConnectedClientIPs();
                        m_UI->SetConnectedClients(clients);
                    }else {
                        m_UI->SetNetworkStatus(true, "Connected successfully", false);
                        m_NetworkManager->sendNames(settings->m_LocalPlayerName);
                    }
                    
                }
            };
            m_NetworkManager->onPlayerNameReceived = [this](std::string receivedPlayerName, char color) {
                // Update UI with player name
                if (color != 0){
                    if(m_UI && settings){
                        if (color == 'w') {//Analysis Mode
                            strncpy(settings->m_LocalPlayerName, receivedPlayerName.c_str(), sizeof(settings->m_LocalPlayerName) - 1);
                            settings->m_LocalPlayerName[sizeof(settings->m_LocalPlayerName) - 1] = '\0';
                            //m_NetworkManager->sendNames(settings->m_LocalPlayerName, color);
                            std::cout << "Local player name set to: " << settings->m_LocalPlayerName << std::endl;
                        } else if (color == 'b') {
                            strncpy(settings->m_LocalOpponentName, receivedPlayerName.c_str(), sizeof(settings->m_LocalOpponentName) - 1);
                            settings->m_LocalOpponentName[sizeof(settings->m_LocalOpponentName) - 1] = '\0';
                            //m_NetworkManager->sendNames(settings->m_LocalOpponentName, color);
                            std::cout << "Local opponent name set to: " << settings->m_LocalOpponentName << std::endl;
                        }
                        
                    }
                } else if (m_UI && settings) { // P2P Mode - color is 0
                    // In P2P mode, accept names from clients
                    if(m_NetworkManager && m_NetworkManager->isServer() &&  m_NetworkManager->GetMaxPeers() == 2) {
                        // Server received player name
                        if(settings->m_LocalPlayerName[0] == '\0') {
                            // First name received - assign to local player
                            strncpy(settings->m_LocalPlayerName, receivedPlayerName.c_str(), sizeof(settings->m_LocalPlayerName) - 1);
                            settings->m_LocalPlayerName[sizeof(settings->m_LocalPlayerName) - 1] = '\0';
                            std::cout << "Local player name set to: " << settings->m_LocalPlayerName << std::endl;
                        } else if(settings->m_LocalOpponentName[0] == '\0') {
                            // Second name received - assign to opponent
                            strncpy(settings->m_LocalOpponentName, receivedPlayerName.c_str(), sizeof(settings->m_LocalOpponentName) - 1);
                            settings->m_LocalOpponentName[sizeof(settings->m_LocalOpponentName) - 1] = '\0';
                            //m_NetworkManager->sendNames(settings->m_LocalPlayerName);  
                            std::cout << "Local opponent name set to: " << settings->m_LocalOpponentName << std::endl;
                        }
                        
                    } else {
                        // Client received player name
                        std::cout << "Received player name: " << receivedPlayerName << " as Client." << std::endl;
                        strncpy(settings->m_LocalOpponentName, receivedPlayerName.c_str(), sizeof(settings->m_LocalOpponentName) - 1);
                        settings->m_LocalOpponentName[sizeof(settings->m_LocalOpponentName) - 1] = '\0';
                        //m_NetworkManager->sendNames(settings->m_LocalPlayerName);  
                        std::cout << "Local opponent name set to: " << settings->m_LocalOpponentName << std::endl;
                    }
                    
                    
                      
                }
            };
            
            m_NetworkManager->onDisconnected = [this]() {
                std::cout << "Network disconnected!" << std::endl;
                // Update UI connection state
         
                m_GameState->Reset();
                settings->m_LocalOpponentName[0] = '\0'; // Clear opponent name
             
 
                if (m_AppState == AppState::InGame){
                    if (m_NetworkManager && m_NetworkManager->isServer()) {
                        //if(m_NetworkManager->isConnected()) m_NetworkManager->disconnect();
                        m_AppState = AppState::PlayNetworkHostP2P; // Go back to host screen
                    } else {
                        m_AppState = AppState::PlayNetworkJoin;
                    }
                    if (m_UI) {
                        m_UI->ResetNetworkState(); // Reset network state in UI
                    }
                    m_NetworkManager->disconnect();
                } else if (m_AppState == AppState::InGameDoubleNetwork){
                    m_AppState = AppState::PlayNetworkHostAnalysis; // Go back to host analysis screen
                    if( m_UI) {
                        m_UI->ResetNetworkState(); // Reset network state in UI
                    }
                    m_NetworkManager->disconnect();
               
                    //m_NetworkManager->SetCurrentNetworkGameID(-1); // Reset network game ID
                    settings->m_LocalPlayerName[0] = '\0'; // Clear local player name
                } else if (m_AppState == AppState::PlayNetworkJoin){
                    if( m_UI) {
                        m_UI->SetNetworkStatus(false, "Disconnected", true);
                        m_UI->SetConnectedClients({}); // Clear connected clients
                        m_UI->ResetNetworkState(); // Reset network state in UI
                    }
                }

                m_GameState->Reset(); // Reset the game state
                m_GameState->SetGameStarted(false); // Reset game started state
                m_GameState->SetEnginePosition(); // Reset engine position if applicable
                m_Clock->Reset(); // Reset the clock
                m_GameState->SetPlayAgainstEngine(false); // Reset play against engine state
                m_GameState->SetMate(false); // Reset mate state
                m_GameState->SetStaleMate(false);
                m_GameState->SetTimeOut(false); // Reset timeout state

            };
            
            // Add callback for when opponent starts game
            m_NetworkManager->onGameStartReceived = [this]() {
                std::cout << "Game start signal received!" << std::endl;
                // The other player clicked "Start Game", so we should also start
                if (m_AppState == AppState::PlayNetworkJoin ||
                    m_AppState == AppState::PlayNetworkHostP2P
                ){
                    m_GameState->Reset();
                    m_GameState->SetPlayAgainstEngine(false);
                    //m_NetworkManager->sendNames(settings->m_LocalPlayerName);
                    m_AppState = AppState::InGame;
                }


            };

            m_NetworkManager->onColorAssigned = [this](bool isWhite) {
                if(m_GameState){
                    m_GameState->SetPlayerColor(isWhite);
                }
                if (m_UI) {
                    m_UI->SetBoardRotation(!isWhite);
                }
            };
            
            m_NetworkManager->onTimeReceived = [this](int minutes) {
                std::cout << "Trying to set initial time to " << minutes << " minutes." << std::endl;
                if (m_Clock) {
                    std::cout << "Setting initial time for clock." << std::endl;
                    m_Clock->SetInitialTimeMinutes(minutes);
                    if(m_UI) m_UI->SetClockTimes(m_Clock->GetWhiteTimeRemaining(), m_Clock->GetBlackTimeRemaining()); // Set initial time in milliseconds
                }
            };
            // Set NetworkManager reference in UIManager for accessing client IP
            
        }
    }

    m_Clock = (m_GameState->GetClockManager());

    m_AppState  = AppState::PlayMenu;
    
   
    //Renderer::Init(glm::ortho(-8.0f, 8.0f, -4.5f, 4.5f), Resources::Shaders::VERTEX_SHADER, Resources::Shaders::FRAGMENT_SHADER); // Initialize the renderer with an orthographic projection and shaders
    
    FramebufferSpecification spec = {width, height}; // Create a framebuffer specification object with the specified width and height
    m_ChessViewport = std::make_shared<Framebuffer>(spec);
    m_ChessViewportRotated = std::make_shared<Framebuffer>(spec);// Create a framebuffer for the chess viewport with the specified dimensions
    m_ChessViewport2 = std::make_shared<Framebuffer>(spec);
}

Application::~Application() {
    if (m_Engine) m_Engine->Stop();
    s_Instance = nullptr;
}


void Application::Run() {
    m_Running = true;
    bool lastDemomMode = m_UI->IsDemoMode();
    
    while (m_Running && !m_WindowManager->ShouldClose()) {
        
        // Update network manager every frame
        if (m_NetworkManager) {
            m_NetworkManager->update();

            if (m_UI && m_NetworkManager->isServer()) {
                std::vector<std::string> clients = m_NetworkManager->getConnectedClientIPs();
                m_UI->SetConnectedClients(clients);
            }
        }
        
        UIAction requestedAction = m_UI->Draw(m_AppState);
        HandleUIAction(requestedAction);
        
        if(m_AppState == AppState::InGame || m_AppState == AppState::InGameDouble || m_AppState == AppState::InGameDoubleNetwork){
            UIAction action = m_GameState->Update();
            if(action == UIAction::GameOver) m_AppState = AppState::GameOverScreen;
            int blackTime  = m_Clock->GetBlackTimeRemaining();
            int whiteTime = m_Clock->GetWhiteTimeRemaining();
            m_UI->SetClockTimes(whiteTime, blackTime);
        }
        //else if(m_AppState == AppState::GameOverScreen);
        //else if (m_AppState == AppState::Exiting) m_Running = false;

        m_WindowManager->SwapBuffers();
        m_WindowManager->PollEvents();

        bool demoMode = m_UI->IsDemoMode();
        if (demoMode != lastDemomMode) {
            lastDemomMode = demoMode;
            m_WindowManager->SetFullscreen(demoMode);
        }
    }
}

void Application::Init() {
    
}



void Application::InitializeEngine() {

    
    char exePath[PATH_MAX];
    
    
    #ifdef _WIN32
    // Windows implementation

    std::filesystem::path enginePath = m_executablePath / "engines/stockfish.exe";
    
    #else
    
    std::filesystem::path enginePath = m_executablePath / "engines/stockfish";
    
    #endif
    
    
    
    if(std::filesystem::exists(enginePath)){
        try{
        
            m_Engine = Engine::Create(enginePath);
            m_Engine->Init();
            m_Engine->SetUpdateCallback([this](const Engine::BestContinuation& c) { 
                
                m_UI->EngineUpdate(c);
               

                /*m_BestContinuation = c;
                Board moveTranslator(m_GameState->GetBoard());
                std::ostringstream continuationText;
                for (LongAlgebraicMove m : m_BestContinuation.Continuation)
                    continuationText << m.ToString() <<  " ";  

                m_BestContinuationAlgebraicMoves = continuationText.str();*/
            });
        } catch (const EngineCreationFailure& e) {
            std::cerr << "Failed to create engine: " << e.what() << "\n";
            m_Engine = nullptr;
        } catch (const EngineNotReady& e) {
            std::cerr << "Failed to initialize engine: " << e.what() << "\n";
            m_Engine = nullptr;
        }
    }else {
        std::cerr << "Engine not found at: " << enginePath << "\n";
        m_Engine = nullptr;
    }
    
    
}


void Application::OnMouseButton(int button, int action, int mods) {
    ImGuiIO& io = ImGui::GetIO();
    /*if (io.WantCaptureMouse) {
        return; // ImGui handled the mouse event
    }*/

    if(m_AppState == AppState::InGame || m_AppState == AppState::InGameDouble || m_AppState == AppState::InGameQuiz){
        // In network game, check if it's this player's turn
        if (m_NetworkManager && m_NetworkManager->isConnected()) {
            if(m_AppState == AppState::InGameDouble){
                return;
            }
            Colour currentTurn = m_GameState->GetBoard().GetPlayerTurn();
            bool isMyTurn = (m_GameState->IsPlayerWhite() && currentTurn == Colour::White) || 
                            (!m_GameState->IsPlayerWhite() && currentTurn == Colour::Black);
            
            if (!isMyTurn) {
                // Not this player's turn in network game
                return;
            }
        }
        
        if (button == GLFW_MOUSE_BUTTON_LEFT) {
            
            //bool boardRotated = m_UI->IsBoardRotated();
            if (action == GLFW_PRESS) {
                m_GameState->LeftMouseDown(m_BoardMousePosition, false);
            } else if (action == GLFW_RELEASE) {
                

                bool movePerformed = m_GameState->LeftMouseUp(m_BoardMousePosition, false);
                if(movePerformed){
                    // Send move over network if in a network game
                    if(m_AppState == AppState::InGameQuiz){
                        if(!m_GameState->IsFenCorrect()){
                            // Undo the incorrect move in quiz mode
                            m_GameState->RestoreQuizState();
                        } else {
                            // Correct move! Advance to next quiz position
                            m_GameState->SetMBoardFENidx(m_GameState->GetMBoardFENidx() + 1);
                            m_GameState->StepForwards();
                        }
                    } else {
                        if (m_NetworkManager && m_NetworkManager->isConnected()) {
                            // Get the last move from the game state and send it
                            const Move& lastMove = m_GameState->GetLastMove();
                            std::string moveStr = lastMove.ToString();
                            m_NetworkManager->sendMove(moveStr);
                        } else {
                            if(m_AppState == AppState::InGame){
                                m_GameState->SetEnginePosition(settings->engineDifficulty);
                            }
                        }
                    }

                   
                    
                }
            }
        } else if (button == GLFW_MOUSE_BUTTON_RIGHT) {
            m_GameState->CancelSelection();
        }
    }
    
   
}

void Application::OnKeyPressed(int key, int scancode, int action, int mods) {
    if (action == GLFW_RELEASE) {
        switch (key) {
            case GLFW_KEY_ESCAPE:
                if (m_AppState == AppState::InGame || 
                    m_AppState == AppState::InGameDouble || 
                    m_AppState == AppState::InGameDoubleNetwork ||
                    m_AppState == AppState::DatabaseGame || 
                    m_AppState == AppState::InGameQuiz) {
                    
                    // Toggle in-game menu instead of exiting
                    m_UI->TogglePauseMenu();
                    if (m_AppState == AppState::InGameDouble){
                        m_Clock->Stop();
                    }
                } 
                break;
            default:
                break;
        }
    }
}

void Application::HandleUIAction(UIAction action) {
    switch (m_AppState) {
        case AppState::OptionsScreen:
            switch(action) {
                case UIAction::Back: 
                    m_AppState = AppState::PlayMenu; 
                    break;
                default: break;
            }
            break;
        case AppState::CreditsScreen:
            switch(action) {
                case UIAction::Back: m_AppState = AppState::MainMenu; break;
                default: break;
            }
            break;
        
        case AppState::PlayMenu:
            switch (action) {
                case UIAction::PlayLocal: m_AppState = AppState::PlayLocal; break;
                case UIAction::PlayNetwork: m_AppState = AppState::PlayNetwork; break;
                case UIAction::Quizzes: m_AppState = AppState::QuizzesScreen; break;
                case UIAction::AnalyzeGames: m_AppState = AppState::AnalyzeGamesScreen; break;
                case UIAction::DatabaseMenu: m_AppState = AppState::DatabaseScreen; break;
                case UIAction::Options: m_AppState = AppState::OptionsScreen; break;
                case UIAction::PlayNetworkHostAnalysis: m_AppState = AppState::PlayNetworkHostAnalysis; break;
                case UIAction::PlayNetworkJoin: m_AppState = AppState::PlayNetworkJoin; break;
                default: break;
            }
            break;
        
        case AppState::PlayLocal:
            switch(action) {
                case UIAction::PlayLocalHuman: m_AppState = AppState::PlayLocalHuman; break;
                case UIAction::PlayLocalEngine: m_AppState = AppState::PlayLocalEngine; break;
                case UIAction::Back: m_AppState = AppState::PlayMenu; break;
                default: break;
            }
            break;

        case AppState::PlayNetwork:
            switch(action) {
                case UIAction::PlayNetworkHostP2P: m_AppState = AppState::PlayNetworkHostP2P; break;
                case UIAction::PlayNetworkHostAnalysis: m_AppState = AppState::PlayNetworkHostAnalysis; break;
                case UIAction::PlayNetworkJoin: m_AppState = AppState::PlayNetworkJoin; break;
                case UIAction::Back: m_AppState = AppState::PlayMenu; break;
                default: break;
            }
            break;
        case AppState::PlayNetworkHostP2P:
            switch(action) {
                case UIAction::Back: 
                    if (m_NetworkManager && m_NetworkManager->isServer()) {
                        m_NetworkManager->disconnect();
                    }   
                    if(m_UI) m_UI->ResetPlayerSettings();
                    m_AppState = AppState::PlayNetwork; 
                    break;
                case UIAction::StartServerP2P:
                    if (m_NetworkManager) {
                        // Clear player names for P2P mode so host can receive client names properly

                        settings->m_LocalOpponentName[0] = '\0';
                        
                        int port = atoi(settings->networkPort); // Get port from UI
                        
                        m_NetworkManager->startServer(port, 1);
                    }
                    break;
                case UIAction::StopServer:
                    if (m_NetworkManager) {
                        m_NetworkManager->disconnect();
                    }
                    break;
                case UIAction::StartNetworkGame:
                    if (m_NetworkManager && m_NetworkManager->isConnected()) {
                        // Send game start signal to client
                        bool colorsCommunicated = m_NetworkManager->sendColors();
                        bool namesCommunicated = m_NetworkManager->sendNames(settings->m_LocalPlayerName);
                        if(colorsCommunicated && namesCommunicated){
                            m_GameState->Reset();
                            m_GameState->SetPlayAgainstEngine(false);
                            
                            m_NetworkManager->sendGameStart();
                            m_AppState = AppState::InGame;   
                        }
                    }
                    break;
                default: break;
            }
        break;
        case AppState::PlayNetworkHostAnalysis:
            switch(action) {
                case UIAction::Back: 
                    if (m_NetworkManager && m_NetworkManager->isServer()) {
                        m_NetworkManager->disconnect();
                    }
                    if(m_UI) m_UI->ResetPlayerSettings();
                    m_AppState = AppState::PlayNetwork; 
                    break;
                case UIAction::StartServerAnalysis:
                    if (m_NetworkManager) {
                        int port = atoi(settings->networkPort); // Get port from UI
                        m_NetworkManager->startServer(port, 2);
                    }
                    break;
                case UIAction::StopServer:
                    if (m_NetworkManager) {
                        m_NetworkManager->disconnect();
                    }
                    break;
                case UIAction::StartNetworkGame:
                    if (m_NetworkManager && m_NetworkManager->isConnected()) {
                        m_previousMoveId = -1; // Reset previous move ID for evaluation updates
                        std::vector<std::string> connectedIPs = m_NetworkManager->getConnectedClientIPs();
                        bool colorsCommunicated = m_NetworkManager->sendColors();
                        bool timeCommunicated = m_NetworkManager->sendTime(settings->minutes);
                        bool namesCommunicated = true;
                        namesCommunicated |= m_NetworkManager->sendNames(settings->m_LocalPlayerName, 'w'); // Send player name with color 'w'
                        namesCommunicated |= m_NetworkManager->sendNames(settings->m_LocalOpponentName, 'b'); // Send opponent name with color 'b'
                        if(colorsCommunicated && timeCommunicated && namesCommunicated){
                            if(
                                std::strcmp(settings->m_LocalPlayerName, settings->m_LocalOpponentName) == 0 
                            ) {
                                std::cerr << "Error: Player names cannot be the same." << std::endl;
                                return;
                            } else if (
                                settings->m_LocalPlayerName[0] == '\0' ||
                                settings->m_LocalOpponentName[0] == '\0') {
                                std::cerr << "Error: Player names cannot be empty." << std::endl;
                            }
                            GameHeader gameHeader;
                            gameHeader.white_player_name = settings->m_LocalPlayerName;
                            gameHeader.black_player_name = settings->m_LocalOpponentName;
                            gameHeader.white_elo = 1000; // Placeholder elo
                            gameHeader.black_elo = 1000; // Placeholder elo
                            
                            gameHeader.date = "2025-06-28"; // Placeholder date
                            gameHeader.event = "Lange Nacht der Wissenschaften"; // Placeholder event
                            gameHeader.site = "HTW Berlin"; // Placeholder site
                            gameHeader.source = "Chess Application"; // Placeholder source
                            gameHeader.is_quiz = false; // Not a quiz game
                            
                            int gameId = m_chess_db->createGame(gameHeader);
                            if (gameId == -1) {
                                std::cerr << "Failed to create game in database." << std::endl;
                                return;
                            }
                            m_NetworkManager->SetCurrentNetworkGameID(gameId);
                            
                            if(m_Clock) m_Clock->SetInitialTimeMinutes(settings->minutes);
                            m_GameState->Reset();
                            if(m_UI && m_Clock) m_UI->SetClockTimes(m_Clock->GetWhiteTimeRemaining(), m_Clock->GetBlackTimeRemaining());
                            m_GameState->SetPlayAgainstEngine(false);
                            m_GameState->SetEnginePosition();
                            m_AppState = AppState::InGameDoubleNetwork;
                            m_NetworkManager->sendGameStart();
                            
                               
                        }
                    }
                    break;
                case UIAction::Play:
                    m_AppState = AppState::PlayMenu; break;
                default: break;
            }
            break;
        case AppState::PlayNetworkJoin:
            switch(action) {
                case UIAction::Back: 
                    if (m_NetworkManager && m_NetworkManager->isConnected()) {
                        m_NetworkManager->disconnect();
                    }
                    if(m_UI) m_UI->ResetPlayerSettings();
                    settings->m_LocalOpponentName[0] = '\0'; // Clear opponent name
                    

                    m_AppState = AppState::PlayNetwork; 
                    break;
                case UIAction::ConnectToServer:
                    if (m_NetworkManager) {
                        std::string ip = std::string(settings->nettworkAddress);     // Get IP from UI
                        int port = atoi(settings->networkPort);         // Get port from UI
                        bool connected = m_NetworkManager->connectToServer(ip, port);
                        
                        
                    }
                    break;
                case UIAction::DisconnectFromServer:
                    if (m_NetworkManager) {
                        m_NetworkManager->disconnect();
                    }
                    if(m_UI) m_UI->ResetNetworkState();
                    break;
                case UIAction::Play: m_AppState = AppState::PlayMenu; break;
                default: break;
            }
            break;

        
        case AppState::PlayLocalEngine:
            switch(action) {
                case UIAction::Back:{
                    m_AppState = AppState::PlayLocal;
                    if(m_UI) m_UI->ResetPlayerSettings();
                    settings->engineDifficulty = 1;
                    break;
                }
                case UIAction::StartGame:{
                    
                    m_GameState->Reset();
                    m_GameState->SetPlayAgainstEngine(true);
                    Colour selectedColor;
                    if(settings->selectedColor == 2) {
                        // Randomly choose color
                        selectedColor = (rand() % 2 == 0) ? Colour::White : Colour::Black;
                    } else {
                        selectedColor = (settings->selectedColor == 0) ? Colour::White : Colour::Black;
                    }
                    m_GameState->SetPlayerColor(selectedColor); // Player chooses color
                    m_UI->SetBoardRotation(selectedColor == Colour::Black); // Rotate board if player is black
                    m_GameState->SetBotColour(selectedColor == Colour::White ? Colour::Black : Colour::White); //NEED RANDOMIZE
                    m_GameState->SetBotDepth(settings->engineDifficulty);
                    m_GameState->SetEnginePosition(settings->engineDifficulty);
                    m_GameState->SetGameStarted(true); // FIX: Enable game logic to run

                    m_AppState = AppState::InGame;
                    break;
                }
                default: break;
            }
            break;
        
        case AppState::PlayLocalHuman:
            switch(action) {
                case UIAction::Back:{
                    m_AppState = AppState::PlayLocal;
                    if(m_UI) m_UI->ResetPlayerSettings();
                    break;
                }
                case UIAction::StartGame:{
                    m_GameState->Reset();
                    m_GameState->SetPlayAgainstEngine(false);
                    int m_WhiteTime = m_Clock->GetWhiteTimeRemaining();
                    int m_BlackTime = m_Clock->GetBlackTimeRemaining();
                    m_UI->SetClockTimes(m_WhiteTime, m_BlackTime);
                    m_AppState = AppState::InGameDouble; break;
                }
                default: break;
            }
            break;
        case AppState::QuizzesScreen:
            switch(action) {
                case UIAction::Back: m_AppState = AppState::PlayMenu; break; //Reset Quiz mode to false
                case UIAction::StartGame:{
                    
                    std::vector<MoveData> moves = m_chess_db->loadRandomQuiz();
                    if(moves.empty()){
                        
                        break;
                    }

                    settings->m_LocalPlayerName[0] = '\0';
                    settings->m_LocalOpponentName[0] = '\0';

                    m_GameState->Reset();
                    m_GameState->SetCurrentFEN(moves[0].fen_after_move);
                    for (size_t i = 1; i < moves.size(); ++i) {
                        m_GameState->AddFENToHistory(moves[i].fen_after_move);
                        std::cout << moves[i].fen_after_move << std::endl;
                    }

                    m_GameState->SetFENHistoryIndex(0); // Reset history index to the start
                    m_GameState->SetPlayAgainstEngine(false);
                    m_GameState->SetGameStarted(true); // Enable game logic to run
                    m_GameState->SetQuizMode(true); // Enable quiz mode
                    
                    // Automatically execute the first computer move in quiz mode
                    m_GameState->StepForwards();
                    
                    Colour playerTurn = m_GameState->GetCurrentPlayer();

                    if(playerTurn == Black){
                        m_GameState->SetPlayerColor(playerTurn);
                        m_UI->SetBoardRotation(true);

                    }

                    m_AppState = AppState::InGameQuiz;
                  
                    break;
                }
                default: break;
            }
            break;
        case AppState::AnalyzeGamesScreen:
            switch(action) {
                case UIAction::RefreshDatabase: {
                    UIManager::DatabaseFilters filters = m_UI->GetDatabaseFilters();

                    m_UI->SetDatabaseGames(m_chess_db->findGamesLimitedSearch(filters.globalSearch, filters.sortColumn, filters.sortAscending));
                    break;
                }
                case UIAction::LoadDatabaseGame: {
                    int gameId = m_UI->GetSelectedDatabaseGameId();
                    if (gameId == -1) {
                        std::cout << "No game selected!" << std::endl;
                        break;
                    }
                    std::cout << "Loading game with ID: " << gameId << std::endl;
                    std::optional<FullGameData> game = m_chess_db->loadFullGame(gameId);
                    if(game){
                        FullGameData fullGame = game.value();
                        // Notify UI about the loaded database game
                        m_UI->NotifyGameLoadedFromDatabase(fullGame);
                        m_GameState->BeginDatabaseGame(fullGame);
                        m_AppState = AppState::DatabaseGame; // Switch to in-game state
                        
                    } else {
                        std::cout << "Failed to load game with ID: " << gameId << std::endl;
                    }

                    
                    break;
                }
                case UIAction::Back: 
                    // Clear player names from analyze games so they don't appear in network menus
                    settings->m_LocalPlayerName[0] = '\0';
                    settings->m_LocalOpponentName[0] = '\0';
                    m_AppState = AppState::PlayMenu; 
                    break;
                default: break;    
            }
            break;
        case AppState::DatabaseScreen:
            switch(action) {
                case UIAction::RefreshDatabase: {
                    UIManager::DatabaseFilters filters = m_UI->GetDatabaseFilters();

                    m_UI->SetDatabaseGames(m_chess_db->findGamesLimitedSearch(filters.globalSearch, filters.sortColumn, filters.sortAscending));
                    break;
                }
                case UIAction::LoadDatabaseGame: {
                    int gameId = m_UI->GetSelectedDatabaseGameId();
                    if (gameId == -1) {
                        std::cout << "No game selected!" << std::endl;
                        break;
                    }
                    std::cout << "Loading game with ID: " << gameId << std::endl;
                    std::optional<FullGameData> game = m_chess_db->loadFullGame(gameId);
                    if(game){
                        FullGameData fullGame = game.value();
                        // Notify UI about the loaded database game
                        m_UI->NotifyGameLoadedFromDatabase(fullGame);
                        m_GameState->BeginDatabaseGame(fullGame);
                        m_AppState = AppState::DatabaseGame; // Switch to in-game state
                        
                    } else {
                        std::cout << "Failed to load game with ID: " << gameId << std::endl;
                    }

                    
                    break;
                }
                case UIAction::Back: 
                    // Clear player names from database screen so they don't appear in network menus
                    settings->m_LocalPlayerName[0] = '\0';
                    settings->m_LocalOpponentName[0] = '\0';
                    m_AppState = AppState::PlayMenu; 
                    break;
                default: break;    
            }
            break;
        case AppState::DatabaseGame:
                    switch(action) {
                        case UIAction::Back:
                    m_AppState = AppState::PlayMenu; // Back to play menu
                    m_GameState->Reset(); // Reset game state
                    // Clear player names from database game so they don't appear in network menus
                    settings->m_LocalPlayerName[0] = '\0';
                    settings->m_LocalOpponentName[0] = '\0';
                    break;
                case UIAction::Resume:
                    m_Clock->Start(); // Falls nötig
                    break;
                case UIAction::Exit:
                    m_AppState = AppState::Exiting;
                    break;
                case UIAction::SaveComment:
                    if (m_UI) {
                        std::optional<CommentData> comment = m_UI->GetLastComment();
                        if(comment.has_value() ) {
                            
                            m_chess_db->storeComment(comment.value());
                        }
                    }
                    break;
                default:
                    // Handle other actions if needed
                    break;
            }
            break;
        case AppState::InGame:
            switch(action) {
                case UIAction::Back:
                    
                    m_GameState->Reset();
                    settings->m_LocalOpponentName[0] = '\0'; // Clear opponent name
                    if(m_NetworkManager && m_NetworkManager->isConnected()) {
                        if (m_NetworkManager->isServer()) {
                            m_AppState = AppState::PlayNetworkHostP2P; // Return to host menu
                        }else {
                            m_AppState = AppState::PlayNetworkJoin; // Return to network menu
                        }
                        m_NetworkManager->disconnect();
                        if(m_UI) m_UI->ResetNetworkState(); // Reset network state in UI
                       
                    } else {
                        m_AppState = AppState::PlayLocalEngine; // Return to main menu
                    }

                    m_GameState->SetGameStarted(false); // Reset game started state
                    m_GameState->SetEnginePosition(); // Reset engine position if applicable
                    m_Clock->Reset(); // Reset the clock
                    m_GameState->SetPlayAgainstEngine(false); // Reset play against engine state
                    m_GameState->SetMate(false); // Reset mate state
                    m_GameState->SetStaleMate(false);
                    m_GameState->SetTimeOut(false); // Reset timeout state

                    break;
                case UIAction::UndoMove: m_GameState->StepBackwards(); break;
                case UIAction::RedoMove: m_GameState->StepForwards(); break;
                case UIAction::NewGame: m_GameState->Reset(); break;
                case UIAction::Exit:
                    m_AppState = AppState::Exiting; // Return to main menu
                    break;
                default: break;
            }
             // If GameState::IsGameOver() becomes true during GameState::Update(),
             // the AppState could be changed here or just before rendering.
             // We added the check after LeftMouseUp, could add it after GSM->Update() too.
            break;

        case AppState::InGameDouble:
            switch(action) {
                case UIAction::Back:
                    m_AppState = AppState::PlayLocalHuman;
                    m_GameState->Reset();
                    break;
                case UIAction::Resume:
                    m_Clock->Start();
                case UIAction::Exit:
                    m_AppState = AppState::Exiting; // Return to main menu
                    break;
                default: break;
            }
            // If GameState::IsGameOver() becomes true during GameState::Update(),
            // the AppState could be changed here or just before rendering.
            // We added the check after LeftMouseUp, could add it after GSM->Update() too.
            break;
        case AppState::GameOverScreen:
            switch(action) {
                case UIAction::Back:
                    settings->m_LocalOpponentName[0] = '\0'; // Clear opponent name

                    m_AppState = AppState::PlayMenu; // Return to main menu after closing dialog
                    if(m_NetworkManager ) {
                        if (m_NetworkManager->isServer()) {
                            m_AppState = AppState::PlayNetworkHostP2P; // Return to host menu
                            if(m_NetworkManager->GetMaxPeers() == 2){
                                m_AppState = AppState::PlayNetworkHostAnalysis; // Return to host analysis menu if max peers is 2
                                settings->m_LocalPlayerName[0] = '\0'; // Clear player name
                            }
                        }else {
                            m_AppState = AppState::PlayNetworkJoin; // Return to network menu
                        }
                        if(m_NetworkManager->isConnected()) m_NetworkManager->disconnect();
                        if(m_UI) m_UI->ResetNetworkState(); // Reset network state in UI
                    }
                   
                    m_GameState->Reset(); // Reset the game state
                    m_GameState->SetGameStarted(false); // Reset game started state
                    m_GameState->SetEnginePosition(); // Reset engine position if applicable
                    m_Clock->Reset(); // Reset the clock
                    m_GameState->SetPlayAgainstEngine(false); // Reset play against engine state
                    m_GameState->SetMate(false); // Reset mate state
                    m_GameState->SetStaleMate(false);
                    m_GameState->SetTimeOut(false); // Reset timeout state

                    break;
                 // Maybe allow "Play Again" action?
                default:
                    // Keep showing dialog until CloseGameOverDialog is received
                    break;
            }
            break;
        case AppState::InGameDoubleNetwork:
            switch(action) {
                case UIAction::Back:
    
                    m_GameState->Reset();
                    settings->m_LocalPlayerName[0] = '\0'; // Clear player name
                    settings->m_LocalOpponentName[0] = '\0'; // Clear opponent name
                    if (m_NetworkManager && m_NetworkManager->isConnected()) {
                        m_NetworkManager->disconnect();
                        if(m_UI) m_UI->ResetNetworkState(); // Reset network state in UI
                    }
                    
                    m_AppState = AppState::PlayNetworkHostAnalysis; // Return to network menu
                    break;
                case UIAction::Exit:
                    m_AppState = AppState::Exiting; // Return to main menu
                    break;
                default: break;
            }
            // If GameState::IsGameOver() becomes true during GameState::Update(),
            // the AppState could be changed here or just before rendering.
            // We added the check after LeftMouseUp, could add it after GSM->Update() too.
            break;
        case AppState::Initializing: break;
        case AppState::Exiting: break;
        default: break;
    }
}












void Application::Mate() {
    
    Colour playerTurn = m_Board.GetPlayerTurn();
    ImVec2 centre = ImGui::GetMainViewport()->GetCenter();
    if (playerTurn == White) {
        ImGui::OpenPopup("Black Wins!");
    } else if (playerTurn == Black) {
        ImGui::OpenPopup("White Wins!");
    }
   
    if (ImGui::IsPopupOpen("Black Wins!")) {
        ImGui::SetNextWindowSize(ImVec2(300, 150));
        if (ImGui::BeginPopupModal("Black Wins!", NULL, 2)) {
            if (ImGui::Button("OK")) {
                ImGui::CloseCurrentPopup();
                m_mate = false;
                m_WhiteTimeLeft = std::chrono::minutes(10);
                m_BlackTimeLeft = std::chrono::minutes(10);
            }
            ImGui::EndPopup();
        }
    }

    if (ImGui::IsPopupOpen("White Wins!")) {
        ImGui::SetNextWindowSize(ImVec2(100, 10));
        if (ImGui::BeginPopupModal("White Wins!", NULL, ImGuiWindowFlags_NoResize)) {       
            if (ImGui::Button("OK")) {
                ImGui::CloseCurrentPopup();
                m_mate = false;
                m_WhiteTimeLeft = std::chrono::minutes(10);
                m_BlackTimeLeft = std::chrono::minutes(10);
            }
            ImGui::EndPopup();
        }
    }    
}

void Application::Stalemate() {
    ImGui::OpenPopup("Stalemate!");
    if (ImGui::IsPopupOpen("Stalemate!")) {
        ImGui::SetNextWindowSize(ImVec2(300, 150));
        if (ImGui::BeginPopupModal("Stalemate!", NULL, 2)) {
            if (ImGui::Button("OK")) {
                ImGui::CloseCurrentPopup();
                m_staleMate = false;
            }
            ImGui::EndPopup();
        }
    }
}

