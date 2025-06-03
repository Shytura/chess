#!/usr/bin/env python3
# -*- coding: utf-8 -*-

import os

class DatabaseConfig:
    def __init__(self, db_name="chess.db"):
        """
        Konfiguration für SQLite-Datenbank
        
        Args:
            db_name (str): Pfad zur SQLite-Datenbankdatei
        """
        # Stelle sicher, dass der Dateiname eine .db-Endung hat
        if not db_name.endswith('.db'):
            db_name += '.db'
        
        self.db_path = db_name
        
        # Erstelle Verzeichnis falls notwendig
        db_dir = os.path.dirname(self.db_path)
        if db_dir and not os.path.exists(db_dir):
            os.makedirs(db_dir)
    
    def get_connection_params(self):
        """
        Gibt die Verbindungsparameter für SQLite zurück
        
        Returns:
            str: Pfad zur SQLite-Datenbankdatei
        """
        return self.db_path
