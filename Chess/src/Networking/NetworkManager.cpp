#include "NetworkManager.h"
#include <enet/enet.h>
#include <iostream>
#include <ifaddrs.h>
#include <netinet/in.h>
#include <arpa/inet.h>
#include <string.h>

bool NetworkManager::s_enetInitialized = false;

NetworkManager::NetworkManager() 
    : m_host(nullptr), m_peer(nullptr), m_isServer(false), m_isConnected(false), m_connectedClientIP("") {
}

NetworkManager::~NetworkManager() {
    disconnect();
}

bool NetworkManager::initializeENet() {
    if (s_enetInitialized) return true;
    
    if (enet_initialize() != 0) {
        std::cerr << "Failed to initialize ENet" << std::endl;
        return false;
    }
    
    s_enetInitialized = true;
    return true;
}

void NetworkManager::deinitializeENet() {
    if (s_enetInitialized) {
        enet_deinitialize();
        s_enetInitialized = false;
    }
}

bool NetworkManager::startServer(int port) {
    if (!s_enetInitialized) {
        if (onStatusUpdate) onStatusUpdate("ENet not initialized", true);
        return false;
    }

    ENetAddress address;
    address.host = ENET_HOST_ANY;
    address.port = port;

    m_host = enet_host_create(&address, 1, 2, 0, 0);
    if (m_host == nullptr) {
        if (onStatusUpdate) onStatusUpdate("Failed to create ENet server", true);
        return false;
    }

    m_isServer = true;
    std::string localIP = getLocalIPAddress();
    if (onStatusUpdate) onStatusUpdate("Server started on " + localIP, false);
    return true;
}

bool NetworkManager::connectToServer(const std::string& ipAddress, int port) {
    if (!s_enetInitialized) {
        if (onStatusUpdate) onStatusUpdate("ENet not initialized", true);
        return false;
    }

    m_host = enet_host_create(nullptr, 1, 2, 0, 0);
    if (m_host == nullptr) {
        if (onStatusUpdate) onStatusUpdate("Failed to create ENet client", true);
        return false;
    }

    ENetAddress address;
    enet_address_set_host(&address, ipAddress.c_str());
    address.port = port;

    m_peer = enet_host_connect(m_host, &address, 2, 0);
    if (m_peer == nullptr) {
        if (onStatusUpdate) onStatusUpdate("Failed to connect to server", true);
        enet_host_destroy(m_host);
        m_host = nullptr;
        return false;
    }

    m_isServer = false;
    if (onStatusUpdate) onStatusUpdate("Connecting to " + ipAddress + ":" + std::to_string(port), false);
    return true;
}

bool NetworkManager::sendMove(const std::string& move) {
    if (!m_isConnected || m_peer == nullptr) {
        return false;
    }

    ENetPacket* packet = enet_packet_create(move.c_str(), move.length() + 1, ENET_PACKET_FLAG_RELIABLE);
    if (packet == nullptr) {
        return false;
    }

    enet_peer_send(m_peer, 0, packet);
    enet_host_flush(m_host);
    return true;
}

bool NetworkManager::sendGameStart() {
    if (!m_isConnected || m_peer == nullptr) {
        return false;
    }

    std::string gameStartSignal = "GAME_START";
    ENetPacket* packet = enet_packet_create(gameStartSignal.c_str(), gameStartSignal.length() + 1, ENET_PACKET_FLAG_RELIABLE);
    if (packet == nullptr) {
        return false;
    }

    enet_peer_send(m_peer, 0, packet);
    enet_host_flush(m_host);
    return true;
}

