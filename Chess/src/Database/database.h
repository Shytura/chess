#ifndef CHESS_DATABASE_H
#define CHESS_DATABASE_H

#include <string>
#include <vector>
#include <filesystem>
#include <optional>
#include "../Database/database.h"
#define LIMIT 300

// Forward declarations for SQLite types to avoid including <sqlite3.h> in the header.
struct sqlite3;
struct sqlite3_stmt;

// Represents a comment for a chess move.
struct CommentData {
    int comment_id;
    int move_db_id;
    std::string source;
    std::string text;
};

// Represents a single chess move loaded from the database.
struct MoveData {
    int move_db_id;
    int move_number_in_game;
    bool played_by_white;
    std::string san = "";
    std::string uci = "";
    std::string fen_after_move = "";
    double eval_score_before_move;
    double eval_score_after_move;
    double eval_difference;
    std::vector<CommentData> comments;
};

// Represents the header information of a chess game.
struct GameHeader {
    int game_db_id;
    std::string white_player_name;
    std::string black_player_name;
    std::optional<int> white_elo;
    std::optional<int> black_elo;
    std::string date;
    std::string event;
    std::string site;
    std::string round;
    std::string result;
    std::string eco_code;
    std::string source;
    bool is_quiz = false;
    std::string quiz_tag;
};

// Contains all data of a complete chess game, including header and moves.
struct FullGameData {
    GameHeader header;
    std::vector<MoveData> moves;
    std::string initial_fen;
    FullGameData() : initial_fen("rnbqkbnr/pppppppp/8/8/8/8/PPPPPPPP/RNBQKBNR w KQkq - 0 1") {}
};

// Interface for reading chess game data from an SQLite database.
class ChessDatabase {
public:
    #ifdef _WIN32
    ChessDatabase(const std::string& db_path_as_string);
    #else
    explicit ChessDatabase(const std::filesystem::path& db_path);
    #endif
    ~ChessDatabase();

    ChessDatabase(const ChessDatabase&) = delete;
    ChessDatabase& operator=(const ChessDatabase&) = delete;
    ChessDatabase(ChessDatabase&&) = delete;
    ChessDatabase& operator=(ChessDatabase&&) = delete;

    // Search for games matching the given filter criteria.
    std::vector<GameHeader> findGames(
        const std::string& white_player_filter = "",
        const std::string& black_player_filter = "",
        const std::string& event_filter = "",
        const std::string& eco_filter = "",
        int sort_column = 0,
        bool sort_ascending = true,
        int limit = 300
    );

    std::vector<GameHeader> findGamesWithBlunder(double min_eval_diff = 2.5, int limit = LIMIT);
    std::vector<GameHeader> findGamesWithMissedMate(int limit);
    std::vector<GameHeader> findPerfectGames(int limit);
    std::vector<GameHeader> findGamesWithComeback(int limit);
    std::vector<GameHeader> findGamesGlobalSearch(const std::string& search_term, int sort_column = 0, bool sort_ascending = true, int limit = LIMIT);
    std::vector<GameHeader> findGamesLimitedSearch(const std::string& search_term, int sort_column = 0, bool sort_ascending = true, int limit = LIMIT);
    

    void updateEvalAfterMoveById(int move_id, float eval_after_move);
    int getOrCreatePlayer(std::string player_name, std::string title = "", int elo = 1000, int fide_id = 0);
    int createGame(const GameHeader& game_header);
    int createMove(int game_id, const MoveData& move);
    int getOrCreatePosition(const std::string& fen, const std::string& position_hash = "");

    // Loads the full data of a specific game by its database ID.
    std::optional<FullGameData> loadFullGame(int game_db_id);

    // Loads all moves for a given game.
    std::vector<MoveData> getMovesForGame(int game_db_id);
    std::vector<CommentData> getCommentsForGame(int game_db_id);

    std::vector<MoveData> loadRandomQuiz();

    void storeComment(CommentData comment);

    std::vector<GameHeader> findQuizLimitedSearch(const std::string& search_term, int sort_column = 0, bool sort_ascending = true, int limit = LIMIT);

private:
    sqlite3* m_db_handle_ = nullptr;

    static std::string safe_get_text(sqlite3_stmt* stmt, int col_idx);
    static std::optional<int> safe_get_int(sqlite3_stmt* stmt, int col_idx);
    static std::optional<double> safe_get_double(sqlite3_stmt* stmt, int col_idx);
};

#endif // CHESS_DATABASE_H