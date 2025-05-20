#include "NetworkManager.h"
#include <iostream> // Für Debug
#include <chrono>

NetworkManager::NetworkManager()
    : m_socket(INVALID_SOCKET_VALUE),
      m_listenSocket(INVALID_SOCKET_VALUE),
      m_port(0),
      m_shouldExit(false),
      m_isConnected(false),
      m_isMyTurn(false),
      m_sendFlag(false),
      m_receiveFlag(false) {
    if (!initializePlatformSockets()) {
        if (onStatusUpdate) onStatusUpdate("Platform socket initialization failed.", true);
    }
}

NetworkManager::~NetworkManager() {
    requestDisconnect();
    cleanupPlatformSockets();
}

bool NetworkManager::initializePlatformSockets() {
#ifdef _WIN32
    WSADATA wsaData;
    if (WSAStartup(MAKEWORD(2, 2), &wsaData) != 0) return false;
#endif
    return true;
}

void NetworkManager::cleanupPlatformSockets() {
#ifdef _WIN32
    WSACleanup();
#endif
}

void NetworkManager::closeSocketsAndReset() {
    if (m_socket != INVALID_SOCKET_VALUE) {
        shutdown(m_socket, SHUT_RDWR_PLATFORM);
        close_socket_platform(m_socket);
        m_socket = INVALID_SOCKET_VALUE;
    }
    if (m_listenSocket != INVALID_SOCKET_VALUE) {
        close_socket_platform(m_listenSocket);
        m_listenSocket = INVALID_SOCKET_VALUE;
    }
    m_isConnected = false;
    m_sendFlag = false;
    m_receiveFlag = false;
    if (onStatusUpdate) onStatusUpdate("Disconnected.", false);
}


bool NetworkManager::startServer(int port) {
    if (m_isConnected || (m_networkThread.joinable() && !m_shouldExit)) {
        if (onStatusUpdate) onStatusUpdate("Server already running or busy.", true);
        return false;
    }
    if (m_networkThread.joinable()) m_networkThread.join(); // Aufräumen alten Thread

    m_port = port;
    m_shouldExit = false;
    m_isMyTurn = false; // Server wartet
    m_networkThread = std::thread(&NetworkManager::networkLoop, this, true /*isServer*/, "");
    return true;
}

bool NetworkManager::connectToServer(const std::string& ipAddress, int port) {
    if (m_isConnected || (m_networkThread.joinable() && !m_shouldExit)) {
        if (onStatusUpdate) onStatusUpdate("Already connected or busy.", true);
        return false;
    }
    if (m_networkThread.joinable()) m_networkThread.join(); // Aufräumen alten Thread

    m_port = port;
    m_targetIp = ipAddress; // IP für den Netzwerk-Thread speichern
    m_shouldExit = false;
    m_isMyTurn = true;  // Client beginnt
    m_networkThread = std::thread(&NetworkManager::networkLoop, this, false /*isServer*/, ipAddress);
    return true;
}

bool NetworkManager::sendMove(const std::string& move) {
    if (!m_isConnected || !m_isMyTurn) {
        if (onStatusUpdate) onStatusUpdate("Cannot send: Not connected or not your turn.", true);
        return false;
    }
    {
        std::lock_guard<std::mutex> lock(m_commMutex);
        m_messageToSend = move;
        m_sendFlag = true;
    }
    m_cv.notify_one(); // Netzwerk-Thread aufwecken
    return true;
}

void NetworkManager::requestDisconnect() {
    if (m_shouldExit) return; // Bereits angefordert

    m_shouldExit = true;
    m_cv.notify_all(); // Netzwerk-Thread aufwecken, falls er wartet

    // Sockets schließen, um blockierende Aufrufe zu unterbrechen
    // Muss vom aufrufenden Thread (UI-Thread) gemacht werden, um den Netzwerk-Thread zu befreien
    if (m_socket != INVALID_SOCKET_VALUE) {
        shutdown(m_socket, SHUT_RDWR_PLATFORM); // Versucht, sauber zu signalisieren
        close_socket_platform(m_socket);        // Schließt den Socket hart
        // m_socket = INVALID_SOCKET_VALUE; // Wird in closeSocketsAndReset gemacht
    }
     if (m_listenSocket != INVALID_SOCKET_VALUE) { // Falls Server auf accept wartet
        close_socket_platform(m_listenSocket);
        // m_listenSocket = INVALID_SOCKET_VALUE; // Wird in closeSocketsAndReset gemacht
    }


    if (m_networkThread.joinable()) {
        m_networkThread.join();
    }
    // Das Zurücksetzen der Flags und Sockets geschieht implizit durch den Netzwerkthread
    // oder hier noch einmal explizit, um sicherzugehen.
    closeSocketsAndReset();
}

