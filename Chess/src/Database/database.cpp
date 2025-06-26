// ChessDatabase.cpp
#include "Database/database.h" // Dein Header für die ChessDatabase Klasse
#include <sqlite3.h>
#include <stdexcept>
#include <iostream>
#include <sstream>
#include <filesystem>

// --- Implementierung der statischen Hilfsmethoden der Klasse ChessDatabase ---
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
#ifdef _WIN32
ChessDatabase::ChessDatabase(const std::string& db_path_as_string) { // db_path_as_string ist der Dateiname als std::string
    // Direkt db_path_as_string.c_str() verwenden, da es schon ein char* ist
    if (sqlite3_open(db_path_as_string.c_str(), &m_db_handle_) != SQLITE_OK) {
        // ... Fehlerbehandlung ...
        throw std::runtime_error("Kann Datenbank nicht öffnen: " + db_path_as_string + " - Fehler: " + sqlite3_errmsg(m_db_handle_));
    }
    std::cout << "Datenbank erfolgreich geöffnet: " << db_path_as_string << std::endl;
}
#else
// --- Implementierung der ChessDatabase Methoden ---
ChessDatabase::ChessDatabase(const std::filesystem::path& db_path) {
    // Öffnet die Verbindung zur Datenbank, die von deinem Python-Skript erstellt wurde.
    if (sqlite3_open(db_path.c_str(), &m_db_handle_) != SQLITE_OK) {
        std::string errmsg = m_db_handle_ ? sqlite3_errmsg(m_db_handle_) : "SQLite konnte Fehlerpuffer nicht allokieren";
        if (m_db_handle_) sqlite3_close(m_db_handle_);
        m_db_handle_ = nullptr;
        throw std::runtime_error("Kann Datenbank nicht öffnen: " + db_path.string() + " - Fehler: " + errmsg);
    }
    // Optional: PRAGMA foreign_keys = ON; (obwohl Python das schon setzt)
    // sqlite3_exec(m_db_handle_, "PRAGMA foreign_keys = ON;", 0, 0, 0);
    std::cout << "Datenbank erfolgreich geöffnet: " << db_path << std::endl;
}
#endif
ChessDatabase::~ChessDatabase() {
    if (m_db_handle_) {
        sqlite3_close(m_db_handle_);
        m_db_handle_ = nullptr;
        std::cout << "Datenbankverbindung geschlossen." << std::endl;
    }
}



std::vector<GameHeader> ChessDatabase::findGamesGlobalSearch(
    const std::string& search_term, 
    int sort_column, 
    bool sort_ascending, 
    int limit) {
    
    std::vector<GameHeader> games;
    
    // Map UI column indices to SQL column names
    const char* column_names[] = {
        "g.game_id",        // 0 - ID
        "p_white.name",     // 1 - White Player
        "p_black.name",     // 2 - Black Player  
        "g.result",         // 3 - Result
        "g.date"            // 4 - Date
    };
    
    // Build SQL query - with or without WHERE clause based on search_term
    std::string sql = "SELECT g.game_id, g.date, g.event, g.site, g.round, g.result, g.eco, "
                      "g.white_elo, g.black_elo, p_white.name AS white_name, p_black.name AS black_name "
                      "FROM games g "
                      "JOIN players p_white ON g.white_player_id = p_white.player_id "
                      "JOIN players p_black ON g.black_player_id = p_black.player_id ";
    
    // Only add WHERE clause if search term is not empty
    if (!search_term.empty()) {
        sql += "WHERE g.is_quiz = 0 AND (p_white.name LIKE ? OR "
               "       p_black.name LIKE ? OR "
               "       g.event LIKE ? OR "
               "       g.site LIKE ? OR "
               "       g.result LIKE ? OR "
               "       g.date LIKE ? OR "
               "       g.eco LIKE ? OR "
               "       g.round LIKE ?) ";
    } else {
        sql += "WHERE g.is_quiz = 0 "; // Nur Spiele, die keine Quizspiele sind
    }
    
    // Add sorting
    if (sort_column >= 0 && sort_column < 5) {
        sql += "ORDER BY " + std::string(column_names[sort_column]);
    } else {
        sql += "ORDER BY g.game_id "; // Default sorting
    }
    sql += sort_ascending ? " ASC " : " DESC ";
    
    sql += " LIMIT ?;";

    printf("SQL Query: %s\n", sql.c_str());

    sqlite3_stmt* stmt = nullptr;
    if (sqlite3_prepare_v2(m_db_handle_, sql.c_str(), -1, &stmt, nullptr) != SQLITE_OK) {
        std::cerr << "Fehler beim Vorbereiten der findGamesGlobalSearch-Anweisung: " << sqlite3_errmsg(m_db_handle_) << std::endl;
        return games;
    }

    int param_index = 1;
    
    // Only bind search parameters if search term is not empty
    if (!search_term.empty()) {
        std::string search_pattern = "%" + search_term + "%";
        for (int i = 1; i <= 8; i++) {
            sqlite3_bind_text(stmt, param_index++, search_pattern.c_str(), -1, SQLITE_STATIC);
        }
    }
    
    // Bind the limit parameter (always the last parameter)
    sqlite3_bind_int(stmt, param_index, limit);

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
    printf("Found %zu games\n", games.size());
    return games;
}

