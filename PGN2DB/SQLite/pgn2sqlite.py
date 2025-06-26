#!/usr/bin/env python3
# -*- coding: utf-8 -*-

import chess
import chess.pgn
import os
import io
import re

from config import DatabaseConfig
from database import DatabaseManager
from player_manager import PlayerManager
from position_analyzer import PositionAnalyzer
from opening_manager import OpeningManager

def strip_eval_from_comment(comment):
    if comment:
        # Entfernt alle [%eval ...] inkl. vorangestelltem Leerzeichen
        return re.sub(r'\s*\[%eval [^\]]+\]', '', comment).strip()
    return ''

class PGN2SQLite:
    def __init__(self, db_name="chess.db", engine_path="../../Chess/engines/stockfish.exe"):
        """Initialisiert den PGN zu SQLite Parser"""
        # Konfiguration
        self.config = DatabaseConfig(db_name)
        
        # Module initialisieren
        self.db_manager = DatabaseManager(self.config)
        self.player_manager = PlayerManager(self.db_manager)
        self.position_analyzer = PositionAnalyzer(self.db_manager, engine_path)
        self.opening_manager = OpeningManager(self.db_manager)
        
        # Tabellen erstellen
        self.db_manager.create_tables()
    
    def parse_pgn_file(self, pgn_file_path):
        """Parst eine PGN-Datei und speichert die Spiele in der Datenbank"""
        if not os.path.exists(pgn_file_path):
            print(f"Fehler: Die Datei {pgn_file_path} existiert nicht.")
            return
        
        game_count = 0
        with open(pgn_file_path, encoding="utf-8-sig") as pgn_file:
            while True:
                game = chess.pgn.read_game(pgn_file)
                if game is None:
                    break
                game_count += 1
                print(f"Verarbeite Spiel #{game_count}: {game.headers.get('White', 'Unknown')} vs {game.headers.get('Black', 'Unknown')} ({game.headers.get('Event', 'Unknown')})")
                
                self.process_game(game)
        
        print(f"PGN-Datei {pgn_file_path} erfolgreich verarbeitet.")
    
    def process_game(self, game):
        """Verarbeitet ein einzelnes Schachspiel"""
        headers = game.headers
        
        # Hilfsfunktion für Integer-Header
        def get_int_header(header_dict, key, default_val=0):
            value_str = header_dict.get(key)
            if value_str and value_str.strip():
                try: return int(value_str)
                except ValueError: return default_val
            return default_val
        
        # Header extrahieren
        white = headers.get("White", "Unknown")
        black = headers.get("Black", "Unknown")
        date = headers.get("Date", "????-??-??")
        event = headers.get("Event", "Unknown")
        site = headers.get("Site", "Unknown")
        round_info = headers.get("Round", "?")
        white_elo = get_int_header(headers, "WhiteElo", 0)
        black_elo = get_int_header(headers, "BlackElo", 0)
        white_title = headers.get("WhiteTitle", "Unknown")
        black_title = headers.get("BlackTitle", "Unknown")
        white_fide_id = get_int_header(headers, "WhiteFideId", 0)
        black_fide_id = get_int_header(headers, "BlackFideId", 0)
        result = headers.get("Result", "*")
        eco = headers.get("ECO", "?")
        opening = headers.get("Opening", "Unknown")
        source = headers.get("Source", "The Week in Chess")
        annotator = headers.get("Annotator", source)  
        
        # Spieler verwalten
        white_player_id = self.player_manager.get_or_create_player(white, white_elo, white_title, white_fide_id)
        black_player_id = self.player_manager.get_or_create_player(black, black_elo, black_title, black_fide_id)
        
        # Spiel einfügen
        self.db_manager.cursor.execute(
            '''INSERT INTO games (white_player_id, black_player_id, date, event, site, round, white_elo, black_elo, result, eco, source, is_quiz)
            VALUES (?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?)''',
            (white_player_id, black_player_id, date, event, site, round_info, white_elo, black_elo, result, eco, source, '0')
        )
        
        game_id = self.db_manager.cursor.lastrowid
        
        # Züge verarbeiten
        self._process_moves(game, game_id, annotator)
        
        # Spielerstatistiken aktualisieren
        self.player_manager.update_player_stats(white_player_id, black_player_id, result)
        
        # Eröffnungsstatistiken aktualisieren
        if eco != "?" and opening != "Unknown":
            self.opening_manager.update_opening_stats(eco, opening, result)
        
        self.db_manager.conn.commit()
    
    

    # ...existing code...

    def _process_moves(self, game, game_id, annotator):
        """Verarbeitet nur die Hauptvariante eines Spiels (keine Nebenvarianten)"""
        board = game.board()

        def process_node(node, board, move_number, white_move, last_eval):
            move = node.move
            if move is not None:
                san_move = board.san(move)
                uci_move = move.uci()
                board.push(move)

                # Kommentare und NAGs auslesen
                comment = node.comment
                nags = list(node.nags)

                # Engine-Evaluation (wie gehabt)
                current_eval = self.position_analyzer.evaluate_position(board, node)
                eval_diff = round(current_eval - last_eval, 2)
                position_id = self.position_analyzer.get_or_create_position(board.fen())
                white_move_int = 1 if white_move else 0

                # Zug speichern
                self.db_manager.cursor.execute('''
                    INSERT INTO moves (game_id, move_number, white_move, move_san, move_uci, position_id, eval_before, eval_after, eval_diff)
                    VALUES (?, ?, ?, ?, ?, ?, ?, ?, ?)
                ''', (game_id, move_number, white_move_int, san_move, uci_move, position_id, last_eval, current_eval, eval_diff))
                move_id = self.db_manager.cursor.lastrowid

                # Kommentare speichern
                if comment and comment.strip():
                    clean_comment = strip_eval_from_comment(comment)
                    if clean_comment:
                        self.db_manager.cursor.execute('''
                            INSERT INTO comments (move_id, source_text, comment_text)
                            VALUES (?, ?, ?)
                        ''', (move_id, annotator, clean_comment))

                # NAGs speichern (optional)
                if nags:
                    self.db_manager.cursor.execute('''
                        INSERT INTO nags (move_id, nags)
                        VALUES (?, ?)
                    ''', (move_id, str(nags)))

                # Für Schwarz den Zugzähler erhöhen
                if not white_move:
                    move_number += 1
            else:
                current_eval = last_eval

            # NUR die Hauptvariante (erste Variation) verarbeiten - KEINE Nebenvarianten!
            if node.variations:
                process_node(node.variations[0], board, move_number, not white_move, current_eval)

            if move is not None:
                board.pop()

        # Starte mit der ersten Variation (dem ersten Zug)
        if game.variations:
            process_node(game.variations[0], board, 1, True, self.position_analyzer.evaluate_position(board, game))
        
    # Delegierte Methoden
    def get_player_stats(self, player_name):
        return self.player_manager.get_player_stats(player_name)
    
    def get_most_common_positions(self, limit=10):
        return self.position_analyzer.get_most_common_positions(limit)
    
    def get_opening_analysis(self, eco_code=None):
        return self.opening_manager.get_opening_analysis(eco_code)
    
    def close(self):
        """Schließt alle Verbindungen"""
        self.db_manager.close()
        self.position_analyzer.close()

# Main function
if __name__ == "__main__":
    import argparse
    
    parser = argparse.ArgumentParser(description="Konvertiert PGN-Dateien in eine SQLite-Datenbank")
    parser.add_argument("pgn_file", help="Pfad zur PGN-Datei")
    parser.add_argument("--db", default="chess.db", help="Pfad zur SQLite-Datenbankdatei (Standard: chess.db)")
    parser.add_argument("--engine", help="Pfad zur Schach-Engine (z.B. Stockfish) für Zugevaluierungen")
    
    args = parser.parse_args()
    
    pgn2sqlite = PGN2SQLite(
        db_name=args.db,
        engine_path=args.engine
    )
    
    try:
        pgn2sqlite.parse_pgn_file(args.pgn_file)
    finally:
        pgn2sqlite.close()