#include "Engine.h"

#include "Option.h"
#include "Utility/StringParser.h"

#include <algorithm>
#include <iostream>
#include <sstream>
#include <mutex>


Engine::~Engine() {
    Stop();
    
    if(m_Thread.joinable()){
        m_Thread.join();
    }

    for (auto option : m_Options)
        delete option;
}

bool Engine::Init() { //initialisiert Verbindung mit Engine
    // *** Start the reader thread here ***
    // Ensure it's only started once if Init could theoretically be called multiple times
    // (though typically it shouldn't be). Add a check if necessary.
    
    
    
    if (!m_Thread.joinable()) { // Start only if not already running
        m_Thread = std::thread(&Engine::RunLoop, this);
        
        
    } else {
        // Handle case where Init is called again? Log warning? Ignore?
        // Depending on design, this might indicate an error.
        throw EngineCreationFailure("INIT FAILED.");
    }
    
    
    Send("uci\n");

    //loop till "uciok" is received
    std::string data;
    while (m_State.load() != State::Ready) {
        std::this_thread::sleep_for(std::chrono::milliseconds(1));
    }
    return true;
}

void Engine::Run(int depth) { //gibt der Engine ein command, damit es nach der besten Zuglinie sucht
    if (m_State.load() != State::Ready) {
        throw EngineNotReady();
    }
    std::stringstream ss;
    if (depth <= 0) {
        ss << "go\n";  
    }else {
        ss << "go depth " << depth << "\n";
    }
    m_State.store(State::Running);
    Send(ss.str()); 
    
    
}



void Engine::Stop() { //stoppt die Engine bei dem was sie tut, bspw beim suchen der besten Zuglinie
    
    // Use a temporary variable to check state to avoid holding lock during Send/wait
    State currentState = m_State.load();
    if (currentState != State::Running) {
        return;
    }
    
    std::unique_lock lock(m_StateMutex); // Lock needed for CV wait
    // Double-check state after acquiring lock, in case it changed.
    if (m_State.load() != State::Running) {
        return;
    }

    m_State.store(State::Stopping); // Indicate intent to stop
    lock.unlock(); // Unlock *before* sending command to avoid deadlock risk if Send() blocks

    Send("stop\n");

    lock.lock();

    // Wait until HandleBestMoveCommand signals completion by setting state to Ready
    m_StopCv.wait(lock, [this]{ return m_State.load() == State::Ready; });
    // Now we know the engine has sent 'bestmove' and state is Ready
    
    
}

bool Engine::SetButton(const std::string& name) {
    if (FindOption(name, Option::OptionType::Button)) {
        std::stringstream ss;
        ss << "setoption name " << name << "\r\n";

        Send(ss.str());

        return true;
    }
    return false;
}

bool Engine::SetCheck(const std::string& name, bool value) {
    if (auto option = FindOption(name, Option::OptionType::Check)) {
        Check* check = (Check*)option.value();

        check->Value = value;

        std::stringstream ss;
        ss << "setoption name " << name << " value " << std::boolalpha << check->Value << "\r\n";

        Send(ss.str());

        return true;
    }

    return false;
}

bool Engine::SetSpin(const std::string& name, int32_t value) {
    if (auto option = FindOption(name, Option::OptionType::Spin)) {
        Spin* spin = (Spin*)option.value();

        if (value < spin->Min || value > spin->Max)
            return false;

        spin->Value = value;

        std::stringstream ss;
        ss << "setoption name " << name << " value " << spin->Value << "\r\n";

        Send(ss.str());

        return true;
    }

    return false;
}

bool Engine::SetString(const std::string& name, const std::string& value) {
    if (auto option = FindOption(name, Option::OptionType::String)) {
        String* string = (String*)option.value();

        string->Value = value;

        std::stringstream ss;
        ss << "setoption name " << name << " value " << string->Value << "\r\n";

        Send(ss.str());

        return true;
    }

    return false;
}

bool Engine::SetCombo(const std::string& name, const std::string& value) {
    if (auto option = FindOption(name, Option::OptionType::Combo)) {
        Combo* combo = (Combo*)option.value();

        // Don't know if this should be case insensitive as well
        auto valueIndex = std::find(combo->Values.begin(), combo->Values.end(), value);

        if (valueIndex == combo->Values.end())
            return false;

        combo->Value = std::distance(combo->Values.begin(), valueIndex);

        std::stringstream ss;
        ss << "setoption name " << name << " value " << combo->Values[combo->Value] << "\r\n";

        Send(ss.str());

        return true;
    }
    return false;
}

