#pragma once

#include <array>
#include <string>
#include <memory>

#include "Graphics/Framebuffer.h"
#include "Graphics/SubTexture.h"

#include "Chess/Board.h"
#include "Engine/Engine.h"

#include <glm/glm.hpp>
#include <imgui.h>

#include <chrono>
#include <memory>

#include "WindowManager.h"
#include "GameStateManager.h"
#include "UIManager.h"
#include "ClockManager.h"

#include "GameSettings.h"

#include "Enums.h"

#include "../Database/database.h"
#include "../Networking/NetworkManager.h"
#include <memory> // Für std::unique_ptr

struct GLFWwindow;


class Application {
public:
    /**
     * @brief Constructs an Application object with specified window dimensions and name.
     * 
     * This constructor initializes the GLFW library, creates a window with the given width, height, and name,
     * sets up various GLFW callbacks, and initializes the OpenGL context using GLAD. Additionally, it sets up
     * the ImGui context and its platform/renderer backends.
     * 
     * @param width The width of the application window.
     * @param height The height of the application window.
     * @param name The name/title of the application window.
     */
    Application(uint32_t width, uint32_t height, const std::string& name);
    
    /**
     * @brief Deleted copy constructor to prevent copying of Application instances.
     * 
     * This constructor is explicitly deleted to ensure that instances of the 
     * Application class cannot be copied. This is useful for enforcing singleton 
     * patterns or ensuring that the class maintains unique state.
     */
    Application(const Application&) = delete;
    
    /**
     * @brief Deleted move constructor to prebvent moving of Application instance.
     *
     * This constructor is explicitly deleted to ensure that instances of the 
     * Application class cannot be moved. This is typically done to maintain 
     * the integrity of the instance and prevent issues related to resource 
     * management or state consistency.
     */
    Application(Application&&) = delete; //prevents moving of Instance

    
    /**
     * @brief Destructor for the Application class.
     * 
     * This destructor is responsible for cleaning up resources
     * used by the Application instance. It ensures that any
     * allocated memory or other resources are properly released
     * when the Application object is destroyed.
     */
    ~Application();

    /**
     * @brief Deleted copy assignment operator to prevent copying of Application instances.
     * 
     * This operator is explicitly deleted to ensure that Application instances cannot be 
     * copied using the assignment operator. This is typically done to enforce singleton 
     * patterns or to manage resources that should not be duplicated.
     */
    Application& operator=(const Application&) = delete;
    /**
     * @brief Deleted move assignment operator to prevent moving of Application instances.
     */
    Application& operator=(Application&&) = delete;

    /**
     * @brief Retrieves the singleton instance of the Application.
     * 
     * This static method returns a reference to the singleton instance of the 
     * Application class. It assumes that the instance has already been created 
     * and initialized elsewhere in the code.
     * 
     * @return Application& Reference to the singleton instance of the Application.
     */
    static Application& Get() { return *s_Instance; } 

    /**
     * @brief Retrieves the GLFW window associated with the application.
     * 
     * @return A pointer to the GLFWwindow object.
     */
    GLFWwindow* GetGLFWWindow() const { return m_Window; }
    /**
     * @brief Starts the execution of the application.
     * 
     * This method initializes and runs the main loop of the application,
     * handling all necessary processes to keep the application running.
     */
    void Run();

    /**
     * @brief A shared pointer to the Framebuffer object used for the chess viewport.
     * 
     * This member variable holds a shared pointer to a Framebuffer instance, which
     * is utilized to render the chessboard and pieces within the application's viewport.
     * The use of std::shared_ptr ensures that the Framebuffer resource is managed
     * with reference counting, allowing for automatic deallocation when no longer in use.
     */
    std::shared_ptr<Framebuffer> m_ChessViewport;
    std::shared_ptr<Framebuffer> m_ChessViewport2;
    std::shared_ptr<Framebuffer> m_ChessViewportRotated;
    /**
     * @brief Stores the size of the chess viewport.
     * 
     * This member variable holds the dimensions of the chess viewport as a 2D vector.
     * It is used to manage and update the size of the viewport where the chessboard
     * and pieces are rendered.
     */
    glm::vec2 m_ChessViewportSize;
    glm::vec2 m_ChessViewportSize2;

