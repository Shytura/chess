#include "Application.h"
#include "Resources.h"
#include "Chess/Board.h"
#include "Graphics/DebugContext.h"
#include "Graphics/Renderer.h"
#include "Graphics/Texture.h"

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
    Renderer::Init(
        glm::ortho(
            0.0f, (float)width,
            0.0f, (float)height
        ),
        Resources::Shaders::VERTEX_SHADER,
        Resources::Shaders::FRAGMENT_SHADER
    );

    m_GameState = std::make_unique<GameStateManager>(m_Engine.get());
    m_UI = std::make_unique<UIManager>(m_WindowManager.get(), m_GameState.get(), m_Engine.get());
    m_UI->Init();

    m_AppState  = AppState::MainMenu;

    


    
   
    //Renderer::Init(glm::ortho(-8.0f, 8.0f, -4.5f, 4.5f), Resources::Shaders::VERTEX_SHADER, Resources::Shaders::FRAGMENT_SHADER); // Initialize the renderer with an orthographic projection and shaders
    
    FramebufferSpecification spec = {width, height}; // Create a framebuffer specification object with the specified width and height
    m_ChessViewport = std::make_shared<Framebuffer>(spec); // Create a framebuffer for the chess viewport with the specified dimensions
}

Application::~Application() {
    if (m_Engine) m_Engine->Stop();
    s_Instance = nullptr;
}


void Application::Run() {
    m_Running = true;
    
    while (m_Running && !m_WindowManager->ShouldClose()) {
        
        
        UIAction requestedAction = m_UI->Draw(m_AppState);
        HandleUIAction(requestedAction);

       

        

        

        //m_UI->RenderFrame();
        
        if(m_AppState == AppState::InGame){
            m_GameState->Update();
        } else if (m_AppState == AppState::GameOverScreen){
            //
        } else if (m_AppState == AppState::Exiting){
            m_Running = false;
        }  

        m_WindowManager->SwapBuffers();
        m_WindowManager->PollEvents();
    }
}



void Application::Init() {
    
}


void Application::InitializeEngine() {
    char exePath[PATH_MAX];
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
    
        
}


void Application::OnMouseButton(int button, int action, int mods) {
    ImGuiIO& io = ImGui::GetIO();
    /*if (io.WantCaptureMouse) {
        return; // ImGui handled the mouse event
    }*/

    if(m_AppState == AppState::InGame || m_AppState == AppState::Analyzing){
        if (button == GLFW_MOUSE_BUTTON_LEFT) {
            bool boardRotated = m_UI->IsBoardRotated();
            if (action == GLFW_PRESS) {
                m_GameState->LeftMouseDown(m_BoardMousePosition, boardRotated);
            } else if (action == GLFW_RELEASE) {
                bool movePerformed = m_GameState->LeftMouseUp(m_BoardMousePosition, boardRotated);
                if(movePerformed){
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
                case UIAction::StartGame:
                    m_AppState = AppState::GameSubMenu; break;
                case UIAction::Options:
                    m_AppState = AppState::OptionsScreen; break;
                case UIAction::Credits:
                    m_AppState = AppState::CreditsScreen; break;
                case UIAction::ExitApp:
                    m_AppState = AppState::Exiting; break;
                default:
                    break;
            }
            break;

        case AppState::GameSubMenu:
            switch (action) {
                case UIAction::SelectPlay:
                    m_AppState = AppState::InGame;
                    m_GameState->Reset(); // Start a new standard game
                    m_GameState->SetPlayAgainstEngine(true); // Example: Default to play vs engine
                    m_GameState->SetEngineAnalyzing(true); // Not in pure analysis mode
                    // Set bot color/depth if needed
                    // printf("App: Selected Play, transitioning to InGame\n");
                    break;
                case UIAction::SelectAnalyze:
                    m_AppState = AppState::InGame; // Or AppState::AnalyzeState if distinct
                    m_GameState->Reset(); // Reset board to start position for analysis
                    m_GameState->SetPlayAgainstEngine(false); // No player vs engine game
                    m_GameState->SetEngineAnalyzing(true); // Turn on engine analysis
                    // printf("App: Selected Analyze, transitioning to InGame (Analysis)\n");
                    break;
                case UIAction::SelectQuiz:
                    // m_appState = AppState::QuizScreen; // Example new state
                    // Load quiz data, initialize quiz state
                    // printf("App: Selected Quiz, transitioning to Quiz state\n");
                    break;
                case UIAction::BackToMainMenu:
                    m_AppState = AppState::MainMenu;
                    // Optional: Perform actions related to exiting GameSubMenu
                    break;
                default:
                    break; // Ignore unrelated actions
            }
            break;

        case AppState::InGame:
             // Actions triggered *from within* the InGame UI (e.g., buttons on a control panel)
             switch(action) {
                case UIAction::BackFromGame:
                     m_AppState = AppState::MainMenu; // Go back to menu
                     // Optional: Reset or save game state
                     m_GameState->Reset(); // Example: Reset game when leaving
                     break;
                 /*case UIAction::ShowSettings:
                      m_UI->ShowSettingsPanel(true); // Tell UIManager to show the panel
                      break;
                 case UIAction::ShowFEN:
                      m_UI->ShowFENPanel(true);
                      break;
                  case UIAction::ShowEngine:
                      m_UI->ShowEnginePanel(true);
                      break;
                  case UIAction::ShowGameControl:
                      m_UI->ShowGameControlPanel(true);
                      break;
                  case UIAction::ShowDatabase:
                      m_UI->ShowDatabasePanel(true);
                      break;*/
                 // Handle Undo, Redo, New Game etc. actions if they come via UIAction
                case UIAction::UndoMove: m_GameState->StepBackwards(); break;
                case UIAction::RedoMove: m_GameState->StepForwards(); break;
                case UIAction::NewGame: m_GameState->Reset(); break;
                
                default:
                    // Ignore actions not relevant to InGame state
                    break;
             }
             // If GameState::IsGameOver() becomes true during GameState::Update(),
             // the AppState could be changed here or just before rendering.
             // We added the check after LeftMouseUp, could add it after GSM->Update() too.
            break;

        case AppState::OptionsScreen:
            switch(action) {
                case UIAction::BackFromOptions: m_AppState = AppState::MainMenu; break;
                // case UIAction::ApplySettings: m_SettingsManager->Apply(...); break; // Example
                default: break;
            }
            break;

        case AppState::CreditsScreen:
             switch(action) {
                case UIAction::BackFromCredits: m_AppState = AppState::MainMenu; break;
                default: break;
            }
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

        case AppState::Initializing:
             // Maybe handle a "Skip Loading" action?
            break;
        case AppState::Exiting:
            // No actions expected here, just waiting for the loop to end.
            break;
        default:
            // Handle unexpected states
            break;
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

