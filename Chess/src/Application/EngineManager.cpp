#include "EngineManager.h"

void EngineManager::AddEngine(const std::string& name, const std::filesystem::path& path){
    m_Engines.emplace_back(std::pair{ name, path });
    s_SelectedEngine = application.m_Engines.end();
}

const std::vector<std::pair<std::string, std::filesystem::path>>& EngineManager::GetEngines() const {
    return m_Engines;
}