     /**
     * @brief Stores the mouse position relative to the chessboard.
     * 
     * This member variable holds the coordinates of the mouse position within the
     * chessboard area. It is used to track and respond to mouse interactions with
     * the chessboard, such as selecting and moving pieces.
     */

    glm::vec2 m_BoardMousePosition;
    /**
     * @brief A 4x4 matrix representing a coordinate transformation.
     * 
     * This matrix is used to transform coordinates from one space to another,
     * typically in graphics applications for operations such as translation,
     * rotation, scaling, and perspective transformations.
     */
    glm::mat4 m_CoordinateTransform;

    Application() {
        try {
            // Passe "chess.db" an den tatsächlichen Pfad/Namen deiner Datenbank an
            m_chess_db = std::make_unique<ChessDatabase>("chess.db");
        } catch (const std::exception& e) {
            std::cerr << "Failed to initialize database: " << e.what() << std::endl;
            // Handle den Fehler, evtl. m_chess_db auf nullptr lassen und im UI anzeigen
        }
    }

    std::unique_ptr<ChessDatabase> m_chess_db;
    
    bool m_LeftMouseButtonPressed = false;
    bool m_RightMouseButtonPressed = false;

    bool m_playAgainstEngine = false;

    /**
     * @brief Indicates whether the application is currently running.
     */
    bool m_Running = false;

    bool m_EngineAnalyzing = false;


    /**
     * @brief A unique pointer to the currently running Engine instance.
     * 
     * This member variable holds a unique pointer to an Engine object, ensuring
     * that the Engine instance is managed with exclusive ownership semantics.
     * The Engine instance will be automatically destroyed when this unique pointer
     * goes out of scope.
     */
    std::unique_ptr<Engine> m_RunningEngine;

    /**
     * @brief A vector of pairs representing chess engines.
     * 
     * Each pair contains:
     * - A string representing the name of the engine.
     * - A std::filesystem::path representing the path to the engine's executable or directory.
     */
    std::vector<std::pair<std::string, std::filesystem::path>> m_Engines;  // Name, path

    std::unique_ptr<Engine> m_Engine = nullptr;

    int m_botDepth = 5;  //default 20, noch zu ändern
    int m_botColour = 1; //default black

    /**
     * @brief Holds the best continuation move sequence as determined by the engine.
     * 
     * This member variable stores the best sequence of moves (continuation) 
     * calculated by the chess engine. It is used to provide insights into 
     * optimal play and to guide the decision-making process during the game.
     */
    Engine::BestContinuation m_BestContinuation;
    /**
     * @brief Stores the best continuation moves in algebraic notation.
     */
    std::string m_BestContinuationAlgebraicMoves;

private:
    /**
     * @brief Initializes the application.
     * 
     * This function sets up the necessary components and resources
     * required for the application to run. It should be called before
     * any other functions in the application.
     */
    void Init();
    /**
     * @brief Renders the chess board on the screen.
     * 
     * This function is responsible for drawing the current state of the chess board,
     * including all pieces and their positions. It should be called whenever the board
     * needs to be updated or initially displayed.
     */
    void RenderBoard();
    /**
     * @brief Renders the ImGui interface.
     * 
     * This function is responsible for rendering the ImGui interface elements.
     * It should be called within the rendering loop to ensure the ImGui elements
     * are properly displayed and updated.
     */
    void RenderImGui();
    /**
     * @brief Renders the chess panel on the user interface.
     *
     * This function is responsible for drawing the chess panel, including the chessboard
     * and any pieces currently in play. It handles the graphical representation of the
     * chess game state.
     */
    void RenderChessPanel();
    /**
     * @brief Renders the engine panel in the application.
     * 
     * This function is responsible for rendering the engine panel
     * within the application's user interface. It takes a pointer
     * to a boolean value that indicates whether the panel should
     * be shown or hidden.
     * 
     * @param show A pointer to a boolean value that determines
     *             the visibility of the engine panel. If true,
     *             the panel will be shown; if false, it will be hidden.
     */
    void RenderEnginePanel(bool* show);
    /**
     * @brief Renders the settings panel in the application.
     * 
     * This function is responsible for rendering the settings panel
     * within the application. It takes a pointer to a boolean value
     * which indicates whether the settings panel should be shown or not.
     * 
     * @param show A pointer to a boolean value that determines the visibility
     *             of the settings panel. If true, the settings panel will be
     *             displayed; if false, it will be hidden.
     */
    void RenderSettingsPanel(bool* show);
    /**
     * @brief Renders the game control panel in the application.
     */
    void RenderGameControlPanel(bool* show);
    /**
     * @brief Renders the database panel in the application.
     */
    void RenderDatabasePanel(bool* show);
    /**
     * @brief Checks for checkmate and sends a popup if someone wins.
     */
    void Mate();

