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

#define DELAYFRAMES 10 //fixes the problem depth = maxdepth
#define GetCentre GetCenter

//using my_type_ms = std::chrono::duration<int, std::ratio<1, 1000>>;


Application* Application::s_Instance = nullptr; 

Application::Application(uint32_t width, uint32_t height, const std::string& name):
    m_WindowManager(std::make_unique<WindowManager>(width, height, name)),
    m_GameState(std::make_unique<GameStateManager>()),
    m_UI(std::make_unique<UIManager>(m_WindowManager.get(), m_GameState.get()))
    
    {
        const std::filesystem::__cxx11::path enginePath = "/home/et/Dokumente/Uni/Semester 4/Softwaretechnik/chess/Engines/stockfish";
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
            }
            catch (...) {
                ImGui::OpenPopup("Failed to create engine");
            }
        }
        


    m_ChessViewportSize = glm::vec2(width, height);

    if (!s_Instance)
        s_Instance = this;//apply this instance as singelton instance if there is no other instance present

     // Initialize the window manager with the specified width, height, and name
    
    if (!m_WindowManager) {
        std::cout << "Could not initialize GLFW!\n"; //Failed to init GLFW
        return;
    }
    /*
#if _DEBUG
    glfwWindowHint(GLFW_CONTEXT_DEBUG, true);
#endif

    // Create a windowed mode window and its OpenGL context
    m_Window = glfwCreateWindow(width, height, name.c_str(), NULL, NULL);
    if (!m_Window) {
        std::cout << "Could not create window!\n"; // Failed to create window
        glfwTerminate(); // Terminate GLFW
        return;
    }

    
    glfwMakeContextCurrent(m_Window);
    glfwSwapInterval(1);
    
    glfwSetWindowCloseCallback(m_Window, [](GLFWwindow* window)
    {
        Get().OnWindowClose();
    });

    glfwSetWindowSizeCallback(m_Window, [](GLFWwindow* window, int width, int height)
    {
        Get().OnWindowResize(width, height); // Call OnWindowResize when the window is resized
    });

    glfwSetKeyCallback(m_Window, [](GLFWwindow* window, int key, int scancode, int action, int mods)
    {
        Get().OnKeyPressed(key, scancode, action, mods); // Call OnKeyPressed when a key is pressed
    });

    glfwSetMouseButtonCallback(m_Window, [](GLFWwindow* window, int button, int action, int mods)
    {
        Get().OnMouseButton(button, action, mods); // Call OnMouseButton when a mouse button is pressed
    });
    
    gladLoadGLLoader((GLADloadproc)glfwGetProcAddress); // Load OpenGL functions using the GLFW loader
    
#if _DEBUG
    // Initialize the debug context if in debug mode
    DebugContext::Init();
#endif
    
    IMGUI_CHECKVERSION();
    ImGui::CreateContext(); // Setup ImGui context
    ImGui_ImplGlfw_InitForOpenGL(m_Window, true); // Initialize ImGui for GLFW backend (window management, evnets)
    ImGui_ImplOpenGL3_Init("#version 450"); // Initialize ImGui for OpenGL 3 backend (raw rendering layer)
    */
}