bool Engine::SetCombo(const std::string& name, size_t valueIndex) {
    if (auto option = FindOption(name, Option::OptionType::Combo)) {
        Combo* combo = (Combo*)option.value();

        if (valueIndex > combo->Values.size())
            return false;

        std::stringstream ss;
        ss << "setoption name " << name << " value " << combo->Values[combo->Value] << "\r\n";
        
        Send(ss.str());

        return true;
    }
    return false;
}

std::string Engine::GetResultingFen(const std::string& currentFen, const std::string& bestMove) {
    std::stringstream ss;
    ss << "position fen " << currentFen << " moves " << bestMove << "\n";
    Send(ss.str());
    
    Send("d\n"); //anforderung der neuen Position als FEN
    while(m_FenResult == ""){
        std::this_thread::sleep_for(std::chrono::milliseconds(1));
    }
    /*std::string response;
    while (true) {
        if (Receive(response)) {
            if (response.find("Fen:") != std::string::npos) {
                // extrahiere antwort
                size_t fenStart = response.find("Fen:") + 5;
                return response.substr(fenStart);
            }
        }
    }*/
    std::string fenResult = m_FenResult;
    m_FenResult = "";
    return fenResult;
}


void Engine::RunLoop() { 
    
    try {
        std::string data;
        while (true) {
            
            if (Receive(data)) {
                //std::cout << data.c_str();
                HandleCommand(data);

            }  else {
                m_State.store(State::Uninitialized);
                {
                   std::lock_guard lock(m_StateMutex);
                   m_StopCv.notify_all();
                }
                break;
            }
        }
    } catch (std::exception&) {
        m_ThreadException = std::current_exception();
        m_State.store(State::Uninitialized);
        {
            std::lock_guard lock(m_StateMutex);
            m_StopCv.notify_all();
        }
    }
}

void Engine::HandleCommand(const std::string& text) {
    StringParser sp(text);

    std::string_view command;
    
    while (sp.Next(command, StringParser::Delimiter::Newline)) {
        // Parse command
        if (command.empty()) continue;
        StringParser commandParser{ std::string(command) };
        std::string_view commandType;
        commandParser.Next(commandType);
        
        
        if (commandType == "uciok") {
            m_State.store(State::Ready);
        } else if (commandType == "readyok") {
            // Ignore readyok if we're not explicitly waiting for it
        } else if (commandType == "id") {
            HandleIdCommand(commandParser);
        } else if (commandType == "option") {
            HandleOptionCommand(commandParser);
        } else if (commandType == "info") {
            HandleInfoCommand(commandParser);
        }
        else if (commandType == "bestmove") { 
            HandleBestMoveCommand(commandParser);
            
            std::unique_lock lock(m_StateMutex);
            bool wasStopping = (m_State.load() == State::Stopping);

            m_State.store(State::Ready);
            
            if(wasStopping){
                lock.unlock();
                m_StopCv.notify_one();
            } else {
                lock.unlock();
            }
        }
        else if (commandType == "Fen:"){
            size_t fenStart = command.find("Fen:") + 5;
            m_FenResult = command.substr(fenStart);
        }

        // Ignore undefined commands
#if _DEBUG
    	else {
            std::cout << "Engine sent unknown command: " << command << "\n";
        }
#endif
    }
}

void Engine::HandleOptionCommand(StringParser& sp) {
    std::string name;
    sp.Next(name);
    sp.Next(name, "type");

    std::string type;
    sp.Next(type, "default");

    if (type == "check") {
        bool value;
        sp.Next(value);
        m_Options.push_back(new Check(name, value));
    } else if (type == "spin") {
        int32_t value, min, max;
        sp.Next(value, "min");
        sp.Next(min, "max");
        sp.Next(max);
        m_Options.push_back(new Spin(name, value, min, max));
    } else if (type == "combo") {
        std::string defaultValue;
        sp.Next(defaultValue, "var");

        size_t defaultValueIndex = 0;
        std::vector<std::string> values;
        std::string value;
        while (sp.Next(value, "var")) {
            values.push_back(std::move(value));

            if (value == defaultValue)
                defaultValueIndex = values.size() - 1;
        }

        m_Options.push_back(new Combo(name, defaultValueIndex, std::move(values)));
    } else if (type == "button") {
        m_Options.push_back(new Button(name));
    } else if (type == "string") {
        std::string value;
        sp.Next(value, StringParser::Delimiter::End);
        m_Options.push_back(new String(name, value));
    }
}

