#pragma once
#include <string>
#include <vector>
#include <optional>

namespace blueberry {

struct ResourceLimits {
    std::optional<size_t> maxMemoryBytes;      // Maximum working set size
    std::optional<size_t> maxProcesses;        // Maximum number of processes
    std::optional<size_t> cpuRate;             // CPU rate limit (1-10000 for 0.01% - 100%)
    std::optional<size_t> maxBandwidthBps;     // Network bandwidth limit in bytes/sec
};

struct IsolationSettings {
    bool useRestrictedToken{true};      // Use restricted token for process isolation
    bool useAppContainer{false};        // Use AppContainer for stronger isolation (Windows 8+)
    bool virtualizeFileSystem{true};    // Enable filesystem virtualization
    bool enableNetworkIsolation{false}; // Enable network isolation
    std::wstring appContainerName;      // Custom AppContainer name if enabled
    std::vector<std::wstring> allowedCapabilities; // AppContainer capabilities
};

struct NamespaceConfig {
    std::wstring name;                 // Friendly name
    std::wstring baseDir;              // Base directory for namespace data
    bool isolateRegistry{true};
    bool killOnJobClose{true};
    ResourceLimits resourceLimits;     // Resource constraints
    IsolationSettings isolation;       // Isolation settings
};

struct StartOptions {
    std::wstring filePath;
    std::wstring arguments; // raw args
    std::optional<std::wstring> workingDir; // default: namespace runtime dir
    std::vector<std::pair<std::wstring, std::wstring>> environment; // extra env
    bool newConsole{true};
};

struct NamespaceInfo {
    std::wstring id;          // GUID string
    std::wstring name;        // Friendly name
    std::wstring rootDir;     // Root folder for this namespace
    std::wstring runtimeDir;  // Runtime (temp)
};

class NamespaceManager {
public:
    static NamespaceInfo CreateNamespace(const NamespaceConfig& cfg);
    static std::vector<NamespaceInfo> ListNamespaces(const std::wstring& baseDir);
    static void DeleteNamespace(const std::wstring& baseDir, const std::wstring& id);

    static unsigned long StartProcessInNamespace(
        const NamespaceInfo& ns,
        const StartOptions& opts);

private:
    static std::wstring GenerateId();
};

} // namespace blueberry