Application::~Application() {
    s_Instance = nullptr;
    /*ImGui_ImplOpenGL3_Shutdown(); // Shutdown ImGui OpenGL3 backend
    ImGui_ImplGlfw_Shutdown(); // Shutdown ImGui GLFW backend
    ImGui::DestroyContext(); // Destroy ImGui context
    glfwTerminate(); // Terminate GLFW*/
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
    Init();
    ImGuiIO &io = ImGui::GetIO();

    //io.IniFilename = "/home/et/Dokumente/Uni/Semester 4/Sof".string().c_str();
    
    //////////////// WINDOW CONFIGURATION //////////////////
    std::string filePath = __FILE__;



    /////////////////////////////////////// Configuration load ///////////////////////////////////////
    /*std::string filePath = __FILE__;
    #ifdef _WIN32
        
        std::string programPath = filePath.substr(0, filePath.find_last_of("\\"));
        programPath = programPath.substr(0, programPath.find_last_of("\\"));
        programPath = programPath.substr(0, programPath.find_last_of("\\"));
        std::string iniPath = programPath + "\\default.ini";
    #elif defined(_WIN64)
        std::string programPath = filePath.substr(0, filePath.find_last_of("\\"));
        programPath = programPath.substr(0, programPath.find_last_of("\\"));
        programPath = programPath.substr(0, programPath.find_last_of("\\"));
        std::string iniPath = programPath + "\\default.ini";
    #else
        std::string programPath = filePath.substr(0, filePath.find_last_of("/"));
        programPath = programPath.substr(0, programPath.find_last_of("/"));
        programPath = programPath.substr(0, programPath.find_last_of("/"));
        std::string iniPath = programPath + "/default.ini";
    #endif
    fprintf(stdout, "%s", iniPath.c_str());

    ImGui::LoadIniSettingsFromDisk(iniPath.c_str());*/
    //&& !m_WindowManager->ShouldClose()
    while (m_Running ) {
        
        auto now = std::chrono::high_resolution_clock::now();
        float deltaTime = std::chrono::duration<float>(now - lastFrame).count();
        lastFrame = now;


        m_UI->RenderFrame();
        m_GameState->Update(deltaTime);
        
        //m_Clock->Update();

       

        ////////////////////Rendering////////////////////////////////////////////////////
        //ImGui_ImplOpenGL3_NewFrame(); // prepare OpenGL3 backend for new ImGui Frame
        //ImGui_ImplGlfw_NewFrame(); //prepare Glfw backend for new ImGui Frame
        //ImGui::NewFrame(); // Start a new ImGui frame
        //RenderImGui(); //Create ImGui UI Structure
        //ImGui::Render(); //Internal "prerendering" of new Frame
        //ImGui_ImplOpenGL3_RenderDrawData(ImGui::GetDrawData()); // Render ImGui draw data using OpenGL3 to backbbuffer
        
        m_WindowManager->SwapBuffers();
        m_WindowManager->PollEvents();
        
        //glfwSwapBuffers(m_Window); // Swap front and back buffers
        //////////////////////////////////////////////////////////////////////////////////////
        
        //glfwPollEvents(); // Poll for and process events

        ///////////////////////////////////ENGINE STUFF//////////////////////////////////////
        
        
        /*if(!m_RunningEngine)UpdateClock();
        Colour playerTurn = m_Board.GetPlayerTurn();
        if(m_playAgainstEngine) m_KingCheck = m_Board.GetKingCheck(playerTurn);
        if (m_playAgainstEngine && ( playerTurn == m_botColour )) {
            
            if (m_IsMovePerformed >= DELAYFRAMES) { //read define
                botMove();
                m_IsMovePerformed = 0;  //reset
            }
            m_IsMovePerformed++;
        }*/
        /////////////////////////////////////////////////////////////////////////////////////
    }
}

/**
 * @brief Converts a hexadecimal color value to a normalized RGBA color.
 *
 * This function takes a 32-bit unsigned integer representing a color in hexadecimal format
 * (0xRRGGBBAA) and converts it to a normalized RGBA color vector.
 *
 * @param colour The hexadecimal color value (0xRRGGBBAA).
 * @return A glm::vec4 containing the normalized RGBA color components.
 */
/*static glm::vec4 HexToColour(uint32_t colour) {
    static constexpr float normalise = 1.0f / 255.0f;
    uint8_t r = (colour & 0xff000000) >> 24;
    uint8_t g = (colour & 0x00ff0000) >> 16;
    uint8_t b = (colour & 0x0000ff00) >> 8;
    uint8_t a = (colour & 0x000000ff);
    return glm::vec4{ r, g, b, a } * normalise;
}*/

