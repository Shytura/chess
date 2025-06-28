#include "Database/database.h" 
#include <sqlite3.h>
#include <stdexcept>
#include <iostream>
#include <sstream>
#include <filesystem>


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
ChessDatabase::ChessDatabase(const std::string& db_path_as_string) {
    if (sqlite3_open(db_path_as_string.c_str(), &m_db_handle_) != SQLITE_OK) {
        throw std::runtime_error("Cannot open database: " + db_path_as_string + " - Error: " + sqlite3_errmsg(m_db_handle_));
    }
    std::cout << "Database successfully opened: " << db_path_as_string << std::endl;
}
#else
ChessDatabase::ChessDatabase(const std::filesystem::path& db_path) {
    if (sqlite3_open(db_path.c_str(), &m_db_handle_) != SQLITE_OK) {
        std::string errmsg = m_db_handle_ ? sqlite3_errmsg(m_db_handle_) : "SQLite could not allocate error buffer";
        if (m_db_handle_) sqlite3_close(m_db_handle_);
        m_db_handle_ = nullptr;
        throw std::runtime_error("Cannot open database: " + db_path.string() + " - Error: " + errmsg);
    }

    std::cout << "Database successfully opened: " << db_path << std::endl;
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
    

    std::string sql = "SELECT g.game_id, g.date, g.event, g.site, g.round, g.result, g.eco, "
                      "g.white_elo, g.black_elo, p_white.name AS white_name, p_black.name AS black_name "
                      "FROM games g "
                      "JOIN players p_white ON g.white_player_id = p_white.player_id "
                      "JOIN players p_black ON g.black_player_id = p_black.player_id ";
    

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
        sql += "WHERE g.is_quiz = 0 "; 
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
        std::cerr << "Error preparing findGamesGlobalSearch statement: " << sqlite3_errmsg(m_db_handle_) << std::endl;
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
    if (!eco_filter.empty()) { 
        conditions.push_back("g.eco LIKE ?");
        bind_params.push_back(eco_filter + "%");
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
        std::cerr << "Error preparing findGames statement: " << sqlite3_errmsg(m_db_handle_) << std::endl;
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
        header.white_elo = safe_get_int(stmt, 7); 
        header.black_elo = safe_get_int(stmt, 8);
        header.white_player_name = safe_get_text(stmt, 9);
        header.black_player_name = safe_get_text(stmt, 10);
        games.push_back(header);
    }

    sqlite3_finalize(stmt);
    return games;
}


int ChessDatabase::getOrCreatePlayer(std::string player_name, std::string title, int elo, int fide_id) {
    int player_id = -1;

    // SQL query to check if the player already exists
    std::string sql_check = "SELECT player_id FROM players WHERE name = ?;";
    sqlite3_stmt* stmt_check = nullptr;
    if (sqlite3_prepare_v2(m_db_handle_, sql_check.c_str(), -1, &stmt_check, nullptr) != SQLITE_OK) {
        throw std::runtime_error("Error preparing getOrCreatePlayer query: " + std::string(sqlite3_errmsg(m_db_handle_)));
    }

    sqlite3_bind_text(stmt_check, 1, player_name.c_str(), -1, SQLITE_STATIC);

    if (sqlite3_step(stmt_check) == SQLITE_ROW) {
        player_id = sqlite3_column_int(stmt_check, 0);
        sqlite3_finalize(stmt_check);
        std::string sql_update = "UPDATE players SET latest_elo = ? WHERE player_id = ?;";
        sqlite3_stmt* stmt_update = nullptr;
        if (sqlite3_prepare_v2(m_db_handle_, sql_update.c_str(), -1, &stmt_update, nullptr) == SQLITE_OK) {
            sqlite3_bind_int(stmt_update, 1, elo);
            sqlite3_bind_int(stmt_update, 2, player_id);
            sqlite3_step(stmt_update);
            sqlite3_finalize(stmt_update);
        }
    }else {
        sqlite3_finalize(stmt_check);
    }
    
    if (player_id == -1) {
        std::string sql_insert = "INSERT INTO players (name, title, first_elo, latest_elo, fide_id) VALUES (?, ?, ?, ?, ?);";
        sqlite3_stmt* stmt_insert = nullptr;
        if (sqlite3_prepare_v2(m_db_handle_, sql_insert.c_str(), -1, &stmt_insert, nullptr) != SQLITE_OK) {
            throw std::runtime_error("Error preparing getOrCreatePlayer insert query: " + std::string(sqlite3_errmsg(m_db_handle_)));
        }

        sqlite3_bind_text(stmt_insert, 1, player_name.c_str(), -1, SQLITE_STATIC);
        sqlite3_bind_text(stmt_insert, 2, title.c_str(), -1, SQLITE_STATIC);
        sqlite3_bind_int(stmt_insert, 3, elo);
        sqlite3_bind_int(stmt_insert, 4, elo); 
        sqlite3_bind_int(stmt_insert, 5, fide_id);

        if (sqlite3_step(stmt_insert) != SQLITE_DONE) {
            sqlite3_finalize(stmt_insert);
            throw std::runtime_error("Error inserting new player: " + std::string(sqlite3_errmsg(m_db_handle_)));
        }
        sqlite3_finalize(stmt_insert);

        // Get the ID of the newly inserted player
        player_id = static_cast<int>(sqlite3_last_insert_rowid(m_db_handle_));
    }

    return player_id;
}