std::vector<GameHeader> ChessDatabase::findGames(
    const std::string& white_player_filter,
    const std::string& black_player_filter,
    const std::string& event_filter,
    const std::string& eco_filter,
    int sort_column ,
    bool sort_ascending,
    int limit) {
    // ... (Implementierung ist schon korrekt und passt zum Python-Schema) ...
    // Beispielhafte Query:
    // SELECT g.game_id, g.date, g.event, g.site, g.round, g.result, g.eco,
    //        g.white_elo, g.black_elo, p_white.name AS white_name, p_black.name AS black_name
    // FROM games g
    // JOIN players p_white ON g.white_player_id = p_white.player_id
    // JOIN players p_black ON g.black_player_id = p_black.player_id
    // WHERE ... (Filterbedingungen) ...
    // ORDER BY g.game_id DESC LIMIT ?;

    std::vector<GameHeader> games;
    std::string sql_base = "SELECT g.game_id, g.date, g.event, g.site, g.round, g.result, g.eco, "
                           "g.white_elo, g.black_elo, p_white.name AS white_name, p_black.name AS black_name "
                           "FROM games g "
                           "JOIN players p_white ON g.white_player_id = p_white.player_id "
                           "JOIN players p_black ON g.black_player_id = p_black.player_id";
    std::stringstream sql_query_ss;
    sql_query_ss << sql_base;

    std::vector<std::string> conditions;
    std::vector<std::string> bind_params;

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
    if (!eco_filter.empty()) { // Annahme: eco_filter ist der ECO-Code
        conditions.push_back("g.eco LIKE ?");
        bind_params.push_back(eco_filter + "%"); // Suche nach Präfix oder exakt, je nach Bedarf
    }

    if (!conditions.empty()) {
        sql_query_ss << " WHERE ";
        for (size_t i = 0; i < conditions.size(); ++i) {
            sql_query_ss << conditions[i] << (i < conditions.size() - 1 ? " AND " : "");
        }
    }
    sql_query_ss << " ORDER BY g.game_id DESC LIMIT ?;";

    sqlite3_stmt* stmt = nullptr;
    if (sqlite3_prepare_v2(m_db_handle_, sql_query_ss.str().c_str(), -1, &stmt, nullptr) != SQLITE_OK) {
        std::cerr << "Fehler beim Vorbereiten der findGames-Anweisung: " << sqlite3_errmsg(m_db_handle_) << std::endl;
        return games;
    }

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
        header.white_elo = safe_get_int(stmt, 7); // SQLite holt int, Konvertierung zu optional<int>
        header.black_elo = safe_get_int(stmt, 8);
        header.white_player_name = safe_get_text(stmt, 9);
        header.black_player_name = safe_get_text(stmt, 10);
        games.push_back(header);
    }

    sqlite3_finalize(stmt);
    return games;
}

