add_library(BlueberryCore STATIC
    NamespaceManager.cpp
    RegistryUtils.cpp
    ProcessUtils.cpp
    JobUtils.cpp
    TokenUtils.cpp
    NetworkPolicy.cpp
    FileSystemFilter.cpp
)

target_include_directories(BlueberryCore PUBLIC ${CMAKE_CURRENT_SOURCE_DIR})

# Link required libraries
# advapi32: Security, registry, and system functions
# userenv: User environment functions
# fwpuclnt: Windows Filtering Platform
# rpcrt4: RPC runtime
# crypt32: Cryptographic API
# iphlpapi: IP Helper API
# ws2_32: Windows Sockets
# fltLib: File system filter manager
# ole32: OLE (for some COM functionality)
# oleaut32: OLE Automation
target_link_libraries(BlueberryCore PUBLIC 
    advapi32 
    userenv 
    fwpuclnt 
    rpcrt4 
    crypt32 
    iphlpapi 
    ws2_32
    fltLib.lib
    ole32
    oleaut32
)

# Add definitions for Windows 10 features
if(WIN32)
    target_compile_definitions(BlueberryCore PRIVATE 
        _WIN32_WINNT=0x0A00  # Windows 10
        WINVER=0x0A00        # Windows 10
        NTDDI_VERSION=0x0A000000  # Windows 10
    )
    
    # Enable C++17 features
    set_property(TARGET BlueberryCore PROPERTY CXX_STANDARD 17)
    set_property(TARGET BlueberryCore PROPERTY CXX_STANDARD_REQUIRED ON)
    set_property(TARGET BlueberryCore PROPERTY CXX_EXTENSIONS OFF)
endif()