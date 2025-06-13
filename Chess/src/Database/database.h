#ifndef CHESS_DATABASE_H
#define CHESS_DATABASE_H

#include <string>
#include <vector>
#include <optional> // Benötigt C++17. Für ältere Standards ggf. anpassen (z.B. Zeiger oder spezielle Werte).

// Forward-Deklaration für die SQLite3-Handle-Struktur.
// Die tatsächliche Einbindung von <sqlite3.h> sollte in der .cpp-Datei erfolgen,
// um die Abhängigkeiten dieser Header-Datei gering zu halten.
struct sqlite3;
struct sqlite3_stmt; // Auch nützlich für die statischen Hilfsmethoden, wenn sie public sind.

/**
 * @brief Stellt die Daten eines einzelnen Schachzuges dar, wie sie aus der Datenbank geladen werden.
 */
struct MoveData {
    int move_db_id;                 // Eindeutige ID des Zuges in der 'moves'-Tabelle der Datenbank.
    int move_number_in_game;        // Die Zugnummer innerhalb des Spiels (z.B. 1 für den ersten Zug von Weiß, 1 für den ersten von Schwarz, dann 2 für Weiß usw.).
                                    // Entspricht der Spalte 'move_number' in der 'moves'-Tabelle.
    bool played_by_white;           // True, wenn der Zug von Weiß gespielt wurde, sonst false.
                                    // Entspricht der Spalte 'white_move' (1 für True, 0 für False).
    std::string san;                // Der Zug in Standard Algebraic Notation (z.B. "e4", "Nf3", "O-O").
                                    // Entspricht der Spalte 'move_san'.
    std::string uci;                // Der Zug in Universal Chess Interface Notation (z.B. "e2e4", "g1f3").
                                    // Entspricht der Spalte 'move_uci'.
    std::string fen_after_move;     // Die FEN-Repräsentation der Brettstellung *nachdem* dieser Zug ausgeführt wurde.
                                    // Wird durch einen JOIN auf die 'positions'-Tabelle über 'position_id' ermittelt.
    double eval_score_before_move;  // Schachliche Bewertung der Stellung *vor* diesem Zug.
                                    // Entspricht der Spalte 'eval_before'.
    double eval_score_after_move;   // Schachliche Bewertung der Stellung *nach* diesem Zug.
                                    // Entspricht der Spalte 'eval_after'.
    double eval_difference;         // Die Veränderung der Bewertung durch diesen Zug.
                                    // Entspricht der Spalte 'eval_diff'.
};

/**
 * @brief Stellt die Header-Informationen eines Schachspiels dar.
 */
struct GameHeader {
    int game_db_id;                 // Eindeutige ID des Spiels in der 'games'-Tabelle.
    std::string white_player_name;  // Name des weißen Spielers (aus der 'players'-Tabelle).
    std::string black_player_name;  // Name des schwarzen Spielers (aus der 'players'-Tabelle).
    std::optional<int> white_elo;   // Elo-Zahl des weißen Spielers. std::nullopt, wenn nicht vorhanden oder 0 in DB.
                                    // Entspricht 'white_elo' in 'games'.
    std::optional<int> black_elo;   // Elo-Zahl des schwarzen Spielers. std::nullopt, wenn nicht vorhanden oder 0 in DB.
                                    // Entspricht 'black_elo' in 'games'.
    std::string date;               // Datum des Spiels (Format "YYYY.MM.DD" oder "????.??.??").
                                    // Entspricht 'date' in 'games'.
    std::string event;              // Name des Turniers oder Anlasses. Entspricht 'event'.
    std::string site;               // Ort des Spiels. Entspricht 'site'.
    std::string round;              // Runde des Spiels. Entspricht 'round'.
    std::string result;             // Ergebnis des Spiels (z.B. "1-0", "0-1", "1/2-1/2"). Entspricht 'result'.
    std::string eco_code;           // ECO-Code der Eröffnung (z.B. "B20"). Entspricht 'eco'.
    // std::string opening_name;    // Optional: Name der Eröffnung, könnte über 'eco' aus 'openings' Tabelle geholt werden.
};

/**
 * @brief Enthält alle Daten eines kompletten Schachspiels, inklusive Header und aller Züge.
 *        Wird für das Abspielen eines Spiels verwendet.
 */
struct FullGameData {
    GameHeader header;              // Die Header-Informationen des Spiels.
    std::vector<MoveData> moves;    // Eine Liste aller Züge des Spiels in chronologischer Reihenfolge.
    std::string initial_fen;        // Die FEN-Repräsentation der Startaufstellung des Spiels.
                                    // Für Standard-Schach ist dies "rnbqkbnr/pppppppp/8/8/8/8/PPPPPPPP/RNBQKBNR w KQkq - 0 1".
                                    // Dein Python-Skript geht von dieser Standard-FEN aus und speichert keine abweichenden Start-FENs.