int ChessDatabase::createGame(const GameHeader& header) {
    
    int game_id = -1;
    sqlite3_stmt* stmt = nullptr;

    // Insert game header
    std::string sql_insert_game = "INSERT INTO games (date, event, site, round, result, eco, white_elo, black_elo, white_player_id, black_player_id, source, is_quiz) "
                                  "VALUES (?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?);";
    if (sqlite3_prepare_v2(m_db_handle_, sql_insert_game.c_str(), -1, &stmt, nullptr) != SQLITE_OK) {
        throw std::runtime_error("Error preparing createGame insert query: " + std::string(sqlite3_errmsg(m_db_handle_)));
    }

    int white_player_id = getOrCreatePlayer(header.white_player_name);
    int black_player_id = getOrCreatePlayer(header.black_player_name);
    if( white_player_id == -1 || black_player_id == -1 || white_player_id == black_player_id) {
        sqlite3_finalize(stmt);
        throw std::runtime_error("Error creating players for game: " + header.white_player_name + " vs " + header.black_player_name);
    }

    sqlite3_bind_text(stmt, 1, header.date.c_str(), -1, SQLITE_STATIC);
    sqlite3_bind_text(stmt, 2, header.event.c_str(), -1, SQLITE_STATIC);
    sqlite3_bind_text(stmt, 3, header.site.c_str(), -1, SQLITE_STATIC);
    sqlite3_bind_text(stmt, 4, header.round.c_str(), -1, SQLITE_STATIC);
    sqlite3_bind_text(stmt, 5, header.result.c_str(), -1, SQLITE_STATIC);
    sqlite3_bind_text(stmt, 6, header.eco_code.c_str(), -1, SQLITE_STATIC);
    sqlite3_bind_int(stmt, 7, header.white_elo.value_or(0));
    sqlite3_bind_int(stmt, 8, header.black_elo.value_or(0));
    sqlite3_bind_int(stmt, 9, white_player_id);
    sqlite3_bind_int(stmt, 10, black_player_id);
    sqlite3_bind_text(stmt, 11, header.source.c_str(), -1, SQLITE_STATIC);
    sqlite3_bind_int(stmt, 12, 0); //is not a quiz game, set to 0

    if (sqlite3_step(stmt) != SQLITE_DONE) {
        sqlite3_finalize(stmt);
        throw std::runtime_error("Error inserting game: " + std::string(sqlite3_errmsg(m_db_handle_)));
    }
    sqlite3_finalize(stmt);

    game_id = static_cast<int>(sqlite3_last_insert_rowid(m_db_handle_));

    return game_id;
}

