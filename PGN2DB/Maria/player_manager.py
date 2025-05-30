#!/usr/bin/env python3
# -*- coding: utf-8 -*-

class PlayerManager:
    def __init__(self, database_manager):
        self.db = database_manager
    
    def get_or_create_player(self, player_name, elo=None, title=None, fide_id=None):
        """Gibt die player_id eines Spielers zurück oder erstellt einen neuen Eintrag"""
        # Prüfen, ob Spieler bereits existiert
        self.db.cursor.execute("SELECT player_id FROM players WHERE name = %s", (player_name,))
        player_id = self.db.cursor.fetchone()
        
        if player_id:
            # Latest ELO und weitere Informationen aktualisieren, falls angegeben
            update_fields = []
            update_values = []
            
            if elo:
                update_fields.append("latest_elo = %s")
                update_values.append(elo)
            if title:
                update_fields.append("title = %s")
                update_values.append(title)
            if fide_id:
                update_fields.append("fide_id = %s")
                update_values.append(fide_id)
            
            if update_fields:
                update_values.append(player_id[0])  # player_id ist ein Tupel
                query = f"UPDATE players SET {', '.join(update_fields)} WHERE player_id = %s"
                self.db.cursor.execute(query, update_values)
                self.db.conn.commit()
            
            return player_id[0]  # player_id ist ein Tupel, daher [0]
        else:
            # Neuen Spieler erstellen
            self.db.cursor.execute(
                "INSERT INTO players (name, first_elo, latest_elo, title, fide_id) VALUES (%s, %s, %s, %s, %s)",
                (player_name, elo, elo, title, fide_id)
            )
            self.db.conn.commit()
            return self.db.cursor.lastrowid
    
    def get_player_stats(self, player_name):
        """Gibt Statistiken für einen bestimmten Spieler zurück"""
        self.db.cursor.execute("""
            SELECT p.name, p.first_elo, p.latest_elo, p.title, 
                   p.total_games, p.wins, p.draws, p.losses, p.fide_id
            FROM players p
            WHERE p.name = %s
        """, (player_name,))
        
        result = self.db.cursor.fetchone()
        if result:
            # Berechne ELO-Differenz und Win-Percentage
            elo_diff = (result[2] - result[1]) if result[1] and result[2] else 0
            win_pct = (result[5] / result[4] * 100) if result[4] > 0 else 0
            
            return {
                'name': result[0], 'first_elo': result[1], 'latest_elo': result[2],
                'elo_difference': elo_diff, 'title': result[3], 'fide_id': result[8], 
                'total_games': result[4], 'wins': result[5], 'draws': result[6],
                'losses': result[7], 'win_percentage': win_pct
            }
        return None
    
    def update_player_stats(self, white_player_id, black_player_id, result):
        """Aktualisiert die Spielstatistiken für beide Spieler nach einem Spiel"""
        # Statistiken für Weißspieler aktualisieren
        if result == "1-0":  # Weiß gewinnt
            self.db.cursor.execute("""
                UPDATE players 
                SET total_games = total_games + 1, wins = wins + 1 
                WHERE player_id = %s
            """, (white_player_id,))
            self.db.cursor.execute("""
                UPDATE players 
                SET total_games = total_games + 1, losses = losses + 1 
                WHERE player_id = %s
            """, (black_player_id,))
        elif result == "0-1":  # Schwarz gewinnt
            self.db.cursor.execute("""
                UPDATE players 
                SET total_games = total_games + 1, losses = losses + 1 
                WHERE player_id = %s
            """, (white_player_id,))
            self.db.cursor.execute("""
                UPDATE players 
                SET total_games = total_games + 1, wins = wins + 1 
                WHERE player_id = %s
            """, (black_player_id,))
        elif result == "1/2-1/2":  # Unentschieden
            for player_id in [white_player_id, black_player_id]:
                self.db.cursor.execute("""
                    UPDATE players 
                    SET total_games = total_games + 1, draws = draws + 1 
                    WHERE player_id = %s
                """, (player_id,))
        
        self.db.conn.commit()
