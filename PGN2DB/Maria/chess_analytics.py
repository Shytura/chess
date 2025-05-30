#!/usr/bin/env python3
# -*- coding: utf-8 -*-

"""
Beispielskript für die Analyse der Schachdatenbank mit den neuen Tabellen
"""

from pgn2mariadb import PGN2DB

def main():
    # Verbindung zur Datenbank herstellen
    pgn2db = PGN2DB(
        db_name="s0589286_chess",
        host="db.f1.htw-berlin.de",
        user="s0589286_parser",
        password="_chess.is.cool_"
    )
    
    try:
        print("=== Schach-Datenbank Analysen ===\n")
        
        # 1. Spielerstatistiken anzeigen
        print("1. Spielerstatistiken für Magnus Carlsen:")
        magnus_stats = pgn2db.get_player_stats("Carlsen, Magnus")
        if magnus_stats:
            print(f"   Name: {magnus_stats['name']}")
            print(f"   Höchste ELO: {magnus_stats['highest_elo']}")
            print(f"   Aktuelle ELO: {magnus_stats['current_elo']}")
            print(f"   Gesamtspiele: {magnus_stats['total_games']}")
            print(f"   Siege: {magnus_stats['wins']}")
            print(f"   Remis: {magnus_stats['draws']}")
            print(f"   Niederlagen: {magnus_stats['losses']}")
        else:
            print("   Spieler nicht gefunden")
        print()
        
        # 2. Häufigste Stellungen
        print("2. Die 5 häufigsten Stellungen:")
        common_positions = pgn2db.get_most_common_positions(5)
        for i, pos in enumerate(common_positions, 1):
            print(f"   {i}. Vorkommen: {pos['occurrence_count']}")
            print(f"      Phase: {pos['phase']}")
            print(f"      Materialgleichgewicht: {pos['material_balance']}")
            print(f"      Figurenanzahl: {pos['piece_count']}")
            print(f"      FEN: {pos['fen'][:50]}...")
            print()
        
        # 3. Eröffnungsanalyse
        print("3. Top 5 Eröffnungen nach Spielanzahl:")
        openings = pgn2db.get_opening_analysis()[:5]
        for opening in openings:
            print(f"   {opening['eco']}: {opening['opening_name']}")
            print(f"      Spiele: {opening['total_games']}")
            print(f"      Weiß-Siege: {opening['white_wins']} ({opening['white_win_percentage']:.1f}%)")
            print(f"      Schwarz-Siege: {opening['black_wins']}")
            print(f"      Remis: {opening['draws']}")
            print()
        
        # 4. Spezifische Eröffnungsanalyse
        print("4. Analyse der Sizilianischen Verteidigung (B20):")
        sicilian = pgn2db.get_opening_analysis("B20")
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
        pgn2db.cursor.execute("SELECT COUNT(*) FROM players")
        player_count = pgn2db.cursor.fetchone()[0]
        print(f"   Gesamtanzahl Spieler: {player_count}")
        
        # Gesamtanzahl Spiele
        pgn2db.cursor.execute("SELECT COUNT(*) FROM games")
        game_count = pgn2db.cursor.fetchone()[0]
        print(f"   Gesamtanzahl Spiele: {game_count}")
        
        # Gesamtanzahl einzigartige Stellungen
        pgn2db.cursor.execute("SELECT COUNT(*) FROM positions")
        position_count = pgn2db.cursor.fetchone()[0]
        print(f"   Einzigartige Stellungen: {position_count}")
        
        # Gesamtanzahl Züge
        pgn2db.cursor.execute("SELECT COUNT(*) FROM moves")
        move_count = pgn2db.cursor.fetchone()[0]
        print(f"   Gesamtanzahl Züge: {move_count}")
        
        # Durchschnittliche Spiellänge
        pgn2db.cursor.execute("""
            SELECT AVG(move_count) FROM (
                SELECT game_id, MAX(move_number * 2 + CASE WHEN white_move THEN 0 ELSE 1 END) as move_count
                FROM moves 
                GROUP BY game_id
            ) as game_lengths
        """)
        avg_length = pgn2db.cursor.fetchone()[0]
        if avg_length:
            print(f"   Durchschnittliche Spiellänge: {avg_length:.1f} Halbzüge")
        
        print()
        
        # 6. Top Spieler nach ELO
        print("6. Top 5 Spieler nach höchster ELO:")
        pgn2db.cursor.execute("""
            SELECT name, highest_elo 
            FROM players 
            WHERE highest_elo IS NOT NULL 
            ORDER BY highest_elo DESC 
            LIMIT 5
        """)
        top_players = pgn2db.cursor.fetchall()
        for i, player in enumerate(top_players, 1):
            print(f"   {i}. {player[0]} - ELO: {player[1]}")
        
    finally:
        pgn2db.close()

if __name__ == "__main__":
    main()
