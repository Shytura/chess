cmake_minimum_required(VERSION 3.10)

project(enet C)

# Source files
set(ENET_SOURCES
    callbacks.c
    compress.c
    host.c
    list.c
    packet.c
    peer.c
    protocol.c
)

# Platform-specific source files
if(WIN32)
    list(APPEND ENET_SOURCES win32.c)
else()
    list(APPEND ENET_SOURCES unix.c)
endif()

# Create the ENet library
add_library(enet STATIC ${ENET_SOURCES})

# Include directories
target_include_directories(enet PUBLIC 
    $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/include>
    $<INSTALL_INTERFACE:include>
)

# Platform-specific definitions and libraries
if(WIN32)
    target_compile_definitions(enet PRIVATE HAS_FCNTL=0 HAS_POLL=0 HAS_GETNAMEINFO=0 HAS_GETADDRINFO=0 HAS_GETHOSTBYNAME_R=0 HAS_GETHOSTBYADDR_R=0 HAS_INET_PTON=0 HAS_INET_NTOP=0 HAS_MSGHDR=0 HAS_SOCKLEN_T=0)
    target_link_libraries(enet ws2_32 winmm)
else()
    # Linux/Unix specific settings
    target_compile_definitions(enet PRIVATE HAS_FCNTL=1 HAS_POLL=1 HAS_GETNAMEINFO=1 HAS_GETADDRINFO=1 HAS_GETHOSTBYNAME_R=1 HAS_GETHOSTBYADDR_R=1 HAS_INET_PTON=1 HAS_INET_NTOP=1 HAS_MSGHDR=1 HAS_SOCKLEN_T=1)
endif()

# Set properties
set_target_properties(enet PROPERTIES
    C_STANDARD 99
    POSITION_INDEPENDENT_CODE ON
)
