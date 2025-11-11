#pragma once
#include <windows.h>
#include <fltUser.h>
#include <string>
#include <vector>
#include <memory>
#include <map>
#include <mutex>

namespace blueberry {

class FileSystemFilter {
public:
    // Represents a path mapping rule
    struct PathMapping {
        std::wstring virtualPath;  // The path that will be visible to the process
        std::wstring realPath;     // The actual path on disk
        bool readOnly;             // If true, writes to this path will be denied
    };

    // Initialize the filesystem filter
    static bool Initialize();
    
    // Shut down the filesystem filter
    static void Shutdown();
    
    // Add a path mapping for a namespace
    static bool AddNamespaceMapping(
        const std::wstring& namespaceId,
        const std::wstring& virtualRoot,
        const std::wstring& realRoot,
        bool readOnly = false);
        
    // Remove all mappings for a namespace
    static bool RemoveNamespaceMappings(const std::wstring& namespaceId);
    
    // Check if a path should be virtualized for a process
    static bool ShouldVirtualizePath(DWORD processId, const std::wstring& path);
    
    // Get the real path for a virtual path
    static std::wstring GetRealPath(DWORD processId, const std::wstring& virtualPath);
    
    // Check if a process is in a namespace
    static bool IsProcessInNamespace(DWORD processId, const std::wstring& namespaceId);
    
    // Add a process to a namespace
    static bool AddProcessToNamespace(DWORD processId, const std::wstring& namespaceId);
    
    // Remove a process from all namespaces
    static bool RemoveProcess(DWORD processId);

private:
    // Prevent instantiation
    FileSystemFilter() = delete;
    ~FileSystemFilter() = delete;
    
    // Internal data structures
    struct NamespaceData {
        std::wstring id;
        std::wstring virtualRoot;
        std::wstring realRoot;
        bool readOnly;
    };
    
    // Process to namespace mapping
    static std::map<DWORD, std::wstring> s_processNamespaces;
    static std::mutex s_processMutex;
    
    // Namespace to data mapping
    static std::map<std::wstring, NamespaceData> s_namespaceData;
    static std::mutex s_namespaceMutex;
    
    // Filter port for communication with the minifilter driver
    static HANDLE s_filterPort;
    static bool s_initialized;
    
    // Helper functions
    static bool ConnectToFilter();
    static void DisconnectFromFilter();
    static bool SendCommandToFilter(const void* input, DWORD inSize, void* output, DWORD outSize);
};

} // namespace blueberry
