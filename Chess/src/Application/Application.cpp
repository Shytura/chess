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

Application* Application::s_Instance = nullptr; 

Application::Application(uint32_t width, uint32_t height, const std::string& name)
    : m_WindowProperties{ width, height, name }, m_ChessViewportSize(width, height) {
    if (!s_Instance)
        s_Instance = this;//apply this instance as singelton instance if there is no other instance present

    if (!glfwInit()) {
        std::cout << "Could not initialize GLFW!\n"; //Failed to init GLFW
        return;
    }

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

    // Make the window's context current
    glfwMakeContextCurrent(m_Window);

    // Enable vsync
    glfwSwapInterval(1);
    
    // Set the window close callback
    glfwSetWindowCloseCallback(m_Window, [](GLFWwindow* window)
    {
        Get().OnWindowClose(); // Call OnWindowClose when the window is closed
    });

    // Set the window resize callback
    glfwSetWindowSizeCallback(m_Window, [](GLFWwindow* window, int width, int height)
    {
        Get().OnWindowResize(width, height); // Call OnWindowResize when the window is resized
    });

    // Set the key press callback
    glfwSetKeyCallback(m_Window, [](GLFWwindow* window, int key, int scancode, int action, int mods)
    {
        Get().OnKeyPressed(key, scancode, action, mods); // Call OnKeyPressed when a key is pressed
    });

    // Set the mouse button callback
    glfwSetMouseButtonCallback(m_Window, [](GLFWwindow* window, int button, int action, int mods)
    {
        Get().OnMouseButton(button, action, mods); // Call OnMouseButton when a mouse button is pressed
    });

    // Load OpenGL functions using the GLFW loader
    gladLoadGLLoader((GLADloadproc)glfwGetProcAddress);

#if _DEBUG
    // Initialize the debug context if in debug mode
    DebugContext::Init();
#endif

    // Setup ImGui context
    IMGUI_CHECKVERSION();
    ImGui::CreateContext();

    // Setup Platform/Renderer backends
    ImGui_ImplGlfw_InitForOpenGL(m_Window, true); // Initialize ImGui for GLFW
    ImGui_ImplOpenGL3_Init("#version 450"); // Initialize ImGui for OpenGL 3
}

Application::~Application() {
    // Shutdown ImGui OpenGL3 backend
    ImGui_ImplOpenGL3_Shutdown();
    // Shutdown ImGui GLFW backend
    ImGui_ImplGlfw_Shutdown();
    // Destroy ImGui context
    ImGui::DestroyContext();

    // Terminate GLFW
    glfwTerminate();
}

