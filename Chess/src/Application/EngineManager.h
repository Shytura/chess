#include <unistd.h>
#include <libgen.h>
#include <string.h>

#include "../Engine/Engine.h"

class EngineManager {
public:
    EngineManager();
    ~EngineManager();
    
    // Engine-Verwaltung
    void AddEngine(const std::string& name, const std::filesystem::path& path);
    void RemoveEngine(size_t index);
    void StartEngine(size_t index, int depth = 0);
    void StopEngine();
    
    // Callback für Engine-Updates
    void SetUpdateCallback(std::function<void(const Engine::BestContinuation&)> callback);
    
    // Spiellogik
    void SetPosition(const std::string& fen, int depth = 0);
    void SetBotColor(Colour color);
    int GetBotDepth() const;
    void SetBotDepth(int depth);
    
    // Getter für UI
    const std::vector<std::pair<std::string, std::filesystem::path>>& GetEngines() const;
    std::shared_ptr<Engine> GetRunningEngine() const;
    const Engine::BestContinuation& GetBestContinuation() const;
    
private:
    std::vector<std::pair<std::string, std::filesystem::path>> m_Engines;
    std::shared_ptr<Engine> m_RunningEngine;
    Engine::BestContinuation m_BestContinuation;
    std::function<void(const Engine::BestContinuation&)> m_UpdateCallback;
    int m_BotDepth;
    Colour m_BotColour;
};