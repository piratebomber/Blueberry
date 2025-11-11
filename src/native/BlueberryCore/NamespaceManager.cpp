#include "NamespaceManager.h"
#include "RegistryUtils.h"
#include "ProcessUtils.h"
#include "JobUtils.h"

#include <windows.h>
#include <userenv.h>
#include <shlwapi.h>
#include <strsafe.h>
#include <filesystem>
#include <fstream>
#include <sstream>
#include <rpc.h>
#include <stdexcept>

#pragma comment(lib, "Rpcrt4.lib")

namespace fs = std::filesystem;

namespace blueberry {

static void WriteText(const fs::path& path, const std::wstring& text) {
    std::wofstream f(path);
    f << text;
}

std::wstring NamespaceManager::GenerateId() {
    UUID uuid{};
    UuidCreate(&uuid);
    RPC_WSTR str{nullptr};
    UuidToStringW(&uuid, &str);
    std::wstring w((wchar_t*)str);
    RpcStringFreeW(&str);
    for (auto& ch : w) if (ch == L'{') ch = L'_'; // avoid braces in paths
    for (auto& ch : w) if (ch == L'}') ch = L'_';
    return w;
}

NamespaceInfo NamespaceManager::CreateNamespace(const NamespaceConfig& cfg) {
    fs::path base = cfg.baseDir;
    fs::create_directories(base);

    NamespaceInfo info{};
    info.id = GenerateId();
    info.name = cfg.name.empty() ? info.id : cfg.name;
    info.rootDir = (base / L"ns" / info.id).wstring();
    info.runtimeDir = (base / L"runtime" / info.id).wstring();

    fs::create_directories(info.rootDir);
    fs::create_directories(info.runtimeDir);
    fs::create_directories(base / L"ns");

    // Persist minimal metadata (simple INI-like format)
    fs::path meta = fs::path(info.rootDir) / L"ns.meta";
    std::wstringstream ss;
    ss << L"id=" << info.id << L"\n";
    ss << L"name=" << info.name << L"\n";
    ss << L"rootDir=" << info.rootDir << L"\n";
    ss << L"runtimeDir=" << info.runtimeDir << L"\n";
    WriteText(meta, ss.str());

    return info;
}

std::vector<NamespaceInfo> NamespaceManager::ListNamespaces(const std::wstring& baseDir) {
    std::vector<NamespaceInfo> out;
    fs::path base(baseDir);
    fs::path nsRoot = base / L"ns";
    if (!fs::exists(nsRoot)) return out;

    for (auto& p : fs::directory_iterator(nsRoot)) {
        if (!p.is_directory()) continue;
        NamespaceInfo info{};
        info.id = p.path().filename().wstring();
        info.rootDir = p.path().wstring();
        fs::path meta = p.path() / L"ns.meta";
        if (fs::exists(meta)) {
            std::wifstream f(meta);
            std::wstring line;
            while (std::getline(f, line)) {
                auto pos = line.find(L'=');
                if (pos == std::wstring::npos) continue;
                auto k = line.substr(0, pos);
                auto v = line.substr(pos + 1);
                if (k == L"name") info.name = v;
                if (k == L"runtimeDir") info.runtimeDir = v;
            }
        }
        if (info.runtimeDir.empty()) info.runtimeDir = (base / L"runtime" / info.id).wstring();
        if (info.name.empty()) info.name = info.id;
        out.push_back(info);
    }
    return out;
}

void NamespaceManager::DeleteNamespace(const std::wstring& baseDir, const std::wstring& id) {
    fs::path base(baseDir);
    fs::remove_all(base / L"ns" / id);
    fs::remove_all(base / L"runtime" / id);
}

unsigned long NamespaceManager::StartProcessInNamespace(
    const NamespaceInfo& ns,
    const StartOptions& opts) {

    // Ensure runtime exists
    fs::create_directories(ns.runtimeDir);

    // Create Job object (kill on close)
    auto hJob = JobUtils::CreateJobWithKillOnClose(L"Global\\Blueberry_" + ns.id);

    // Registry override (optional, per-process tree)
    RegOverrideGuard regGuard; // no-op unless activated
    HKEY hOverride = nullptr;
    if (RegistryUtils::OpenOrCreateNamespaceHKCU(ns.id, hOverride)) {
        regGuard.Activate(HKEY_CURRENT_USER, hOverride);
    }

    // Build environment: inherit + add BB vars
    std::wstring envBlock = ProcessUtils::BuildEnvironmentBlock({
        {L"BLUEBERRY_NS_ID", ns.id},
        {L"BLUEBERRY_NS_NAME", ns.name},
        {L"BLUEBERRY_NS_ROOT", ns.rootDir},
        {L"BLUEBERRY_NS_RUNTIME", ns.runtimeDir}
    }, opts.environment);

    std::wstring cmd = L"\"" + opts.filePath + L"\"";
    if (!opts.arguments.empty()) {
        cmd += L" ";
        cmd += opts.arguments;
    }

    STARTUPINFOW si{}; si.cb = sizeof(si);
    PROCESS_INFORMATION pi{};

    DWORD flags = CREATE_UNICODE_ENVIRONMENT;
    if (opts.newConsole) flags |= CREATE_NEW_CONSOLE;

    std::wstring cwd = opts.workingDir.value_or(ns.runtimeDir);

    if (!CreateProcessW(
        nullptr,
        cmd.data(),
        nullptr,
        nullptr,
        FALSE,
        flags,
        (LPVOID)envBlock.c_str(),
        cwd.c_str(),
        &si,
        &pi)) {
        throw std::runtime_error("CreateProcessW failed");
    }

    // Assign to job
    if (hJob) {
        AssignProcessToJobObject(hJob.get(), pi.hProcess);
    }

    // Close thread handle, return PID
    CloseHandle(pi.hThread);
    DWORD pid = GetProcessId(pi.hProcess);
    CloseHandle(pi.hProcess);
    return pid;
}

} // namespace blueberry
