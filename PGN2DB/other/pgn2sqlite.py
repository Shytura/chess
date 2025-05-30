#!/usr/bin/env python3
# -*- coding: utf-8 -*-

import chess
import chess.pgn
import chess.engine
import sqlite3
import os
import io

class PGN2DB:
    def __init__(self, db_path="chess.db", engine_path=None):
        """
        Initialisiert den PGN zu DB Parser
        
        Args:
            db_path (str): Pfad zur Datenbank-Datei
            engine_path (str): Pfad zur Schach-Engine (z.B. Stockfish)
        """
        self.db_path = db_path
        self.engine_path = engine_path
        self.engine = None
        
        # Verbindung zur Datenbank herstellen und Tabellen erstellen
        self.conn = sqlite3.connect(db_path)
        self.cursor = self.conn.cursor()
        self.create_tables()
        
        # Schach-Engine initialisieren, falls ein Pfad angegeben wurde
        if engine_path and os.path.exists(engine_path):
            self.engine = chess.engine.SimpleEngine.popen_uci(engine_path)
    
    def create_tables(self):
        """Erstellt die notwendigen Tabellen in der Datenbank, falls sie nicht existieren"""
        # Tabelle für Schachspiele
        self.cursor.execute('''
        CREATE TABLE IF NOT EXISTS games (
            game_id INTEGER PRIMARY KEY,
            white TEXT,
            black TEXT,
            date TEXT,
            event TEXT,
            site TEXT,
            round TEXT,
            white_elo INTEGER,
            black_elo INTEGER,
            result TEXT,
            eco TEXT
        )
        ''')
        
        # Tabelle für Züge
        self.cursor.execute('''
        CREATE TABLE IF NOT EXISTS moves (
            move_id INTEGER PRIMARY KEY,
            game_id INTEGER,
            move_number INTEGER,
            white_move BOOLEAN,
            move_san TEXT,
            move_uci TEXT,
            position_fen TEXT,
            eval_before REAL,
            eval_after REAL,
            eval_diff REAL,
            FOREIGN KEY (game_id) REFERENCES games (game_id)
        )
        ''')
        
        self.conn.commit()
    
    def _parse_pgn_stream(self, pgn_stream):
        """
        Interne Methode zum Parsen eines PGN-Streams.
        
        Args:
            pgn_stream: Ein dateiähnliches Objekt, das PGN-Daten enthält.
        """
        while True:
            # Nächstes Spiel aus dem Stream lesen
            game = chess.pgn.read_game(pgn_stream)
            if game is None:
                # Ende des Streams erreicht
                break
            
            # Spiel in die Datenbank einfügen
            self.process_game(game)
    
    def parse_pgn_file(self, pgn_file_path):
        """
        Parst eine PGN-Datei und speichert die Spiele und Züge in der Datenbank
        
        Args:
            pgn_file_path (str): Pfad zur PGN-Datei
        """
        
        # Prüfen, ob die Datei existiert
        if not os.path.exists(pgn_file_path):
            print(f"Fehler: Die Datei {pgn_file_path} existiert nicht.")
            return
        
        # PGN-Datei öffnen
        with open(pgn_file_path, encoding="utf-8-sig") as pgn_file:
            self._parse_pgn_stream(pgn_file)
        
        print(f"PGN-Datei {pgn_file_path} erfolgreich verarbeitet.")
    
    def parse_pgn_string(self, pgn_string):
        """
        Parst einen PGN-String und speichert die Spiele und Züge in der Datenbank
        
        Args:
            pgn_string (str): PGN-String mit einem oder mehreren Spielen
        """
        pgn_io = io.StringIO(pgn_string)
        self._parse_pgn_stream(pgn_io)
    
    def process_game(self, game):
        """
        Verarbeitet ein einzelnes Schachspiel und speichert es in der Datenbank
        
        Args:
            game (chess.pgn.Game): Das zu verarbeitende Schachspiel
        """
        # Spiel-Header auslesen
        headers = game.headers

        # Hilfsfunktion für sicheres Auslesen und Konvertieren von Integer-Headern
        def get_int_header(header_dict, key, default_val=0):
            value_str = header_dict.get(key)
            if value_str and value_str.strip():
                try: return int(value_str)
                except ValueError: return default_val
            return default_val

       
        white = headers.get("White", "Unknown")
        black = headers.get("Black", "Unknown")
        date = headers.get("Date", "????-??-??")
        event = headers.get("Event", "Unknown")
        site = headers.get("Site", "Unknown")
        round_info = headers.get("Round", "?")
        white_elo = get_int_header(headers, "WhiteElo", 0)
        black_elo = get_int_header(headers, "BlackElo", 0)
        result = headers.get("Result", "*") 
        eco = headers.get("ECO", "?")

        # Spiel in die Datenbank einfügen
        self.cursor.execute(
            '''INSERT INTO games (white, black, date, event, site, round, white_elo, black_elo, result, eco)
            VALUES (?, ?, ?, ?, ?, ?, ?, ?, ?, ?)''',
            (white, black,date, event, site, round_info, white_elo, black_elo, result,eco)
        )
        
        # ID des gerade eingefügten Spiels abrufen
        game_id = self.cursor.lastrowid
        
        # Züge verarbeiten
        board = game.board()
        move_number = 1
        white_move = True
        last_eval = self.evaluate_position(board) if self.engine else 0.0
        
        for move in game.mainline_moves():
            # Zug ausführen
            san_move = board.san(move)
            uci_move = move.uci()
            board.push(move)
            
            # Position nach dem Zug evaluieren
            current_eval = self.evaluate_position(board) if self.engine else 0.0
            
            # Evaluationsdifferenz berechnen (aus Sicht des Spielers am Zug)
            if white_move:
                eval_diff = current_eval - last_eval
            else:
                eval_diff = -(current_eval - last_eval)
            
            # Zug in die Datenbank einfügen
            self.cursor.execute('''
            INSERT INTO moves (game_id, move_number, white_move, move_san, move_uci, position_fen, eval_before, eval_after, eval_diff)
            VALUES (?, ?, ?, ?, ?, ?, ?, ?, ?)
            ''', (
                game_id,
                move_number,
                white_move,
                san_move,
                uci_move,
                board.fen(),
                last_eval,
                current_eval,
                eval_diff
            ))
            
            # Für den nächsten Zug vorbereiten
            last_eval = current_eval
            if not white_move:
                move_number += 1
            white_move = not white_move
        
        # Änderungen speichern
        self.conn.commit()
    
    def evaluate_position(self, board):
        """
        Evaluiert die aktuelle Schachposition
        
        Args:
            board (chess.Board): Das Schachbrett mit der zu evaluierenden Position
            
        Returns:
            float: Evaluation in Bauerneinheiten (positiv = Vorteil für Weiß)
        """
        if self.engine is None:
            return 0.0
        
        try:
            # Position analysieren (mit begrenzter Zeit)
            info = self.engine.analyse(board, chess.engine.Limit(time=0.1))
            
            # Evaluierung extrahieren und in Bauerneinheiten umrechnen
            if "score" in info:
                score = info["score"].white()
                
                if score.is_mate():
                    # Matt-Bewertung in Bauerneinheiten umwandeln
                    # Je kürzer der Weg zum Matt, desto höher die Bewertung
                    mate_score = score.mate()
                    if mate_score > 0:
                        return 10.0 + (100.0 / mate_score)  # Matt für Weiß
                    else:
                        return -10.0 - (100.0 / abs(mate_score))  # Matt für Schwarz
                else:
                    # Normale Bewertung in Bauerneinheiten
                    return score.score() / 100.0
            
            return 0.0
        except Exception as e:
            print(f"Fehler bei der Positionsevaluierung: {e}")
            return 0.0
    
    def close(self):
        """Schließt die Verbindung zur Datenbank und zur Schach-Engine"""
        if self.conn:
            self.conn.close()
        
        if self.engine:
            self.engine.quit()


#Main function called when script executed
if __name__ == "__main__":
    import argparse
    
    parser = argparse.ArgumentParser(description="Konvertiert PGN-Dateien in eine SQLite-Datenbank")
    parser.add_argument("pgn_file", help="Pfad zur PGN-Datei")
    parser.add_argument("--db", default="chess.db", help="Pfad zur Ausgabe-Datenbankdatei (Standard: chess.db)")
    parser.add_argument("--engine", help="Pfad zur Schach-Engine (z.B. Stockfish) für Zugevaluierungen")
    
    args = parser.parse_args()
    
    # PGN zu DB Konverter erstellen
    pgn2db = PGN2DB(db_path=args.db, engine_path=args.engine)
    
    try:
        # PGN-Datei verarbeiten
        pgn2db.parse_pgn_file(args.pgn_file)
    finally:
        # Verbindungen schließen
        pgn2db.close()