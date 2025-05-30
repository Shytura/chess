# Erweiterte Schach-Datenbank mit Players und Stellungen

## Überblick

Die Schach-Datenbank wurde um zwei wichtige Tabellen erweitert:

### 1. **Players Tabelle** 
Zentrale Spielerverwaltung mit folgenden Vorteilen:
- Eliminiert Redundanz in der games-Tabelle
- Ermöglicht erweiterte Spielerprofile (Titel, Land, FIDE-ID)
- Tracking der höchsten und aktuellen ELO-Bewertungen
- Automatische Zeitstempel für Erstellung/Aktualisierung

### 2. **Stellungen (Positionen) Tabelle**
Intelligente Speicherung einzigartiger Schachpositionen:
- Jede FEN-Position wird nur einmal gespeichert
- Automatisches Zählen der Vorkommen
- Spielphasen-Klassifizierung (Eröffnung, Mittelspiel, Endspiel)
- Materialgleichgewicht-Berechnung
- Performance-optimiert durch Hashing

## Datenbankschema

### Neue Tabellen

#### `players`
```sql
player_id (INT, PRIMARY KEY)
name (VARCHAR, UNIQUE)
title (VARCHAR) - GM, IM, FM, etc.
country (VARCHAR)
highest_elo (INT)
current_elo (INT)
birth_year (INT)
fide_id (VARCHAR)
created_at (TIMESTAMP)
updated_at (TIMESTAMP)
```

#### `stellungen`
```sql
stellung_id (INT, PRIMARY KEY)
fen (VARCHAR, UNIQUE) - Forsyth-Edwards Notation
position_hash (VARCHAR, UNIQUE) - MD5 Hash für Performance
material_balance (INT) - Materialvorteil (+/- Bauerneinheiten)
piece_count (INT) - Anzahl Figuren auf dem Brett
phase (VARCHAR) - opening/middlegame/endgame
first_seen (TIMESTAMP)
occurrence_count (INT) - Wie oft diese Position auftritt
avg_evaluation (FLOAT) - Durchschnittliche Engine-Bewertung
```

### Modifizierte Tabellen

#### `games` (erweitert)
- `white_player_id` und `black_player_id` (Foreign Keys zu players)
- Behält `white_elo` und `black_elo` für historische Genauigkeit
- Zusätzliches `opening` Feld

#### `moves` (erweitert)
- `stellung_id` (Foreign Key zu stellungen) ersetzt `position_fen`
- Reduziert Speicherplatzbedarf erheblich

## Neue Features und Methoden

### Automatische Spielerverwaltung
```python
# Spieler wird automatisch erstellt oder gefunden
player_id = pgn2db.get_or_create_player("Carlsen, Magnus", 2830)
```

### Intelligente Stellungsspeicherung
```python
# Position wird nur einmal gespeichert, Vorkommen gezählt
stellung_id = pgn2db.get_or_create_stellung("rnbqkbnr/pppppppp/8/8/8/8/PPPPPPPP/RNBQKBNR w KQkq - 0 1")
```

### Analysemethoden
```python
# Spielerstatistiken
stats = pgn2db.get_player_stats("Kasparov, Garry")

# Häufigste Positionen
positions = pgn2db.get_most_common_positions(10)

# Eröffnungsanalyse
openings = pgn2db.get_opening_analysis("B20")  # Sizilianische Verteidigung
```

## Performance-Verbesserungen

### Speicherplatz-Optimierung
- **Vorher**: Jeder Zug speichert komplette FEN-String (~80 Zeichen)
- **Nachher**: Jeder Zug referenziert nur eine stellung_id (4 Bytes)
- **Einsparung**: ~95% weniger Speicher für Positionsdaten

### Query-Performance
- Indizierte FEN-Strings und Position-Hashes
- Foreign Key Constraints für Datenintegrität
- Optimierte Joins zwischen verwandten Tabellen

## Verwendung

### Basis-Setup (unverändert)
```bash
python pgn2mariadb.py my_games.pgn --engine /path/to/stockfish
```

### Erweiterte Analysen
```bash
# Ausführliches Analyseskript
python chess_analytics.py

# Oder eigene SQL-Abfragen
mysql -u user -p database < useful_queries.sql
```

## Nützliche SQL-Abfragen

Siehe `useful_queries.sql` für eine umfangreiche Sammlung von:
- Spieler-Rankings und -Statistiken
- Stellungsanalysen nach Spielphasen
- Eröffnungsstatistiken
- Zug-Evaluierungen und Blunder-Erkennung
- Performance-Analysen verschiedener Spielstärken

## Beispiel-Analysen

### 1. Top Spieler nach ELO
```sql
SELECT name, highest_elo, title, country 
FROM players 
WHERE highest_elo IS NOT NULL 
ORDER BY highest_elo DESC 
LIMIT 10;
```

### 2. Häufigste Endspielstellungen
```sql
SELECT fen, occurrence_count, piece_count 
FROM stellungen 
WHERE phase = 'endgame' 
ORDER BY occurrence_count DESC 
LIMIT 5;
```

### 3. Materiell unausgewogene Positionen
```sql
SELECT fen, material_balance, occurrence_count 
FROM stellungen 
WHERE ABS(material_balance) >= 5 
ORDER BY ABS(material_balance) DESC;
```

## Migration bestehender Daten

Das Skript erstellt die Tabellen automatisch neu und migriert vorhandene Daten:
1. Spielernamen werden aus games extrahiert und in players eingefügt
2. FEN-Positionen werden dedupliziert und in stellungen gespeichert
3. Foreign Key Referenzen werden automatisch erstellt

## Wartung und Optimierung

### Regelmäßige Wartung
- Index-Reorganisation für bessere Performance
- Aktualisierung von Spieler-ELO-Werten
- Bereinigung verwaister Datensätze

### Monitoring
- Überwachung der Stellungs-Deduplizierungsrate
- Analyse der häufigsten Zugriffsmuster
- Performance-Metriken für große Datenmengen
