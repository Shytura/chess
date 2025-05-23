#ifndef NETWORKMANAGER_H
#define NETWORKMANAGER_H

#include <string>
#include <functional>
#include <memory>

// Forward declare ENet types to avoid including enet.h in header
struct _ENetHost;
struct _ENetPeer;
typedef _ENetHost ENetHost;
typedef _ENetPeer ENetPeer;

class NetworkManager {
public:
    // Callback functions
    std::function<void(const std::string& move)> onMoveReceived;
    std::function<void(const std::string& message, bool isError)> onStatusUpdate;
    std::function<void()> onConnected;
    std::function<void()> onDisconnected;
    std::function<void()> onGameStartReceived; // Callback for when opponent starts game

    NetworkManager();
    ~NetworkManager();

    // Initialize ENet (call once at startup)
    static bool initializeENet();
    static void deinitializeENet();

    // Server functions
    bool startServer(int port);
    
    // Client functions
    bool connectToServer(const std::string& ipAddress, int port);
    
    // Common functions
    bool sendMove(const std::string& move);
    bool sendGameStart(); // Send game start signal
    void update(); // Call this every frame to process network events
    void disconnect();
    
    bool isConnected() const;
    bool isServer() const;
    
    // Get connected client IP (for server)
    std::string getConnectedClientIP() const { return m_connectedClientIP; }

private:
    ENetHost* m_host;
    ENetPeer* m_peer;
    bool m_isServer;
    bool m_isConnected;
    std::string m_connectedClientIP; // Store connected client IP address
    
    static bool s_enetInitialized;

    // Helper function to get local IP address
    std::string getLocalIPAddress();

    // Prevent copying
    NetworkManager(const NetworkManager&) = delete;
    NetworkManager& operator=(const NetworkManager&) = delete;
};

#endif // NETWORKMANAGER_H