std::vector<MoveData> ChessDatabase::getMovesForGame(int game_db_id) {
    // ... (Implementierung ist schon korrekt und passt zum Python-Schema) ...
    // Beispielhafte Query:
    // SELECT m.move_id, m.move_number, m.white_move, m.move_san, m.move_uci,
    //        p.fen AS fen_after_move, m.eval_before, m.eval_after, m.eval_diff
    // FROM moves m
    // JOIN positions p ON m.position_id = p.position_id
    // WHERE m.game_id = ?
    // ORDER BY m.move_id ASC; // Stellt chronologische Reihenfolge sicher

    std::vector<MoveData> moves_data; // Geändert von 'moves' zu 'moves_data' um Namenskonflikt zu vermeiden
    std::string sql = "SELECT m.move_id, m.move_number, m.white_move, m.move_san, m.move_uci, "
                      "p.fen AS fen_after_move, m.eval_before, m.eval_after, m.eval_diff, "
                      "c.comment_id, c.source_text, c.comment_text "
                      "FROM moves m "
                      "JOIN positions p ON m.position_id = p.position_id "
                      "LEFT JOIN comments c ON m.move_id = c.move_id "
                      "WHERE m.game_id = ? "
                      "ORDER BY m.move_id ASC;";

    sqlite3_stmt* stmt = nullptr;
    if (sqlite3_prepare_v2(m_db_handle_, sql.c_str(), -1, &stmt, nullptr) != SQLITE_OK) {
        std::cerr << "Fehler beim Vorbereiten der getMovesForGame-Anweisung: " << sqlite3_errmsg(m_db_handle_) << std::endl;
        return moves_data;
    }

    sqlite3_bind_int(stmt, 1, game_db_id);

    int last_move_id = -1;
    MoveData* current_move = nullptr;

    while (sqlite3_step(stmt) == SQLITE_ROW) {
        int move_id = sqlite3_column_int(stmt, 0);
        if(move_id != last_move_id) {
            // Neuer Zug, also neuen MoveData anlegen
            MoveData move;
            move.move_db_id = move_id;
            move.move_number_in_game = sqlite3_column_int(stmt, 1);
            move.played_by_white = (sqlite3_column_int(stmt, 2) == 1); // Dein Python speichert 0/1
            move.san = safe_get_text(stmt, 3);
            move.uci = safe_get_text(stmt, 4);
            move.fen_after_move = safe_get_text(stmt, 5);
            move.eval_score_before_move = safe_get_double(stmt, 6).value_or(0.0); // value_or für Default
            move.eval_score_after_move = safe_get_double(stmt, 7).value_or(0.0);
            move.eval_difference = safe_get_double(stmt, 8).value_or(0.0);
            moves_data.push_back(move);
            current_move = &moves_data.back(); // Zeiger auf den aktuellen Zug
            last_move_id = move_id; // Update last_move_id
        }
        if (sqlite3_column_type(stmt, 9) != SQLITE_NULL) {
            CommentData comment;
            comment.comment_id = sqlite3_column_int(stmt, 9);
            comment.move_db_id = move_id;
            comment.source = safe_get_text(stmt, 10);
            comment.text = safe_get_text(stmt, 11);
            current_move->comments.push_back(comment);
        }
        
    }

    sqlite3_finalize(stmt);
    return moves_data;
}

std::vector<MoveData> ChessDatabase::loadRandomQuiz(){
    std::vector<MoveData> moves_data; // Geändert von 'moves' zu 'moves_data' um Namenskonflikt zu vermeiden
    std::string sql = "SELECT g.game_id, "
                      "m.move_id, m.move_number, m.white_move, m.move_san, m.move_uci, "
                      "p.fen AS fen_after_move "
                      "FROM games g "
                      "JOIN moves m ON g.game_id = m.game_id "
                      "JOIN positions p ON m.position_id = p.position_id "
                      "WHERE g.is_quiz = 1 AND g.game_id = ("
                      "    SELECT game_id FROM games WHERE is_quiz = 1 ORDER BY RANDOM() LIMIT 1"
                      ") "
                      "ORDER BY m.move_id ASC;";
    sqlite3_stmt* stmt = nullptr;
    if (sqlite3_prepare_v2(m_db_handle_, sql.c_str(), -1, &stmt, nullptr) != SQLITE_OK) {
        std::cerr << "Fehler beim Vorbereiten der getMovesForGame-Anweisung: " << sqlite3_errmsg(m_db_handle_) << std::endl;
        return moves_data;
    }

     

    while (sqlite3_step(stmt) == SQLITE_ROW) {
        MoveData move;
        move.move_db_id = sqlite3_column_int(stmt, 1);
        move.move_number_in_game = sqlite3_column_int(stmt, 2);
        move.played_by_white = (sqlite3_column_int(stmt, 3) == 1); // Dein Python speichert 0/1
        move.san = safe_get_text(stmt, 4);
        move.uci = safe_get_text(stmt, 5);
        move.fen_after_move = safe_get_text(stmt, 6);
        moves_data.push_back(move);
    }


    sqlite3_finalize(stmt);

    return moves_data;
}