    void Stalemate();
    /**
     * @brief Retrieves the sprite associated with a given chess piece.
     * 
     * This function returns a shared pointer to a SubTexture object that represents
     * the visual representation of the specified chess piece.
     * 
     * @param p The chess piece for which the sprite is to be retrieved.
     * @return std::shared_ptr<SubTexture> A shared pointer to the SubTexture representing the chess piece.
     */
    std::shared_ptr<SubTexture> GetChessSprite(Piece p);

    /**
     * @brief Handles the event when the window is closed.
     *
     * This function is called to perform necessary actions when the window
     * close event is triggered. It ensures that the application responds
     * appropriately to the window being closed.
     */
    void OnWindowClose();
    /**
     * @brief Handles the event when the window is resized.
     * 
     * This function is called whenever the window is resized and updates
     * the application state accordingly.
     * 
     * @param width The new width of the window.
     * @param height The new height of the window.
     */
    void OnWindowResize(int32_t width, int32_t height);
    /**
     * @brief Handles key press events.
     * 
     * This function is called whenever a key is pressed, released, or held down.
     * It processes the key event based on the provided parameters.
     * 
     * @param key The key code of the key that was pressed or released.
     * @param scancode The system-specific scancode of the key.
     * @param action The action that was performed (e.g., press, release, repeat).
     * @param mods Bitfield describing which modifier keys were held down.
     */
    void OnKeyPressed(int32_t key, int32_t scancode, int32_t action, int32_t mods);
    /**
     * @brief Handles mouse button events.
     * 
     * This function is called whenever a mouse button is pressed or released.
     * It processes the button event and performs the necessary actions based
     * on the button pressed, the action performed, and any modifier keys that
     * are held down.
     * 
     * @param button The mouse button that was pressed or released.
     *               Typically, 0 represents the left button, 1 represents the
     *               right button, and 2 represents the middle button.
     * @param action The action performed on the mouse button. This is usually
     *               GLFW_PRESS for a button press or GLFW_RELEASE for a button
     *               release.
     * @param mods   Modifier keys that were held down during the event. This
     *               is a bitfield combination of GLFW_MOD_SHIFT, GLFW_MOD_CONTROL,
     *               GLFW_MOD_ALT, and GLFW_MOD_SUPER.
     */
    void OnMouseButton(int32_t button, int32_t action, int32_t mods);

    /**
     * @brief Handles the update event from the chess engine.
     * 
     * This function is called when the chess engine provides an update
     * on the best continuation of moves. It processes the provided
     * best continuation and updates the application state accordingly.
     * 
     * @param bestContinuation The best continuation of moves as determined by the chess engine.
     */
    void OnEngineUpdate(const Engine::BestContinuation& bestContinuation);

    void performMove(Square start, Square destinaton, PieceType promotion);

    void botMove(); //executes the move of the engine

    void handleClock();

    void UpdateClock();

    void InitializeEngine();

    void HandleUIAction(UIAction action);


    void HostNetworkGame(int port = 54321); // Port als optionalen Parameter
    void JoinNetworkGame(const std::string& ipAddress, int port = 54321);
    void SendNetworkMove(const std::string& move);
    void DisconnectNetworkGame();
    
    
    std::unique_ptr<NetworkManager> m_NetworkManager; 

private:
    /**
     * @brief A static pointer to the singleton instance of the Application class.
     * 
     * This member variable holds the single instance of the Application class,
     * ensuring that only one instance of the application exists throughout the
     * program's lifecycle. It is used to access the application instance globally.
     */
    static Application* s_Instance;

