# PGN2DB

Dieses Tool konvertiert Schachpartien im PGN-Format (Portable Game Notation) in eine SQLite-Datenbank mit zwei Tabellen:
1. **games**: Enthält Informationen zu den Schachspielen (Spieler, Datum, Event, etc.)
2. **moves**: Enthält alle Züge der Spiele mit Stellungsbewertungen und Bewertungsunterschieden nach jedem Zug

## Voraussetzungen

- Python 3.6 oder höher
- `python-chess` Bibliothek
- Optional: Eine UCI-kompatible Schach-Engine (wie Stockfish) für Stellungsbewertungen

## Installation

1. Klonen Sie dieses Repository oder laden Sie die Dateien herunter
2. Installieren Sie die erforderlichen Abhängigkeiten:

```bash
pip install python-chess
```

3. Optional: Installieren Sie eine Schach-Engine wie Stockfish:

Für Ubuntu/Debian:
```bash
sudo apt-get install stockfish
```

Für andere Betriebssysteme können Sie Stockfish von der [offiziellen Website](https://stockfishchess.org/download/) herunterladen.

## Verwendung

```bash
python pgn2db.py pfad/zur/pgn-datei.pgn [--db ausgabe.db] [--engine pfad/zu/stockfish]
```

### Parameter:

- `pgn_file`: Pfad zur PGN-Datei, die konvertiert werden soll
- `--db`: Optionaler Parameter für den Pfad der Ausgabe-Datenbankdatei (Standard: chess.db)
- `--engine`: Optionaler Parameter für den Pfad zur Schach-Engine (z.B. Stockfish)

### Beispiel:

```bash
python pgn2db.py spiele.pgn --db schachdatenbank.db --engine /usr/bin/stockfish
```

## Datenbankstruktur

### Tabelle: games

| Spalte     | Typ      | Beschreibung                              |
|------------|----------|-------------------------------------------|
| game_id    | INTEGER  | Primärschlüssel                           |
| white      | TEXT     | Name des Spielers mit den weißen Figuren  |
| black      | TEXT     | Name des Spielers mit den schwarzen Figuren |
| date       | TEXT     | Datum des Spiels (YYYY.MM.DD)             |
| event      | TEXT     | Name des Turniers oder Events             |
| site       | TEXT     | Ort des Spiels                            |
| round      | TEXT     | Runde im Turnier                          |
| white_elo  | INTEGER  | Elo-Wertung des Spielers mit Weiß         |
| black_elo  | INTEGER  | Elo-Wertung des Spielers mit Schwarz      |
| result     | TEXT     | Ergebnis (1-0, 0-1, 1/2-1/2, *)           |
| eco        | TEXT     | ECO-Code der Eröffnung                    |

### Tabelle: moves

| Spalte        | Typ     | Beschreibung                                 |
|---------------|---------|----------------------------------------------|
| move_id       | INTEGER | Primärschlüssel                              |
| game_id       | INTEGER | Fremdschlüssel zur games-Tabelle             |
| move_number   | INTEGER | Zugnummer im Spiel                           |
| white_move    | BOOLEAN | True für Weiß, False für Schwarz             |
| move_san      | TEXT    | Zug in Standard Algebraic Notation (SAN)     |
| move_uci      | TEXT    | Zug in Universal Chess Interface (UCI) Format |
| position_fen  | TEXT    | FEN-Notation der Stellung nach dem Zug       |
| eval_before   | REAL    | Stellungsbewertung vor dem Zug (in Bauerneinheiten) |
| eval_after    | REAL    | Stellungsbewertung nach dem Zug (in Bauerneinheiten) |
| eval_diff     | REAL    | Differenz der Bewertungen (aus Sicht des Spielers am Zug) |

## Hinweise

- Positive Evaluierungswerte bedeuten Vorteil für Weiß
- Die Evaluierungsdifferenz zeigt an, ob der gespielte Zug die Stellung verbessert (positiv) oder verschlechtert (negativ) hat
- Ohne Schach-Engine werden alle Evaluierungen auf 0.0 gesetzt