    FullGameData() : initial_fen("rnbqkbnr/pppppppp/8/8/8/8/PPPPPPPP/RNBQKBNR w KQkq - 0 1") {}
};

/**
 * @class ChessDatabase
 * @brief Bietet eine Schnittstelle zum Lesen von Schachspieldaten aus einer SQLite-Datenbank.
 *
 * Diese Klasse ist dafür verantwortlich, die Verbindung zur Datenbank herzustellen,
 * Spiele anhand von Kriterien zu suchen und vollständige Spieldaten (Header und Züge)
 * für das Replay zu laden.
 */
class ChessDatabase {
public:
    /**
     * @brief Konstruktor. Öffnet die SQLite-Datenbank unter dem angegebenen Pfad.
     * @param db_path Der Dateipfad zur SQLite-Datenbank (z.B. "chess.db").
     * @throws std::runtime_error Wenn die Datenbank nicht geöffnet werden kann.
     */
    explicit ChessDatabase(const std::string& db_path);

    /**
     * @brief Destruktor. Schließt die Datenbankverbindung, falls sie offen ist.
     */
    ~ChessDatabase();

    // Verhindere das Kopieren und Zuweisen von ChessDatabase-Objekten,
    // da das SQLite-Handle nicht trivial kopierbar ist.
    ChessDatabase(const ChessDatabase&) = delete;
    ChessDatabase& operator=(const ChessDatabase&) = delete;
    ChessDatabase(ChessDatabase&&) = delete; // Auch Move-Semantik ggf. überdenken oder explizit definieren
    ChessDatabase& operator=(ChessDatabase&&) = delete;

    /**
     * @brief Sucht nach Spielen in der Datenbank, die den angegebenen Filterkriterien entsprechen.
     * @param white_player_filter Optionaler Filter für den Namen des weißen Spielers (Teilstring-Suche).
     * @param black_player_filter Optionaler Filter für den Namen des schwarzen Spielers (Teilstring-Suche).
     * @param event_filter Optionaler Filter für den Namen des Events (Teilstring-Suche).
     * @param eco_filter Optionaler Filter für den ECO-Code (Teilstring-Suche).
     * @param limit Maximale Anzahl der zurückzugebenden Spiele.
     * @return Ein Vektor von GameHeader-Objekten, die den Kriterien entsprechen.
     */
    std::vector<GameHeader> findGames(
        const std::string& white_player_filter = "",
        const std::string& black_player_filter = "",
        const std::string& event_filter = "",
        const std::string& eco_filter = "",
        int limit = 50
    );

    /**
     * @brief Lädt die vollständigen Daten eines bestimmten Spiels anhand seiner Datenbank-ID.
     * @param game_db_id Die eindeutige ID des Spiels in der 'games'-Tabelle der Datenbank.
     * @return Ein std::optional<FullGameData>. Enthält die Spieldaten, wenn das Spiel gefunden wurde,
     *         sonst std::nullopt (z.B. wenn die ID ungültig ist oder ein Lesefehler auftritt).
     */
    std::optional<FullGameData> loadFullGame(int game_db_id);

    /**
     * @brief Hilfsmethode: Extrahiert sicher einen Textwert aus einer SQLite-Abfrageergebnisspalte.
     * @param stmt Das vorbereitete SQLite-Statement.
     * @param col_idx Der Spaltenindex (0-basiert).
     * @return Den Textwert als std::string. Gibt einen leeren String zurück, falls der Wert SQL NULL ist oder ein Fehler auftritt.
     */
    static std::string safe_get_text(sqlite3_stmt* stmt, int col_idx);

    /**
     * @brief Hilfsmethode: Extrahiert sicher einen Integerwert aus einer SQLite-Abfrageergebnisspalte.
     * @param stmt Das vorbereitete SQLite-Statement.
     * @param col_idx Der Spaltenindex (0-basiert).
     * @return Ein std::optional<int>. Enthält den Wert, wenn er nicht SQL NULL ist, sonst std::nullopt.
     */
    static std::optional<int> safe_get_int(sqlite3_stmt* stmt, int col_idx);

    /**
     * @brief Hilfsmethode: Extrahiert sicher einen Double-Wert aus einer SQLite-Abfrageergebnisspalte.
     * @param stmt Das vorbereitete SQLite-Statement.
     * @param col_idx Der Spaltenindex (0-basiert).
     * @return Ein std::optional<double>. Enthält den Wert, wenn er nicht SQL NULL ist, sonst std::nullopt.
     */
    static std::optional<double> safe_get_double(sqlite3_stmt* stmt, int col_idx);

private:
    sqlite3* m_db_handle_ = nullptr; // Das Handle zur geöffneten SQLite-Datenbank.

    /**
     * @brief Interne Methode zum Laden aller Züge für ein gegebenes Spiel.
     * @param game_db_id Die ID des Spiels.
     * @return Ein Vektor von MoveData-Objekten.
     */
    std::vector<MoveData> getMovesForGame(int game_db_id);
};

#endif // CHESS_DATABASE_H