std::vector<CommentData> ChessDatabase::getCommentsForGame(int game_db_id) {
    // Diese Methode lädt alle Kommentare für ein bestimmtes Spiel.
    // Die Tabelle 'comments' muss existieren und die Spalten 'move_id', 'source_text' und 'comment_text' haben.
    std::vector<CommentData> comments;
    std::string sql = "SELECT c.comment_id, c.move_id, c.source_text, c.comment_text "
                      "FROM comments c "
                      "JOIN moves m ON c.move_id = m.move_id "
                      "WHERE m.game_id = ?;";

    sqlite3_stmt* stmt = nullptr;
    if (sqlite3_prepare_v2(m_db_handle_, sql.c_str(), -1, &stmt, nullptr) != SQLITE_OK) {
        std::cerr << "Fehler beim Vorbereiten von getCommentsForGame: " << sqlite3_errmsg(m_db_handle_) << std::endl;
        return comments;
    }

    sqlite3_bind_int(stmt, 1, game_db_id);

    while (sqlite3_step(stmt) == SQLITE_ROW) {
        CommentData comment;
        comment.comment_id = sqlite3_column_int(stmt, 0);
        comment.move_db_id = sqlite3_column_int(stmt, 1);
        comment.source = safe_get_text(stmt, 2);
        comment.text = safe_get_text(stmt, 3);
        comments.push_back(comment);
    }

    sqlite3_finalize(stmt);
    return comments;
}

void ChessDatabase::storeComment(CommentData comment) {
    // Diese Methode speichert einen Kommentar für einen Zug in der Datenbank.
    // Die Tabelle 'move_comments' muss existieren und die Spalten 'move_id' und 'comment' haben.
    std::string sql = "INSERT INTO comments (move_id, source_text, comment_text) VALUES (?, ?, ?);";

    sqlite3_stmt* stmt = nullptr;
    if (sqlite3_prepare_v2(m_db_handle_, sql.c_str(), -1, &stmt, nullptr) != SQLITE_OK) {
        std::cerr << "Fehler beim Vorbereiten von storeComment: " << sqlite3_errmsg(m_db_handle_) << std::endl;
        return;
    }

    sqlite3_bind_int(stmt, 1, comment.move_db_id);
    sqlite3_bind_text(stmt, 2, comment.source.c_str(), -1, SQLITE_STATIC);   // <--- source richtig binden!
    sqlite3_bind_text(stmt, 3, comment.text.c_str(), -1, SQLITE_STATIC);  // <--- comment richtig binden!

    if (sqlite3_step(stmt) != SQLITE_DONE) {
        std::cerr << "Fehler beim Ausführen von storeComment: " << sqlite3_errmsg(m_db_handle_) << std::endl;
    }

    sqlite3_finalize(stmt);
}