bool NetworkManager::isConnected() const {
    return m_isConnected.load();
}
bool NetworkManager::isMyTurn() const {
    return m_isMyTurn.load();
}

// Netzwerk-Thread-Hauptfunktion
void NetworkManager::networkLoop(bool isServer, std::string serverIpForClient) {
    if (isServer) {
        m_listenSocket = socket(AF_INET, SOCK_STREAM, IPPROTO_TCP);
        if (m_listenSocket == INVALID_SOCKET_VALUE) {
            if (onStatusUpdate) onStatusUpdate("Server: socket() failed: " + std::to_string(socket_errno_platform), true);
            closeSocketsAndReset(); return;
        }
        int optval = 1;
        #ifdef _WIN32
        setsockopt(m_listenSocket, SOL_SOCKET, SO_REUSEADDR, (const char*)&optval, sizeof(optval));
        #else
        setsockopt(m_listenSocket, SOL_SOCKET, SO_REUSEADDR, &optval, sizeof(optval));
        #endif

        sockaddr_in addr{};
        addr.sin_family = AF_INET;
        addr.sin_addr.s_addr = INADDR_ANY;
        addr.sin_port = htons(m_port);

        if (bind(m_listenSocket, (sockaddr*)&addr, sizeof(addr)) == SOCKET_ERROR_VALUE) {
            if (onStatusUpdate) onStatusUpdate("Server: bind() failed: " + std::to_string(socket_errno_platform), true);
            closeSocketsAndReset(); return;
        }
        if (listen(m_listenSocket, 1) == SOCKET_ERROR_VALUE) {
            if (onStatusUpdate) onStatusUpdate("Server: listen() failed: " + std::to_string(socket_errno_platform), true);
            closeSocketsAndReset(); return;
        }
        if (onStatusUpdate) onStatusUpdate("Server: Waiting for connection on port " + std::to_string(m_port), false);
        
        sockaddr_in client_addr{};
        socklen_t_compat client_addr_len = sizeof(client_addr);
        // ACHTUNG: accept() ist blockierend. requestDisconnect muss m_listenSocket schließen können.
        m_socket = accept(m_listenSocket, (sockaddr*)&client_addr, &client_addr_len);
        close_socket_platform(m_listenSocket); // Wichtig!
        m_listenSocket = INVALID_SOCKET_VALUE;

        if (m_shouldExit) { closeSocketsAndReset(); return;} // Schnell-Ausstieg, wenn Disconnect während Accept

        if (m_socket == INVALID_SOCKET_VALUE) {
            if (onStatusUpdate) onStatusUpdate("Server: accept() failed: " + std::to_string(socket_errno_platform), true);
            closeSocketsAndReset(); return;
        }
        char client_ip_str[INET_ADDRSTRLEN];
        inet_ntop(AF_INET, &client_addr.sin_addr, client_ip_str, INET_ADDRSTRLEN);
        if (onStatusUpdate) onStatusUpdate("Server: Connected to client " + std::string(client_ip_str), false);
        m_isConnected = true;
        // m_isMyTurn ist schon false für Server

    } else { // Client-Modus
        m_socket = socket(AF_INET, SOCK_STREAM, IPPROTO_TCP);
        if (m_socket == INVALID_SOCKET_VALUE) {
            if (onStatusUpdate) onStatusUpdate("Client: socket() failed: " + std::to_string(socket_errno_platform), true);
            closeSocketsAndReset(); return;
        }
        sockaddr_in server_addr{};
        server_addr.sin_family = AF_INET;
        server_addr.sin_port = htons(m_port);
        if (inet_pton(AF_INET, serverIpForClient.c_str(), &server_addr.sin_addr) <= 0) {
            if (onStatusUpdate) onStatusUpdate("Client: Invalid server IP: " + serverIpForClient, true);
            closeSocketsAndReset(); return;
        }
        if (onStatusUpdate) onStatusUpdate("Client: Connecting to " + serverIpForClient + ":" + std::to_string(m_port), false);
        
        // ACHTUNG: connect() ist blockierend.
        if (connect(m_socket, (sockaddr*)&server_addr, sizeof(server_addr)) == SOCKET_ERROR_VALUE) {
            if (m_shouldExit) { closeSocketsAndReset(); return; } // Schnell-Ausstieg
            if (onStatusUpdate) onStatusUpdate("Client: connect() failed: " + std::to_string(socket_errno_platform), true);
            closeSocketsAndReset(); return;
        }
        if (m_shouldExit) { closeSocketsAndReset(); return; } // Schnell-Ausstieg

        if (onStatusUpdate) onStatusUpdate("Client: Connected to server " + serverIpForClient, false);
        m_isConnected = true;
        // m_isMyTurn ist schon true für Client
    }


    // Hauptkommunikationsschleife
    char buffer[4096];
    while (!m_shouldExit && m_isConnected) {
        if (m_isMyTurn) { // UI soll senden, Netzwerk-Thread wartet auf m_sendFlag
            std::unique_lock<std::mutex> lock(m_commMutex);
            // Warte, bis sendFlag gesetzt ist oder beendet werden soll
            m_cv.wait(lock, [this] { return m_shouldExit.load() || m_sendFlag; });

            if (m_shouldExit || !m_isConnected) break;

            if (m_sendFlag) {
                std::string msg = m_messageToSend; // Kopieren unter Lock
                m_sendFlag = false; // Flag zurücksetzen
                lock.unlock(); // Mutex freigeben vor dem Senden

                if (send(m_socket, msg.c_str(), (int)msg.length(), 0) == SOCKET_ERROR_VALUE) {
                    if (onStatusUpdate) onStatusUpdate("Send error: " + std::to_string(socket_errno_platform), true);
                    m_shouldExit = true; // Fehler -> beenden
                    break;
                }
                 if (onStatusUpdate) onStatusUpdate("Sent: " + msg, false);
                if (msg == "quit") { m_shouldExit = true; break;}
                m_isMyTurn = false; // Zug abgeben
            } else {
                lock.unlock(); // Falls m_sendFlag nicht gesetzt war (sollte nicht passieren wegen wait)
            }
        } else { // Netzwerk-Thread soll empfangen
            // Verwende select für nicht-blockierendes Prüfen oder recv mit Timeout
            // Hier für Einfachheit: select mit kurzem Timeout
            fd_set read_fds;
            FD_ZERO(&read_fds);
            if (m_socket != INVALID_SOCKET_VALUE) FD_SET(m_socket, &read_fds); else break; // Socket weg?

            struct timeval tv;
            tv.tv_sec = 0;
            tv.tv_usec = 200000; // 200ms Timeout, um auf m_shouldExit zu reagieren

            int activity;
            #ifdef _WIN32
            activity = select(0, &read_fds, nullptr, nullptr, &tv);
            #else
            activity = select(m_socket + 1, &read_fds, nullptr, nullptr, &tv);
            #endif
            
            if (m_shouldExit || !m_isConnected) break;

            if (activity == SOCKET_ERROR_VALUE) {
                #ifndef _WIN32
                if (socket_errno_platform == EINTR) continue; // select unterbrochen, erneut versuchen
                #endif
                if (onStatusUpdate) onStatusUpdate("select() error: " + std::to_string(socket_errno_platform), true);
                m_shouldExit = true; break;
            }

            if (activity > 0 && m_socket != INVALID_SOCKET_VALUE && FD_ISSET(m_socket, &read_fds)) {
                int bytes_received = recv(m_socket, buffer, sizeof(buffer) - 1, 0);
                if (m_shouldExit || !m_isConnected) break;

                if (bytes_received > 0) {
                    buffer[bytes_received] = '\0';
                    std::string received_msg = buffer;
                    
                    if (onStatusUpdate) onStatusUpdate("Received: " + received_msg, false);
                    if (onMoveReceived) onMoveReceived(received_msg);
                    
                    if (received_msg == "quit") { m_shouldExit = true; break;}
                    m_isMyTurn = true; // Zug erhalten

                } else if (bytes_received == 0) {
                    if (onStatusUpdate) onStatusUpdate("Peer disconnected.", false);
                    m_shouldExit = true; break;
                } else { // SOCKET_ERROR
                    // Fehler nur melden, wenn nicht sowieso schon beendet wird (durch requestDisconnect)
                    if (!m_shouldExit) {
                         if (onStatusUpdate) onStatusUpdate("Receive error: " + std::to_string(socket_errno_platform), true);
                    }
                    m_shouldExit = true; break;
                }
            }
            // Wenn activity == 0 (Timeout), passiert nichts, Schleife läuft weiter und prüft m_shouldExit
        }
    } // Ende while

    closeSocketsAndReset(); // Endgültiges Aufräumen im Netzwerk-Thread
    if (onStatusUpdate) onStatusUpdate("Network thread finished.", false);
}