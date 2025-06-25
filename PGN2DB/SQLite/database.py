#!/usr/bin/env python3
# -*- coding: utf-8 -*-

import sqlite3
import sys
import os

class DatabaseManager:
    def __init__(self, config):
        self.config = config
        self.conn = None
        self.cursor = None
        self._connect()
    
    def _connect(self):
        try:
            db_path = self.config.get_connection_params()
            print(f"Connecting to SQLite database: {db_path}")
            
            # Verbindung zur SQLite-Datenbank herstellen
            self.conn = sqlite3.connect(db_path)
            self.cursor = self.conn.cursor()
            
            # SQLite-spezifische Einstellungen
            self.cursor.execute("PRAGMA foreign_keys = ON")  # Foreign Key Constraints aktivieren
            self.cursor.execute("PRAGMA journal_mode = WAL")  # Write-Ahead Logging für bessere Performance
            
        except sqlite3.Error as err:
            print(f"SQLite-Datenbankfehler: {err}")
            sys.exit(1)
        except Exception as e:
            print(f"Unerwarteter Fehler: {e}")
            sys.exit(1)
    
    def create_tables(self):
        """Erstellt die notwendigen Tabellen in der Datenbank"""
        drop_tables = [
            "DROP TABLE IF EXISTS comments",
            "DROP TABLE IF EXISTS nags",
            "DROP TABLE IF EXISTS moves",
            "DROP TABLE IF EXISTS games",
            "DROP TABLE IF EXISTS opening_stats",
            "DROP TABLE IF EXISTS positions",
            "DROP TABLE IF EXISTS players"
        ]
        
        tables = {
            'opening_stats': '''
                CREATE TABLE opening_stats (
                    eco TEXT PRIMARY KEY,
                    opening_name TEXT,
                    total_games INTEGER DEFAULT 0,
                    white_wins INTEGER DEFAULT 0,
                    black_wins INTEGER DEFAULT 0,
                    draws INTEGER DEFAULT 0
                )''',
            'players': '''
                CREATE TABLE IF NOT EXISTS players (
                    player_id INTEGER PRIMARY KEY AUTOINCREMENT,
                    name TEXT UNIQUE NOT NULL,
                    title TEXT,
                    first_elo INTEGER,
                    latest_elo INTEGER,
                    total_games INTEGER DEFAULT 0,
                    wins INTEGER DEFAULT 0,
                    draws INTEGER DEFAULT 0,
                    losses INTEGER DEFAULT 0,
                    fide_id TEXT
                )''',
            'positions': '''
                CREATE TABLE IF NOT EXISTS positions (
                    position_id INTEGER PRIMARY KEY AUTOINCREMENT,
                    fen TEXT UNIQUE NOT NULL,
                    position_hash TEXT UNIQUE,
                    occurrence_count INTEGER DEFAULT 1
                )''',
            'games': '''
                CREATE TABLE IF NOT EXISTS games (
                    game_id INTEGER PRIMARY KEY AUTOINCREMENT,
                    white_player_id INTEGER,
                    black_player_id INTEGER,
                    date TEXT,
                    event TEXT,
                    site TEXT,
                    round TEXT,
                    white_elo INTEGER,
                    black_elo INTEGER,
                    result TEXT,
                    eco TEXT,
                    source TEXT,
                    is_quiz INTEGER,
                    FOREIGN KEY (white_player_id) REFERENCES players (player_id),
                    FOREIGN KEY (black_player_id) REFERENCES players (player_id)
                )''',
            'moves': '''
                CREATE TABLE IF NOT EXISTS moves (
                    move_id INTEGER PRIMARY KEY AUTOINCREMENT,
                    game_id INTEGER,
                    move_number INTEGER,
                    white_move INTEGER,
                    move_san TEXT,
                    move_uci TEXT,
                    position_id INTEGER,
                    eval_before REAL,
                    eval_after REAL,
                    eval_diff REAL,
                    comment TEXT,
                    FOREIGN KEY (game_id) REFERENCES games (game_id),
                    FOREIGN KEY (position_id) REFERENCES positions (position_id)
                )''',
            'comments': '''
                CREATE TABLE IF NOT EXISTS comments (
                    comment_id INTEGER PRIMARY KEY AUTOINCREMENT,
                    move_id INTEGER NOT NULL,
                    source_text TEXT,
                    comment_text TEXT NOT NULL,
                    FOREIGN KEY (move_id) REFERENCES moves (move_id)
                )''',
            'nags': '''
                CREATE TABLE IF NOT EXISTS nags (
                    nag_id INTEGER PRIMARY KEY AUTOINCREMENT,
                    move_id INTEGER NOT NULL,
                    nags TEXT,
                    FOREIGN KEY (move_id) REFERENCES moves (move_id)
        )'''
        }
        
        # Tabellen löschen
        for drop_query in drop_tables:
            self.cursor.execute(drop_query)
        
        # Tabellen erstellen
        for table_name, create_query in tables.items():
            self.cursor.execute(create_query)
        
        # Indizes für bessere Performance erstellen
        indices = [
            "CREATE INDEX IF NOT EXISTS idx_positions_fen ON positions(fen)",
            "CREATE INDEX IF NOT EXISTS idx_positions_hash ON positions(position_hash)", 
            "CREATE INDEX IF NOT EXISTS idx_games_white_player ON games(white_player_id)",
            "CREATE INDEX IF NOT EXISTS idx_games_black_player ON games(black_player_id)",
            "CREATE INDEX IF NOT EXISTS idx_moves_game ON moves(game_id)",
            "CREATE INDEX IF NOT EXISTS idx_moves_position ON moves(position_id)"
        ]
        
        for index_query in indices:
            self.cursor.execute(index_query)
                
        self.conn.commit()
    
    def close(self):
        if self.conn:
            self.conn.close()
