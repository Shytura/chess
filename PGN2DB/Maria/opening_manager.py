#!/usr/bin/env python3
# -*- coding: utf-8 -*-

class OpeningManager:
    def __init__(self, database_manager):
        self.db = database_manager
    
    def update_opening_stats(self, eco, opening_name, result):
        """Aktualisiert die Eröffnungsstatistiken nach dem Einfügen eines Spiels"""
        self.db.cursor.execute("SELECT * FROM opening_stats WHERE eco = %s", (eco,))
        row = self.db.cursor.fetchone()
        
        white_win = 1 if result == "1-0" else 0
        black_win = 1 if result == "0-1" else 0
        draw = 1 if result == "1/2-1/2" else 0
        
        if row is None:
            # Neue Eröffnung erstellen
            self.db.cursor.execute("""
                INSERT INTO opening_stats 
                (eco, opening_name, total_games, white_wins, black_wins, draws) 
                VALUES (%s, %s, 1, %s, %s, %s)
                """, 
                (eco, opening_name, white_win, black_win, draw)
            )
        else:
            # Bestehende Eröffnung aktualisieren
            self.db.cursor.execute("""
                UPDATE opening_stats SET 
                total_games = total_games + 1,
                white_wins = white_wins + %s,
                black_wins = black_wins + %s,
                draws = draws + %s
                WHERE eco = %s
                """,
                (white_win, black_win, draw, eco)
            )
        
        self.db.conn.commit()
    
    def get_opening_analysis(self, eco_code=None):
        """Gibt Eröffnungsanalysen zurück"""
        if eco_code:
            self.db.cursor.execute("""
                SELECT eco, opening_name, total_games, white_wins, black_wins, draws
                FROM opening_stats WHERE eco = %s
            """, (eco_code,))
        else:
            self.db.cursor.execute("""
                SELECT eco, opening_name, total_games, white_wins, black_wins, draws
                FROM opening_stats ORDER BY total_games DESC LIMIT 20
            """)
        
        results = []
        for row in self.db.cursor.fetchall():
            total_games = row[2]
            white_wins = row[3]
            white_win_percentage = (white_wins / total_games * 100) if total_games > 0 else 0
            
            results.append({
                'eco': row[0], 
                'opening_name': row[1], 
                'total_games': total_games,
                'white_wins': white_wins, 
                'black_wins': row[4], 
                'draws': row[5],
                'white_win_percentage': round(white_win_percentage, 2)
            })
        
        return results
