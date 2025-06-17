#ifndef DATABASE_H
#define DATABASE_H

#include <string>
#include <vector>
#include <optional>

struct sqlite3;
struct sqlite3_stmt;

struct MoveData {
    int move_db_id;
    int move_number_in_game;
    bool played_by_white;
    std::string san;
    std::string uci;
    std::string fen_after_move; // Wird direkt aus moves.position_fen gelesen
    double eval_score_before_move;
    double eval_score_after_move;
    double eval_difference;
};

struct GameHeader {
    int game_db_id;
    std::string white_player_name; // Wird direkt aus games.white gelesen
    std::string black_player_name; // Wird direkt aus games.black gelesen
    std::optional<int> white_elo;
    std::optional<int> black_elo;
    std::string date;
    std::string event;
    std::string site;
    std::string round;
    std::string result;
    std::string eco_code;
};

struct FullGameData {
    GameHeader header;
    std::vector<MoveData> moves;
    std::string initial_fen;

    FullGameData() : initial_fen("rnbqkbnr/pppppppp/8/8/8/8/PPPPPPPP/RNBQKBNR w KQkq - 0 1") {}
};

class ChessDatabase {
public:
    explicit ChessDatabase(const std::string& db_path);
    ~ChessDatabase();

    ChessDatabase(const ChessDatabase&) = delete;
    ChessDatabase& operator=(const ChessDatabase&) = delete;
    ChessDatabase(ChessDatabase&&) = delete;
    ChessDatabase& operator=(ChessDatabase&&) = delete;

    std::vector<GameHeader> findGames(
        const std::string& white_player_filter = "",
        const std::string& black_player_filter = "",
        const std::string& event_filter = "",
        const std::string& eco_filter = "",
        int limit = 50
    );
    std::optional<FullGameData> loadFullGame(int game_db_id);

private:
    sqlite3* m_db_handle_ = nullptr;
    std::vector<MoveData> getMovesForGame(int game_db_id);

    static std::string safe_get_text(sqlite3_stmt* stmt, int col_idx);
    static std::optional<int> safe_get_int(sqlite3_stmt* stmt, int col_idx);
    static std::optional<double> safe_get_double(sqlite3_stmt* stmt, int col_idx);
};

#endif 