int ChessDatabase::createMove(int game_id, const MoveData& move) {
    int move_id = -1;
    if(game_id == -1) return -1;
    static sqlite3_stmt* stmt = nullptr;
    std::string sql_insert_move = "INSERT INTO moves (game_id, move_number, white_move, move_san, move_uci, position_id, eval_before, eval_after, eval_diff) "
                                  "VALUES (?, ?, ?, ?, ?, ?, ?, ?, ?);";
    
    if (sqlite3_prepare_v2(m_db_handle_, sql_insert_move.c_str(), -1, &stmt, nullptr) != SQLITE_OK) {
        throw std::runtime_error("Fehler beim Vorbereiten der createMove-Einfügeabfrage: " + std::string(sqlite3_errmsg(m_db_handle_)));
    }
    int position_id = getOrCreatePosition(move.fen_after_move); 
    if( position_id == -1) {
        std::cerr << "Warnung: Position-ID ist -1, es wird angenommen, dass die Position nicht existiert." << std::endl;
        sqlite3_finalize(stmt);
        return move_id;
    }

    sqlite3_bind_int(stmt, 1, game_id);
    sqlite3_bind_int(stmt, 2, move.move_number_in_game);
    sqlite3_bind_int(stmt, 3, move.played_by_white ? 1 : 0);
    sqlite3_bind_text(stmt, 4, move.san.c_str(), -1, SQLITE_STATIC);
    sqlite3_bind_text(stmt, 5, move.uci.c_str(), -1, SQLITE_STATIC);
    sqlite3_bind_int(stmt, 6, position_id); 
    sqlite3_bind_double(stmt, 7, move.eval_score_before_move);
    sqlite3_bind_double(stmt, 8, move.eval_score_after_move);
    sqlite3_bind_double(stmt, 9, move.eval_difference);

    if (sqlite3_step(stmt) != SQLITE_DONE) {
        sqlite3_finalize(stmt);
        throw std::runtime_error("Fehler beim Einfügen eines Zuges: " + std::string(sqlite3_errmsg(m_db_handle_)));
    }
    sqlite3_finalize(stmt);
    move_id = static_cast<int>(sqlite3_last_insert_rowid(m_db_handle_));
    return move_id;

}

void ChessDatabase::updateEvalAfterMoveById(int move_id, float eval_after_move) {
    float eval_before_move = 0.0f;
    bool played_by_white = true;
    {
        std::string sql = "SELECT eval_before, white_move FROM moves WHERE move_id = ?;";
        sqlite3_stmt* stmt = nullptr;
        if (sqlite3_prepare_v2(m_db_handle_, sql.c_str(), -1, &stmt, nullptr) == SQLITE_OK) {
            sqlite3_bind_int(stmt, 1, move_id);
            if (sqlite3_step(stmt) == SQLITE_ROW) {
                eval_before_move = static_cast<float>(sqlite3_column_double(stmt, 0));
                played_by_white = sqlite3_column_int(stmt, 1) == 1;
            }
            sqlite3_finalize(stmt);
        }
    }


    float eval_diff = eval_after_move - eval_before_move;
    if (!played_by_white) eval_diff = -eval_diff;

    std::string sql = "UPDATE moves SET eval_after = ?, eval_diff = ? WHERE move_id = ?;";
    sqlite3_stmt* stmt = nullptr;
    if (sqlite3_prepare_v2(m_db_handle_, sql.c_str(), -1, &stmt, nullptr) == SQLITE_OK) {
        sqlite3_bind_double(stmt, 1, eval_after_move);
        sqlite3_bind_double(stmt, 2, eval_diff);
        sqlite3_bind_int(stmt, 3, move_id);
        sqlite3_step(stmt);
        sqlite3_finalize(stmt);
    }
}

int ChessDatabase::getOrCreatePosition(const std::string& fen, const std::string& position_hash) {
    int position_id = -1;


    std::string sql_check = "SELECT position_id FROM positions WHERE fen = ?;";
    sqlite3_stmt* stmt_check = nullptr;
    if (sqlite3_prepare_v2(m_db_handle_, sql_check.c_str(), -1, &stmt_check, nullptr) != SQLITE_OK) {
        throw std::runtime_error("Fehler beim Vorbereiten der getOrCreatePosition-Abfrage: " + std::string(sqlite3_errmsg(m_db_handle_)));
    }
    sqlite3_bind_text(stmt_check, 1, fen.c_str(), -1, SQLITE_STATIC);

    if (sqlite3_step(stmt_check) == SQLITE_ROW) {
        position_id = sqlite3_column_int(stmt_check, 0);
    }
    sqlite3_finalize(stmt_check);


    if (position_id == -1) {
        std::string sql_insert = "INSERT INTO positions (fen) VALUES (?);";
        sqlite3_stmt* stmt_insert = nullptr;
        if (sqlite3_prepare_v2(m_db_handle_, sql_insert.c_str(), -1, &stmt_insert, nullptr) != SQLITE_OK) {
            throw std::runtime_error("Fehler beim Vorbereiten der createPosition-Abfrage: " + std::string(sqlite3_errmsg(m_db_handle_)));
        }
        sqlite3_bind_text(stmt_insert, 1, fen.c_str(), -1, SQLITE_STATIC);

        if (sqlite3_step(stmt_insert) != SQLITE_DONE) {
            sqlite3_finalize(stmt_insert);
            throw std::runtime_error("Fehler beim Einfügen der Position: " + std::string(sqlite3_errmsg(m_db_handle_)));
        }
        sqlite3_finalize(stmt_insert);

        position_id = static_cast<int>(sqlite3_last_insert_rowid(m_db_handle_));
    }

    return position_id;
}