    /**
     * @brief Pointer to the GLFW window instance.
     * 
     * This member variable holds a pointer to the GLFW window that is used
     * for rendering the application's graphical interface. It is initialized
     * to nullptr and should be properly set up during the initialization phase
     * of the application.
     */
    GLFWwindow* m_Window = nullptr;

    /**
     * @brief Structure to hold window properties.
     * 
     * This structure contains the following properties:
     * - Width: The width of the window.
     * - Height: The height of the window.
     * - Name: The name of the window.
     */
    struct {
        uint32_t Width, Height;
        std::string Name;
    } m_WindowProperties;

    
    GameSettings* settings;
    

    bool m_mate = false;

    bool m_staleMate = false;

    bool rotate = false;

    bool lockRotate = true;

    bool m_gameStarted = false;



    std::chrono::_V2::system_clock::time_point lastFrame;

    /**
     * @brief Represents the chess board used in the application.
     * 
     * This member variable holds the state of the chess board, including the positions
     * of all pieces. It is used to manage and update the game state throughout the 
     * application's lifecycle.
     */
    Board m_Board;
    /**
     * @brief Represents the currently selected piece on the chessboard.
     * 
     * This member variable holds the position of the selected piece on the chessboard.
     * If no piece is selected, it is set to INVALID_SQUARE.
     */
    Square m_SelectedPiece = INVALID_SQUARE;
    /**
     * @brief Indicates whether a piece is currently being held by the player.
     * 
     * This boolean variable is used to track the state of piece interaction
     * within the application. When set to true, it signifies that the player
     * is holding a piece, typically for the purpose of moving it to a new
     * position on the chessboard.
     */
    bool m_IsHoldingPiece = false;  
    int m_IsMovePerformed = 0; //nur ein zähler, beschissener name
    /**
     * @brief Represents the legal moves in a bitboard format.
     * 
     * This member variable stores the legal moves for a chess piece using a bitboard,
     * which is a compact representation of the chessboard where each bit corresponds
     * to a square on the board. A value of 1 indicates a legal move to that square,
     * while a value of 0 indicates an illegal move.
     */
    BitBoard m_LegalMoves = 0;
    BitBoard m_KingCheck = 0;

   

    bool m_wantsPromotion = false;

    Square m_PromotionSquare = INVALID_SQUARE;
    Square m_PromotionStartSquare = INVALID_SQUARE;

    /**
     * @brief A string representing the board position in Forsyth-Edwards Notation (FEN).
     */
    std::string m_BoardFEN;

    std::vector<std::string> m_BoardFENprev;
    int m_BoardFENidx;

    /**
     * @brief An array of shared pointers to SubTexture objects representing chess piece sprites.
     * 
     * This array holds 12 shared pointers, each pointing to a SubTexture object that 
     * represents a different chess piece sprite. The SubTexture class is assumed to 
     * encapsulate the texture data for each chess piece.
     */
    std::array<std::shared_ptr<SubTexture>, 12> m_ChessPieceSprites;



    

   

    // TODO: Make a 'Settings' struct and UI
    glm::vec4 m_LightSquareColour;
    glm::vec4 m_DarkSquareColour;
    glm::vec4 m_LegalMoveColour;
    glm::vec4 m_BackgroundColour;
    glm::vec4 m_KingCheckColour; 

    /**
     * @brief Converts a glm::vec4 color to ImU32 format 
     */
    ImU32 ToImU32(const glm::vec4& colour);
    
    
    

    std::chrono::time_point<std::chrono::high_resolution_clock> m_WhiteStartTime;
    std::chrono::time_point<std::chrono::high_resolution_clock> m_BlackStartTime;
    std::chrono::milliseconds m_WhiteTimeLeft;
    std::chrono::milliseconds m_BlackTimeLeft;


    std::unique_ptr<WindowManager> m_WindowManager;
    std::unique_ptr<GameStateManager> m_GameState;
    std::unique_ptr<UIManager> m_UI;
    ClockManager* m_Clock;

    AppState m_AppState = AppState::Initializing;
    
};