void Application::Run() {
    m_Running = true; // Set the running flag to true

    Init(); // Initialize the application

    while (m_Running) {
        // Start the Dear ImGui frame
        ImGui_ImplOpenGL3_NewFrame(); // Start a new frame for ImGui with OpenGL3 backend
        ImGui_ImplGlfw_NewFrame(); // Start a new frame for ImGui with GLFW backend
        ImGui::NewFrame(); // Start a new ImGui frame
        
        RenderImGui(); // Render ImGui components

        ImGui::Render(); // Render ImGui draw data
        ImGui_ImplOpenGL3_RenderDrawData(ImGui::GetDrawData()); // Render ImGui draw data using OpenGL3

        glfwSwapBuffers(m_Window); // Swap front and back buffers

        glfwPollEvents(); // Poll for and process events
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
static glm::vec4 HexToColour(uint32_t colour) {
    static constexpr float normalise = 1.0f / 255.0f;
    uint8_t r = (colour & 0xff000000) >> 24;
    uint8_t g = (colour & 0x00ff0000) >> 16;
    uint8_t b = (colour & 0x0000ff00) >> 8;
    uint8_t a = (colour & 0x000000ff);
    return glm::vec4{ r, g, b, a } * normalise;
}

std::shared_ptr<SubTexture> Application::GetChessSprite(Piece p) {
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
}

void Application::Init() {
    Renderer::Init(glm::ortho(-8.0f, 8.0f, -4.5f, 4.5f), Resources::Shaders::VERTEX_SHADER, Resources::Shaders::FRAGMENT_SHADER); // Initialize the renderer with an orthographic projection and shaders

    ImGuiIO& io = ImGui::GetIO(); (void)io; // Get the ImGui IO object and cast to void to avoid unused variable warning
    io.ConfigFlags |= ImGuiConfigFlags_DockingEnable; // Enable docking in ImGui
    io.ConfigFlags |= ImGuiConfigFlags_NavEnableKeyboard; // Enable keyboard navigation in ImGui

    ImFontConfig fontConfig; // Create a font configuration object
    fontConfig.FontDataOwnedByAtlas = false; // Specify that the font data is not owned by the ImGui font atlas

    void* font = (void*)Resources::Fonts::Roboto::ROBOTO_REGULAR; // Get a pointer to the Roboto Regular font data
    int32_t fontSize = sizeof(Resources::Fonts::Roboto::ROBOTO_REGULAR); // Get the size of the Roboto Regular font data
    io.FontDefault = io.Fonts->AddFontFromMemoryTTF(font, fontSize, 20.0f, &fontConfig); // Add the font to ImGui and set it as the default font

    //font = (void*)Resources::Fonts::Roboto::ROBOTO_BOLD;
    //fontSize = sizeof(Resources::Fonts::Roboto::ROBOTO_BOLD);
    //io.Fonts->AddFontFromMemoryTTF(font, fontSize, 20.0f, &fontConfig);

    // Check if the ImGui settings file exists
    if (!std::filesystem::exists("imgui.ini"))
        // If the settings file does not exist, load default settings from memory
        ImGui::LoadIniSettingsFromMemory(Resources::DEFAULT_IMGUI_INI);

    ImGui::StyleColorsDark(); // Set the ImGui style to a dark theme

    ImGuiStyle& style = ImGui::GetStyle();
    style.WindowMenuButtonPosition = ImGuiDir_None; // Remove the menu button from the window title bar
    style.GrabRounding = 4.0f; // Set the rounding radius for grab corners
    style.WindowRounding = 4.0f; // Set the rounding radius for window corners
    style.FrameRounding = 4.0f; // Set the rounding radius for frame corners
    style.WindowBorderSize = 0.0f; // Set the border size for windows to 0 (no border)
    style.PopupBorderSize = 0.0f; // Set the border size for popups to 0 (no border)
    style.ChildBorderSize = 0.0f; // Set the border size for child windows to 0 (no border)
    style.WindowMinSize = { 200.0f, 200.0f }; // Set the minimum size for windows

    std::shared_ptr<Texture> chessPieces = std::make_shared<Texture>(Resources::Textures::CHESS_PIECES, sizeof(Resources::Textures::CHESS_PIECES)); // Load the chess pieces texture from resources

    const float tileSize = (float)chessPieces->GetWidth() / 6.0f; // Calculate the size of each tile in the chess pieces texture
    for (int y = 0; y < 2; y++) // Loop through the rows of the chess pieces texture
        for (int x = 0; x < 6; x++) // Loop through the columns of the chess pieces texture
            m_ChessPieceSprites[y * 6 + x] = std::make_shared<SubTexture>(chessPieces, glm::vec2(x, y), glm::vec2(tileSize)); // Create a subtexture for each chess piece and store it in the array

    m_DarkSquareColour = HexToColour(0x532A00FF); // Set the color for dark squares on the chessboard
    m_LightSquareColour = HexToColour(0xFFB160FF); // Set the color for light squares on the chessboard
    m_LegalMoveColour = { 1.0f, 0.0f, 1.0f, 0.5f }; // Set the color for legal move indicators
    m_BackgroundColour = { 0.2f, 0.2f, 0.2f, 1.0f }; // Set the background color for the application

    m_BoardFEN = Board::StartFen; // Initialize the board FEN string with the starting position
    m_BoardFEN.resize(100); // Resize the FEN string to accommodate up to 100 characters 
    m_BoardFENprev.push_back(m_BoardFEN);
    m_BoardFENidx = 0;
    
    FramebufferSpecification spec; // Create a framebuffer specification object
    spec.Width = m_WindowProperties.Width; // Set the width of the framebuffer to the window width
    spec.Height = m_WindowProperties.Height; // Set the height of the framebuffer to the window height
    m_ChessViewport = std::make_shared<Framebuffer>(spec); // Create a framebuffer for the chess viewport with the specified dimensions
}

void Application::RenderImGui() {
    static bool s_ShowSettingsWindow = true; // Boolean flag to show/hide the settings window
    static bool s_ShowFENWindow = true;      // Boolean flag to show/hide the FEN window
    static bool s_ShowEngineWindow = true;   // Boolean flag to show/hide the engine window
    static bool s_ShowGameControlWindow = true; 

    {
        // Fullscreen stuff
        const ImGuiViewport* viewport = ImGui::GetMainViewport();
        ImGui::SetNextWindowPos(viewport->WorkPos);
        ImGui::SetNextWindowSize(viewport->WorkSize);
        ImGui::SetNextWindowViewport(viewport->ID);
        ImGui::PushStyleVar(ImGuiStyleVar_WindowRounding, 0.0f);
        ImGui::PushStyleVar(ImGuiStyleVar_WindowBorderSize, 0.0f);

        // We are using the ImGuiWindowFlags_NoDocking flag to make the parent window not dockable into,
        // because it would be confusing to have two docking targets within each others.
        ImGuiWindowFlags window_flags = ImGuiWindowFlags_MenuBar | ImGuiWindowFlags_NoDocking;
        window_flags |= ImGuiWindowFlags_NoTitleBar | ImGuiWindowFlags_NoCollapse | ImGuiWindowFlags_NoResize;
        window_flags |= ImGuiWindowFlags_NoMove | ImGuiWindowFlags_NoBringToFrontOnFocus | ImGuiWindowFlags_NoNavFocus;
        // When using ImGuiDockNodeFlags_PassthruCentralNode, DockSpace() will render our background
        // and handle the pass-thru hole, so we ask Begin() to not render a background.
        window_flags |= ImGuiWindowFlags_NoBackground;

        // Important: note that we proceed even if Begin() returns false (aka window is collapsed).
        // This is because we want to keep our DockSpace() active. If a DockSpace() is inactive,
        // all active windows docked into it will lose their parent and become undocked.
        // We cannot preserve the docking relationship between an active window and an inactive docking, otherwise
        // any change of dockspace/settings would lead to windows being stuck in limbo and never being visible.
        ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(0.0f, 0.0f));
        ImGui::Begin("DockSpace Demo", nullptr, window_flags);
        ImGui::PopStyleVar();

        ImGui::PopStyleVar(2);

        // Submit the DockSpace
        static ImGuiDockNodeFlags dockspaceFlags = ImGuiDockNodeFlags_PassthruCentralNode;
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

                ImGui::EndMenu();
            }
            else if (ImGui::BeginMenu("About")) {
                ImGui::Text("OpenGL Version: %s", Renderer::GetOpenGLVersion());

                ImGui::EndMenu();
            }

            ImGui::EndMenuBar();
        }

        ImGui::End();
    }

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
            if (m_RunningEngine)
                m_RunningEngine->SetPosition(m_BoardFEN);
        }

        ImGui::End(); //Pops window from stack
    }

    RenderChessPanel();
    RenderSettingsPanel(&s_ShowSettingsWindow);
    RenderEnginePanel(&s_ShowEngineWindow);
    RenderGameControlPanel(&s_ShowGameControlWindow);
}

