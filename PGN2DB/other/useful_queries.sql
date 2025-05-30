-- Nützliche SQL-Abfragen für die erweiterte Schachdatenbank
-- Tabellen: players, stellungen, games (erweitert), moves (erweitert), opening_stats

-- ===== SPIELER-ANALYSEN =====

-- 1. Top 10 Spieler nach höchster ELO
SELECT name, highest_elo, title, country, 
       COUNT(CASE WHEN white_player_id = p.player_id THEN 1 END) as white_games,
       COUNT(CASE WHEN black_player_id = p.player_id THEN 1 END) as black_games
FROM players p
LEFT JOIN games g ON (p.player_id = g.white_player_id OR p.player_id = g.black_player_id)
WHERE highest_elo IS NOT NULL
GROUP BY p.player_id
ORDER BY highest_elo DESC
LIMIT 10;

-- 2. Spieler mit den meisten Spielen
SELECT p.name, p.highest_elo, COUNT(g.game_id) as total_games,
       SUM(CASE WHEN (g.white_player_id = p.player_id AND g.result = '1-0') OR 
                     (g.black_player_id = p.player_id AND g.result = '0-1') THEN 1 ELSE 0 END) as wins,
       SUM(CASE WHEN g.result = '1/2-1/2' THEN 1 ELSE 0 END) as draws
FROM players p
JOIN games g ON (p.player_id = g.white_player_id OR p.player_id = g.black_player_id)
GROUP BY p.player_id
HAVING total_games >= 5
ORDER BY total_games DESC
LIMIT 10;

-- 3. Winrate-Analyse nach Farbe
SELECT p.name,
       COUNT(CASE WHEN g.white_player_id = p.player_id THEN 1 END) as white_games,
       SUM(CASE WHEN g.white_player_id = p.player_id AND g.result = '1-0' THEN 1 ELSE 0 END) as white_wins,
       COUNT(CASE WHEN g.black_player_id = p.player_id THEN 1 END) as black_games,
       SUM(CASE WHEN g.black_player_id = p.player_id AND g.result = '0-1' THEN 1 ELSE 0 END) as black_wins,
       CASE WHEN COUNT(CASE WHEN g.white_player_id = p.player_id THEN 1 END) > 0 
            THEN SUM(CASE WHEN g.white_player_id = p.player_id AND g.result = '1-0' THEN 1 ELSE 0 END) * 100.0 / 
                 COUNT(CASE WHEN g.white_player_id = p.player_id THEN 1 END)
            ELSE 0 END as white_winrate,
       CASE WHEN COUNT(CASE WHEN g.black_player_id = p.player_id THEN 1 END) > 0 
            THEN SUM(CASE WHEN g.black_player_id = p.player_id AND g.result = '0-1' THEN 1 ELSE 0 END) * 100.0 / 
                 COUNT(CASE WHEN g.black_player_id = p.player_id THEN 1 END)
            ELSE 0 END as black_winrate
FROM players p
JOIN games g ON (p.player_id = g.white_player_id OR p.player_id = g.black_player_id)
GROUP BY p.player_id
HAVING (white_games + black_games) >= 5
ORDER BY (white_winrate + black_winrate) DESC
LIMIT 15;

-- ===== STELLUNGS-ANALYSEN =====

-- 4. Häufigste Stellungen pro Spielphase
SELECT phase, COUNT(*) as unique_positions, 
       SUM(occurrence_count) as total_occurrences,
       AVG(occurrence_count) as avg_occurrences,
       AVG(material_balance) as avg_material_balance
FROM stellungen
GROUP BY phase
ORDER BY total_occurrences DESC;

-- 5. Stellungen mit extremem Materialvorteil
SELECT fen, material_balance, occurrence_count, phase, piece_count
FROM stellungen
WHERE ABS(material_balance) >= 5
ORDER BY ABS(material_balance) DESC, occurrence_count DESC
LIMIT 20;

-- 6. Endspielstellungen (wenige Figuren)
SELECT fen, piece_count, material_balance, occurrence_count
FROM stellungen
WHERE piece_count <= 8 AND phase = 'endgame'
ORDER BY occurrence_count DESC
LIMIT 15;

-- ===== ERÖFFNUNGS-ANALYSEN =====

-- 7. Eröffnungen mit bester Winrate für Weiß
SELECT eco, opening_name, total_games, white_win_percentage
FROM opening_stats
WHERE total_games >= 5
ORDER BY white_win_percentage DESC
LIMIT 10;

