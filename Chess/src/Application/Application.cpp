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

//#define DELAYFRAMES 10 //fixes the problem depth = maxdepth
//#define GetCentre GetCenter

//using my_type_ms = std::chrono::duration<int, std::ratio<1, 1000>>;


Application* Application::s_Instance = nullptr; 

Application::Application(uint32_t width, uint32_t height, const std::string& name){
    if (!s_Instance) s_Instance = this;

    m_WindowManager = std::make_unique<WindowManager>(width, height, name);
    if (!m_WindowManager) {
        std::cout << "Could not initialize GLFW!\n"; //Failed to init GLFW
        return;
    }
    
    
    
    // Look for engine relative to executable
    //std::filesystem::path enginePath = executablePath / "../Engines/stockfish";
    
    InitializeEngine();


    //const std::filesystem::__cxx11::path enginePath = "/home/et/Dokumente/Uni/Semester 4/Softwaretechnik/chess/Engines/stockfish";
    //InitializeEngine(enginePath);

    m_ChessViewportSize = glm::vec2(width, height);  

    //Renderer::Init(glm::ortho(-8.0f, 8.0f, -4.5f, 4.5f), Resources::Shaders::VERTEX_SHADER, Resources::Shaders::FRAGMENT_SHADER); // Initialize the renderer with an orthographic projection and shaders
    Renderer::Init(
        glm::ortho(
            0.0f, (float)m_WindowManager->GetProperties().Width,
            0.0f, (float)m_WindowManager->GetProperties().Height
        ),
        Resources::Shaders::VERTEX_SHADER,
        Resources::Shaders::FRAGMENT_SHADER
    );

    
    m_GameState->Init();
    m_UI->Init();
    

    FramebufferSpecification spec; // Create a framebuffer specification object
    spec.Width = m_WindowManager->GetProperties().Width; // Set the width of the framebuffer to the window width
    spec.Height = m_WindowManager->GetProperties().Height; // Set the height of the framebuffer to the window height
    m_ChessViewport = std::make_shared<Framebuffer>(spec); // Create a framebuffer for the chess viewport with the specified dimensions
}

Application::~Application() {
    if (m_Engine){
        m_Engine->Stop();
    }
    s_Instance = nullptr;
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

void Application::Run() {
    m_Running = true;
    
    while (m_Running && !m_WindowManager->ShouldClose()) {
        float deltaTime = 0.0f;
        m_UI->RenderFrame();
        m_GameState->Update(deltaTime);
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
                
                m_BestContinuation = c;
                Board moveTranslator(m_GameState->GetBoard());
                std::ostringstream continuationText;
                for (LongAlgebraicMove m : m_BestContinuation.Continuation)
                    continuationText << m.ToString() <<  " ";  

                m_BestContinuationAlgebraicMoves = continuationText.str();
            });
        } catch (const EngineCreationFailure& e) {
            std::cerr << "Failed to create engine: " << e.what() << "\n";
        } catch (const EngineNotReady& e) {
            std::cerr << "Failed to initialize engine: " << e.what() << "\n";
        }
    }else {
        std::cerr << "Engine not found at: " << enginePath << "\n";
    }
    m_GameState = std::make_unique<GameStateManager>(m_Engine.get());
    m_UI = std::make_unique<UIManager>(m_WindowManager.get(), m_GameState.get(), m_Engine.get());
        
}