/*std::shared_ptr<SubTexture> Application::GetChessSprite(Piece p) {
    switch (p) {
    case WhitePawn:   return m_ChessPieceSprites[11];
    case WhiteKnight: return m_ChessPieceSprites[9];
    case WhiteBishop: return m_ChessPieceSprites[8];
    case WhiteRook:   return m_ChessPieceSprites[10];
    case WhiteQueen:  return m_ChessPieceSprites[7];
    case WhiteKing:   return m_ChessPieceSprites[6];
    case BlackPawn:   return m_ChessPieceSprites[5];
    case BlackKnight: return m_ChessPieceSprites[3];
    case BlackBishop: return m_ChessPieceSprites[2];
    case BlackRook:   return m_ChessPieceSprites[4];
    case BlackQueen:  return m_ChessPieceSprites[1];
    case BlackKing:   return m_ChessPieceSprites[0];
    case None:        return nullptr;
    }
    
    throw std::runtime_error("Invalid Piece enum!");
}*/

void Application::Init() {
    //Renderer::Init(glm::ortho(-8.0f, 8.0f, -4.5f, 4.5f), Resources::Shaders::VERTEX_SHADER, Resources::Shaders::FRAGMENT_SHADER); // Initialize the renderer with an orthographic projection and shaders
    Renderer::Init(
        glm::ortho(0.0f, (float)m_WindowManager->GetProperties().Width, 0.0f, (float)m_WindowManager->GetProperties().Height),
        Resources::Shaders::VERTEX_SHADER,
        Resources::Shaders::FRAGMENT_SHADER
    );

    
    m_GameState->Init();
    m_UI->Init();
    
    /*ImGuiIO& io = ImGui::GetIO(); (void)io; // Get the ImGui IO object and cast to void to avoid unused variable warning
    //io.ConfigFlags |= ImGuiConfigFlags_DockingEnable; // Enable docking in ImGui
    //io.ConfigFlags |= ImGuiConfigFlags_NavEnableKeyboard; // Enable keyboard navigation in ImGui
    
    ImFontConfig fontConfig; // Create a font configuration object
    fontConfig.FontDataOwnedByAtlas = false; // Specify that the font data is not owned by the ImGui font atlas

    void* font = (void*)Resources::Fonts::Roboto::ROBOTO_REGULAR; // Get a pointer to the Roboto Regular font data
    int32_t fontSize = sizeof(Resources::Fonts::Roboto::ROBOTO_REGULAR); // Get the size of the Roboto Regular font data
    io.FontDefault = io.Fonts->AddFontFromMemoryTTF(font, fontSize, 20.0f, &fontConfig); // Add the font to ImGui and set it as the default font
    
    // Check if the ImGui settings file exists
    f (!std::filesystem::exists("imgui.ini"))
        // If the settings file does not exist, load default settings from memory
        ImGui::LoadIniSettingsFromMemory(Resources::DEFAULT_IMGUI_INI);
    
    //ImGui::StyleColorsDark(); // Set the ImGui style to a dark theme
    
    ImGuiStyle& style = ImGui::GetStyle();
    style.WindowMenuButtonPosition = ImGuiDir_None; // Remove the menu button from the window title bar
    style.GrabRounding = 4.0f; // Set the rounding radius for grab corners
    style.WindowRounding = 4.0f; // Set the rounding radius for window corners
    style.FrameRounding = 4.0f; // Set the rounding radius for frame corners
    style.WindowBorderSize = 0.0f; // Set the border size for windows to 0 (no border)
    style.PopupBorderSize = 0.0f; // Set the border size for popups to 0 (no border)
    style.ChildBorderSize = 0.0f; // Set the border size for child windows to 0 (no border)
    style.WindowMinSize = { 200.0f, 200.0f }; // Set the minimum size for windows

    //std::shared_ptr<Texture> chessPieces = std::make_shared<Texture>(Resources::Textures::CHESS_PIECES, sizeof(Resources::Textures::CHESS_PIECES)); // Load the chess pieces texture from resources

    const float tileSize = (float)chessPieces->GetWidth() / 6.0f; // Calculate the size of each tile in the chess pieces texture
    for (int y = 0; y < 2; y++) // Loop through the rows of the chess pieces texture
        for (int x = 0; x < 6; x++) // Loop through the columns of the chess pieces texture
            m_ChessPieceSprites[y * 6 + x] = std::make_shared<SubTexture>(chessPieces, glm::vec2(x, y), glm::vec2(tileSize)); // Create a subtexture for each chess piece and store it in the array
    
    m_DarkSquareColour = HexToColour(0x532A00FF); // Set the color for dark squares on the chessboard
    m_LightSquareColour = HexToColour(0xFFB160FF); // Set the color for light squares on the chessboard
    m_LegalMoveColour = { 1.0f, 0.0f, 1.0f, 0.5f }; // Set the color for legal move indicators
    m_BackgroundColour = { 0.2f, 0.2f, 0.2f, 1.0f }; // Set the background color for the application
    m_KingCheckColour = { 1.0f, 0.0f, 0.0f, 0.5f }; // Set the check color to red
    
    m_BoardFEN = Board::StartFen; // Initialize the board FEN string with the starting position
    m_BoardFEN.resize(100); // Resize the FEN string to accommodate up to 100 characters 
    m_BoardFENprev.push_back(m_BoardFEN);
    m_BoardFENidx = 0;*/
    
    FramebufferSpecification spec; // Create a framebuffer specification object
    spec.Width = m_WindowManager->GetProperties().Width; // Set the width of the framebuffer to the window width
    spec.Height = m_WindowManager->GetProperties().Height; // Set the height of the framebuffer to the window height
    m_ChessViewport = std::make_shared<Framebuffer>(spec); // Create a framebuffer for the chess viewport with the specified dimensions
    

    //////////////////////CHESS CLOCK STUF///////////////////////////////////
    /*m_WhiteTimeLeft = std::chrono::minutes(10);
    m_BlackTimeLeft = std::chrono::minutes(10);
    m_WhiteStartTime = std::chrono::high_resolution_clock::now();
    m_BlackStartTime = std::chrono::high_resolution_clock::now();*/
}