std::vector<MoveData> ChessDatabase::getMovesForGame(int game_db_id) {

    std::vector<MoveData> moves_data; 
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
            MoveData move;
            move.move_db_id = move_id;
            move.move_number_in_game = sqlite3_column_int(stmt, 1);
            move.played_by_white = (sqlite3_column_int(stmt, 2) == 1); 
            move.san = safe_get_text(stmt, 3);
            move.uci = safe_get_text(stmt, 4);
            move.fen_after_move = safe_get_text(stmt, 5);
            move.eval_score_before_move = safe_get_double(stmt, 6).value_or(0.0); 
            move.eval_score_after_move = safe_get_double(stmt, 7).value_or(0.0);
            move.eval_difference = safe_get_double(stmt, 8).value_or(0.0);
            moves_data.push_back(move);
            current_move = &moves_data.back(); 
            last_move_id = move_id; 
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
    std::vector<MoveData> moves_data; 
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
        move.played_by_white = (sqlite3_column_int(stmt, 3) == 1); 
        move.san = safe_get_text(stmt, 4);
        move.uci = safe_get_text(stmt, 5);
        move.fen_after_move = safe_get_text(stmt, 6);
        moves_data.push_back(move);
    }


    sqlite3_finalize(stmt);

    return moves_data;
}

std::vector<CommentData> ChessDatabase::getCommentsForGame(int game_db_id) {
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
    std::string sql = "INSERT INTO comments (move_id, source_text, comment_text) VALUES (?, ?, ?);";

    sqlite3_stmt* stmt = nullptr;
    if (sqlite3_prepare_v2(m_db_handle_, sql.c_str(), -1, &stmt, nullptr) != SQLITE_OK) {
        std::cerr << "Fehler beim Vorbereiten von storeComment: " << sqlite3_errmsg(m_db_handle_) << std::endl;
        return;
    }

    sqlite3_bind_int(stmt, 1, comment.move_db_id);
    sqlite3_bind_text(stmt, 2, comment.source.c_str(), -1, SQLITE_STATIC);   
    sqlite3_bind_text(stmt, 3, comment.text.c_str(), -1, SQLITE_STATIC); 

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
        "WHERE m.eval_diff IS NOT NULL "  // only consider moves with eval_diff
        "  AND ABS(m.eval_before) < 9500 "  // no extreme evals before move
        "  AND ABS(m.eval_after) < 9500 "   // no extreme evals after move
        "GROUP BY g.game_id "
        "HAVING "
        "COUNT(m.move_id) >= 20 AND "       
        "AVG(ABS(m.eval_diff)) <= 0.15 AND " // low average eval difference
        "MAX(ABS(m.eval_diff)) <= 0.5 "     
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
        // real blunder, not only a small mistake
        "  AND ABS(m.eval_before) < 5.0 "     // position before move is not a mate
        "  AND ABS(m.eval_diff) >= ? "        // minimum eval difference for a blunder
        // no extreme evals, no mates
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
        "    MIN(m.eval_after) as min_eval, "        // worst position (for white)
        "    MAX(m.eval_after) as max_eval, "        // best position (for white)
        "    MAX(m.eval_after) - MIN(m.eval_after) as eval_swing, "  // Eval-Swing
        "    MIN(m.eval_after) as max_deficit, "     // worst position (for black)
        "    (SELECT eval_after FROM moves WHERE game_id = m.game_id ORDER BY move_id DESC LIMIT 1) as final_eval "
        "    FROM moves m "
        "    WHERE m.eval_after IS NOT NULL "
        "      AND ABS(m.eval_after) < 9500 "       // no mate positions
        "    GROUP BY m.game_id "
        "    HAVING "
        "    ("
        // white-comeback
        "      (MIN(m.eval_after) <= -3.0 AND "
        "       (SELECT eval_after FROM moves WHERE game_id = m.game_id ORDER BY move_id DESC LIMIT 1) >= -1.0 AND "
        "       MAX(m.eval_after) - MIN(m.eval_after) >= 4.0) "
        "    OR "
        // black-comeback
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
        full_game_data.header.source = safe_get_text(stmt_header, 12); 
    } else {
        std::cerr << "Spiel mit ID " << game_db_id << " nicht gefunden." << std::endl;
        sqlite3_finalize(stmt_header);
        return std::nullopt;
    }
    sqlite3_finalize(stmt_header);

    full_game_data.moves = getMovesForGame(game_db_id);

    return full_game_data;
}