-- 8. Ausgewogenste Eröffnungen (nahe 50% Winrate)
SELECT eco, opening_name, total_games, white_win_percentage,
       ABS(white_win_percentage - 50.0) as balance_score
FROM opening_stats
WHERE total_games >= 10
ORDER BY balance_score ASC
LIMIT 10;

-- ===== ZUG-ANALYSEN =====

-- 9. Durchschnittliche Evaluation pro Spielphase
SELECT s.phase, 
       COUNT(m.move_id) as total_moves,
       AVG(m.eval_after) as avg_evaluation,
       AVG(ABS(m.eval_diff)) as avg_eval_change,
       MAX(ABS(m.eval_diff)) as max_eval_swing
FROM moves m
JOIN stellungen s ON m.stellung_id = s.stellung_id
WHERE m.eval_after IS NOT NULL
GROUP BY s.phase
ORDER BY avg_evaluation DESC;

-- 10. Größte Evaluations-Schwankungen (Blunder)
SELECT g.white_player_id, g.black_player_id, w.name as white_name, b.name as black_name,
       m.move_number, m.white_move, m.move_san, m.eval_diff,
       g.date, g.event
FROM moves m
JOIN games g ON m.game_id = g.game_id
JOIN players w ON g.white_player_id = w.player_id
JOIN players b ON g.black_player_id = b.player_id
WHERE ABS(m.eval_diff) >= 2.0  -- Verlust von mindestens 2 Bauerneinheiten
ORDER BY ABS(m.eval_diff) DESC
LIMIT 20;

-- ===== KOMPLEXE ANALYSEN =====

-- 11. Spieler-Performance in verschiedenen Spielphasen
SELECT p.name,
       AVG(CASE WHEN s.phase = 'opening' THEN m.eval_diff END) as opening_performance,
       AVG(CASE WHEN s.phase = 'middlegame' THEN m.eval_diff END) as middlegame_performance,
       AVG(CASE WHEN s.phase = 'endgame' THEN m.eval_diff END) as endgame_performance,
       COUNT(DISTINCT m.game_id) as games_analyzed
FROM players p
JOIN games g ON (p.player_id = g.white_player_id OR p.player_id = g.black_player_id)
JOIN moves m ON g.game_id = m.game_id
JOIN stellungen s ON m.stellung_id = s.stellung_id
WHERE m.eval_diff IS NOT NULL 
  AND ((g.white_player_id = p.player_id AND m.white_move = 1) OR 
       (g.black_player_id = p.player_id AND m.white_move = 0))
GROUP BY p.player_id
HAVING games_analyzed >= 3
ORDER BY (opening_performance + middlegame_performance + endgame_performance) DESC
LIMIT 10;

-- 12. Häufigste Zugmuster
SELECT m.move_san, COUNT(*) as frequency,
       AVG(m.eval_diff) as avg_eval_impact,
       s.phase
FROM moves m
JOIN stellungen s ON m.stellung_id = s.stellung_id
GROUP BY m.move_san, s.phase
HAVING frequency >= 5
ORDER BY frequency DESC, s.phase
LIMIT 30;

-- 13. Turnier-Statistiken
SELECT event, COUNT(DISTINCT game_id) as games,
       COUNT(DISTINCT white_player_id) + COUNT(DISTINCT black_player_id) as unique_players,
       AVG(white_elo + black_elo) / 2 as avg_tournament_elo,
       MIN(date) as start_date, MAX(date) as end_date
FROM games
WHERE event != 'Unknown'
GROUP BY event
HAVING games >= 5
ORDER BY avg_tournament_elo DESC
LIMIT 15;

-- ===== DATENQUALITÄT UND STATISTIKEN =====

-- 14. Datenbankübersicht
SELECT 
  (SELECT COUNT(*) FROM players) as total_players,
  (SELECT COUNT(*) FROM games) as total_games,
  (SELECT COUNT(*) FROM stellungen) as unique_positions,
  (SELECT COUNT(*) FROM moves) as total_moves,
  (SELECT COUNT(*) FROM opening_stats) as tracked_openings,
  (SELECT AVG(highest_elo) FROM players WHERE highest_elo IS NOT NULL) as avg_player_elo;

-- 15. Stellungen-Effizienz (Speicherplatz-Analyse)
SELECT 
  COUNT(*) as unique_positions,
  SUM(occurrence_count) as total_position_instances,
  SUM(occurrence_count) / COUNT(*) as avg_reuse_factor,
  MAX(occurrence_count) as most_common_position_count
FROM stellungen;
