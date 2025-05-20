      
#ifndef NETWORKMANAGER_H
#define NETWORKMANAGER_H

#include <string>
#include <thread>
#include <mutex>
#include <condition_variable>
#include <atomic>
#include <functional>

// (Plattformspezifische Socket-Includes wie zuvor)
#ifdef _WIN32
    #define _WINSOCK_DEPRECATED_NO_WARNINGS
    #include <winsock2.h>
    #include <ws2tcpip.h>
    #pragma comment(lib, "ws2_32.lib")
    typedef SOCKET socket_t;
    typedef int socklen_t_compat;
    const int INVALID_SOCKET_VALUE = INVALID_SOCKET;
    const int SOCKET_ERROR_VALUE = SOCKET_ERROR;
    #define close_socket_platform closesocket
    #define socket_errno_platform WSAGetLastError()
    const int SHUT_RDWR_PLATFORM = SD_BOTH;
#else
    #include <sys/socket.h>
    #include <netinet/in.h>
    #include <arpa/inet.h>
    #include <unistd.h>
    #include <errno.h>
    #include <sys/select.h>
    typedef int socket_t;
    typedef socklen_t socklen_t_compat;
    const int INVALID_SOCKET_VALUE = -1;
    const int SOCKET_ERROR_VALUE = -1;
    #define close_socket_platform close
    #define socket_errno_platform errno
    const int SHUT_RDWR_PLATFORM = SHUT_RDWR;
#endif


class NetworkManager {
public:
    std::function<void(const std::string& move)> onMoveReceived;
    std::function<void(const std::string& message, bool isError)> onStatusUpdate; // True für Fehler, False für Status

    NetworkManager();
    ~NetworkManager();

    bool startServer(int port);
    bool connectToServer(const std::string& ipAddress, int port);
    bool sendMove(const std::string& move); // Gibt false zurück, wenn nicht gesendet werden konnte (nicht dran, nicht verbunden)
    void requestDisconnect();

    bool isConnected() const;
    bool isMyTurn() const;

private:
    socket_t m_socket;
    socket_t m_listenSocket; // Nur für Server-Modus
    int m_port;
    std::string m_targetIp; // Für Client-Modus

    std::thread m_networkThread;
    std::atomic<bool> m_shouldExit;
    std::atomic<bool> m_isConnected;
    std::atomic<bool> m_isMyTurn; // True = UI darf senden, False = Netzwerk-Thread empfängt

    // Für die Kommunikation zwischen UI- und Netzwerk-Thread
    std::mutex m_commMutex;
    std::condition_variable m_cv;
    std::string m_messageToSend;    // UI setzt diese, Netzwerk-Thread liest
    bool m_sendFlag;                // True, wenn m_messageToSend gültig ist
    std::string m_messageReceived;  // Netzwerk-Thread setzt diese, UI liest
    bool m_receiveFlag;             // True, wenn m_messageReceived gültig ist

    void networkLoop();
    bool initializePlatformSockets();
    void cleanupPlatformSockets();
    void closeSocketsAndReset();

    // Verhindere Kopieren und Zuweisen
    NetworkManager(const NetworkManager&) = delete;
    NetworkManager& operator=(const NetworkManager&) = delete;
};

#endif // NETWORKMANAGER_H

    