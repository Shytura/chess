#!/usr/bin/env python3
# -*- coding: utf-8 -*-

import mysql.connector
import sys

class DatabaseManager:
    def __init__(self, config):
        self.config = config
        self.conn = None
        self.cursor = None
        self._connect()
    
    def _connect(self):
        try:
            print(f"Connecting to {self.config.db_name} on address {self.config.host} on port {self.config.port} as user {self.config.user}")
            self.conn = mysql.connector.connect(**self.config.get_connection_params())
            self.cursor = self.conn.cursor()
            
            self.cursor.execute(f"CREATE DATABASE IF NOT EXISTS {self.config.db_name}")
            self.cursor.execute(f"USE {self.config.db_name}")
            
        except mysql.connector.Error as err:
            if "Access denied" in str(err):
                print("Zugriff verweigert. Bitte überprüfen Sie Benutzername und Passwort.")
            elif "Can't connect" in str(err):
                print(f"Verbindung zum Server {self.config.host} konnte nicht hergestellt werden.")
            sys.exit(1)
        except Exception as e:
            print(f"Unerwarteter Fehler: {e}")
            sys.exit(1)
    
    def create_tables(self):
        """Erstellt die notwendigen Tabellen in der Datenbank"""
        drop_tables = [
            "DROP TABLE IF EXISTS moves",
            "DROP TABLE IF EXISTS games", 
            "DROP TABLE IF EXISTS opening_stats",
            "DROP TABLE IF EXISTS positions",
            "DROP TABLE IF EXISTS players"
        ]
        #created_at TIMESTAMP DEFAULT CURRENT_TIMESTAMP,
        #updated_at TIMESTAMP DEFAULT CURRENT_TIMESTAMP ON UPDATE CURRENT_TIMESTAMP
        tables = {
            'opening_stats': '''
                CREATE TABLE opening_stats (
                    eco VARCHAR(10) PRIMARY KEY,
                    opening_name VARCHAR(255),
                    total_games INT DEFAULT 0,
                    white_wins INT DEFAULT 0,
                    black_wins INT DEFAULT 0,
                    draws INT DEFAULT 0
                )''',
            'players': '''
                CREATE TABLE IF NOT EXISTS players (
                    player_id INT AUTO_INCREMENT PRIMARY KEY,
                    name VARCHAR(255) UNIQUE NOT NULL,
                    title VARCHAR(10),
                    first_elo INT,
                    latest_elo INT,
                    total_games INT DEFAULT 0,
                    wins INT DEFAULT 0,
                    draws INT DEFAULT 0,
                    losses INT DEFAULT 0,
                    fide_id VARCHAR(20)
                )''',
            'positions': '''
                CREATE TABLE IF NOT EXISTS positions (
                    position_id INT AUTO_INCREMENT PRIMARY KEY,
                    fen VARCHAR(100) UNIQUE NOT NULL,
                    position_hash VARCHAR(64) UNIQUE,
                    occurrence_count INT DEFAULT 1,
                    INDEX idx_fen (fen),
                    INDEX idx_hash (position_hash)
                )''',
            'games': '''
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
                    FOREIGN KEY (white_player_id) REFERENCES players (player_id),
                    FOREIGN KEY (black_player_id) REFERENCES players (player_id)
                )''',
            'moves': '''
                CREATE TABLE IF NOT EXISTS moves (
                    move_id INT AUTO_INCREMENT PRIMARY KEY,
                    game_id INT,
                    move_number INT,
                    white_move BOOLEAN,
                    move_san VARCHAR(10),
                    move_uci VARCHAR(10),
                    position_id INT,
                    eval_before FLOAT,
                    eval_after FLOAT,
                    eval_diff FLOAT,
                    FOREIGN KEY (game_id) REFERENCES games (game_id),
                    FOREIGN KEY (position_id) REFERENCES positions (position_id)
                )'''
            
        }
        
        # Tabellen löschen
        for drop_query in drop_tables:
            self.cursor.execute(drop_query)
        
        # Tabellen erstellen
        for table_name, create_query in tables.items():
            self.cursor.execute(create_query)
                
        
        self.conn.commit()
    
    def close(self):
        if self.conn:
            self.conn.close()
