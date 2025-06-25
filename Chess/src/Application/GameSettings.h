#pragma once
struct GameSettings {
    int selectedColor = 0;
    int engineDifficulty = 1; // 1-5, where 1 is easiest and 5 is hardest
    char m_LocalPlayerName[32] = "";     // Used in local human vs human (for one player)
    char m_LocalOpponentName[32] = "";
    char networkPort[6] = "12345";
    char nettworkAddress[16] = "127.0.0.1";
    int minutes = 3;
    // Could add more settings later: time control, difficulty, etc.
};