void Application::RenderImGui() {
    //static bool s_ShowSettingsWindow = true; // Boolean flag to show/hide the settings window
    //static bool s_ShowFENWindow = true;      // Boolean flag to show/hide the FEN window
    //static bool s_ShowEngineWindow = true;   // Boolean flag to show/hide the engine window
    //static bool s_ShowGameControlWindow = true; 
    //static bool s_ShowDatabaseWindow = true;
    //if(m_playAgainstEngine || m_gameStarted) s_ShowGameControlWindow = false;
    

    {
        // Fullscreen stuff
        /*const ImGuiViewport* viewport = ImGui::GetMainViewport();
        ImGui::SetNextWindowPos(viewport->WorkPos);
        ImGui::SetNextWindowSize(viewport->WorkSize);
        ImGui::SetNextWindowViewport(viewport->ID);
        ImGui::PushStyleVar(ImGuiStyleVar_WindowRounding, 0.0f);
        ImGui::PushStyleVar(ImGuiStyleVar_WindowBorderSize, 0.0f);*/

        // We are using the ImGuiWindowFlags_NoDocking flag to make the parent window not dockable into,
        // because it would be confusing to have two docking targets within each others.
        //ImGuiWindowFlags window_flags = ImGuiWindowFlags_MenuBar | ImGuiWindowFlags_NoDocking;
        //window_flags |= ImGuiWindowFlags_NoTitleBar | ImGuiWindowFlags_NoCollapse | ImGuiWindowFlags_NoResize;
        //window_flags |= ImGuiWindowFlags_NoMove | ImGuiWindowFlags_NoBringToFrontOnFocus | ImGuiWindowFlags_NoNavFocus;
        // When using ImGuiDockNodeFlags_PassthruCentralNode, DockSpace() will render our background
        // and handle the pass-thru hole, so we ask Begin() to not render a background.
        //window_flags |= ImGuiWindowFlags_NoBackground;

        // Important: note that we proceed even if Begin() returns false (aka window is collapsed).
        // This is because we want to keep our DockSpace() active. If a DockSpace() is inactive,
        // all active windows docked into it will lose their parent and become undocked.
        // We cannot preserve the docking relationship between an active window and an inactive docking, otherwise
        // any change of dockspace/settings would lead to windows being stuck in limbo and never being visible.
        //ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(0.0f, 0.0f));
        //ImGui::Begin("DockSpace Demo", nullptr, window_flags);
        //ImGui::PopStyleVar();
        //ImGui::PopStyleVar(2);

        // Submit the DockSpace
        /*static ImGuiDockNodeFlags dockspaceFlags = ImGuiDockNodeFlags_PassthruCentralNode;
        ImGuiID dockspaceID = ImGui::GetID("MyDockSpace");
        ImGui::DockSpace(dockspaceID, ImVec2(0.0f, 0.0f), dockspaceFlags);

        if (ImGui::BeginMenuBar()) {
            if (ImGui::BeginMenu("File")) {
                ImGui::MenuItem("New");

                ImGui::Separator();

                if (ImGui::MenuItem("Quit"))
                    m_Running = false;

                ImGui::EndMenu();
            }
            else if (ImGui::BeginMenu("View")) {
                if (ImGui::MenuItem("Colours")) { s_ShowSettingsWindow = true; }
                if (ImGui::MenuItem("FEN"))     { s_ShowFENWindow     = true; }
                if (ImGui::MenuItem("Engine"))  { s_ShowEngineWindow  = true; }
                if (ImGui::MenuItem("GameControl")) { s_ShowGameControlWindow = true;}
                if (ImGui::MenuItem("Database")) { s_ShowDatabaseWindow = true;}
                
                ImGui::EndMenu();
            }
            else if (ImGui::BeginMenu("About")) {
                ImGui::Text("OpenGL Version: %s", Renderer::GetOpenGLVersion());
                ImGui::EndMenu();
            }
            ImGui::EndMenuBar();
        }
        ImGui::End();
    }*/
    /*
    if (s_ShowFENWindow) {
        ImGui::Begin("FEN", &s_ShowFENWindow); // Pushes window to stack 

        // Input field for FEN string. If Enter is pressed, update the board with the new FEN string.
        if (ImGui::InputText("##FEN", m_BoardFEN.data(), m_BoardFEN.size(), ImGuiInputTextFlags_EnterReturnsTrue))
            m_Board.FromFEN(m_BoardFEN);

        // Wenn der "Copy FEN to clipboard"-Button in der ImGui-Benutzeroberfläche gedrückt wird setz den Inhalt der Zwischenablage auf den FEN-String des Schachbretts
        if (ImGui::Button("Copy FEN to clipboard"))
            glfwSetClipboardString(m_Window, m_BoardFEN.c_str());

        // Überprüft, ob der "Reset board"-Button in der ImGui-Benutzeroberfläche gedrückt wurde.
        // Wenn der Button gedrückt wird:
        // 1. Setzt das Schachbrett zurück, indem die Reset-Methode von m_Board aufgerufen wird.
        // 2. Setzt die FEN-String-Darstellung des Schachbretts auf die Startposition zurück.
        // 3. Wenn eine Schach-Engine läuft, wird deren Position ebenfalls auf die Startposition gesetzt.
        if (ImGui::Button("Reset board")) {
            m_Board.Reset();  // Reset FEN string
            m_BoardFEN = Board::StartFen;
            m_KingCheck = 0; //reset
            m_WhiteTimeLeft = std::chrono::minutes(10);
            m_BlackTimeLeft = std::chrono::minutes(10);
            if (m_RunningEngine)
                m_RunningEngine->SetPosition(m_BoardFEN,0);
            m_BoardFENprev.clear();
            m_BoardFENprev.push_back(m_BoardFEN);
            m_BoardFENidx = 0;
            m_gameStarted = false;



            if (m_RunningEngine) {
                m_RunningEngine->Stop();
                m_RunningEngine.reset();
                m_RunningEngine = nullptr;
            } 
            //s_SelectedEngine = m_Engines.end();
            m_playAgainstEngine = false;
        }

        ImGui::End(); //Pops window from stack*/
    }

    //RenderChessPanel();
    //RenderSettingsPanel(&s_ShowSettingsWindow);
    //RenderEnginePanel(&s_ShowEngineWindow);
    //RenderGameControlPanel(&s_ShowGameControlWindow);
    //RenderDatabasePanel(&s_ShowDatabaseWindow);
}
/*
void Application::OnWindowClose() {
    m_Running = false;
}*/
/*
void Application::OnWindowResize(int32_t width, int32_t height) {
    m_WindowProperties.Width = width;
    m_WindowProperties.Height = height;
}*/

