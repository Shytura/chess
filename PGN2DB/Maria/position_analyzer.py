#!/usr/bin/env python3
# -*- coding: utf-8 -*-

import chess
import chess.engine
import hashlib
import os

class PositionAnalyzer:
    def __init__(self, database_manager, engine_path=None):
        self.db = database_manager
        self.engine = None
        
        if engine_path and os.path.exists(engine_path):
            self.engine = chess.engine.SimpleEngine.popen_uci(engine_path)
    
    def get_or_create_position(self, fen):
        """Gibt die position_id einer Position zurück oder erstellt einen neuen Eintrag"""
        position_hash = hashlib.md5(fen.encode()).hexdigest()
        
        self.db.cursor.execute("SELECT position_id FROM positions WHERE fen = %s", (fen,))
        result = self.db.cursor.fetchone()
        
        if result:
            position_id = result[0]
            self.db.cursor.execute(
                "UPDATE positions SET occurrence_count = occurrence_count + 1 WHERE position_id = %s",
                (position_id,)
            )
            self.db.conn.commit()
            return position_id
        else:
            self.db.cursor.execute(
                """INSERT INTO positions (fen, position_hash, occurrence_count) 
                   VALUES (%s, %s, %s)""",
                (fen, position_hash, 1)
            )
            self.db.conn.commit()
            return self.db.cursor.lastrowid
    
    def evaluate_position(self, board):
        """Evaluiert die aktuelle Schachposition"""
        if self.engine is None:
            return 0.0
        
        try:
            info = self.engine.analyse(board, chess.engine.Limit(time=0.1, depth=20))
            
            if "score" in info:
                score = info["score"].white()
                
                if score.is_mate():
                    mate_score = score.mate()
                    if mate_score > 0:
                        return 10.0 + (100.0 / mate_score)
                    else:
                        return -10.0 - (100.0 / abs(mate_score))
                else:
                    return score.score() / 100.0
            
            return 0.0
        except Exception as e:
            print(f"Fehler bei der Positionsevaluierung: {e}")
            return 0.0
    
    def _determine_game_phase(self, fen):
        pieces = fen.split()[0]
        piece_count = sum(1 for c in pieces if c.isalpha())
        
        if piece_count > 28:
            return "opening"
        elif piece_count > 12:
            return "middlegame"
        else:
            return "endgame"
    
    def _count_pieces(self, fen):
        pieces = fen.split()[0]
        return sum(1 for c in pieces if c.isalpha())
    
    def _calculate_material_balance(self, fen):
        pieces = fen.split()[0]
        values = {'q': 9, 'r': 5, 'b': 3, 'n': 3, 'p': 1}
        
        balance = 0
        for char in pieces:
            if char.lower() in values:
                if char.isupper():
                    balance += values[char.lower()]
                else:
                    balance -= values[char.lower()]
        
        return balance
    
    def get_most_common_positions(self, limit=10):
        """Gibt die häufigsten Stellungen zurück"""
        self.db.cursor.execute("""
            SELECT fen, occurrence_count
            FROM positions
            ORDER BY occurrence_count DESC
            LIMIT %s
        """, (limit,))
        
        return [
            {
                'fen': row[0], 'occurrence_count': row[1]
            }
            for row in self.db.cursor.fetchall()
        ]
    
    def close(self):
        if self.engine:
            self.engine.quit()
