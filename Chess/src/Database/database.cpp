// chess_database.cpp
#include "database.h"
#include <sqlite3.h>
#include <stdexcept> // Für std::runtime_error
#include <iostream>  // Für Debug-Ausgaben (optional)
#include <sstream>   // Für String-Konstruktion in findGames

// --- Implementierung der statischen Hilfsmethoden ---
std::string ChessDatabase::safe_get_text(sqlite3_stmt* stmt, int col_idx) {
    if (sqlite3_column_type(stmt, col_idx) == SQLITE_NULL) {
        return ""; // Oder einen anderen Default-Wert, falls gewünscht
    }
    const unsigned char* text = sqlite3_column_text(stmt, col_idx);
    return text ? reinterpret_cast<const char*>(text) : "";
}

std::optional<int> ChessDatabase::safe_get_int(sqlite3_stmt* stmt, int col_idx) {
    if (sqlite3_column_type(stmt, col_idx) == SQLITE_NULL) {
        return std::nullopt;
    }
    return sqlite3_column_int(stmt, col_idx);
}

std::optional<double> ChessDatabase::safe_get_double(sqlite3_stmt* stmt, int col_idx) {
    if (sqlite3_column_type(stmt, col_idx) == SQLITE_NULL) {
        return std::nullopt;
    }
    return sqlite3_column_double(stmt, col_idx);
}


// --- Implementierung der ChessDatabase Methoden ---
ChessDatabase::ChessDatabase(const std::string& db_path) {
    if (sqlite3_open(db_path.c_str(), &m_db_handle_) != SQLITE_OK) {
        std::string errmsg = m_db_handle_ ? sqlite3_errmsg(m_db_handle_) : "SQLite could not allocate memory for error message";
        if (m_db_handle_) sqlite3_close(m_db_handle_); // Versuch zu schließen, wenn handle teilw. initialisiert wurde
        m_db_handle_ = nullptr;
        throw std::runtime_error("Cannot open database: " + errmsg);
    }
    // Optional: Setze PRAGMA foreign_keys = ON; wenn du Foreign Key Constraints nutzt und sie aktiv sein sollen
    // sqlite3_exec(db_handle_, "PRAGMA foreign_keys = ON;", 0, 0, 0);
    std::cout << "Database opened successfully: " << db_path << std::endl;
}

ChessDatabase::~ChessDatabase() {
    if (m_db_handle_) {
        sqlite3_close(m_db_handle_);
        m_db_handle_ = nullptr;
        std::cout << "Database closed." << std::endl;
    }
}

std::vector<GameHeader> ChessDatabase::findGames(
    const std::string& white_player_filter,
    const std::string& black_player_filter,
    const std::string& event_filter,
    const std::string& eco_filter,
    int limit) {

    std::vector<GameHeader> games;
    std::string sql_base = "SELECT g.game_id, g.date, g.event, g.site, g.round, g.result, g.eco, "
                           "g.white_elo, g.black_elo, p_white.name AS white_name, p_black.name AS black_name "
                           "FROM games g "
                           "JOIN players p_white ON g.white_player_id = p_white.player_id "
                           "JOIN players p_black ON g.black_player_id = p_black.player_id";
    std::stringstream sql_query_ss;
    sql_query_ss << sql_base;

    std::vector<std::string> conditions;
    std::vector<std::string> bind_params; // Parameter für LIKE Abfragen

    if (!white_player_filter.empty()) {
        conditions.push_back("p_white.name LIKE ?");
        bind_params.push_back("%" + white_player_filter + "%");
    }
    if (!black_player_filter.empty()) {
        conditions.push_back("p_black.name LIKE ?");
        bind_params.push_back("%" + black_player_filter + "%");
    }
    if (!event_filter.empty()) {
        conditions.push_back("g.event LIKE ?");
        bind_params.push_back("%" + event_filter + "%");
    }
    if (!eco_filter.empty()) {
        conditions.push_back("g.eco LIKE ?");
        bind_params.push_back("%" + eco_filter + "%");
    }

    if (!conditions.empty()) {
        sql_query_ss << " WHERE ";
        for (size_t i = 0; i < conditions.size(); ++i) {
            sql_query_ss << conditions[i] << (i < conditions.size() - 1 ? " AND " : "");
        }
    }
    sql_query_ss << " ORDER BY g.game_id DESC LIMIT ?;"; // Neueste Spiele zuerst, oder g.date DESC

    sqlite3_stmt* stmt = nullptr;
    if (sqlite3_prepare_v2(m_db_handle_, sql_query_ss.str().c_str(), -1, &stmt, nullptr) != SQLITE_OK) {
        std::cerr << "Failed to prepare findGames statement: " << sqlite3_errmsg(m_db_handle_) << std::endl;
        return games;
    }

    // Parameter binden
    int param_idx = 1;
    for (const auto& param_val : bind_params) {
        sqlite3_bind_text(stmt, param_idx++, param_val.c_str(), -1, SQLITE_STATIC);
    }
    sqlite3_bind_int(stmt, param_idx, limit);


    while (sqlite3_step(stmt) == SQLITE_ROW) {
        GameHeader header;
        header.game_db_id = sqlite3_column_int(stmt, 0);
        header.date = safe_get_text(stmt, 1);
        header.event = safe_get_text(stmt, 2);
        header.site = safe_get_text(stmt, 3);
        header.round = safe_get_text(stmt, 4);
        header.result = safe_get_text(stmt, 5);
        header.eco_code = safe_get_text(stmt, 6);
        header.white_elo = safe_get_int(stmt, 7);
        header.black_elo = safe_get_int(stmt, 8);
        header.white_player_name = safe_get_text(stmt, 9);
        header.black_player_name = safe_get_text(stmt, 10);
        games.push_back(header);
    }

    sqlite3_finalize(stmt);
    return games;
}