std::vector<GameHeader> ChessDatabase::findGamesWithMissedMate(int limit) {
    std::vector<GameHeader> games;
    std::string sql =
        "SELECT g.game_id, g.date, g.event, g.site, g.round, g.result, g.eco, "
        "g.white_elo, g.black_elo, p_white.name AS white_name, p_black.name AS black_name "
        "FROM ("
        "    SELECT DISTINCT m.game_id "
        "    FROM moves m "
        "    WHERE m.eval_before IS NOT NULL "
        "      AND m.eval_after IS NOT NULL "
        "      AND ("
        // Matt in 1-2 verschenkt mit Toleranz und echtem "Verschenken"
        "        (m.eval_before >= 9998.5 AND m.eval_after <= 500.0) OR "  // Weiß verschenkt Matt komplett
        "        (m.eval_before <= -9998.5 AND m.eval_after >= -500.0)"    // Schwarz verschenkt Matt komplett
        "      )"
        ") missed_games "
        "JOIN games g ON missed_games.game_id = g.game_id "
        "JOIN players p_white ON g.white_player_id = p_white.player_id "
        "JOIN players p_black ON g.black_player_id = p_black.player_id "
        "ORDER BY g.game_id DESC LIMIT ?;";


    sqlite3_stmt* stmt = nullptr;
    if (sqlite3_prepare_v2(m_db_handle_, sql.c_str(), -1, &stmt, nullptr) != SQLITE_OK) {
        std::cerr << "Fehler beim Vorbereiten der findGamesWithMissedMate-Anweisung: " << sqlite3_errmsg(m_db_handle_) << std::endl;
        return games;
    }
    sqlite3_bind_int(stmt, 1, limit);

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

std::vector<GameHeader> ChessDatabase::findPerfectGames(int limit) {
    std::vector<GameHeader> games;
    std::string sql =
        "SELECT g.game_id, g.date, g.event, g.site, g.round, g.result, g.eco, "
        "g.white_elo, g.black_elo, p_white.name AS white_name, p_black.name AS black_name, "
        "AVG(ABS(m.eval_diff)) as avg_eval_diff, "
        "MAX(ABS(m.eval_diff)) as max_eval_diff, "
        "COUNT(m.move_id) as move_count "
        "FROM games g "
        "JOIN players p_white ON g.white_player_id = p_white.player_id "
        "JOIN players p_black ON g.black_player_id = p_black.player_id "
        "JOIN moves m ON g.game_id = m.game_id "
        "WHERE m.eval_diff IS NOT NULL "  // Nur Züge mit gültiger Evaluation
        "  AND ABS(m.eval_before) < 9500 "  // Keine Matt-Positionen vorher
        "  AND ABS(m.eval_after) < 9500 "   // Keine Matt-Positionen nachher
        "GROUP BY g.game_id "
        "HAVING "
        "COUNT(m.move_id) >= 20 AND "       // Mindestens 20 Züge für Relevanz
        "AVG(ABS(m.eval_diff)) <= 0.15 AND " // Sehr niedrige durchschnittliche Eval-Differenz
        "MAX(ABS(m.eval_diff)) <= 0.5 "     // Keine großen Blunder
        "ORDER BY AVG(ABS(m.eval_diff)) ASC LIMIT ?;";

    sqlite3_stmt* stmt = nullptr;
    if (sqlite3_prepare_v2(m_db_handle_, sql.c_str(), -1, &stmt, nullptr) != SQLITE_OK) {
        std::cerr << "Fehler beim Vorbereiten der findPerfectGames-Anweisung: " << sqlite3_errmsg(m_db_handle_) << std::endl;
        return games;
    }
    sqlite3_bind_int(stmt, 1, limit);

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

std::vector<GameHeader> ChessDatabase::findGamesWithBlunder(double min_eval_diff, int limit) {
    std::vector<GameHeader> games;
    std::string sql =
        "SELECT DISTINCT g.game_id, g.date, g.event, g.site, g.round, g.result, g.eco, "
        "g.white_elo, g.black_elo, p_white.name AS white_name, p_black.name AS black_name, "
        "MAX(ABS(m.eval_diff)) as worst_blunder "
        "FROM games g "
        "JOIN players p_white ON g.white_player_id = p_white.player_id "
        "JOIN players p_black ON g.black_player_id = p_black.player_id "
        "JOIN moves m ON g.game_id = m.game_id "
        "WHERE m.eval_diff IS NOT NULL "
        // Echte Blunder: Keine bereits verlorenen Positionen
        "  AND ABS(m.eval_before) < 5.0 "     // Position vorher nicht schon hoffnungslos
        "  AND ABS(m.eval_diff) >= ? "        // Mindest-Eval-Differenz
        // Ausschluss von Matt-zu-Matt Übergängen
        "  AND NOT (ABS(m.eval_before) >= 9500 AND ABS(m.eval_after) >= 9500) "
        "GROUP BY g.game_id "
        "ORDER BY MAX(ABS(m.eval_diff)) DESC LIMIT ?;";

    sqlite3_stmt* stmt = nullptr;
    if (sqlite3_prepare_v2(m_db_handle_, sql.c_str(), -1, &stmt, nullptr) != SQLITE_OK) {
        std::cerr << "Fehler beim Vorbereiten der findGamesWithBlunder-Anweisung: " << sqlite3_errmsg(m_db_handle_) << std::endl;
        return games;
    }
    
    sqlite3_bind_double(stmt, 1, min_eval_diff);
    sqlite3_bind_int(stmt, 2, limit);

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

std::vector<GameHeader> ChessDatabase::findGamesWithComeback(int limit) {
    std::vector<GameHeader> games;
    std::string sql =
        "SELECT DISTINCT g.game_id, g.date, g.event, g.site, g.round, g.result, g.eco, "
        "g.white_elo, g.black_elo, p_white.name AS white_name, p_black.name AS black_name, "
        "comeback_data.max_deficit, comeback_data.final_eval, comeback_data.eval_swing "
        "FROM ("
        "    SELECT m.game_id, "
        "    MIN(m.eval_after) as min_eval, "        // Schlechteste Position (für Weiß)
        "    MAX(m.eval_after) as max_eval, "        // Beste Position (für Weiß)
        "    MAX(m.eval_after) - MIN(m.eval_after) as eval_swing, "  // Gesamte Schwankung
        "    MIN(m.eval_after) as max_deficit, "     // Größtes Defizit (für Weiß)
        "    (SELECT eval_after FROM moves WHERE game_id = m.game_id ORDER BY move_id DESC LIMIT 1) as final_eval "
        "    FROM moves m "
        "    WHERE m.eval_after IS NOT NULL "
        "      AND ABS(m.eval_after) < 9500 "       // Keine Matt-Positionen
        "    GROUP BY m.game_id "
        "    HAVING "
        // KORRIGIERT: Comeback-Szenarien für beide Seiten
        "    ("
        // Weiß-Comeback: war mindestens -3.0 im Rückstand, endete bei >= -1.0
        "      (MIN(m.eval_after) <= -3.0 AND "
        "       (SELECT eval_after FROM moves WHERE game_id = m.game_id ORDER BY move_id DESC LIMIT 1) >= -1.0 AND "
        "       MAX(m.eval_after) - MIN(m.eval_after) >= 4.0) "
        "    OR "
        // Schwarz-Comeback: war mindestens +3.0 im Rückstand, endete bei <= +1.0
        "      (MAX(m.eval_after) >= 3.0 AND "
        "       (SELECT eval_after FROM moves WHERE game_id = m.game_id ORDER BY move_id DESC LIMIT 1) <= 1.0 AND "
        "       MAX(m.eval_after) - MIN(m.eval_after) >= 4.0) "
        "    )"
        ") comeback_data "
        "JOIN games g ON comeback_data.game_id = g.game_id "
        "JOIN players p_white ON g.white_player_id = p_white.player_id "
        "JOIN players p_black ON g.black_player_id = p_black.player_id "
        "ORDER BY comeback_data.eval_swing DESC LIMIT ?;";

    sqlite3_stmt* stmt = nullptr;
    if (sqlite3_prepare_v2(m_db_handle_, sql.c_str(), -1, &stmt, nullptr) != SQLITE_OK) {
        std::cerr << "Fehler beim Vorbereiten der findGamesWithComeback-Anweisung: " << sqlite3_errmsg(m_db_handle_) << std::endl;
        return games;
    }
    sqlite3_bind_int(stmt, 1, limit);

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

std::optional<FullGameData> ChessDatabase::loadFullGame(int game_db_id) {
    // ... (Implementierung ist schon korrekt: lädt erst Header, dann Züge via getMovesForGame) ...
    FullGameData full_game_data;

    std::string sql_header = "SELECT g.game_id, g.date, g.event, g.site, g.round, g.result, g.eco, "
                             "g.white_elo, g.black_elo, p_white.name AS white_name, p_black.name AS black_name, g.source "
                             "FROM games g "
                             "JOIN players p_white ON g.white_player_id = p_white.player_id "
                             "JOIN players p_black ON g.black_player_id = p_black.player_id "
                             "WHERE g.game_id = ?;";

    sqlite3_stmt* stmt_header = nullptr;
    if (sqlite3_prepare_v2(m_db_handle_, sql_header.c_str(), -1, &stmt_header, nullptr) != SQLITE_OK) {
        std::cerr << "Fehler beim Vorbereiten von loadFullGame (Header): " << sqlite3_errmsg(m_db_handle_) << std::endl;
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
        full_game_data.header.source = safe_get_text(stmt_header, 12); // Annahme: 'source' ist die Spalte für den Source-Text
    } else {
        std::cerr << "Spiel mit ID " << game_db_id << " nicht gefunden." << std::endl;
        sqlite3_finalize(stmt_header);
        return std::nullopt;
    }
    sqlite3_finalize(stmt_header);

    full_game_data.moves = getMovesForGame(game_db_id);
    // full_game_data.initial_fen wird vom Default-Konstruktor gesetzt.

    return full_game_data;
}