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
    void SetWhiteTime(int timeMs) { m_whiteTimeMs = timeMs; };
    void SetBlackTime(int timeMs)  { m_blackTimeMs = timeMs; };
    bool IsWhiteTurn() const { return m_isWhiteTurn; }
    std::chrono::time_point<std::chrono::steady_clock> GetLastSwitch() {return m_lastSwitch;}
    void SetInitialTimeMinutes(int minutes) {
        m_initialTimeMinutes = minutes;
        m_whiteTimeMs = minutes * 60 * 1000; // Convert minutes to
        m_blackTimeMs = minutes * 60 * 1000; // Convert minutes to milliseconds
    }
    
private:
    std::chrono::time_point<std::chrono::steady_clock> m_lastUpdate;
    int m_whiteTimeMs;
    int m_blackTimeMs;
    bool m_isRunning = false;
    bool m_isWhiteTurn = true;
    int m_initialTimeMinutes; // Initial time in milliseconds
    std::chrono::time_point<std::chrono::steady_clock> m_lastSwitch;
    
};