/*
void Application::OnKeyPressed(int32_t key, int32_t scancode, int32_t action, int32_t mods) {
    if (key == GLFW_KEY_ESCAPE) {
        m_Running = false;
    }
}*/

/*
void Application::OnMouseButton(int32_t button, int32_t action, int32_t mods) {
    if (button == GLFW_MOUSE_BUTTON_LEFT) {//left mouse button event
        Square boardSquare = m_GameState->GetBoardSquareFromMousePosition(m_BoardMousePosition);
            
        if (action == GLFW_PRESS) {
            if (m_GameState->IsInPromotionMode()) {
                //PieceType promotion = GetPromotionTypeFromPosition(boardSquare);
                //m_GameState.CompletePromotion(promotion);
            } else {
                m_GameState->SelectPiece(boardSquare);
            }
            
        } else if (action == GLFW_RELEASE) {
            Square selectedPiece = m_GameState->GetSelectedPiece();
            if (selectedPiece != INVALID_SQUARE && selectedPiece != boardSquare) {
                m_GameState->PerformMove(boardSquare, Queen, selectedPiece);
            }
        }
    }
    else if (button == GLFW_MOUSE_BUTTON_RIGHT) { //right click/release resets variables
        m_GameState->CancelSelection();
    }
}*/

/*void Application::OnMouseButton(int32_t button, int32_t action, int32_t mods) {
    if (button == GLFW_MOUSE_BUTTON_LEFT && !(m_Board.GetPlayerTurn() == m_botColour && m_playAgainstEngine)) {//left mouse button event
        glm::vec2& point = m_BoardMousePosition;
        if (point.x > -4 && point.x < 4 && point.y > -4 && point.y < 4) {
            Square file = (Square)(point.x + 4.0f); 
            Square rank = (Square)(point.y + 4.0f); 
            Square selectedSquare = ToSquare('a' + file, '1' + rank);

            if(rotate) selectedSquare = 63-selectedSquare;
            
            if (action == GLFW_PRESS) {
                m_IsHoldingPiece = true;
                if(!m_wantsPromotion){
                    m_LegalMoves = m_Board.GetPieceLegalMoves(selectedSquare);//calculate legal moves for clicked piece
                    m_SelectedPiece = m_LegalMoves == 0 ? INVALID_SQUARE : selectedSquare; //in case of no possible legal move of seleceted piece unselect piece else apply selected piece to m_SelectedPiece
                } else {
                    Square adjustedPromotionSquare = rotate ? 63-m_PromotionSquare : m_PromotionSquare;
                    if(file == FileOf(adjustedPromotionSquare)){//had to switch file with rank because developer failed
                        PieceType selectedPromotion;
                        if (rank >= 4) rank = 7-rank;
                        performMove(m_PromotionStartSquare, m_PromotionSquare, (PieceType[]){Queen, Knight, Rook, Bishop}[rank]);
                    }
                    m_KingCheck = m_Board.GetKingCheck(selectedSquare);
                }
                m_wantsPromotion = false;
                m_PromotionSquare = INVALID_SQUARE; 
                m_PromotionStartSquare = INVALID_SQUARE; 
            } else if (action == GLFW_RELEASE) {

                if (m_SelectedPiece != INVALID_SQUARE && m_SelectedPiece != selectedSquare) {//peice selected
                    if ((1ull << selectedSquare) & m_LegalMoves) {//square position in bitboard is legal move
                        if(GetPieceType(m_Board[m_SelectedPiece]) == Pawn && (1ull << selectedSquare) & 0xFF000000000000FF){
                            m_wantsPromotion = true;
                            m_PromotionSquare = selectedSquare;
                            m_PromotionStartSquare = m_SelectedPiece;
                        } else {
                            performMove(m_SelectedPiece,selectedSquare, Queen);
                        }
                    }
                    m_KingCheck = m_Board.GetKingCheck(selectedSquare);
                }
                m_LegalMoves = 0;
                m_IsHoldingPiece = false;
                m_SelectedPiece = INVALID_SQUARE; 
            }
        } else {
            m_SelectedPiece = INVALID_SQUARE; 
            m_LegalMoves = 0;
        }
    }
    else if (button == GLFW_MOUSE_BUTTON_RIGHT) { //right click/release resets variables
        m_SelectedPiece = INVALID_SQUARE;
        m_IsHoldingPiece = false; 
        m_LegalMoves = 0;
    }
}*/