void NetworkManager::update() {
    if (m_host == nullptr) return;

    ENetEvent event;
    while (enet_host_service(m_host, &event, 0) > 0) {
        switch (event.type) {
            case ENET_EVENT_TYPE_CONNECT:
                if (m_isServer) {
                    m_peer = event.peer;
                    // Get client IP address for display
                    char clientIP[16];
                    enet_address_get_host_ip(&event.peer->address, clientIP, 16);
                    m_connectedClientIP = std::string(clientIP);
                    // Don't override server status message - just notify connection
                } else {
                    if (onStatusUpdate) onStatusUpdate("Connected to server", false);
                }
                m_isConnected = true;
                if (onConnected) onConnected();
                break;

            case ENET_EVENT_TYPE_RECEIVE: {
                std::string message(reinterpret_cast<char*>(event.packet->data));
                
                // Check if this is a game start signal
                if (message == "GAME_START") {
                    if (onGameStartReceived) onGameStartReceived();
                } else {
                    // Otherwise treat it as a move
                    if (onMoveReceived) onMoveReceived(message);
                }
                
                enet_packet_destroy(event.packet);
                break;
            }

            case ENET_EVENT_TYPE_DISCONNECT:
                if (!m_isServer) {
                    // Only update status message for clients, not servers
                    if (onStatusUpdate) onStatusUpdate("Disconnected", false);
                }
                m_isConnected = false;
                m_connectedClientIP = ""; // Clear client IP when disconnected
                m_peer = nullptr;
                if (onDisconnected) onDisconnected();
                break;

            default:
                break;
        }
    }
}

void NetworkManager::disconnect() {
    if (m_peer != nullptr && m_isConnected) {
        enet_peer_disconnect(m_peer, 0);
        
        // Wait for the disconnect to complete
        ENetEvent event;
        while (enet_host_service(m_host, &event, 3000) > 0) {
            if (event.type == ENET_EVENT_TYPE_DISCONNECT) {
                break;
            }
        }
    }

    // Clean up state
    m_peer = nullptr;
    bool wasConnected = m_isConnected;
    m_isConnected = false;
    m_connectedClientIP = "";
    
    // For servers: destroy the host since we need to recreate it to restart
    if (m_isServer) {
        if (m_host != nullptr) {
            enet_host_destroy(m_host);
            m_host = nullptr;
        }
        m_isServer = false;
    } else {
        // For clients: keep the host alive but destroy it to allow reconnection
        if (m_host != nullptr) {
            enet_host_destroy(m_host);
            m_host = nullptr;
        }
    }
    
    // Notify UI about disconnection if we were connected
    if (wasConnected) {
        if (onStatusUpdate) onStatusUpdate("Disconnected", false);
        if (onDisconnected) onDisconnected();
    }
}

bool NetworkManager::isConnected() const {
    return m_isConnected;
}

bool NetworkManager::isServer() const {
    return m_isServer;
}

// Helper function to get local IP address
std::string NetworkManager::getLocalIPAddress() {
    struct ifaddrs *ifaddrsPtr = nullptr;
    void *tmpAddrPtr = nullptr;
    std::string result = "127.0.0.1"; // fallback to localhost
    
    if (getifaddrs(&ifaddrsPtr) == -1) {
        return result;
    }
    
    for (struct ifaddrs *ifa = ifaddrsPtr; ifa != nullptr; ifa = ifa->ifa_next) {
        if (!ifa->ifa_addr) {
            continue;
        }
        
        // Check if it's IPv4
        if (ifa->ifa_addr->sa_family == AF_INET) {
            tmpAddrPtr = &((struct sockaddr_in *)ifa->ifa_addr)->sin_addr;
            char addressBuffer[INET_ADDRSTRLEN];
            inet_ntop(AF_INET, tmpAddrPtr, addressBuffer, INET_ADDRSTRLEN);
            
            // Skip loopback interface, prefer actual network interfaces
            if (strcmp(addressBuffer, "127.0.0.1") != 0) {
                result = std::string(addressBuffer);
                break;
            }
        }
    }
    
    if (ifaddrsPtr != nullptr) {
        freeifaddrs(ifaddrsPtr);
    }
    
    return result;
}