std::vector<GameHeader> ChessDatabase::findGamesLimitedSearch(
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
    
    std::string sql = "SELECT g.game_id, g.date, g.event, g.site, g.round, g.result, g.eco, "
                      "g.white_elo, g.black_elo, p_white.name AS white_name, p_black.name AS black_name, g.source "
                      "FROM games g "
                      "JOIN players p_white ON g.white_player_id = p_white.player_id "
                      "JOIN players p_black ON g.black_player_id = p_black.player_id ";
    
    if (!search_term.empty()) {
        // ONLY search in: players, results, dates and source - NO event, site, eco or round!
        sql += "WHERE g.is_quiz = 0 AND (p_white.name LIKE ? OR "
               "       p_black.name LIKE ? OR "
               "       g.result LIKE ? OR "
               "       g.date LIKE ? OR "
               "       g.source LIKE ?) ";
    } else {
        sql += "WHERE g.is_quiz = 0 "; 
    }
    
    // Add sorting
    if (sort_column >= 0 && sort_column < 5) {
        sql += "ORDER BY " + std::string(column_names[sort_column]);
    } else {
        sql += "ORDER BY g.game_id "; // Default sorting
    }
    sql += sort_ascending ? " ASC " : " DESC ";
    
    sql += " LIMIT ?;";

    sqlite3_stmt* stmt = nullptr;
    if (sqlite3_prepare_v2(m_db_handle_, sql.c_str(), -1, &stmt, nullptr) != SQLITE_OK) {
        std::cerr << "Fehler beim Vorbereiten der findGamesLimitedSearch-Anweisung: " << sqlite3_errmsg(m_db_handle_) << std::endl;
        return games;
    }

    int param_index = 1;
    
    // Only bind search parameters if search term is not empty
    if (!search_term.empty()) {
        std::string search_pattern = "%" + search_term + "%";
        // ONLY 5 parameters (white_player, black_player, result, date, source)
        for (int i = 1; i <= 5; i++) {
            sqlite3_bind_text(stmt, param_index++, search_pattern.c_str(), -1, SQLITE_STATIC);
        }
    }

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
        header.source = safe_get_text(stmt, 11);
        games.push_back(header);
    }

    sqlite3_finalize(stmt);
    return games;
}


std::vector<GameHeader> ChessDatabase::findQuizLimitedSearch(
    const std::string& search_term, 
    int sort_column, 
    bool sort_ascending, 
    int limit) {
    
    std::vector<GameHeader> games;
    
    // Map UI column indices to SQL column names
    const char* column_names[] = {
        "g.game_id",        // 0 - ID
        "g.quiz_tag"        // 1 - Tag
    };
    
    std::string sql = "SELECT g.game_id, g.quiz_tag "
                      "FROM games g ";
    
    if (!search_term.empty()) {
        // ONLY search in: players, results, dates and source - NO event, site, eco or round!
        sql += "WHERE g.is_quiz = 1 AND (p_white.name LIKE ? ) ";
    } else {
        sql += "WHERE g.is_quiz = 1 "; 
    }
    
    // Add sorting
    if (sort_column >= 0 && sort_column < 2) {
        sql += "ORDER BY " + std::string(column_names[sort_column]);
    } else {
        sql += "ORDER BY g.game_id "; // Default sorting
    }
    sql += sort_ascending ? " ASC " : " DESC ";
    
    sql += " LIMIT ?;";

    sqlite3_stmt* stmt = nullptr;
    if (sqlite3_prepare_v2(m_db_handle_, sql.c_str(), -1, &stmt, nullptr) != SQLITE_OK) {
        std::cerr << "Fehler beim Vorbereiten der findGamesLimitedSearch-Anweisung: " << sqlite3_errmsg(m_db_handle_) << std::endl;
        return games;
    }

    int param_index = 1;
    
    // Only bind search parameters if search term is not empty
    if (!search_term.empty()) {
        std::string search_pattern = "%" + search_term + "%";
        // ONLY 5 parameters (white_player, black_player, result, date, source)
        for (int i = 1; i <= 5; i++) {
            sqlite3_bind_text(stmt, param_index++, search_pattern.c_str(), -1, SQLITE_STATIC);
        }
    }

    sqlite3_bind_int(stmt, param_index, limit);

    while (sqlite3_step(stmt) == SQLITE_ROW) {
        GameHeader header;
        header.game_db_id = sqlite3_column_int(stmt, 0);
        header.quiz_tag = safe_get_text(stmt,1);
        header.source = "Lichess";
        games.push_back(header);
    }

    sqlite3_finalize(stmt);
    return games;
}

