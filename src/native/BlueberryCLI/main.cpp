#include <windows.h>
#include <ShlObj.h>
#include <string>
#include <vector>
#include <iostream>
#include <filesystem>
#include "../BlueberryCore/NamespaceManager.h"

using namespace blueberry;
namespace fs = std::filesystem;

static void PrintUsage() {
    std::wcout << L"BlueberryCLI commands:\n"
               << L"  create [--name <name>] [--base <dir>]\n"
               << L"  list [--base <dir>]\n"
               << L"  delete --ns <id> [--base <dir>]\n"
               << L"  start --ns <id> [--base <dir>] -- <exe> [args...]\n"
               << L"  shell --ns <id> [--base <dir>]\n";
}

static std::wstring GetDefaultBase() {
    wchar_t path[MAX_PATH];
    SHGetFolderPathW(nullptr, CSIDL_LOCAL_APPDATA, nullptr, SHGFP_TYPE_CURRENT, path);
    fs::path p = fs::path(path) / L"Blueberry";
    return p.wstring();
}

int wmain(int argc, wchar_t** argv) {
    if (argc < 2) { PrintUsage(); return 1; }
    std::wstring cmd = argv[1];

    std::wstring base = GetDefaultBase();

    auto nextArg = [&](int& i) -> std::wstring { if (i+1 < argc) return argv[++i]; return L""; };

    try {
        if (cmd == L"create") {
            NamespaceConfig cfg{};
            cfg.baseDir = base;
            for (int i=2; i<argc; ++i) {
                std::wstring a = argv[i];
                if (a == L"--name") cfg.name = nextArg(i);
                else if (a == L"--base") cfg.baseDir = nextArg(i);
                else { /* ignore */ }
            }
            auto ns = NamespaceManager::CreateNamespace(cfg);
            std::wcout << L"Created namespace:\n  id=" << ns.id << L"\n  name=" << ns.name << L"\n  root=" << ns.rootDir << L"\n";
            return 0;
        }
        if (cmd == L"list") {
            for (int i=2; i<argc; ++i) {
                std::wstring a = argv[i];
                if (a == L"--base") base = nextArg(i);
            }
            auto list = NamespaceManager::ListNamespaces(base);
            for (auto& ns : list) {
                std::wcout << ns.id << L"\t" << ns.name << L"\t" << ns.rootDir << L"\n";
            }
            return 0;
        }
        if (cmd == L"delete") {
            std::wstring id;
            for (int i=2; i<argc; ++i) {
                std::wstring a = argv[i];
                if (a == L"--ns") id = nextArg(i);
                else if (a == L"--base") base = nextArg(i);
            }
            if (id.empty()) { PrintUsage(); return 2; }
            NamespaceManager::DeleteNamespace(base, id);
            std::wcout << L"Deleted " << id << L"\n";
            return 0;
        }
        if (cmd == L"start") {
            std::wstring id;
            int sep = -1;
            for (int i=2; i<argc; ++i) {
                std::wstring a = argv[i];
                if (a == L"--ns") id = nextArg(i);
                else if (a == L"--base") base = nextArg(i);
                else if (a == L"--") { sep = i; break; }
            }
            if (id.empty() || sep < 0 || sep+1 >= argc) { PrintUsage(); return 2; }
            auto list = NamespaceManager::ListNamespaces(base);
            NamespaceInfo ns{}; bool found=false;
            for (auto& n : list) if (n.id == id) { ns = n; found=true; break; }
            if (!found) { std::wcerr << L"Namespace not found\n"; return 3; }
            StartOptions so{};
            so.filePath = argv[sep+1];
            std::wstring args;
            for (int i=sep+2; i<argc; ++i) { args += argv[i]; if (i+1<argc) args += L" "; }
            so.arguments = args;
            auto pid = NamespaceManager::StartProcessInNamespace(ns, so);
            std::wcout << L"Started PID " << pid << L"\n";
            return 0;
        }
        if (cmd == L"shell") {
            std::wstring id;
            for (int i=2; i<argc; ++i) {
                std::wstring a = argv[i];
                if (a == L"--ns") id = nextArg(i);
                else if (a == L"--base") base = nextArg(i);
            }
            if (id.empty()) { PrintUsage(); return 2; }
            auto list = NamespaceManager::ListNamespaces(base);
            NamespaceInfo ns{}; bool found=false;
            for (auto& n : list) if (n.id == id) { ns = n; found=true; break; }
            if (!found) { std::wcerr << L"Namespace not found\n"; return 3; }
            StartOptions so{};
            so.filePath = L"powershell.exe";
            so.arguments = L"-NoLogo";
            so.newConsole = true;
            NamespaceManager::StartProcessInNamespace(ns, so);
            return 0;
        }
        PrintUsage();
        return 1;
    } catch (const std::exception& ex) {
        std::wcerr << L"Error: " << ex.what() << L"\n";
        return 100;
    }
}
