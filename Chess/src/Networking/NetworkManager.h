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
    std::function<void(bool isWhite)> onColorAssigned; // Callback color asignement
    std::function<void(std::string receivedPlayerName, char color)> onPlayerNameReceived; // Callback for player name
    std::function<void(int minutes)> onTimeReceived; // Callback for sent time

    NetworkManager();
    ~NetworkManager();

    // Initialize ENet (call once at startup)
    static bool initializeENet();
    static void deinitializeENet();

    // Server functions
    bool startServer(int port, int maxPeers = 1);
    
    // Client functions
    bool connectToServer(const std::string& ipAddress, int port);
    
    // Common functions
    bool sendMove(const std::string& move);
    bool sendTime(int minutes);
    bool sendColors(bool isWhite = false);
    bool sendNames(const std::string& name, char color = 0); // Send player name to opponent
    bool sendGameStart(); // Send game start signal
    void update(); // Call this every frame to process network events
    void disconnect();
    
    bool isConnected() const;
    bool isServer() const;
    
    int getConnectedPeerCount() const {return m_peers.size(); }
    bool isServerFull() const { return m_peers.size() >= m_maxPeers; }
    // Get connected client IP (for server)
    std::vector<std::string> getConnectedClientIPs() const { return m_connectedClientIPs; }
    bool sendToSpecificClient(const std::string& clientIP, const std::string& message);

    void SetCurrentNetworkGameID(int gameID) { m_currentNetWorkGameID = gameID; }
    int GetCurrentNetworkGameID() const { return m_currentNetWorkGameID; }
    int GetMaxPeers() const { return m_maxPeers; }

private:
    ENetHost* m_host;
    std::vector<ENetPeer*> m_peers; // For server with multiple clients
    bool m_isServer;
    bool m_isConnected;
    bool m_disconnecting = false;
    std::vector<std::string> m_connectedClientIPs; // For server with multiple clients
    int m_maxPeers;

    int m_currentNetWorkGameID = -1; // Unique ID for the current network game
    static bool s_enetInitialized;

    // Helper function to get local IP address
    std::string getLocalIPAddress();

    // Prevent copying
    NetworkManager(const NetworkManager&) = delete;
    NetworkManager& operator=(const NetworkManager&) = delete;


};

#endif // NETWORKMANAGER_H

