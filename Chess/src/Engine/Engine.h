#pragma once

#include <filesystem>
#include <functional>
#include <optional>
#include <string>
#include <thread>
#include <vector>
#include <mutex>
#include <atomic>
#include <condition_variable>
#include "EngineException.h"
#include "Option.h"

#include "Chess/Move.h"

#include "Utility/StringParser.h"

class Engine {
public:
    static std::unique_ptr<Engine> Create(const std::filesystem::path& path);

    Engine(const Engine& other) = delete;
    Engine(Engine&& other) noexcept = delete;

    Engine& operator=(const Engine& other) = delete;
    Engine& operator=(Engine&& other) noexcept = delete;

        enum class State {
        Uninitialized,
        Ready,
        Running,
        Stopping
    };
    //State m_State = State::Uninitialized;
    
    
    virtual ~Engine();

    bool Init();
    void Run(int depth); // Sends the "go" command
    void Stop();

    bool IsRunning() const { return m_State == State::Running; }
    std::string GetBestMove();
    const std::vector<Option*>& GetOptions() const { return m_Options; }
    bool SetButton(const std::string& name);
    bool SetCheck(const std::string& name, bool value);
    bool SetSpin(const std::string& name, int32_t value);
    bool SetString(const std::string& name, const std::string& value);
    bool SetCombo(const std::string& name, const std::string& value);
    bool SetCombo(const std::string& name, size_t valueIndex);
    void SetPosition(const std::string& fen, int depth);
    void PrintInfo() const;

    struct BestContinuation {
        std::vector<LongAlgebraicMove> Continuation;
        LongAlgebraicMove PonderMove;
        int32_t Depth = 0;
        int32_t Score = 0;  // Could be centipawns or mate
        bool Mate = false;  // If the score is mate or centipawns
    };
    std::string GetResultingFen(const std::string& currentFen, const std::string& bestMove);

    const BestContinuation& GetBestContinuation() const { return m_BestContinuation; }

    void SetUpdateCallback(const std::function<void(const BestContinuation&)>& callback) { m_UpdateCallback = callback; }

    std::exception_ptr GetThreadException() const { return m_ThreadException; }

    std::string m_BestMove = "";
private:
    std::string m_Name, m_Author;
    std::vector<Option*> m_Options;
    
    mutable std::mutex m_StateMutex; 
    
    std::atomic<State> m_State = State::Uninitialized;
    
    BestContinuation m_BestContinuation;
    std::function<void(const BestContinuation& continuation)> m_UpdateCallback;

    std::thread m_Thread;
    std::exception_ptr m_ThreadException;

    std::condition_variable m_StopCv;

    std::string m_FenResult = "";
protected:
    Engine() = default;
private:
    virtual void Send(const std::string& message) = 0;
    virtual bool Receive(std::string& message) = 0;  // Returns false if no data received

    void RunLoop();

    void HandleCommand(const std::string& text);
    void HandleOptionCommand(StringParser& sp);
    void HandleIdCommand(StringParser& sp);
    void HandleInfoCommand(StringParser& sp);
    void HandleBestMoveCommand(StringParser& sp);
    std::optional<Option*> FindOption(const std::string& name, Option::OptionType type);
};
