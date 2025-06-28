from player_manager import PlayerManager
from config import DatabaseConfig
from position_analyzer import PositionAnalyzer
from database import DatabaseManager

import os
import chess
import chess.pgn
import csv

class Quiz2SQLite:
    def __init__(self, db_name = "chess.db"):
        self.config = DatabaseConfig(db_name)
        
        self.db_manager = DatabaseManager(self.config)
        self.player_manager = PlayerManager(self.db_manager)
        self.position_analyzer = PositionAnalyzer(self.db_manager)
        
       
        
    def parse_csv_file(self, csv_file_path):
    
        if not os.path.exists(csv_file_path):
            print(f"Fehler: Die Datei {csv_file_path} existiert nicht.")
            return
        
        with open(csv_file_path, encoding="utf-8-sig", newline='') as csv_file:
            csv_reader = csv.DictReader(csv_file)
            
            for row in csv_reader:
                fen = row['FEN']
                moves = row['Moves']
                themes = row['Themes']
                
                themesAray = themes.split(' ') if themes else []
                mateTags = [theme for theme in themesAray if "mateIn" in theme]
                mateTag = mateTags[0] if mateTags else None
                    
                
                board = chess.Board(fen)
                game = chess.pgn.Game()
                game.setup(board)
                
                
                node = game
                
                for move_uci in moves.split():
                    try:
                        move = chess.Move.from_uci(move_uci)
                        if move in board.legal_moves:
                            node = node.add_variation(move)
                            board.push(move)
                        else:
                            print(f"Ungültiger Zug: {move_uci} in Position {fen}")
                            break
                    except ValueError:
                        print(f"Fehler beim Parsen des Zugs: {move_uci}")
                        break
        
                self.process_game(game, mateTag)
        
        print(f"PGN-Datei {csv_file_path} erfolgreich verarbeitet.")
        
    def process_game(self, game, mateTag=None):
        """Verarbeitet ein einzelnes Schachspiel"""
        
        
        # Header extrahieren
        white = "Unknown"
        black = "Unknown"
        date = "????-??-??"
        event = "Unknown"
        site = "Unknown"
        round_info = "?"
        white_elo = 0
        black_elo = 0
        white_title = "Unknown"
        black_title = "Unknown"
        white_fide_id = 0
        black_fide_id = 0
        result = "*"
        eco = "?"
        opening = "Unknown"
        
        white_player_id = self.player_manager.get_or_create_player("Quiz")
        black_player_id = self.player_manager.get_or_create_player("Quiz")
        
        # Spieler verwalten
     
        
        # Spiel einfügen
        if not mateTag: mateTag = "unknown"
        self.db_manager.cursor.execute(
            '''INSERT INTO games (white_player_id, black_player_id, date, event, site, round, white_elo, black_elo, result, eco, source, is_quiz, quiz_tag)
            VALUES (?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?)''',
            (white_player_id, black_player_id, date, event, site, round_info, white_elo, black_elo, result, eco, "Lichess", '1', mateTag)
        )
        
        game_id = self.db_manager.cursor.lastrowid
        
        # Züge verarbeiten
        self._process_moves(game, game_id)
        
        print(f"Spiel mit ID {game_id} erfolgreich verarbeitet.")
        
        # Spielerstatistiken aktualisieren
        
        
        # Eröffnungsstatistiken aktualisieren
        
        
        self.db_manager.conn.commit()

    def _process_moves(self, game, game_id):
        """Verarbeitet die Züge eines Spiels"""
        board = game.board()
        move_number = 0
        white_move = board.turn
       
        initial_position_id = self.position_analyzer.get_or_create_position(board.fen())
        
         # INITIALE POSITION als "Zug 0" speichern
        self.db_manager.cursor.execute('''
        INSERT INTO moves (game_id, move_number, white_move, move_san, move_uci, position_id, eval_before, eval_after, eval_diff, comment)
        VALUES (?, ?, ?, ?, ?, ?, ?, ?, ?, ?)
        ''', (game_id, 0, 1 if white_move else 0, "", "", initial_position_id, 0, 0, 0, ""))
        
        move_number = 1
        
        for move in game.mainline_moves():
            san_move = board.san(move)
            uci_move = move.uci()
            board.push(move)

            position_id = self.position_analyzer.get_or_create_position(board.fen())
            
            # SQLite verwendet INTEGER für BOOLEAN (1 für True, 0 für False)
            white_move_int = 1 if white_move else 0
            
            self.db_manager.cursor.execute('''
            INSERT INTO moves (game_id, move_number, white_move, move_san, move_uci, position_id, eval_before, eval_after, eval_diff, comment)
            VALUES (?, ?, ?, ?, ?, ?, ?, ?, ?, ?)
            ''', (game_id, move_number, white_move_int, san_move, uci_move, position_id, 0, 0, 0, ""))
            
          
            if not white_move:
                move_number += 1
            white_move = not white_move 
            
    def close(self):
        """Schließt alle Verbindungen"""
        self.db_manager.close()
        self.position_analyzer.close()
            
            
if __name__ == "__main__":
    import argparse
    
    parser = argparse.ArgumentParser(description="Konvertiert PGN-Dateien in eine SQLite-Datenbank")
    parser.add_argument("csv_file", help="Pfad zur CSV-Datei")
    parser.add_argument("--db", default="chess.db", help="Pfad zur SQLite-Datenbankdatei (Standard: chess.db)")
    
    
    args = parser.parse_args()
    
    quiz2sqlite = Quiz2SQLite(
        db_name=args.db,
    )
    
    try:
        quiz2sqlite.parse_csv_file(args.csv_file)
    finally:
        quiz2sqlite.close()