std::vector<MoveData> ChessDatabase::getMovesForGame(int game_db_id) {
    std::vector<MoveData> moves;
    // Wichtig: Die Reihenfolge der Züge muss korrekt sein!
    // Dein Python Skript fügt Züge sequentiell ein, moves.move_id (PK) ist auto-inkrementierend
    // Alternativ: ORDER BY m.move_number, m.white_move (wenn white_move=1 für weiß und 0 für schwarz)
    // Wenn move_number den Halbzug zählt (1. e4, 2. e5), dann ORDER BY m.move_number ASC
    // Wenn move_number den Vollzug zählt (1. e4 e5, 2. Nf3 Nc6), dann ORDER BY m.move_number ASC, m.white_move DESC (damit Weiß zuerst kommt)
    // Dein Python Skript: move_number erhöht sich *nach* Schwarz' Zug. white_move ist 1 für weiß.
    // Also sollte ORDER BY m.move_number ASC, m.white_move DESC passen,
    // ODER einfach m.move_id ASC, wenn die IDs verlässlich sequentiell sind.
    // Ich nehme hier m.move_id an, da es der Primärschlüssel ist und i.d.R. die Einfügereihenfolge widerspiegelt.
    std::string sql = "SELECT m.move_id, m.move_number, m.white_move, m.move_san, m.move_uci, "
                      "p.fen AS fen_after_move, m.eval_before, m.eval_after, m.eval_diff "
                      "FROM moves m "
                      "JOIN positions p ON m.position_id = p.position_id "
                      "WHERE m.game_id = ? "
                      "ORDER BY m.move_id ASC;"; // Sicherste Annahme für die Reihenfolge

    sqlite3_stmt* stmt = nullptr;
    if (sqlite3_prepare_v2(m_db_handle_, sql.c_str(), -1, &stmt, nullptr) != SQLITE_OK) {
        std::cerr << "Failed to prepare getMovesForGame statement: " << sqlite3_errmsg(m_db_handle_) << std::endl;
        return moves;
    }

    sqlite3_bind_int(stmt, 1, game_db_id);

    while (sqlite3_step(stmt) == SQLITE_ROW) {
        MoveData move;
        move.move_db_id = sqlite3_column_int(stmt, 0);
        move.move_number_in_game = sqlite3_column_int(stmt, 1);
        move.played_by_white = (sqlite3_column_int(stmt, 2) == 1);
        move.san = safe_get_text(stmt, 3);
        move.uci = safe_get_text(stmt, 4);
        move.fen_after_move = safe_get_text(stmt, 5);
        
        auto eval_before_opt = safe_get_double(stmt, 6);
        move.eval_score_before_move = eval_before_opt.value_or(0.0); // Default 0.0 wenn NULL

        auto eval_after_opt = safe_get_double(stmt, 7);
        move.eval_score_after_move = eval_after_opt.value_or(0.0);

        auto eval_diff_opt = safe_get_double(stmt, 8);
        move.eval_difference = eval_diff_opt.value_or(0.0);

        moves.push_back(move);
    }

    sqlite3_finalize(stmt);
    return moves;
}

std::optional<FullGameData> ChessDatabase::loadFullGame(int game_db_id) {
    FullGameData full_game_data;

    // 1. Lade GameHeader
    std::string sql_header = "SELECT g.game_id, g.date, g.event, g.site, g.round, g.result, g.eco, "
                             "g.white_elo, g.black_elo, p_white.name AS white_name, p_black.name AS black_name "
                             "FROM games g "
                             "JOIN players p_white ON g.white_player_id = p_white.player_id "
                             "JOIN players p_black ON g.black_player_id = p_black.player_id "
                             "WHERE g.game_id = ?;";

    sqlite3_stmt* stmt_header = nullptr;
    if (sqlite3_prepare_v2(m_db_handle_, sql_header.c_str(), -1, &stmt_header, nullptr) != SQLITE_OK) {
        std::cerr << "Failed to prepare loadFullGame (header) statement: " << sqlite3_errmsg(m_db_handle_) << std::endl;
        return std::nullopt;
    }

    sqlite3_bind_int(stmt_header, 1, game_db_id);

    if (sqlite3_step(stmt_header) == SQLITE_ROW) {
        full_game_data.header.game_db_id = sqlite3_column_int(stmt_header, 0);
        full_game_data.header.date = safe_get_text(stmt_header, 1);
        full_game_data.header.event = safe_get_text(stmt_header, 2);
        full_game_data.header.site = safe_get_text(stmt_header, 3);
        full_game_data.header.round = safe_get_text(stmt_header, 4);
        full_game_data.header.result = safe_get_text(stmt_header, 5);
        full_game_data.header.eco_code = safe_get_text(stmt_header, 6);
        full_game_data.header.white_elo = safe_get_int(stmt_header, 7);
        full_game_data.header.black_elo = safe_get_int(stmt_header, 8);
        full_game_data.header.white_player_name = safe_get_text(stmt_header, 9);
        full_game_data.header.black_player_name = safe_get_text(stmt_header, 10);
    } else {
        std::cerr << "Game with ID " << game_db_id << " not found." << std::endl;
        sqlite3_finalize(stmt_header);
        return std::nullopt; // Spiel nicht gefunden
    }
    sqlite3_finalize(stmt_header);

    // 2. Lade Züge
    full_game_data.moves = getMovesForGame(game_db_id);

    // Initial FEN wird vom Default-Konstruktor von FullGameData gesetzt.
    // Dein Python-Skript speichert keine abweichenden Start-FENs, daher ist das ok.

    return full_game_data;
}