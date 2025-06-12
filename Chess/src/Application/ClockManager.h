#pragma once
#include <chrono>

class ClockManager {
public:
    ClockManager(int initialTimeMinutes = 10);
    
    void Start();
    void Stop();
    void Reset();
    void SwitchPlayer();
    void SwitchPlayerWithoutTime(); // For engine timing without clock
    
    void Update();
    
    int GetWhiteTimeRemaining() const;
    int GetBlackTimeRemaining() const;
    bool IsWhiteTurn() const { return m_isWhiteTurn; }
    std::chrono::time_point<std::chrono::steady_clock> GetLastSwitch() {return m_lastSwitch;}
    
    
private:
    std::chrono::time_point<std::chrono::steady_clock> m_lastUpdate;
    int m_whiteTimeMs;
    int m_blackTimeMs;
    bool m_isRunning = false;
    bool m_isWhiteTurn = true;
    std::chrono::time_point<std::chrono::steady_clock> m_lastSwitch;
    
};