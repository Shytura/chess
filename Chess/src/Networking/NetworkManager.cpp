#include "NetworkManager.h"
#include <enet/enet.h>
#include <iostream>
#include <string>
#include <vector>
#include <algorithm>

#ifdef _WIN32
    #define WIN32_LEAN_AND_MEAN
    #include <winsock2.h>
    #include <ws2tcpip.h>
    #include <iphlpapi.h>
    #pragma comment(lib, "Ws2_32.lib")
    #pragma comment(lib, "Iphlpapi.lib")
#else
    #include <ifaddrs.h>
    #include <netinet/in.h>
    #include <arpa/inet.h>
    #include <sys/socket.h>
    #include <netdb.h>
    #include <unistd.h>
    #include <cstring>
#endif

bool NetworkManager::s_enetInitialized = false;

NetworkManager::NetworkManager()
    : m_host(nullptr), m_isServer(false), m_isConnected(false), m_maxPeers(1) {
}

NetworkManager::~NetworkManager() {
    disconnect();
    deinitializeENet();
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

bool NetworkManager::startServer(int port, int maxPeers) {
    if (!s_enetInitialized) {
        if (!initializeENet()) {
             if (onStatusUpdate) onStatusUpdate("Failed to initialize ENet for server", true);
            return false;
        }
    }
    m_maxPeers = maxPeers;

    ENetAddress address;
    address.host = ENET_HOST_ANY;
    address.port = static_cast<enet_uint16>(port);

    m_host = enet_host_create(&address, maxPeers, 2, 0, 0);
    if (m_host == nullptr) {
        if (onStatusUpdate) onStatusUpdate("Failed to create ENet server", true);
        return false;
    }

    m_isServer = true;
    std::string localIP = getLocalIPAddress();
    if (localIP.empty() || localIP == "127.0.0.1" && !m_host->address.host) {
        if (onStatusUpdate) onStatusUpdate("Server started (IP lookup failed, use external tool to find IP)", false);
    } else {
        if (onStatusUpdate) onStatusUpdate("Server started on " + localIP + ":" + std::to_string(port), false);
    }
    return true;
}

bool NetworkManager::connectToServer(const std::string& ipAddress, int port) {
    if (!s_enetInitialized) {
         if (!initializeENet()) {
            if (onStatusUpdate) onStatusUpdate("Failed to initialize ENet for client", true);
            return false;
        }
    }
    if (m_host != nullptr) {
        enet_host_destroy(m_host);
        m_host = nullptr;
    }

    m_host = enet_host_create(nullptr, 1, 2, 0, 0);
    if (m_host == nullptr) {
        if (onStatusUpdate) onStatusUpdate("Failed to create ENet client host", true);
        return false;
    }

    ENetAddress address;
    if (enet_address_set_host(&address, ipAddress.c_str()) != 0) {
        if (onStatusUpdate) onStatusUpdate("Invalid server IP address format", true);
        enet_host_destroy(m_host);
        m_host = nullptr;
        return false;
    }
    address.port = static_cast<enet_uint16>(port);
    
    m_peers.push_back(enet_host_connect(m_host, &address, 2, 0));
    if (m_peers.back() == nullptr) {
        if (onStatusUpdate) onStatusUpdate("Failed to initiate connection to server", true);
        enet_host_destroy(m_host);
        m_host = nullptr;
        return false;
    }

    m_isServer = false;
    if (onStatusUpdate) onStatusUpdate("Connecting to " + ipAddress + ":" + std::to_string(port), false);
    return true;
}

bool NetworkManager::sendMove(const std::string& move) {
    if (m_peers.empty()) return false;
    
    

    bool success = true;
    for (auto* peer : m_peers) {
        if (peer && peer->state == ENET_PEER_STATE_CONNECTED) {
            ENetPacket* packet = enet_packet_create(move.c_str(), move.length() + 1, ENET_PACKET_FLAG_RELIABLE);
            if (packet == nullptr) {
                if (onStatusUpdate) onStatusUpdate("Failed to create packet for move", true);
                success = false;
                continue;
            }

            if (enet_peer_send(peer, 0, packet) != 0) {
                success = false;
            }
        }
    }
    return success;
}

bool sendPeer(ENetPeer* peer, std::string message){
    if (peer && peer->state == ENET_PEER_STATE_CONNECTED){
        ENetPacket* packet = enet_packet_create(message.c_str(), message.length() + 1, ENET_PACKET_FLAG_RELIABLE);
        if (packet!=nullptr){
            if(enet_peer_send(peer,0,packet) == 0){
                return true;
            }
        }
        enet_packet_destroy(packet);
    }
    return false;
}

bool NetworkManager::sendTime(int minutes){
    if (m_peers.empty()) return false;

    std::string timeMessage = "TIME:" + std::to_string(minutes);
    bool success = true;
    
    for (auto* peer : m_peers) {
       success |= sendPeer(peer, timeMessage);
    }
    return success;
}

bool NetworkManager::sendColors(bool isWhite){
    bool success = true;
    if (m_maxPeers == 2 && m_peers.size() == 2 ) {
        success |= sendPeer(m_peers[0], "YOU_ARE_WHITE");
        success |= sendPeer(m_peers[1], "YOU_ARE_BLACK");
    } else if (m_maxPeers == 1 && m_peers.size() == 1){
        success = sendPeer(m_peers[0], "YOU_ARE_BLACK");
    }
    return success;
}
bool NetworkManager::sendNames(const std::string& name, char color) {
    bool success = true;
    if(m_maxPeers == 1 && m_peers.size() == 1) {
        success |= sendPeer(m_peers[0], "NAME:" + name);
        std::cout << "Sending name to server: " << name  << " with success:" << success << std::endl;
    }
    else if (m_maxPeers == 2 && m_peers.size() == 2) {
        if (color == 'w') {
            success |= sendPeer(m_peers[1], "NAME:" + name);
        } else if (color == 'b') {
            success |= sendPeer(m_peers[0], "NAME:" + name);
        }
    }
    return success;
}

bool NetworkManager::sendToSpecificClient(const std::string& clientIP, const std::string& message) {
    // Find the peer that matches this IP
    for (size_t i = 0; i < m_peers.size() && i < m_connectedClientIPs.size(); ++i) {
        if (m_connectedClientIPs[i] == clientIP) {
            ENetPeer* targetPeer = m_peers[i];
            if (targetPeer && targetPeer->state == ENET_PEER_STATE_CONNECTED) {
                ENetPacket* packet = enet_packet_create(message.c_str(), message.length() + 1, ENET_PACKET_FLAG_RELIABLE);
                if (packet == nullptr) {
                    if (onStatusUpdate) onStatusUpdate("Failed to create packet for specific client", true);
                    return false;
                }
                return enet_peer_send(targetPeer, 0, packet) == 0;
            }
        }
    }
    return false;
}

bool NetworkManager::sendGameStart() {
    if (m_peers.empty()) {
        return false;
    }

    std::string gameStartSignal = "GAME_START";
    bool success = true;
    
    for (auto* peer : m_peers) {
        if (peer && peer->state == ENET_PEER_STATE_CONNECTED) {
            ENetPacket* packet = enet_packet_create(gameStartSignal.c_str(), gameStartSignal.length() + 1, ENET_PACKET_FLAG_RELIABLE);
            if (packet == nullptr) {
                if (onStatusUpdate) onStatusUpdate("Failed to create packet for game start", true);
                success = false;
                continue;
            }
            
            if (enet_peer_send(peer, 0, packet) != 0) {
                success = false;
            }
        }
    }
    return success;
}

void NetworkManager::update() {
    if (m_host == nullptr) return;

    ENetEvent event;
    while (m_host != nullptr && enet_host_service(m_host, &event, 0) > 0) {
        switch (event.type) {
            case ENET_EVENT_TYPE_CONNECT:{
                if (m_isServer) {
                    if(m_peers.size() < static_cast<size_t>(m_maxPeers)) {
                        m_peers.push_back(event.peer);
                        char clientIP[40];
                        enet_address_get_host_ip(&event.peer->address, clientIP, sizeof(clientIP));
                        m_connectedClientIPs.push_back(std::string(clientIP));
                        //if (onStatusUpdate) onStatusUpdate("Client connected: " + std::string(clientIP), false);
                        enet_peer_timeout(event.peer, 1000, 500, 2000); // Set timeouts for the peer
                        enet_peer_ping_interval(event.peer, 250); // Set ping interval for the peer
                    } else {
                        enet_peer_disconnect(event.peer, 0);
                        //if (onStatusUpdate) onStatusUpdate("Server is full, client rejected", true);
                        break;
                    }
                   
                } else {
                    if (onStatusUpdate) onStatusUpdate("Successfully connected to server", false);
                    
                }
                m_isConnected = !m_peers.empty();
                if (onConnected) onConnected();
                break;
            }
            case ENET_EVENT_TYPE_RECEIVE: {
                std::string message(reinterpret_cast<char*>(event.packet->data), event.packet->dataLength);
                if (!message.empty() && message.back() == '\0') {
                    message.pop_back();
                }


                if (message == "GAME_START") {
                    if (onGameStartReceived) onGameStartReceived();
                } else if (message == "YOU_ARE_WHITE") {
                    if (onStatusUpdate) onStatusUpdate("You are playing as White!", false);
                    if (onColorAssigned) onColorAssigned(true);
                } else if (message == "YOU_ARE_BLACK") {
                    if (onStatusUpdate) onStatusUpdate("You are playing as Black!", false);
                    if (onColorAssigned) onColorAssigned(false);
                } else if (message.rfind("NAME:", 0) == 0) {
                    std::string playerName = message.substr(5);
                    std::cout << "Received player name: " << playerName << " as Server." << std::endl;
                    if(onPlayerNameReceived){
                        if(m_maxPeers == 2){
                            
                            if (event.peer == m_peers[0]) {
                                onPlayerNameReceived(playerName, 0);
                            }
                            else {
                                onPlayerNameReceived(playerName, 0);
                            }


                        } else {
                            onPlayerNameReceived(playerName, 0);
                        }
                        
                    }
                } else if (message.rfind("TIME:", 0) == 0) {
                    std::string timeStr = message.substr(5);
                    int minutes = std::stoi(timeStr);
                    if (onStatusUpdate) onStatusUpdate("Time received: " + timeStr, false);
                    if (!m_isServer && onTimeReceived){
                        onTimeReceived(minutes);
                    }

                } else {
                    // Normal move message
                    if (onMoveReceived) onMoveReceived(message);
                    if (m_isServer && m_peers.size() == 2) {//is server and 2 clients connected (meaning analysis mode)
                        ENetPacket* packet = enet_packet_create(message.c_str(), message.length() + 1, ENET_PACKET_FLAG_RELIABLE);
                        if(packet){
                            ENetPeer* receiver = event.peer == m_peers[0] ? m_peers[1] : m_peers[0]; //decide who is receiver by looking who is sender (event.peer)
                            if(receiver->state == ENET_PEER_STATE_CONNECTED) enet_peer_send(receiver, 0, packet);
                        } else {
                            enet_packet_destroy(packet);
                        }
                    }
                }
                enet_packet_destroy(event.packet);
                break;
            }
            case ENET_EVENT_TYPE_DISCONNECT:{
                auto it = std::find(m_peers.begin(), m_peers.end(), event.peer);    
                if (it != m_peers.end()) {
                    size_t index = std::distance(m_peers.begin(), it);
                    m_peers.erase(it);    
                    
                    if(index < m_connectedClientIPs.size()) {
                        std::string disconnectedIP = m_connectedClientIPs[index];
                        m_connectedClientIPs.erase(m_connectedClientIPs.begin() + index);
                        //if (onStatusUpdate) onStatusUpdate("Client disconnected: " + disconnectedIP, false);
                    } else {
                        //if (onStatusUpdate) onStatusUpdate("Peer disconnected", false);
                    }
                    
                    m_isConnected = !m_peers.empty();

                    if(onDisconnected) {
                        onDisconnected();
                    }
                }
                break;
            }    
            case ENET_EVENT_TYPE_NONE:{
                break;
            }
        }
    }

}

void NetworkManager::disconnect() {
  
    
    for (auto* peer : m_peers) {
        if (peer != nullptr) {
            enet_peer_disconnect_later(peer, 0);
        }
    }

    if (!m_isServer && m_host != nullptr) {
        enet_host_flush(m_host);
        enet_host_destroy(m_host);
        m_host = nullptr;
    }

    bool wasConnected = m_isConnected;
    m_isConnected = false;
    m_peers.clear();
    m_connectedClientIPs.clear();

    if (m_isServer && m_host != nullptr) {
        enet_host_destroy(m_host);
        m_host = nullptr;
        m_isServer = false;
    }

    /*if (wasConnected) {
        if (onStatusUpdate) onStatusUpdate("Disconnected", false);
        if (onDisconnected) onDisconnected();
    }*/
}

bool NetworkManager::isConnected() const {
    return m_isConnected;
}

bool NetworkManager::isServer() const {
    return m_isServer;
}

std::string NetworkManager::getLocalIPAddress() {
    std::string result = "127.0.0.1";

#ifdef _WIN32
    ULONG bufferSize = 15000;
    PIP_ADAPTER_ADDRESSES pAddresses = nullptr;
    DWORD dwRetVal = 0;

    std::vector<BYTE> buffer(bufferSize);
    pAddresses = reinterpret_cast<PIP_ADAPTER_ADDRESSES>(buffer.data());

    dwRetVal = GetAdaptersAddresses(AF_INET, // Nur IPv4
                                    GAA_FLAG_SKIP_ANYCAST | GAA_FLAG_SKIP_MULTICAST | GAA_FLAG_SKIP_DNS_SERVER,
                                    nullptr, pAddresses, &bufferSize);

    if (dwRetVal == ERROR_BUFFER_OVERFLOW) {
        buffer.resize(bufferSize);
        pAddresses = reinterpret_cast<PIP_ADAPTER_ADDRESSES>(buffer.data());
        dwRetVal = GetAdaptersAddresses(AF_INET,
                                        GAA_FLAG_SKIP_ANYCAST | GAA_FLAG_SKIP_MULTICAST | GAA_FLAG_SKIP_DNS_SERVER,
                                        nullptr, pAddresses, &bufferSize);
    }

    std::string wlanIp = ""; // saving the found ip

    if (dwRetVal == NO_ERROR) {
        for (PIP_ADAPTER_ADDRESSES pCurrAddresses = pAddresses; pCurrAddresses != nullptr; pCurrAddresses = pCurrAddresses->Next) {
            if (pCurrAddresses->OperStatus == IfOperStatusUp && 
                pCurrAddresses->IfType == IF_TYPE_IEEE80211) {  // needs to be wlan-adapter (type 71)
                
                for (PIP_ADAPTER_UNICAST_ADDRESS pUnicast = pCurrAddresses->FirstUnicastAddress; pUnicast != nullptr; pUnicast = pUnicast->Next) {
                    if (pUnicast->Address.lpSockaddr->sa_family == AF_INET) { // look if it is IPv4
                        SOCKADDR_IN* sa_in = reinterpret_cast<SOCKADDR_IN*>(pUnicast->Address.lpSockaddr);
                        char ipStringBuffer[INET_ADDRSTRLEN];
                        if (inet_ntop(AF_INET, &(sa_in->sin_addr), ipStringBuffer, INET_ADDRSTRLEN) != nullptr) {
                            std::string currentIP(ipStringBuffer);

                            if (currentIP.rfind("169.254.", 0) != 0) { 
                                wlanIp = currentIP;
                                goto found_wlan_ip; 
                            } else if (wlanIp.empty()) { 
                                wlanIp = currentIP;
                            }
                        }
                    }
                }
            }
        }

    found_wlan_ip:; // label 

        if (!wlanIp.empty()) {
            result = wlanIp; 
        } else {
            std::cerr << "Kein aktiver WLAN-Adapter mit IPv4-Adresse gefunden." << std::endl;
        }
        return result; 

    } else {
        std::cerr << "GetAdaptersAddresses failed with error: " << dwRetVal << std::endl;
    }
#else
    struct ifaddrs *ifaddrsPtr = nullptr;
    void *tmpAddrPtr = nullptr;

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

    
#endif

    return result;
}
