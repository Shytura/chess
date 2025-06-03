#!/usr/bin/env python3
# -*- coding: utf-8 -*-

"""
Beispielskript für die Analyse der SQLite-Schachdatenbank
"""

from pgn2mariadb import PGN2SQLite

def main():
    # Verbindung zur SQLite-Datenbank herstellen
    pgn2sqlite = PGN2SQLite(db_name="chess.db")
    
    try:
        print("=== SQLite Schach-Datenbank Analysen ===\n")
        
        # 1. Spielerstatistiken anzeigen
        print("1. Spielerstatistiken für Magnus Carlsen:")
        magnus_stats = pgn2sqlite.get_player_stats("Carlsen, Magnus")
        if magnus_stats:
            print(f"   Name: {magnus_stats['name']}")
            print(f"   Erste ELO: {magnus_stats['first_elo']}")
            print(f"   Letzte ELO: {magnus_stats['latest_elo']}")
            print(f"   ELO-Differenz: {magnus_stats['elo_difference']}")
            print(f"   Gesamtspiele: {magnus_stats['total_games']}")
            print(f"   Siege: {magnus_stats['wins']}")
            print(f"   Remis: {magnus_stats['draws']}")
            print(f"   Niederlagen: {magnus_stats['losses']}")
            print(f"   Siegprozent: {magnus_stats['win_percentage']:.1f}%")
        else:
            print("   Spieler nicht gefunden")
        print()
        
        # 2. Häufigste Stellungen
        print("2. Die 5 häufigsten Stellungen:")
        common_positions = pgn2sqlite.get_most_common_positions(5)
        for i, pos in enumerate(common_positions, 1):
            print(f"   {i}. Vorkommen: {pos['occurrence_count']}")
            print(f"      FEN: {pos['fen'][:50]}...")
            print()
        
        # 3. Eröffnungsanalyse
        print("3. Top 5 Eröffnungen nach Spielanzahl:")
        openings = pgn2sqlite.get_opening_analysis()[:5]
        for opening in openings:
            print(f"   {opening['eco']}: {opening['opening_name']}")
            print(f"      Spiele: {opening['total_games']}")
            print(f"      Weiß-Siege: {opening['white_wins']} ({opening['white_win_percentage']:.1f}%)")
            print(f"      Schwarz-Siege: {opening['black_wins']}")
            print(f"      Remis: {opening['draws']}")
            print()
        
        # 4. Spezifische Eröffnungsanalyse
        print("4. Analyse der Sizilianischen Verteidigung (B44):")
        sicilian = pgn2sqlite.get_opening_analysis("B44")
        if sicilian:
            opening = sicilian[0]
            print(f"   {opening['eco']}: {opening['opening_name']}")
            print(f"   Spiele: {opening['total_games']}")
            print(f"   Weiß-Winrate: {opening['white_win_percentage']:.1f}%")
        else:
            print("   Eröffnung nicht gefunden")
        print()
        
        # 5. Datenbankstatistiken
        print("5. Allgemeine Datenbankstatistiken:")
        
        # Gesamtanzahl Spieler
        pgn2sqlite.db_manager.cursor.execute("SELECT COUNT(*) FROM players")
        player_count = pgn2sqlite.db_manager.cursor.fetchone()[0]
        print(f"   Gesamtanzahl Spieler: {player_count}")
        
        # Gesamtanzahl Spiele
        pgn2sqlite.db_manager.cursor.execute("SELECT COUNT(*) FROM games")
        game_count = pgn2sqlite.db_manager.cursor.fetchone()[0]
        print(f"   Gesamtanzahl Spiele: {game_count}")
        
        # Gesamtanzahl einzigartige Stellungen
        pgn2sqlite.db_manager.cursor.execute("SELECT COUNT(*) FROM positions")
        position_count = pgn2sqlite.db_manager.cursor.fetchone()[0]
        print(f"   Einzigartige Stellungen: {position_count}")
        
        # Gesamtanzahl Züge
        pgn2sqlite.db_manager.cursor.execute("SELECT COUNT(*) FROM moves")
        move_count = pgn2sqlite.db_manager.cursor.fetchone()[0]
        print(f"   Gesamtanzahl Züge: {move_count}")
        
        # Durchschnittliche Spiellänge
        pgn2sqlite.db_manager.cursor.execute("""
            SELECT AVG(move_count) FROM (
                SELECT game_id, MAX(move_number * 2 + CASE WHEN white_move THEN 0 ELSE 1 END) as move_count
                FROM moves 
                GROUP BY game_id
            ) as game_lengths
        """)
        avg_length = pgn2sqlite.db_manager.cursor.fetchone()[0]
        if avg_length:
            print(f"   Durchschnittliche Spiellänge: {avg_length:.1f} Halbzüge")
        
        print()
        
        # 6. Top Spieler nach ELO
        print("6. Top 5 Spieler nach höchster ELO:")
        pgn2sqlite.db_manager.cursor.execute("""
            SELECT name, latest_elo 
            FROM players 
            WHERE latest_elo IS NOT NULL 
            ORDER BY latest_elo DESC 
            LIMIT 5
        """)
        top_players = pgn2sqlite.db_manager.cursor.fetchall()
        for i, player in enumerate(top_players, 1):
            print(f"   {i}. {player[0]} - ELO: {player[1]}")
        
        # 7. SQLite-spezifische Informationen
        print()
        print("7. SQLite-Datenbankinfo:")
        
        # Datenbankgröße
        import os
        db_path = pgn2sqlite.config.get_connection_params()
        if os.path.exists(db_path):
            size_mb = os.path.getsize(db_path) / (1024 * 1024)
            print(f"   Datenbankgröße: {size_mb:.2f} MB")
        
        # Pragma-Informationen
        pgn2sqlite.db_manager.cursor.execute("PRAGMA foreign_keys")
        fk_status = pgn2sqlite.db_manager.cursor.fetchone()[0]
        print(f"   Foreign Keys aktiviert: {'Ja' if fk_status else 'Nein'}")
        
        pgn2sqlite.db_manager.cursor.execute("PRAGMA journal_mode")
        journal_mode = pgn2sqlite.db_manager.cursor.fetchone()[0]
        print(f"   Journal Mode: {journal_mode}")
        
    finally:
        pgn2sqlite.close()

if __name__ == "__main__":
    main()
