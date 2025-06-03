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

#include "WindowManager.h"
#include "UIManager.h"
#include "GameStateManager.h"
#include "ClockManager.h"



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




    m_GameState = std::make_unique<GameStateManager>(m_Engine.get());
    m_UI = std::make_unique<UIManager>(m_WindowManager.get(), m_GameState.get(), m_Engine.get());
    m_UI->Init();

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
                    return;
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
                    m_GameState->ApplyNetworkMove(start, destination, promotion);
                } else {
                    std::cerr << "Invalid squares in move: " << moveStr << std::endl;
                }
            };
            
            m_NetworkManager->onStatusUpdate = [this](const std::string& message, bool isError) {
                std::cout << "Network status: " << message << std::endl;
                // Update UI status - use server status for server messages, regular status for client messages
                if (m_UI) {
                    if (m_NetworkManager->isServer() && message.find("Server started on") != std::string::npos) {
                        // This is a server startup message - use separate server status
                        m_UI->UpdateServerStatus(message, isError);
                    } else {
                        // This is a regular network status message
                        m_UI->UpdateNetworkStatus(message, isError);
                    }
                }
            };
            
            m_NetworkManager->onConnected = [this]() {
                std::cout << "Network connected!" << std::endl;
                // Update UI connection state
                if (m_UI) {
                    m_UI->SetNetworkConnected(true);
                    // For server: don't override the "Server started on [IP]" message
                    // For client: show connected message
                    if (!m_NetworkManager->isServer()) {
                        m_UI->UpdateNetworkStatus("Connected successfully", false);
                    }
                }
            };
            
            m_NetworkManager->onDisconnected = [this]() {
                std::cout << "Network disconnected!" << std::endl;
                // Update UI connection state
                if (m_UI) {
                    m_UI->SetNetworkConnected(false);
                    // For server: preserve the server status, just update connection status
                    // For client: show disconnected message
                    if (!m_NetworkManager->isServer()) {
                        m_UI->UpdateNetworkStatus("Disconnected", false);
                    }
                }
            };
            
            // Add callback for when opponent starts game
            m_NetworkManager->onGameStartReceived = [this]() {
                std::cout << "Game start signal received!" << std::endl;
                // The other player clicked "Start Game", so we should also start
                if (m_AppState == AppState::HostScreen || m_AppState == AppState::JoinScreen) {
                    m_GameState->Reset();
                    
                    // Set player colors - host is white, client is black (temporary solution)
                    m_GameState->SetPlayAgainstEngine(false);
                    
                    // Determine board rotation based on role
                    bool shouldRotate = false; // Default for host (white)
                    if (m_AppState == AppState::JoinScreen) {
                        shouldRotate = true; // Client plays as black
                    }
                    
                    m_UI->SetBoardRotation(shouldRotate);
                    
                    m_AppState = AppState::InGame;
                }
            };
            
            // Set NetworkManager reference in UIManager for accessing client IP
            m_UI->SetNetworkManager(m_NetworkManager.get());
        }
    }

    m_AppState  = AppState::MainMenu;

    


    
   
    //Renderer::Init(glm::ortho(-8.0f, 8.0f, -4.5f, 4.5f), Resources::Shaders::VERTEX_SHADER, Resources::Shaders::FRAGMENT_SHADER); // Initialize the renderer with an orthographic projection and shaders
    
    FramebufferSpecification spec = {width, height}; // Create a framebuffer specification object with the specified width and height
    m_ChessViewport = std::make_shared<Framebuffer>(spec); // Create a framebuffer for the chess viewport with the specified dimensions
    m_ChessViewport2 = std::make_shared<Framebuffer>(spec);
}

Application::~Application() {
    if (m_Engine) m_Engine->Stop();
    s_Instance = nullptr;
}


void Application::Run() {
    m_Running = true;
    
    while (m_Running && !m_WindowManager->ShouldClose()) {
        
        // Update network manager every frame
        if (m_NetworkManager) {
            m_NetworkManager->update();
        }
        
        UIAction requestedAction = m_UI->Draw(m_AppState);
        HandleUIAction(requestedAction);
        
        if(m_AppState == AppState::InGame) m_GameState->Update();
        else if(m_AppState == AppState::GameOverScreen);
        else if (m_AppState == AppState::Exiting) m_Running = false;

        m_WindowManager->SwapBuffers();
        m_WindowManager->PollEvents();
    }
}

void Application::Init() {
    
}



