// database.cpp
#include "Database/database.h" 
#include <sqlite3.h>
#include <stdexcept>
#include <iostream>
#include <sstream>


std::string ChessDatabase::safe_get_text(sqlite3_stmt* stmt, int col_idx) {
    if (sqlite3_column_type(stmt, col_idx) == SQLITE_NULL) {
        return "";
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


ChessDatabase::ChessDatabase(const std::string& db_path) {
    if (sqlite3_open(db_path.c_str(), &m_db_handle_) != SQLITE_OK) {
        std::string errmsg = m_db_handle_ ? sqlite3_errmsg(m_db_handle_) : "SQLite C-API error: sqlite3_open failed and could not allocate memory for error message.";
        if (m_db_handle_) { // Nur schließen, wenn Handle != nullptr
            sqlite3_close(m_db_handle_);
        }
        m_db_handle_ = nullptr;
        throw std::runtime_error("Cannot open database: " + db_path + " - Error: " + errmsg);
    }
    std::cout << "ChessDatabase: Datenbank '" << db_path << "' erfolgreich geöffnet/erstellt." << std::endl;
}

ChessDatabase::~ChessDatabase() {
    if (m_db_handle_) {
        sqlite3_close(m_db_handle_);
        m_db_handle_ = nullptr;
        std::cout << "ChessDatabase: Datenbankverbindung geschlossen." << std::endl;
    }
}

std::vector<GameHeader> ChessDatabase::findGames(
    const std::string& white_player_filter,
    const std::string& black_player_filter,
    const std::string& event_filter,
    const std::string& eco_filter,
    int limit) {

    std::vector<GameHeader> games;
    const char* sql = "SELECT game_id, white, black, result FROM games LIMIT 10;"; // Nur ein paar Spalten zum Testen
    sqlite3_stmt* stmt = nullptr;

    std::cout << "TEST-SQL (findGames): " << sql << std::endl;

    if (sqlite3_prepare_v2(m_db_handle_, sql, -1, &stmt, nullptr) != SQLITE_OK) {
        std::cerr << "Fehler beim Vorbereiten des Test-SQL (games): " << sqlite3_errmsg(m_db_handle_) << std::endl;
        return games;
    }

    std::cout << "Test-SQL (games) vorbereitet. Versuche, Zeilen zu lesen..." << std::endl;
    int row_count = 0;
    while (sqlite3_step(stmt) == SQLITE_ROW) {
        row_count++;
        int id = sqlite3_column_int(stmt, 0);
        const unsigned char* white_player_raw = sqlite3_column_text(stmt, 1);
        std::string white_player = white_player_raw ? (const char*)white_player_raw : "N/A";
        // ... (weitere Spalten bei Bedarf lesen) ...
        std::cout << "Gefundenes Spiel (Test): ID=" << id << ", Weiß=" << white_player << std::endl;

        // Du könntest hier auch versuchen, es in einen GameHeader zu packen,
        // aber für den reinen "Lesetest" reicht die Ausgabe.
    }
    std::cout << "Test-SQL (games): " << row_count << " Zeilen verarbeitet." << std::endl;

    if (row_count == 0 && sqlite3_errcode(m_db_handle_) != SQLITE_DONE && sqlite3_errcode(m_db_handle_) != SQLITE_OK) {
         std::cerr << "Fehler beim Ausführen von sqlite3_step (games): " << sqlite3_errmsg(m_db_handle_) << std::endl;
    }


    sqlite3_finalize(stmt);
    return games; // Gibt eine leere Liste zurück, da wir nichts hinzugefügt haben, aber wir sehen die couts
}

std::vector<MoveData> ChessDatabase::getMovesForGame(int game_db_id) {
    std::vector<MoveData> moves;
    std::string sql = "SELECT m.move_id, m.move_number, m.white_move, m.move_san, m.move_uci, "
                      "m.position_fen AS fen_after_move, m.eval_before, m.eval_after, m.eval_diff "
                      "FROM moves m "
                      "WHERE m.game_id = ? "
                      "ORDER BY m.move_id ASC;";

    // std::cout << "Executing SQL (getMovesForGame for game_id " << game_db_id << "): " << sql << std::endl;

    sqlite3_stmt* stmt = nullptr;
    if (sqlite3_prepare_v2(m_db_handle_, sql.c_str(), -1, &stmt, nullptr) != SQLITE_OK) {
        std::cerr << "ChessDatabase Error: Failed to prepare getMovesForGame statement: " << sqlite3_errmsg(m_db_handle_) << std::endl;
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
        move.eval_score_before_move = safe_get_double(stmt, 6).value_or(0.0);
        move.eval_score_after_move = safe_get_double(stmt, 7).value_or(0.0);
        move.eval_difference = safe_get_double(stmt, 8).value_or(0.0);
        moves.push_back(move);
    }

    sqlite3_finalize(stmt);
    return moves;
}

std::optional<FullGameData> ChessDatabase::loadFullGame(int game_db_id) {
    FullGameData full_game_data;

    std::string sql_header = "SELECT g.game_id, g.date, g.event, g.site, g.round, g.result, g.eco, "
                             "g.white_elo, g.black_elo, g.white AS white_name, g.black AS black_name "
                             "FROM games g "
                             "WHERE g.game_id = ?;";

    // std::cout << "Executing SQL (loadFullGame header for game_id " << game_db_id << "): " << sql_header << std::endl;

    sqlite3_stmt* stmt_header = nullptr;
    if (sqlite3_prepare_v2(m_db_handle_, sql_header.c_str(), -1, &stmt_header, nullptr) != SQLITE_OK) {
        std::cerr << "ChessDatabase Error: Failed to prepare loadFullGame (header) statement: " << sqlite3_errmsg(m_db_handle_) << std::endl;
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
        std::cerr << "ChessDatabase: Game with ID " << game_db_id << " not found in games table." << std::endl;
        sqlite3_finalize(stmt_header);
        return std::nullopt;
    }
    sqlite3_finalize(stmt_header);

    full_game_data.moves = getMovesForGame(game_db_id);
    if (full_game_data.moves.empty() && sqlite3_errcode(m_db_handle_) == SQLITE_OK) { // Prüfe, ob getMovesForGame leer zurückgab, aber kein DB Fehler vorlag
        std::cerr << "ChessDatabase: No moves found for game with ID " << game_db_id << ". This might be expected if the game has no moves." << std::endl;
    }


    return full_game_data;
}