//////////////////////////////MOVE//////////////////////////////////////////////////////////
/*
void Application::UpdateClock() {
    if(!m_mate) {
        auto now = std::chrono::high_resolution_clock::now();
        Colour playerTurn = m_Board.GetPlayerTurn();
        if (playerTurn == White && m_Board.GetFullMoves() > 1) {
            // Aktualisiere die verbleibende Zeit für den weißen Spieler
            m_WhiteTimeLeft -= std::chrono::duration_cast<std::chrono::milliseconds>(now - m_WhiteStartTime);
            m_WhiteStartTime = now;
        } else if (playerTurn == Black) {
            // Aktualisiere die verbleibende Zeit für den schwarzen Spieler
            m_BlackTimeLeft -= std::chrono::duration_cast<std::chrono::milliseconds>(now - m_BlackStartTime);
            m_BlackStartTime = now;
        }
        
        std::chrono::milliseconds zms  = std::chrono::milliseconds(0);
        if(m_BlackTimeLeft <=  zms || m_WhiteTimeLeft <= zms) {
            m_mate = true;
        }
    }
}*/
/*
void Application::botMove() {
    Colour playerTurn = m_Board.GetPlayerTurn();
    if (playerTurn == m_botColour ) {
        //; //denkzeit
        //std::string bestMove = m_RunningEngine->GetBestMove(); //bestmove
        if(m_RunningEngine->m_BestMove != ""){
            std::this_thread::sleep_for(std::chrono::milliseconds(1000));
            
            m_BoardFEN = m_RunningEngine->GetResultingFen(m_BoardFEN, m_RunningEngine->m_BestMove); //bestmove on FEN
            m_Board.FromFEN(m_BoardFEN); //on board
            m_RunningEngine->m_BestMove = "";
        }
        
        
    }
}
*/

