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
        float deltaTime = 0.0f;
        m_UI->RenderFrame();
        m_GameState->Update();
        m_WindowManager->SwapBuffers();
        m_WindowManager->PollEvents();
    }
}



void Application::Init() {
    
}



void Application::InitializeEngine() {
    #ifdef _WIN32
    #else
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
        } catch (const EngineNotReady& e) {
            std::cerr << "Failed to initialize engine: " << e.what() << "\n";
        }
    }else {
        std::cerr << "Engine not found at: " << enginePath << "\n";
    }
    
    #endif
}


void Application::OnMouseButton(int button, int action, int mods) {
    if (button == GLFW_MOUSE_BUTTON_LEFT) {
        bool boardRotated = m_UI->IsBoardRotated();
        if (action == GLFW_PRESS) {
            m_GameState->LeftMouseDown(m_BoardMousePosition, boardRotated);
        } else if (action == GLFW_RELEASE) {
            bool movePerformed = m_GameState->LeftMouseUp(m_BoardMousePosition, boardRotated);
            if(movePerformed) m_UI->OnSuccessfulMove();
        }
    } else if (button == GLFW_MOUSE_BUTTON_RIGHT) {
        m_GameState->CancelSelection();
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

