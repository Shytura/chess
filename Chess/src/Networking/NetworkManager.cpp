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
    : m_host(nullptr), m_peer(nullptr), m_isServer(false), m_isConnected(false), m_connectedClientIP("") {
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

bool NetworkManager::startServer(int port) {
    if (!s_enetInitialized) {
        if (!initializeENet()) {
             if (onStatusUpdate) onStatusUpdate("Failed to initialize ENet for server", true);
            return false;
        }
    }

    ENetAddress address;
    address.host = ENET_HOST_ANY;
    address.port = static_cast<enet_uint16>(port);

    m_host = enet_host_create(&address, 1, 2, 0, 0);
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

    m_peer = enet_host_connect(m_host, &address, 2, 0);
    if (m_peer == nullptr) {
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
    if (!m_isConnected || m_peer == nullptr) {
        return false;
    }

    ENetPacket* packet = enet_packet_create(move.c_str(), move.length() + 1, ENET_PACKET_FLAG_RELIABLE);
    if (packet == nullptr) {
        if (onStatusUpdate) onStatusUpdate("Failed to create packet for move", true);
        return false;
    }

    if (enet_peer_send(m_peer, 0, packet) != 0) {
        return false;
    }
    return true;
}

bool NetworkManager::sendGameStart() {
    if (!m_isConnected || m_peer == nullptr) {
        return false;
    }

    std::string gameStartSignal = "GAME_START";
    ENetPacket* packet = enet_packet_create(gameStartSignal.c_str(), gameStartSignal.length() + 1, ENET_PACKET_FLAG_RELIABLE);
    if (packet == nullptr) {
        if (onStatusUpdate) onStatusUpdate("Failed to create packet for game start", true);
        return false;
    }
    
    if (enet_peer_send(m_peer, 0, packet) != 0) {
        return false;
    }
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
                    char clientIP[40];
                    enet_address_get_host_ip(&event.peer->address, clientIP, sizeof(clientIP));
                    m_connectedClientIP = std::string(clientIP);
                     if (onStatusUpdate) onStatusUpdate("Client connected: " + m_connectedClientIP, false);
                } else {
                    if (onStatusUpdate) onStatusUpdate("Successfully connected to server", false);
                }
                m_isConnected = true;
                if (onConnected) onConnected();
                break;

            case ENET_EVENT_TYPE_RECEIVE: {
                std::string message(reinterpret_cast<char*>(event.packet->data), event.packet->dataLength);
                if (!message.empty() && message.back() == '\0') {
                    message.pop_back();
                }

                if (message == "GAME_START") {
                    if (onGameStartReceived) onGameStartReceived();
                } else {
                    if (onMoveReceived) onMoveReceived(message);
                }
                enet_packet_destroy(event.packet);
                break;
            }
            case ENET_EVENT_TYPE_DISCONNECT:
                if (event.peer == m_peer) {
                    if (onStatusUpdate) onStatusUpdate("Disconnected.", false);
                    m_isConnected = false;
                    m_connectedClientIP = "";
                    m_peer = nullptr;
                    if (onDisconnected) onDisconnected();
                }
                break;
            
            case ENET_EVENT_TYPE_NONE:
                break;
        }
    }
}