/*
void Application::performMove(Square start, Square destinaton, PieceType promotion) {
    auto now = std::chrono::high_resolution_clock::now();
    Colour playerTurn = m_Board.GetPlayerTurn();
    if(playerTurn == White) m_BlackStartTime = now;
    else m_WhiteStartTime = now;
    
    AlgebraicMove moveResult =  m_Board.Move({ start, destinaton, promotion });//move piece
    m_mate = (moveResult.Flags >> 7) & 1; //extracst bit that tells if move made a check mate
    m_staleMate = (moveResult.Flags >> 8) & 1;
    m_BoardFEN = m_Board.ToFEN();

    if(m_BoardFENprev.size() != m_BoardFENidx) m_BoardFENprev.resize(m_BoardFENidx+1); 

    m_BoardFENprev.push_back(m_BoardFEN);
    m_BoardFENidx++;

    if (m_RunningEngine) {
        if(m_playAgainstEngine) {
            m_RunningEngine->SetPosition(m_BoardFEN, m_botDepth);
            //m_RunningEngine->Run(m_botDepth);
        }else {
            m_RunningEngine->SetPosition(m_BoardFEN,0);
            //m_RunningEngine->Run(0);
        }
    }
    if(!lockRotate) rotate = rotate ? false : true;
}*/