void Engine::HandleIdCommand(StringParser& sp) {
    std::string_view id;
    sp.Next(id);

    if (id == "name")
        sp.Next(m_Name, StringParser::Delimiter::End);
    else if (id == "author")
        sp.Next(m_Author, StringParser::Delimiter::End);
}

std::string Engine::GetBestMove(){
        if (!m_BestContinuation.Continuation.empty()) {
        // extrahiert den ersten Zug aus der continuation
        return m_BestContinuation.Continuation[0].ToString(); //erstes element bzw bester zug
    }
    return "";
}

void Engine::HandleBestMoveCommand(StringParser& sp)
{
    std::string bestMove;
    sp.Next(bestMove);

    m_BestMove = bestMove; // Speichert den besten Zug

    std::cout << "Best Move: " << m_BestMove << "\n";
    //m_State = State::Ready;
}

void Engine::HandleInfoCommand(StringParser& sp) {
    std::string_view infoType;
    sp.Next(infoType);

    do {
        if (infoType == "string") {
            std::string_view string;
            sp.Next(string, StringParser::Delimiter::End);

            // TODO: Make callback for this

            return;
        } else if (infoType == "depth") {
            sp.Next(m_BestContinuation.Depth);
        } else if (infoType == "pv") {
            m_BestContinuation.Continuation.clear();
            
            std::string_view move;
            while (sp.Next(move))
                m_BestContinuation.Continuation.emplace_back(LongAlgebraicMove(move));

            m_UpdateCallback(m_BestContinuation);

            return;
        } else if (infoType == "cp") {
            sp.Next(m_BestContinuation.Score);
            m_BestContinuation.Mate = false;
        } else if (infoType == "mate") {
            sp.Next(m_BestContinuation.Score);
            m_BestContinuation.Mate = true;
        } else if (infoType == "refutation") {
            std::string_view move;
            sp.Next(move);

            std::string_view refutation;
            sp.Next(refutation, StringParser::Delimiter::End);

            return;
        }
    } while (sp.Next(infoType));
}

void Engine::PrintInfo() const {
    std::cout << "Name: " << m_Name << "\n";
    std::cout << "Author: " << m_Author << "\n";

    std::cout << "\n---------------- OPTIONS ----------------\n";
    std::cout << "Number of options: " << m_Options.size() << "\n";

    for (Option* option : m_Options) {
        std::cout << "Option name: " << option->Name << " type: " << Option::TypeToString(option->Type);

        switch (option->Type) {
            case Option::OptionType::Check: {
                Check* c = (Check*)option;
                std::cout << " Value: " << std::boolalpha << c->Value;
                break;
            }
            case Option::OptionType::Spin: {
                Spin* s = (Spin*)option;
                std::cout << " Value: " << s->Value << " Min: " << s->Min << " Max: " << s->Max;
                break;
            }
            case Option::OptionType::Combo: {
                Combo* c = (Combo*)option;
                std::cout << " Values: ";
                for (std::string& v : c->Values)
                    std::cout << v << " ";

                std::cout << " Default: " << c->Values[c->Value];
                break;
            }
            case Option::OptionType::Button: {
                break;
            }
            case Option::OptionType::String: {
                String* s = (String*)option;
                std::cout << " Value: " << s->Value;
                break;
            }
        }

        std::cout << "\n";
    }
}

void Engine::SetPosition(const std::string& fen, int depth) { 
    
    if (m_State.load() == State::Running) {
        // TODO: Can this be improved (better thread synchronization)? 
        Stop();
    }

    Send("position fen " + fen + "\n");
    try {
        Run(depth);
    } catch (const EngineNotReady& e) {
        std::cerr << "Engine not ready for position: " << e.what() << "\n";
        // Optional: Warten bis Engine bereit ist
        while (m_State.load() != State::Ready) {
            std::this_thread::sleep_for(std::chrono::milliseconds(10));
        }
        // Nochmal versuchen
        try {
            Run(depth);
        } catch (const EngineNotReady&) {
            std::cerr << "Engine still not ready after waiting\n";
        }
    }
}

std::optional<Option*> Engine::FindOption(const std::string& name, Option::OptionType type) {
    auto position = std::find_if(m_Options.begin(), m_Options.end(),
        [&](Option* o) {
            if (o->Name.size() != name.size())
                return false;

            for (size_t i = 0; i < name.size(); i++)
                if (std::tolower(o->Name[i]) != std::tolower(name[i]))
                    return false;

            if (o->Type != type)
                return false;

            return true;
        }
    );
    return position == m_Options.end() ? std::nullopt : std::optional<Option*>{ *position };
}
