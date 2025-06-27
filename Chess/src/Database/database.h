#ifndef CHESS_DATABASE_H
#define CHESS_DATABASE_H

#include <string>
#include <vector>
#include <filesystem> // Für Dateipfade und Dateisystemoperationen
#include <optional> // Für C++17. Wenn nicht verfügbar, alternative Lösungen bedenken.
#include "../Database/database.h" // Deine Header-Datei für die ChessDatabase Klasse

// Forward-Deklarationen für SQLite-Typen, um #include <sqlite3.h> im Header zu vermeiden.
// Der eigentliche Include erfolgt in ChessDatabase.cpp.
struct sqlite3;
struct sqlite3_stmt;

/**
 * @brief Stellt die Daten eines einzelnen Schachzuges dar, wie sie aus der Datenbank geladen werden.
 *        Entspricht den relevanten Spalten der 'moves'-Tabelle und verknüpften Tabellen.
 */
struct CommentData {
    int comment_id; // Eindeutige ID des Kommentars.
    int move_db_id; // ID des Zuges, zu dem dieser Kommentar gehört.
    std::string source;
    std::string text; // Quelle des Kommentars (z.B. Engine, User, etc.)

};

struct MoveData {
    int move_db_id;                 // 'move_id' aus der 'moves'-Tabelle.
    int move_number_in_game ;        // 'move_number' aus der 'moves'-Tabelle.
    bool played_by_white;           // Abgeleitet von 'white_move' (1 für Weiß, 0 für Schwarz) aus 'moves'.
    std::string san = "";                // 'move_san' aus 'moves'.
    std::string uci = "";                // 'move_uci' aus 'moves'.
    std::string fen_after_move = "";     // 'fen' aus der 'positions'-Tabelle (gejoint über 'position_id').
    double eval_score_before_move;  // 'eval_before' aus 'moves'.
    double eval_score_after_move;   // 'eval_after' aus 'moves'.
    double eval_difference;         // 'eval_diff' aus 'moves'.
    std::vector<CommentData> comments; // Kommentare zu diesem Zug, falls vorhanden.
};



/**
 * @brief Stellt die Header-Informationen eines Schachspiels dar.
 *        Entspricht den relevanten Spalten der 'games'-Tabelle und verknüpften Spielerinformationen.
 */
struct GameHeader {
    int game_db_id;                 // 'game_id' aus der 'games'-Tabelle.
    std::string white_player_name;  // 'name' aus 'players' (gejoint über 'white_player_id').
    std::string black_player_name;  // 'name' aus 'players' (gejoint über 'black_player_id').
    std::optional<int> white_elo;   // 'white_elo' aus 'games'. Dein Python-Skript speichert 0 für unbekannt.
    std::optional<int> black_elo;   // 'black_elo' aus 'games'. Dein Python-Skript speichert 0 für unbekannt.
    std::string date;               // 'date' aus 'games'.
    std::string event;              // 'event' aus 'games'.
    std::string site;               // 'site' aus 'games'.
    std::string round;              // 'round' aus 'games'.
    std::string result;             // 'result' aus 'games'.
    std::string eco_code;           // 'eco' aus 'games'.
    std::string source;             // 'source' aus 'games'.
    bool is_quiz = false;           // 'is_quiz' aus 'games'. Standardmäßig false, wenn nicht gesetzt.
    // Optional: opening_name könnte hier hinzugefügt werden, wenn du die 'opening_stats'-Tabelle joinst.
};

/**
 * @brief Enthält alle Daten eines kompletten Schachspiels, inklusive Header und aller Züge.
 */
struct FullGameData {
    GameHeader header;              // Die Header-Informationen des Spiels.
    std::vector<MoveData> moves;    // Eine Liste aller Züge des Spiels in chronologischer Reihenfolge.
    std::string initial_fen;        // Die FEN der Startaufstellung.
                                    // Dein Python-Skript geht von der Standard-Start-FEN aus.

    // Default-Konstruktor, der die Standard-Start-FEN setzt.
    FullGameData() : initial_fen("rnbqkbnr/pppppppp/8/8/8/8/PPPPPPPP/RNBQKBNR w KQkq - 0 1") {}
};

/**
 * @class ChessDatabase
 * @brief Bietet eine Schnittstelle zum Lesen von Schachspieldaten aus einer SQLite-Datenbank,
 *        die durch das pgn2sqlite.py Skript erstellt wurde.
 */
class ChessDatabase {
public:
    /**
     * @brief Konstruktor. Öffnet die SQLite-Datenbank unter dem angegebenen Pfad.
     * @param db_path Der Dateipfad zur SQLite-Datenbank (z.B. "chess.db").
     * @throws std::runtime_error Wenn die Datenbank nicht geöffnet werden kann.
     */
    #ifdef _WIN32
    ChessDatabase(const std::string& db_path_as_string);
    #else
    explicit ChessDatabase(const std::filesystem::path& db_path);
    #endif
    /**
     * @brief Destruktor. Schließt die Datenbankverbindung, falls sie offen ist.
     */
    ~ChessDatabase();