void Application::InitializeEngine() {

    
    char exePath[PATH_MAX];
    
    #ifdef _WIN32
    
    #else
    
    ssize_t count = readlink("/proc/self/exe", exePath, PATH_MAX);
    std::filesystem::path executablePath;
    if (count != -1) {
        executablePath = std::filesystem::path(std::string(exePath, count));
        // Go to parent directory of executable
        executablePath = executablePath.parent_path().parent_path();
    } else {
        std::cerr << "Warning: Could not determine executable path\n";
        executablePath = std::filesystem::current_path();
    }
    
    std::filesystem::path enginePath = executablePath / "engines/stockfish";
    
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
    
    #endif
}


void Application::OnMouseButton(int button, int action, int mods) {
    ImGuiIO& io = ImGui::GetIO();
    /*if (io.WantCaptureMouse) {
        return; // ImGui handled the mouse event
    }*/

    if(m_AppState == AppState::InGame || m_AppState == AppState::Analyzing){
        // In network game, check if it's this player's turn
        if (m_NetworkManager && m_NetworkManager->isConnected()) {
            Colour currentTurn = m_GameState->GetBoard().GetPlayerTurn();
            bool isMyTurn = (m_NetworkManager->isServer() && currentTurn == Colour::White) || 
                            (!m_NetworkManager->isServer() && currentTurn == Colour::Black);
            
            if (!isMyTurn) {
                // Not this player's turn in network game
                return;
            }
        }
        
        if (button == GLFW_MOUSE_BUTTON_LEFT) {
            bool boardRotated = m_UI->IsBoardRotated();
            if (action == GLFW_PRESS) {
                m_GameState->LeftMouseDown(m_BoardMousePosition, boardRotated);
            } else if (action == GLFW_RELEASE) {
                bool movePerformed = m_GameState->LeftMouseUp(m_BoardMousePosition, boardRotated);
                if(movePerformed){
                    // Send move over network if in a network game
                    if (m_NetworkManager && m_NetworkManager->isConnected()) {
                        // Get the last move from the game state and send it
                        const Move& lastMove = m_GameState->GetLastMove();
                        std::string moveStr = lastMove.ToString();
                        m_NetworkManager->sendMove(moveStr);
                    }
                    
                    m_UI->OnSuccessfulMove();
                    if(m_GameState->IsGameOver()){
                        m_AppState = AppState::GameOverScreen;
                    }
                }
            }
        } else if (button == GLFW_MOUSE_BUTTON_RIGHT) {
            m_GameState->CancelSelection();
        }
    }
    
   
}

