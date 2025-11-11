#include "FileSystemFilter.h"
#include <algorithm>
#include <sstream>
#include <iomanip>
#include <AclAPI.h>
#include <sddl.h>

// Define the control code for our filter driver
#define BLUEBERRY_ADD_MAPPING     CTL_CODE(FILE_DEVICE_UNKNOWN, 0x800, METHOD_BUFFERED, FILE_ANY_ACCESS)
#define BLUEBERRY_REMOVE_MAPPING  CTL_CODE(FILE_DEVICE_UNKNOWN, 0x801, METHOD_BUFFERED, FILE_ANY_ACCESS)
#define BLUEBERRY_ADD_PROCESS     CTL_CODE(FILE_DEVICE_UNKNOWN, 0x802, METHOD_BUFFERED, FILE_ANY_ACCESS)
#define BLUEBERRY_REMOVE_PROCESS  CTL_CODE(FILE_DEVICE_UNKNOWN, 0x803, METHOD_BUFFERED, FILE_ANY_ACCESS)

// Structure for filter communication
#pragma pack(push, 1)
struct FilterCommand {
    DWORD command;
    DWORD processId;
    wchar_t namespaceId[64];
    wchar_t path1[MAX_PATH];
    wchar_t path2[MAX_PATH];
    DWORD flags;
};
#pragma pack(pop)

namespace blueberry {

// Static member initialization
std::map<DWORD, std::wstring> FileSystemFilter::s_processNamespaces;
std::mutex FileSystemFilter::s_processMutex;
std::map<std::wstring, FileSystemFilter::NamespaceData> FileSystemFilter::s_namespaceData;
std::mutex FileSystemFilter::s_namespaceMutex;
HANDLE FileSystemFilter::s_filterPort = INVALID_HANDLE_VALUE;
bool FileSystemFilter::s_initialized = false;

bool FileSystemFilter::Initialize() {
    if (s_initialized) {
        return true;
    }
    
    // In a real implementation, we would load and start the minifilter driver here
    // For now, we'll just simulate the connection
    s_initialized = ConnectToFilter();
    return s_initialized;
}

void FileSystemFilter::Shutdown() {
    if (!s_initialized) {
        return;
    }
    
    DisconnectFromFilter();
    s_initialized = false;
}

bool FileSystemFilter::ConnectToFilter() {
    // In a real implementation, this would connect to the minifilter driver
    // For now, we'll just simulate a successful connection
    return true;
}

void FileSystemFilter::DisconnectFromFilter() {
    // In a real implementation, this would disconnect from the minifilter driver
}

bool FileSystemFilter::SendCommandToFilter(const void* input, DWORD inSize, void* output, DWORD outSize) {
    if (!s_initialized) {
        return false;
    }
    
    // In a real implementation, this would send a command to the minifilter driver
    // and wait for a response
    return true;
}

bool FileSystemFilter::AddNamespaceMapping(
    const std::wstring& namespaceId,
    const std::wstring& virtualRoot,
    const std::wstring& realRoot,
    bool readOnly) {
    
    std::lock_guard<std::mutex> lock(s_namespaceMutex);
    
    // Add to our local mapping
    NamespaceData data{
        .id = namespaceId,
        .virtualRoot = virtualRoot,
        .realRoot = realRoot,
        .readOnly = readOnly
    };
    
    s_namespaceData[namespaceId] = data;
    
    // Send command to filter driver
    FilterCommand cmd{};
    cmd.command = BLUEBERRY_ADD_MAPPING;
    wcscpy_s(cmd.namespaceId, namespaceId.c_str());
    wcscpy_s(cmd.path1, virtualRoot.c_str());
    wcscpy_s(cmd.path2, realRoot.c_str());
    cmd.flags = readOnly ? 1 : 0;
    
    return SendCommandToFilter(&cmd, sizeof(cmd), nullptr, 0);
}

bool FileSystemFilter::RemoveNamespaceMappings(const std::wstring& namespaceId) {
    std::lock_guard<std::mutex> lock(s_namespaceMutex);
    
    // Remove from our local mapping
    s_namespaceData.erase(namespaceId);
    
    // Send command to filter driver
    FilterCommand cmd{};
    cmd.command = BLUEBERRY_REMOVE_MAPPING;
    wcscpy_s(cmd.namespaceId, namespaceId.c_str());
    
    return SendCommandToFilter(&cmd, sizeof(cmd), nullptr, 0);
}

bool FileSystemFilter::ShouldVirtualizePath(DWORD processId, const std::wstring& path) {
    std::lock_guard<std::mutex> lock(s_processMutex);
    auto it = s_processNamespaces.find(processId);
    if (it == s_processNamespaces.end()) {
        return false;
    }
    
    std::wstring namespaceId = it->second;
    
    std::lock_guard<std::mutex> nsLock(s_namespaceMutex);
    auto nsIt = s_namespaceData.find(namespaceId);
    if (nsIt == s_namespaceData.end()) {
        return false;
    }
    
    // Check if the path starts with our virtual root
    const std::wstring& virtualRoot = nsIt->second.virtualRoot;
    return _wcsnicmp(path.c_str(), virtualRoot.c_str(), virtualRoot.length()) == 0;
}

std::wstring FileSystemFilter::GetRealPath(DWORD processId, const std::wstring& virtualPath) {
    std::lock_guard<std::mutex> lock(s_processMutex);
    auto it = s_processNamespaces.find(processId);
    if (it == s_processNamespaces.end()) {
        return virtualPath; // No mapping, return original path
    }
    
    std::wstring namespaceId = it->second;
    
    std::lock_guard<std::mutex> nsLock(s_namespaceMutex);
    auto nsIt = s_namespaceData.find(namespaceId);
    if (nsIt == s_namespaceData.end()) {
        return virtualPath; // No namespace data, return original path
    }
    
    const NamespaceData& data = nsIt->second;
    
    // If the path starts with our virtual root, replace it with the real root
    if (_wcsnicmp(virtualPath.c_str(), data.virtualRoot.c_str(), data.virtualRoot.length()) == 0) {
        std::wstring relPath = virtualPath.substr(data.virtualRoot.length());
        return data.realRoot + relPath;
    }
    
    return virtualPath;
}

bool FileSystemFilter::IsProcessInNamespace(DWORD processId, const std::wstring& namespaceId) {
    std::lock_guard<std::mutex> lock(s_processMutex);
    auto it = s_processNamespaces.find(processId);
    return it != s_processNamespaces.end() && it->second == namespaceId;
}

bool FileSystemFilter::AddProcessToNamespace(DWORD processId, const std::wstring& namespaceId) {
    std::lock_guard<std::mutex> lock(s_processMutex);
    
    // Add to our local mapping
    s_processNamespaces[processId] = namespaceId;
    
    // Send command to filter driver
    FilterCommand cmd{};
    cmd.command = BLUEBERRY_ADD_PROCESS;
    cmd.processId = processId;
    wcscpy_s(cmd.namespaceId, namespaceId.c_str());
    
    return SendCommandToFilter(&cmd, sizeof(cmd), nullptr, 0);
}

bool FileSystemFilter::RemoveProcess(DWORD processId) {
    std::lock_guard<std::mutex> lock(s_processMutex);
    
    // Remove from our local mapping
    s_processNamespaces.erase(processId);
    
    // Send command to filter driver
    FilterCommand cmd{};
    cmd.command = BLUEBERRY_REMOVE_PROCESS;
    cmd.processId = processId;
    
    return SendCommandToFilter(&cmd, sizeof(cmd), nullptr, 0);
}

} // namespace blueberry