    // Verhindere das Kopieren und Zuweisen von ChessDatabase-Objekten.
    ChessDatabase(const ChessDatabase&) = delete;
    ChessDatabase& operator=(const ChessDatabase&) = delete;
    ChessDatabase(ChessDatabase&&) = delete;
    ChessDatabase& operator=(ChessDatabase&&) = delete;

    /**
     * @brief Sucht nach Spielen in der Datenbank, die den angegebenen Filterkriterien entsprechen.
     * @param white_player_filter Optionaler Filter für den Namen des weißen Spielers (Teilstring-Suche).
     * @param black_player_filter Optionaler Filter für den Namen des schwarzen Spielers (Teilstring-Suche).
     * @param event_filter Optionaler Filter für den Namen des Events (Teilstring-Suche).
     * @param eco_filter Optionaler Filter für den ECO-Code (Teilstring- oder Präfix-Suche).
     * @param limit Maximale Anzahl der zurückzugebenden Spiele.
     * @return Ein Vektor von GameHeader-Objekten, die den Kriterien entsprechen.
     */
    std::vector<GameHeader> findGames(
        const std::string& white_player_filter = "",
        const std::string& black_player_filter = "",
        const std::string& event_filter = "",
        const std::string& eco_filter = "",
        int sort_column = 0,
        bool sort_ascending = true,
        int limit = 100 // Ein sinnvolles Standardlimit
    );

    std::vector<GameHeader> findGamesWithBlunder(double min_eval_diff = 2.5, int limit = 100);
    std::vector<GameHeader> findGamesWithMissedMate(int limit = 100);
    std::vector<GameHeader> findPerfectGames(int limit = 100);
    std::vector<GameHeader> findGamesWithComeback(int limit);
    std::vector<GameHeader> findGamesGlobalSearch(const std::string& search_term, int sort_column = 0, bool sort_ascending = true, int limit=100);

    void updateEvalAfterMoveById(int move_id, float eval_after_move);
    int getOrCreatePlayer(std::string player_name, std::string title = "", int elo = 1000, int fide_id = 0);
    int createGame(const GameHeader& game_header);
    int createMove(int game_id, const MoveData& move);
    int getOrCreatePosition(const std::string& fen, const std::string& position_hash = "");
    /**
     * @brief Lädt die vollständigen Daten eines bestimmten Spiels anhand seiner Datenbank-ID.
     * @param game_db_id Die eindeutige ID des Spiels in der 'games'-Tabelle der Datenbank.
     * @return Ein std::optional<FullGameData>. Enthält die Spieldaten, wenn das Spiel gefunden wurde,
     *         sonst std::nullopt.
     */
    std::optional<FullGameData> loadFullGame(int game_db_id);

     /**
     * @brief Interne Hilfsmethode zum Laden aller Züge für ein gegebenes Spiel.
     * @param game_db_id Die ID des Spiels.
     * @return Ein Vektor von MoveData-Objekten für das angegebene Spiel.
     */
    std::vector<MoveData> getMovesForGame(int game_db_id);
    std::vector<CommentData> getCommentsForGame(int game_db_id);

    std::vector<MoveData> loadRandomQuiz();

    void storeComment(CommentData comment);

private:
    sqlite3* m_db_handle_ = nullptr; // Das SQLite-Datenbank-Handle.

   

    // Statische Hilfsmethoden zum sicheren Abrufen von Daten aus SQLite-Statements.
    // Diese könnten auch public sein, wenn sie außerhalb nützlich sind, aber für die Kapselung hier private.
    // In der Implementierung sind sie oft static, auch wenn sie private sind.
    static std::string safe_get_text(sqlite3_stmt* stmt, int col_idx);
    static std::optional<int> safe_get_int(sqlite3_stmt* stmt, int col_idx);
    static std::optional<double> safe_get_double(sqlite3_stmt* stmt, int col_idx);

    // Freundschaftserklärung für die Implementierungsdatei, falls die Hilfsmethoden
    // tatsächlich private static sind und nur in ChessDatabase.cpp verwendet werden.
    // Ist aber meist nicht nötig, wenn sie static sind, können sie auch ohne friend aufgerufen werden,
    // wenn sie in derselben Übersetzungseinheit definiert sind oder public sind.
    // Für den Moment lasse ich sie hier ohne friend, da sie als static deklariert sind und
    // in ChessDatabase.cpp implementiert werden.
};

#endif // CHESS_DATABASE_H