void Application::OnWindowClose() {
    m_Running = false;
}

void Application::OnWindowResize(int32_t width, int32_t height) {
    m_WindowProperties.Width = width;
    m_WindowProperties.Height = height;
}

void Application::OnKeyPressed(int32_t key, int32_t scancode, int32_t action, int32_t mods) {
    if (key == GLFW_KEY_ESCAPE) {
        m_Running = false;
    }
}

void Application::OnMouseButton(int32_t button, int32_t action, int32_t mods) {
    if (button == GLFW_MOUSE_BUTTON_LEFT) {//left mouse button event
        // Convert ImGui viewport coordinates (of monitor i.e.) to rendering coordinates (of the window)
        glm::vec2& point = m_BoardMousePosition;

        //if mouse was pressed
        if (action == GLFW_PRESS) {
            m_IsHoldingPiece = true;

            //checks whether mouse click coords lie in bounds of chess board. middle of the board is (x=0,y=0) top right (4,4) , top left (-4,4) ...
            if (point.x > -4 && point.x < 4 && point.y > -4 && point.y < 4) {
                Square rank = (Square)(point.x + 4.0f); //calculate row number of mouse click. normalise by adding 4
                Square file = (Square)(point.y + 4.0f); //calculate column number of mouse click. normalise by adding 4

                // Number of the square the mouse clicked on (0-7,...,56-63, left to right, bottom to top)
                Square selectedSquare = ToSquare('a' + rank, '1' + file);

                // If a piece was already selected, move piece to clicked square
                if (m_SelectedPiece != INVALID_SQUARE && m_SelectedPiece != selectedSquare) {
                    // if corresponding bit of selectedSquare in bitmap of legalmoves is set to 1 or same field figure is standing on is clicked again (which btw is impossible in this case if you look at the condition above)
                    if (m_LegalMoves & (1ull << selectedSquare) || selectedSquare == m_SelectedPiece) {
                        m_Board.Move({ m_SelectedPiece, selectedSquare });//moves piece to clicked square
                        m_BoardFEN = m_Board.ToFEN(); //updates FEN String
                        if (m_RunningEngine)
                            m_RunningEngine->SetPosition(m_BoardFEN); // udate engine game field state with new FEN
                    }

                    m_SelectedPiece = INVALID_SQUARE; //unselect piece
                    m_LegalMoves = 0; //invalidate legal moves bitmap
                }
                else {  // If no piece already selected, select piece
                    if(!m_wantsPromotion){
                        m_LegalMoves = m_Board.GetPieceLegalMoves(selectedSquare);//calculate legal moves for clicked piece
                        m_SelectedPiece = m_LegalMoves == 0 ? INVALID_SQUARE : selectedSquare; //in case of no possible legal move of seleceted piece unselect piece else apply selected piece to m_SelectedPiece
                    } else {
                        if(rank == FileOf(m_PromotionSquare)){//had to switch file with rank because developer failed
                            PieceType selectedPromotion;
                            if(file <= 3 && RankOf(m_PromotionSquare) == 0){//rank to file because see above
                                switch (file)
                                {
                                case 0:
                                    selectedPromotion = Queen;break;
                                case 1:
                                    selectedPromotion = Knight;break;
                                case 2:
                                    selectedPromotion = Rook;break;
                                case 3:
                                    selectedPromotion = Bishop;break;
                                default:
                                    break;
                                }
                                m_Board.Move({ m_PromotionStartSquare, m_PromotionSquare, selectedPromotion });//move piece
                                m_BoardFEN = m_Board.ToFEN();//same as above
                                if (m_RunningEngine) //same as above
                                    m_RunningEngine->SetPosition(m_BoardFEN);//same as above  


                            } else if(file >=4 && RankOf(m_PromotionSquare) == 7){
                                switch (7 - file)
                                {
                                case 0:
                                    selectedPromotion = Queen;break;
                                case 1:
                                    selectedPromotion = Knight;break;
                                case 2:
                                    selectedPromotion = Rook;break;
                                case 3:
                                    selectedPromotion = Bishop;break;
                                default:
                                    break;
                                }
                                m_Board.Move({ m_PromotionStartSquare, m_PromotionSquare, selectedPromotion });//move piece
                                
                                std::string newBoardFen = m_Board.ToFEN();//same as aboves
                                if(m_BoardFEN != newBoardFen){
                                    m_BoardFEN = newBoardFen;
                                    m_BoardFENprev.push_back(newBoardFen);
                                    m_BoardFENidx++;
                                }   

                                if (m_RunningEngine) //same as above
                                    m_RunningEngine->SetPosition(m_BoardFEN);//same as above  
                            }
                        }
                    }
                    
                }
            }
            else {//clicked outside of board
                m_SelectedPiece = INVALID_SQUARE; //invalidate selected piece
                m_LegalMoves = 0; //invalidate calculated legal moves of possible previously selected pieces 
            }
            m_wantsPromotion = false;
            m_PromotionSquare = INVALID_SQUARE; 
            m_PromotionStartSquare = INVALID_SQUARE; 

        }
        //if mouse was released
        else if (action == GLFW_RELEASE) {
            if (point.x > -4 && point.x < 4 && point.y > -4 && point.y < 4) {//same check as above for board bounds
                Square rank = (Square)(point.x + 4.0f); //same as above
                Square file = (Square)(point.y + 4.0f); //same as above

                // The square the mouse was released on
                Square selectedSquare = ToSquare('a' + rank, '1' + file); // same as above

                if (m_SelectedPiece != INVALID_SQUARE) {//if piece was selected
                    if (m_LegalMoves & (1ull << selectedSquare)) {//check if new squre is legal move
                        
                        Piece piece = m_Board[m_SelectedPiece];
                        PieceType piecetype = GetPieceType(piece);
                        if(piecetype == Pawn && (1ull << selectedSquare) & 0xFF000000000000FF){
                            m_wantsPromotion = true;
                            m_PromotionSquare = selectedSquare;
                            m_PromotionStartSquare = m_SelectedPiece;
                        }else{
                            m_Board.Move({ m_SelectedPiece, selectedSquare, Queen });//move piece
                            
                            std::string newBoardFen = m_Board.ToFEN();//same as aboves
                            if(m_BoardFEN != newBoardFen){
                                m_BoardFEN = newBoardFen;
                                m_BoardFENprev.push_back(newBoardFen);
                                m_BoardFENidx++;
                            }
                            
                            
                            if (m_RunningEngine) //same as above
                                m_RunningEngine->SetPosition(m_BoardFEN);//same as above  
                        }
                        m_LegalMoves = 0;//same as above
                        
                        
                    }
                }
            }

            m_IsHoldingPiece = false;
            m_SelectedPiece = INVALID_SQUARE; //TODO: Could maybe placed insidte the above condition. Depending on intetntion.
            //Possible moves still highlighted after dragging piece outside of board but m_SelectedPiece is equal to INVALID_SQUARE at same time.
        }
    }
    else if (button == GLFW_MOUSE_BUTTON_RIGHT) { //right click/release resets variables
        m_SelectedPiece = INVALID_SQUARE;
        m_IsHoldingPiece = false; 
        m_LegalMoves = 0;
    }
}