void NetworkManager::disconnect() {
    if (m_peer != nullptr) {
        enet_peer_disconnect_later(m_peer, 0);
    }

    if (!m_isServer && m_host != nullptr) {
        enet_host_flush(m_host);
        enet_host_destroy(m_host);
        m_host = nullptr;
    } else if (m_isServer && m_peer == nullptr && m_isConnected) {
    }

    bool wasConnected = m_isConnected;
    m_isConnected = false;
    m_connectedClientIP = "";
    if (m_peer != nullptr && m_peer->state != ENET_PEER_STATE_CONNECTED && m_peer->state != ENET_PEER_STATE_CONNECTING && m_peer->state != ENET_PEER_STATE_DISCONNECT_LATER) {
        m_peer = nullptr;
    }

    if (m_isServer && m_host != nullptr) {
        enet_host_destroy(m_host);
        m_host = nullptr;
        m_isServer = false;
    }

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

std::string NetworkManager::getLocalIPAddress() {
    std::string result = "127.0.0.1";

#ifdef _WIN32
    ULONG bufferSize = 15000;
    PIP_ADAPTER_ADDRESSES pAddresses = nullptr;
    DWORD dwRetVal = 0;

    std::vector<BYTE> buffer(bufferSize);
    pAddresses = reinterpret_cast<PIP_ADAPTER_ADDRESSES>(buffer.data());

    dwRetVal = GetAdaptersAddresses(AF_INET,
                                    GAA_FLAG_SKIP_ANYCAST | GAA_FLAG_SKIP_MULTICAST | GAA_FLAG_SKIP_DNS_SERVER | GAA_FLAG_SKIP_FRIENDLY_NAME,
                                    nullptr, pAddresses, &bufferSize);

    if (dwRetVal == ERROR_BUFFER_OVERFLOW) {
        buffer.resize(bufferSize);
        pAddresses = reinterpret_cast<PIP_ADAPTER_ADDRESSES>(buffer.data());
        dwRetVal = GetAdaptersAddresses(AF_INET,
                                        GAA_FLAG_SKIP_ANYCAST | GAA_FLAG_SKIP_MULTICAST | GAA_FLAG_SKIP_DNS_SERVER | GAA_FLAG_SKIP_FRIENDLY_NAME,
                                        nullptr, pAddresses, &bufferSize);
    }

    if (dwRetVal == NO_ERROR) {
        for (PIP_ADAPTER_ADDRESSES pCurrAddresses = pAddresses; pCurrAddresses != nullptr; pCurrAddresses = pCurrAddresses->Next) {
            if (pCurrAddresses->OperStatus == IfOperStatusUp &&
                pCurrAddresses->IfType != IF_TYPE_SOFTWARE_LOOPBACK &&
                pCurrAddresses->IfType != IF_TYPE_TUNNEL) {
                
                for (PIP_ADAPTER_UNICAST_ADDRESS pUnicast = pCurrAddresses->FirstUnicastAddress; pUnicast != nullptr; pUnicast = pUnicast->Next) {
                    if (pUnicast->Address.lpSockaddr->sa_family == AF_INET) {
                        SOCKADDR_IN* sa_in = reinterpret_cast<SOCKADDR_IN*>(pUnicast->Address.lpSockaddr);
                        char ipString[INET_ADDRSTRLEN];
                        if (inet_ntop(AF_INET, &(sa_in->sin_addr), ipString, INET_ADDRSTRLEN) != nullptr) {
                            std::string currentIP = ipString;
                            if (currentIP.rfind("169.254.", 0) != 0) {
                                result = currentIP;
                                return result;
                            } else if (result == "127.0.0.1") {
                                result = currentIP;
                            }
                        }
                    }
                }
            }
        }
    } else {
        std::cerr << "GetAdaptersAddresses failed with error: " << dwRetVal << std::endl;
    }
    return result;

#else
    struct ifaddrs *ifaddr, *ifa;
    int family, s;
    char host[NI_MAXHOST];

    if (getifaddrs(&ifaddr) == -1) {
        perror("getifaddrs");
        return result;
    }

    for (ifa = ifaddr; ifa != nullptr; ifa = ifa->ifa_next) {
        if (ifa->ifa_addr == nullptr)
            continue;

        family = ifa->ifa_addr->sa_family;

        if (family == AF_INET) {
            if ((ifa->ifa_flags & IFF_UP) && !(ifa->ifa_flags & IFF_LOOPBACK)) {
                 s = getnameinfo(ifa->ifa_addr, sizeof(struct sockaddr_in),
                                host, NI_MAXHOST, nullptr, 0, NI_NUMERICHOST);
                if (s != 0) {
                    std::cerr << "getnameinfo() failed: " << gai_strerror(s) << std::endl;
                    continue;
                }
                std::string currentIP = host;
                if (currentIP.rfind("169.254.", 0) != 0) {
                    result = currentIP;
                    freeifaddrs(ifaddr);
                    return result;
                } else if (result == "127.0.0.1") {
                     result = currentIP;
                }
            }
        }
    }
    freeifaddrs(ifaddr);
    return result;
#endif
}
