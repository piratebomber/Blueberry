#pragma once
#include <windows.h>
#include <string>
#include <vector>
#include <sstream>

namespace blueberry::ProcessUtils {

// Builds a UNICODE environment block suitable for CreateProcessW when CREATE_UNICODE_ENVIRONMENT is set.
// Merges current process env with provided maps; last provider wins on conflict.
inline std::wstring BuildEnvironmentBlock(
    const std::vector<std::pair<std::wstring, std::wstring>>& defaults,
    const std::vector<std::pair<std::wstring, std::wstring>>& extras) {

    // Get current env as a multistring
    std::wstring result;
    LPWCH env = GetEnvironmentStringsW();
    if (env) {
        // Copy existing block
        for (LPWCH p = env; *p; ) {
            size_t len = wcslen(p);
            result.append(p, p + len + 1);
            p += len + 1;
        }
        FreeEnvironmentStringsW(env);
    }

    auto appendKV = [&](const std::wstring& k, const std::wstring& v) {
        std::wstring kv = k + L"=" + v;
        result.append(kv);
        result.push_back(L'\0');
    };

    for (auto& kv : defaults) appendKV(kv.first, kv.second);
    for (auto& kv : extras) appendKV(kv.first, kv.second);

    // Double null terminate
    result.push_back(L'\0');
    return result;
}

} // namespace blueberry::ProcessUtils
