#include "ClockManager.h"

ClockManager::ClockManager(int initialTimeMinutes) 
    : m_whiteTimeMs(initialTimeMinutes * 60 * 1000),
      m_blackTimeMs(initialTimeMinutes * 60 * 1000),
      m_lastUpdate(std::chrono::steady_clock::now()),
      m_lastSwitch(m_lastUpdate){
    
}

void ClockManager::Start() {
    if (!m_isRunning) {
        m_lastUpdate = std::chrono::steady_clock::now();
        m_isRunning = true;
    }
}

void ClockManager::Stop() {
    m_isRunning = false;
}

void ClockManager::Reset() {
    m_whiteTimeMs = 10 * 60 * 1000; // 10 Minuten
    m_blackTimeMs = 10 * 60 * 1000; // 10 Minuten
    m_isWhiteTurn = true;
    m_isRunning = false;
}

void ClockManager::SwitchPlayer() {
    if (m_isRunning) {
        // Zeit des aktuellen Spielers aktualisieren
        Update();
        
        // Spieler wechseln
        m_isWhiteTurn = !m_isWhiteTurn;
        
        // Zeitmessung zurücksetzen für den neuen Spieler
        m_lastUpdate = std::chrono::steady_clock::now();
        m_lastSwitch = m_lastUpdate;
    }
}

void ClockManager::Update() {
    if (!m_isRunning) return;
    
    auto now = std::chrono::steady_clock::now();
    auto elapsedMs = std::chrono::duration_cast<std::chrono::milliseconds>(now - m_lastUpdate).count();
    m_lastUpdate = now;
    
    // Zeit vom aktiven Spieler abziehen
    if (m_isWhiteTurn) {
        m_whiteTimeMs -= elapsedMs;
        if (m_whiteTimeMs < 0) m_whiteTimeMs = 0;
    } else {
        m_blackTimeMs -= elapsedMs;
        if (m_blackTimeMs < 0) m_blackTimeMs = 0;
    }
}

int ClockManager::GetWhiteTimeRemaining() const {
    return m_whiteTimeMs;
}

int ClockManager::GetBlackTimeRemaining() const {
    return m_blackTimeMs;
}