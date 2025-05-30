#!/usr/bin/env python3
# -*- coding: utf-8 -*-

import getpass
import sys

class DatabaseConfig:
    def __init__(self, db_name="test", host="localhost", port=3306, user="root", password=""):
        self.db_name = db_name
        self.host = host
        self.port = port
        self.user = user
        self.password = password
        
        # Passwort abfragen für Remote-Server
        if ("localhost" not in self.host and "127.0.0.1" not in self.host) and (not self.password or self.password == ""):
            try:
                self.password = getpass.getpass(f"Passwort für Benutzer {self.user} auf {self.host}: ")
            except Exception as e:
                print(f"Fehler beim Einlesen des Passworts: {e}")
                sys.exit(1)
    
    def get_connection_params(self):
        return {
            'host': self.host,
            'user': self.user,
            'password': self.password,
            'port': self.port,
            'database': self.db_name
        }
