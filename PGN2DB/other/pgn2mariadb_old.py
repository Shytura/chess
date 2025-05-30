#!/usr/bin/env python3
# -*- coding: utf-8 -*-

import chess
import chess.pgn
import chess.engine
import mysql.connector
import os
import io
import getpass
import sys

class PGN2DB:
    def __init__(self, db_name="test", host="localhost", port=3306, user="root", password="", engine_path=None):
        """
        Initialisiert den PGN zu DB Parser
        
        Args:
            db_name (str): Name der Datenbank
            host (str): Host der Datenbank (Standard: localhost)
            user (str): Benutzername für die Datenbank
            password (str): Passwort für die Datenbank
            engine_path (str): Pfad zur Schach-Engine (z.B. Stockfish)
        """
        self.db_name = db_name
        self.host = host
        self.port = port
        self.user = user
        self.password = password
        
        self.engine_path = engine_path
        self.engine = None
        self.conn = None
        self.cursor = None
        
        # Wenn kein Passwort angegeben wurde, aber es sich um einen Remote-Server handelt, 
        # nach einem Passwort fragen
        if ("localhost" not in self.host and "127.0.0.1" not in self.host) and (not self.password or self.password == "") :
            try:
                self.password = getpass.getpass(f"Passwort für Benutzer {self.user} auf {self.host}: ")
            except Exception as e:
                print(f"Fehler beim Einlesen des Passworts: {e}")
                sys.exit(1)
        print(f"Connecting to {self.db_name} on address {self.host} on port {self.port} as user {self.user} with password {self.password}")
        try:
            # Verbindung zur Datenbank herstellen
            self.conn = mysql.connector.connect(
                host=self.host,
                user=self.user,
                password=self.password,
                port=self.port,
                database=self.db_name
            )
            self.cursor = self.conn.cursor()
            
            # Datenbank erstellen, falls sie nicht existiert
            self.cursor.execute(f"CREATE DATABASE IF NOT EXISTS {self.db_name}")
            self.cursor.execute(f"USE {self.db_name}")
            
            self.create_tables()
            
            # Schach-Engine initialisieren, falls ein Pfad angegeben wurde
            if engine_path and os.path.exists(engine_path):
                self.engine = chess.engine.SimpleEngine.popen_uci(engine_path)
                
        except mysql.connector.Error as err:
            #print(f"Datenbankfehler: {err}")
            if "Access denied" in str(err):
                print("Zugriff verweigert. Bitte überprüfen Sie Benutzername und Passwort.")
            elif "Can't connect" in str(err):
                print(f"Verbindung zum Server {self.host} konnte nicht hergestellt werden.")
            sys.exit(1)
        except Exception as e:
            print(f"Unerwarteter Fehler: {e}")
            sys.exit(1)
    
    def create_tables(self):
        """Erstellt die notwendigen Tabellen in der Datenbank, falls sie nicht existieren"""
        
         # Bestehende Tabellen löschen, falls vorhanden (in richtiger Reihenfolge wegen Foreign Keys)
        self.cursor.execute("DROP TABLE IF EXISTS moves")
        self.cursor.execute("DROP TABLE IF EXISTS games")
        self.cursor.execute("DROP TABLE IF EXISTS opening_stats")
        self.cursor.execute("DROP TABLE IF EXISTS stellungen")
        self.cursor.execute("DROP TABLE IF EXISTS players")
        
        # Tabelle für Spieler
        self.cursor.execute('''
        CREATE TABLE IF NOT EXISTS players (
            player_id INT AUTO_INCREMENT PRIMARY KEY,
            name VARCHAR(255) UNIQUE NOT NULL,
            title VARCHAR(10),
            country VARCHAR(10),
            highest_elo INT,
            current_elo INT,
            birth_year INT,
            fide_id VARCHAR(20),
            created_at TIMESTAMP DEFAULT CURRENT_TIMESTAMP,
            updated_at TIMESTAMP DEFAULT CURRENT_TIMESTAMP ON UPDATE CURRENT_TIMESTAMP
        )
        ''')
        
        # Tabelle für Stellungen (einzigartige Positionen)
        self.cursor.execute('''
        CREATE TABLE IF NOT EXISTS stellungen (
            stellung_id INT AUTO_INCREMENT PRIMARY KEY,
            fen VARCHAR(100) UNIQUE NOT NULL,
            position_hash VARCHAR(64) UNIQUE,
            material_balance INT,
            piece_count INT,
            phase VARCHAR(20),
            first_seen TIMESTAMP DEFAULT CURRENT_TIMESTAMP,
            occurrence_count INT DEFAULT 1,
            avg_evaluation FLOAT DEFAULT 0.0,
            INDEX idx_fen (fen),
            INDEX idx_hash (position_hash)
        )
        ''')
        
        # Tabelle für Schachspiele (modifiziert mit Foreign Keys)
        self.cursor.execute('''
        CREATE TABLE IF NOT EXISTS games (
            game_id INT AUTO_INCREMENT PRIMARY KEY,
            white_player_id INT,
            black_player_id INT,
            date VARCHAR(20),
            event VARCHAR(255),
            site VARCHAR(255),
            round VARCHAR(20),
            white_elo INT,
            black_elo INT,
            result VARCHAR(10),
            eco VARCHAR(10),
            opening VARCHAR(255),
            FOREIGN KEY (white_player_id) REFERENCES players (player_id),
            FOREIGN KEY (black_player_id) REFERENCES players (player_id)
        )
        ''')
        
        # Tabelle für Züge (modifiziert mit Stellungen-Referenz)
        self.cursor.execute('''
        CREATE TABLE IF NOT EXISTS moves (
            move_id INT AUTO_INCREMENT PRIMARY KEY,
            game_id INT,
            move_number INT,
            white_move BOOLEAN,
            move_san VARCHAR(10),
            move_uci VARCHAR(10),
            stellung_id INT,
            eval_before FLOAT,
            eval_after FLOAT,
            eval_diff FLOAT,
            FOREIGN KEY (game_id) REFERENCES games (game_id),
            FOREIGN KEY (stellung_id) REFERENCES stellungen (stellung_id)
        )
        ''')
        
        #Tabelle für Eröffnungen
        self.cursor.execute('''
        CREATE TABLE opening_stats (
        eco VARCHAR(10) PRIMARY KEY,
        opening_name VARCHAR(255),
        total_games INT DEFAULT 0,
        white_wins INT DEFAULT 0,
        black_wins INT DEFAULT 0,
        draws INT DEFAULT 0,
        white_win_percentage FLOAT DEFAULT 0.0,
        avg_eval FLOAT DEFAULT 0.0
    )
    ''')
        
        self.conn.commit()
    
    def get_or_create_player(self, player_name, elo=None):
        """
        Gibt die player_id eines Spielers zurück oder erstellt einen neuen Eintrag
        
        Args:
            player_name (str): Name des Spielers
            elo (int): ELO-Rating des Spielers
            
        Returns:
            int: player_id des Spielers
        """
        # Prüfen, ob Spieler bereits existiert
        self.cursor.execute("SELECT player_id, highest_elo FROM players WHERE name = %s", (player_name,))
        result = self.cursor.fetchone()
        
        if result:
            player_id, highest_elo = result
            # ELO aktualisieren, falls höher
            if elo and (not highest_elo or elo > highest_elo):
                self.cursor.execute(
                    "UPDATE players SET highest_elo = %s, current_elo = %s WHERE player_id = %s",
                    (elo, elo, player_id)
                )
                self.conn.commit()
            return player_id
        else:
            # Neuen Spieler erstellen
            self.cursor.execute(
                "INSERT INTO players (name, highest_elo, current_elo) VALUES (%s, %s, %s)",
                (player_name, elo, elo)
            )
            self.conn.commit()
            return self.cursor.lastrowid
    
    def get_or_create_stellung(self, fen):
        """
        Gibt die stellung_id einer Position zurück oder erstellt einen neuen Eintrag
        
        Args:
            fen (str): FEN-String der Position
            
        Returns:
            int: stellung_id der Position
        """
        import hashlib
        
        # Position-Hash erstellen für bessere Performance
        position_hash = hashlib.md5(fen.encode()).hexdigest()
        
        # Prüfen, ob Stellung bereits existiert
        self.cursor.execute("SELECT stellung_id FROM stellungen WHERE fen = %s", (fen,))
        result = self.cursor.fetchone()
        
        if result:
            stellung_id = result[0]
            # Vorkommen-Zähler erhöhen
            self.cursor.execute(
                "UPDATE stellungen SET occurrence_count = occurrence_count + 1 WHERE stellung_id = %s",
                (stellung_id,)
            )
            self.conn.commit()
            return stellung_id
        else:
            # Neue Stellung erstellen
            phase = self._determine_game_phase(fen)
            piece_count = self._count_pieces(fen)
            material_balance = self._calculate_material_balance(fen)
            
            self.cursor.execute(
                """INSERT INTO stellungen (fen, position_hash, material_balance, piece_count, phase) 
                   VALUES (%s, %s, %s, %s, %s)""",
                (fen, position_hash, material_balance, piece_count, phase)
            )
            self.conn.commit()
            return self.cursor.lastrowid
    
    def _determine_game_phase(self, fen):
        """Bestimmt die Spielphase basierend auf der FEN-Position"""
        pieces = fen.split()[0]
        piece_count = sum(1 for c in pieces if c.isalpha())
        
        if piece_count > 28:
            return "opening"
        elif piece_count > 12:
            return "middlegame"
        else:
            return "endgame"
    
    def _count_pieces(self, fen):
        """Zählt die Anzahl der Figuren auf dem Brett"""
        pieces = fen.split()[0]
        return sum(1 for c in pieces if c.isalpha())
    
    def _calculate_material_balance(self, fen):
        """Berechnet das Materialgleichgewicht (positiv = Vorteil für Weiß)"""
        pieces = fen.split()[0]
        values = {'q': 9, 'r': 5, 'b': 3, 'n': 3, 'p': 1}
        
        balance = 0
        for char in pieces:
            if char.lower() in values:
                if char.isupper():  # Weiße Figur
                    balance += values[char.lower()]
                else:  # Schwarze Figur
                    balance -= values[char.lower()]
        
        return balance
    
    def update_opening_stats(self, eco, opening_name, result):
        """
        Aktualisiert die Eröffnungsstatistiken nach dem Einfügen eines Spiels
        
        Args:
            eco (str): ECO-Code der Eröffnung
            result (str): Ergebnis des Spiels ("1-0", "0-1", "1/2-1/2", "*")
            eval_after_opening (float): Evaluation nach der Eröffnung (ca. Zug 10-15)
        """
        # Überprüfen, ob der ECO-Code bereits in der Tabelle vorhanden ist
        self.cursor.execute("SELECT * FROM opening_stats WHERE eco = %s", (eco,))
        row = self.cursor.fetchone()
        
        # Ergebnis in Siege/Niederlagen umwandeln
        white_win = 1 if result == "1-0" else 0
        black_win = 1 if result == "0-1" else 0
        draw = 1 if result == "1/2-1/2" else 0
        
        if row is None:
            # Neuen Eintrag erstellen
            #opening_name = self.get_opening_name(eco)  # Diese Funktion müsstest du implementieren
            self.cursor.execute("""
                INSERT INTO opening_stats 
                (eco, opening_name, total_games, white_wins, black_wins, draws, white_win_percentage, avg_eval) 
                VALUES (%s, %s, 1, %s, %s, %s, %s, %s)
                """, 
                (eco, opening_name, white_win, black_win, draw, 
                white_win * 100.0)
            )
        else:
            # Bestehenden Eintrag aktualisieren
            self.cursor.execute("""
                UPDATE opening_stats SET 
                total_games = total_games + 1,
                white_wins = white_wins + %s,
                black_wins = black_wins + %s,
                draws = draws + %s,
                white_win_percentage = (white_wins + %s) * 100.0 / (total_games + 1),
                WHERE eco = %s
                """,
                (white_win, black_win, draw, white_win, eco)
            )
        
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
        opening = headers.get("Opening", "Unknown")

        # Spieler in der Datenbank erstellen/finden
        white_player_id = self.get_or_create_player(white, white_elo)
        black_player_id = self.get_or_create_player(black, black_elo)

        # Spiel in die Datenbank einfügen - mit Spieler-IDs
        self.cursor.execute(
            '''INSERT INTO games (white_player_id, black_player_id, date, event, site, round, white_elo, black_elo, result, eco, opening)
            VALUES (%s, %s, %s, %s, %s, %s, %s, %s, %s, %s, %s)''',
            (white_player_id, black_player_id, date, event, site, round_info, white_elo, black_elo, result, eco, opening)
        )
        
        # ID des gerade eingefügten Spiels abrufen - Anpassung für MySQL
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
            
            # Stellung in der Datenbank speichern/finden
            stellung_id = self.get_or_create_stellung(board.fen())
            
            # Zug in die Datenbank einfügen - mit Stellungs-ID
            self.cursor.execute('''
            INSERT INTO moves (game_id, move_number, white_move, move_san, move_uci, stellung_id, eval_before, eval_after, eval_diff)
            VALUES (%s, %s, %s, %s, %s, %s, %s, %s, %s)
            ''', (
                game_id,
                move_number,
                white_move,
                san_move,
                uci_move,
                stellung_id,
                last_eval,
                current_eval,
                eval_diff
            ))
            
            # Für den nächsten Zug vorbereiten
            last_eval = current_eval
            if not white_move:
                move_number += 1
            white_move = not white_move
        
        # Eröffnungsstatistiken aktualisieren
        if eco != "?" and opening != "Unknown":
            self.update_opening_stats(eco, opening, result)
        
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
            info = self.engine.analyse(board, chess.engine.Limit(time=0.1, depth=20))
            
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
    
    def get_player_stats(self, player_name):
        """Gibt Statistiken für einen bestimmten Spieler zurück"""
        self.cursor.execute("""
            SELECT p.name, p.highest_elo, p.current_elo, p.title, p.country,
                   COUNT(g.game_id) as total_games,
                   SUM(CASE WHEN g.white_player_id = p.player_id AND g.result = '1-0' THEN 1
                            WHEN g.black_player_id = p.player_id AND g.result = '0-1' THEN 1
                            ELSE 0 END) as wins,
                   SUM(CASE WHEN g.result = '1/2-1/2' THEN 1 ELSE 0 END) as draws
            FROM players p
            LEFT JOIN games g ON (p.player_id = g.white_player_id OR p.player_id = g.black_player_id)
            WHERE p.name = %s
            GROUP BY p.player_id
        """, (player_name,))
        
        result = self.cursor.fetchone()
        if result:
            return {
                'name': result[0],
                'highest_elo': result[1],
                'current_elo': result[2],
                'title': result[3],
                'country': result[4],
                'total_games': result[5],
                'wins': result[6],
                'draws': result[7],
                'losses': result[5] - result[6] - result[7] if result[5] else 0
            }
        return None
    
    def get_most_common_positions(self, limit=10):
        """Gibt die häufigsten Stellungen zurück"""
        self.cursor.execute("""
            SELECT fen, occurrence_count, phase, material_balance, piece_count
            FROM stellungen
            ORDER BY occurrence_count DESC
            LIMIT %s
        """, (limit,))
        
        return [
            {
                'fen': row[0],
                'occurrence_count': row[1],
                'phase': row[2],
                'material_balance': row[3],
                'piece_count': row[4]
            }
            for row in self.cursor.fetchall()
        ]
    
    def get_opening_analysis(self, eco_code=None):
        """Gibt Eröffnungsanalysen zurück"""
        if eco_code:
            self.cursor.execute("""
                SELECT eco, opening_name, total_games, white_wins, black_wins, draws, white_win_percentage
                FROM opening_stats
                WHERE eco = %s
            """, (eco_code,))
        else:
            self.cursor.execute("""
                SELECT eco, opening_name, total_games, white_wins, black_wins, draws, white_win_percentage
                FROM opening_stats
                ORDER BY total_games DESC
                LIMIT 20
            """)
        
        return [
            {
                'eco': row[0],
                'opening_name': row[1],
                'total_games': row[2],
                'white_wins': row[3],
                'black_wins': row[4],
                'draws': row[5],
                'white_win_percentage': row[6]
            }
            for row in self.cursor.fetchall()
        ]

    def close(self):
        """Schließt die Verbindung zur Datenbank und zur Schach-Engine"""
        if self.conn:
            self.conn.close()
        
        if self.engine:
            self.engine.quit()




#Main function called when script executed
if __name__ == "__main__":
    import argparse
    
    parser = argparse.ArgumentParser(description="Konvertiert PGN-Dateien in eine MariaDB/MySQL-Datenbank")
    parser.add_argument("pgn_file", help="Pfad zur PGN-Datei")
    parser.add_argument("--engine", help="Pfad zur Schach-Engine (z.B. Stockfish) für Zugevaluierungen")
    
    args = parser.parse_args()
    
    # PGN zu DB Konverter erstellen
    pgn2db = PGN2DB(
        db_name="s0589286_chess",
        host="db.f1.htw-berlin.de",
        user="s0589286_parser",
        password="_chess.is.cool_",
        engine_path=args.engine
    )
    
    try:
        # PGN-Datei verarbeiten
        pgn2db.parse_pgn_file(args.pgn_file)
    finally:
        # Verbindungen schließen
        pgn2db.close()
