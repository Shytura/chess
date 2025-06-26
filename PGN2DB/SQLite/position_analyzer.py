#!/usr/bin/env python3
# -*- coding: utf-8 -*-

import chess
import chess.engine
import hashlib
import os
import re
import locale # Locale für deutsche Zahlenformate

def extract_eval_from_comment(comment):
    if not comment:
        return None
        
    m = re.search(r'\[%eval ([^\]]+)\]', comment)
    if m:
        eval_str = m.group(1).strip()
        
        try:
            if eval_str == '#':
                return 10000.0  # Unbestimmtes Matt für aktuelle Seite
            elif eval_str.startswith('#'):
                mate_moves = int(eval_str[1:])
                if mate_moves > 0:
                    return 10000.0 - mate_moves  # Matt in X Zügen
                else:
                    return -10000.0 + mate_moves  # Matt gegen uns in X Zügen
            else:
                # Komma durch Punkt ersetzen für deutsche Zahlenformate
                eval_str_fixed = eval_str.replace(',', '.')
                eval_value = float(eval_str_fixed)
                return round(eval_value, 2)
        except ValueError as e:
            print(f"Fehler beim Parsen von Eval-String '{eval_str}': {e}")
            return None
            
    return None

class PositionAnalyzer:
    def __init__(self, database_manager, engine_path=None):
        self.db = database_manager
        self.engine = None
        
        if engine_path and os.path.exists(engine_path):
            self.engine = chess.engine.SimpleEngine.popen_uci(engine_path)
    
    
    def get_or_create_position(self, fen):
        """Gibt die position_id einer Position zurück oder erstellt einen neuen Eintrag"""
        position_hash = hashlib.md5(fen.encode()).hexdigest()
        
        self.db.cursor.execute("SELECT position_id FROM positions WHERE fen = ?", (fen,))
        result = self.db.cursor.fetchone()
        
        if result:
            position_id = result[0]
            self.db.cursor.execute(
                "UPDATE positions SET occurrence_count = occurrence_count + 1 WHERE position_id = ?",
                (position_id,)
            )
            self.db.conn.commit()
            return position_id
        else:
            self.db.cursor.execute(
                """INSERT INTO positions (fen, position_hash, occurrence_count) 
                   VALUES (?, ?, ?)""",
                (fen, position_hash, 1)
            )
            self.db.conn.commit()
            return self.db.cursor.lastrowid
    
    def evaluate_position(self, board, node):
        try:
            # Prüfe zuerst ob das Spiel beendet ist
            if board.is_checkmate():
                # Wenn Schachmatt, dann hat der aktuelle Spieler (am Zug) verloren
                if board.turn == chess.WHITE:
                    return -10000.0  # Weiß ist am Zug und Matt → Schwarz hat gewonnen
                else:
                    return 10000.0   # Schwarz ist am Zug und Matt → Weiß hat gewonnen
            
            # Zuerst versuchen, aus Kommentar zu extrahieren
            if hasattr(node, 'comment') and node.comment:
                eval_from_comment = extract_eval_from_comment(node.comment)
                if eval_from_comment is not None:
                    return float(eval_from_comment)
            
            # Falls Engine verfügbar, Engine-Evaluation
            if self.engine:
                info = self.engine.analyse(board, chess.engine.Limit(depth=10))
                score = info["score"]
                
                # WICHTIG: white() für konsistente Sicht aus Weißer Perspektive
                white_score = score.white()
                
                if white_score.is_mate():
                    mate_in = white_score.mate()
                    if mate_in > 0:
                        return 10000.0 - mate_in  # Matt für Weiß: 9999, 9998, 9997...
                    else:
                        return -10000.0 - mate_in  # Matt für Schwarz: -9999, -9998, -9997...
                else:
                    centipawns = white_score.score()
                    
                    if centipawns is None:
                        return 0.0
                        
                    eval_value = float(centipawns) / 100.0
                    return round(eval_value, 2)
            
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
            LIMIT ?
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
