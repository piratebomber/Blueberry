#pragma once
#include <windows.h>
#include <string>

namespace blueberry::RegistryUtils {

// Creates/opens HKCU\Software\Blueberry\Namespaces\{id}\HKCU and returns a handle.
inline bool OpenOrCreateNamespaceHKCU(const std::wstring& id, HKEY& out) {
    HKEY hBase = nullptr;
    if (RegCreateKeyExW(HKEY_CURRENT_USER, L"Software\\Blueberry\\Namespaces", 0, nullptr, 0, KEY_ALL_ACCESS, nullptr, &hBase, nullptr) != ERROR_SUCCESS) return false;
    HKEY hNs = nullptr;
    std::wstring sub = id + L"\\HKCU";
    LONG r = RegCreateKeyExW(hBase, sub.c_str(), 0, nullptr, 0, KEY_ALL_ACCESS, nullptr, &hNs, nullptr);
    RegCloseKey(hBase);
    if (r != ERROR_SUCCESS) return false;
    out = hNs; // caller closes via RegOverrideGuard
    return true;
}

} // namespace blueberry::RegistryUtils

class RegOverrideGuard {
    HKEY _target{nullptr};
    HKEY _override{nullptr};
    bool _active{false};
public:
    void Activate(HKEY target, HKEY overrideKey) {
        if (_active) return;
        if (RegOverridePredefKey(target, overrideKey) == ERROR_SUCCESS) {
            _target = target;
            _override = overrideKey; // do not close until deactivation
            _active = true;
        } else {
            RegCloseKey(overrideKey);
        }
    }
    ~RegOverrideGuard() {
        if (_active) {
            RegOverridePredefKey(_target, nullptr);
            RegCloseKey(_override);
        }
    }
};