void Application::HandleUIAction(UIAction action) {
    switch (m_AppState) {
        case AppState::MainMenu:
            switch (action) {
                case UIAction::Play: m_AppState = AppState::PlayMenu; break;
                case UIAction::Options: m_AppState = AppState::OptionsScreen; break;
                case UIAction::Credits: m_AppState = AppState::CreditsScreen; break;
                case UIAction::ExitApp: m_AppState = AppState::Exiting; break;
                default: break;
            }
            break;
        case AppState::PlayMenu:
            switch (action) {
                case UIAction::PlayAgainstHuman: m_AppState = AppState::PlayAgainstHumanScreen; break;
                case UIAction::PlayAgainstEngine: m_AppState = AppState::PlayAgainstEngineScreen; break;
                case UIAction::Quizzes: m_AppState = AppState::QuizzesScreen; break;
                case UIAction::AnalyzeGames: m_AppState = AppState::AnalyzeGamesScreen; break;
                case UIAction::Back: m_AppState = AppState::MainMenu; break;
                default: break;
            }
            break;
        case AppState::OptionsScreen:
            switch(action) {
                case UIAction::Back: 
                case UIAction::BackFromOptions: 
                    m_AppState = AppState::MainMenu; 
                    break;
                case UIAction::ApplySettings: 
                    // Settings are already applied in real-time through the UI
                    // Could add additional logic here if needed (save to file, etc.)
                    std::cout << "Settings applied!" << std::endl;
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
        case AppState::PlayAgainstHumanScreen:
            switch(action) {
                case UIAction::LocalGame: m_AppState = AppState::PlayAgainstHumanLocalScreen; break;
                case UIAction::NetworkGame: m_AppState = AppState::PlayAgainstHumanNetworkScreen; break;
                case UIAction::Back: m_AppState = AppState::PlayMenu; break;
                default: break;
            }
            break;

        case AppState::PlayAgainstHumanLocalScreen:
            switch(action) {
                case UIAction::Back: m_AppState = AppState::PlayAgainstHumanScreen; break;
                case UIAction::StartGame: m_AppState = AppState::InGame; break;
                default: break;
            }
            break;



        case AppState::PlayAgainstHumanNetworkScreen:
            switch(action) {
                case UIAction::Back: m_AppState = AppState::PlayAgainstHumanScreen; break;
                case UIAction::JoinGame: m_AppState = AppState::JoinScreen; break;
                case UIAction::HostGame: m_AppState = AppState::HostScreen; break;
                default: break;
            }
            break;
        
        case AppState::HostScreen:
            switch(action) {
                case UIAction::Back: 
                    if (m_NetworkManager && m_NetworkManager->isServer()) {
                        m_NetworkManager->disconnect();
                    }
                    m_AppState = AppState::PlayAgainstHumanNetworkScreen; 
                    break;
                case UIAction::StartServer:
                    if (m_NetworkManager) {
                        int port = m_UI->m_NetworkPort; // Get port from UI
                        m_NetworkManager->startServer(port);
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
                        m_NetworkManager->sendGameStart();
                        
                        // Set up the game
                        m_GameState->Reset();
                        m_GameState->SetPlayAgainstEngine(false);
                        
                        // Set board rotation - host plays as white
                        m_UI->SetBoardRotation(false);
                        
                        m_AppState = AppState::InGame;
                    }
                    break;
                default: break;
            }
            break;
        case AppState::JoinScreen:
            switch(action) {
                case UIAction::Back: 
                    if (m_NetworkManager && m_NetworkManager->isConnected()) {
                        m_NetworkManager->disconnect();
                    }
                    m_AppState = AppState::PlayAgainstHumanNetworkScreen; 
                    break;
                case UIAction::ConnectToServer:
                    if (m_NetworkManager) {
                        std::string ip = m_UI->m_NetworkIP;     // Get IP from UI
                        int port = m_UI->m_NetworkPort;         // Get port from UI
                        m_NetworkManager->connectToServer(ip, port);
                    }
                    break;
                case UIAction::DisconnectFromServer:
                    if (m_NetworkManager) {
                        m_NetworkManager->disconnect();
                    }
                    break;
                case UIAction::StartNetworkGame:
                    // Both host and client can start the game when ready
                    if (m_NetworkManager && m_NetworkManager->isConnected()) {
                        // Send game start signal to host
                        m_NetworkManager->sendGameStart();
                        
                        // Set up the game
                        m_GameState->Reset();
                        m_GameState->SetPlayAgainstEngine(false);
                        
                        // Set board rotation - client plays as black
                        m_UI->SetBoardRotation(true);
                        
                        m_AppState = AppState::InGame;
                    }
                    break;
                default: break;
            }
            break;
        case AppState::PlayAgainstEngineScreen:
            switch(action) {
                case UIAction::Back: m_AppState = AppState::PlayMenu; break;
                case UIAction::StartGame: m_AppState = AppState::InGame; break;
                default: break;
            }
            break;
        case AppState::QuizzesScreen:
            switch(action) {
                case UIAction::Back: m_AppState = AppState::PlayMenu; break;
                default: break;
            }
            break;
        case AppState::AnalyzeGamesScreen:
            switch(action) {
                case UIAction::Back: m_AppState = AppState::PlayMenu; break;
                default: break;
            }
            break;
        case AppState::InGame:
            switch(action) {
                case UIAction::Back: m_AppState = AppState::MainMenu; m_GameState->Reset(); break;
                case UIAction::UndoMove: m_GameState->StepBackwards(); break;
                case UIAction::RedoMove: m_GameState->StepForwards(); break;
                case UIAction::NewGame: m_GameState->Reset(); break;
                default: break;
            }
             // If GameState::IsGameOver() becomes true during GameState::Update(),
             // the AppState could be changed here or just before rendering.
             // We added the check after LeftMouseUp, could add it after GSM->Update() too.
            break;
        case AppState::GameOverScreen:
            switch(action) {
                case UIAction::CloseGameOverDialog:
                    m_AppState = AppState::MainMenu; // Return to main menu after closing dialog
                    m_GameState->Reset(); // Reset the game state
                    break;
                 // Maybe allow "Play Again" action?
                default:
                    // Keep showing dialog until CloseGameOverDialog is received
                    break;
            }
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

