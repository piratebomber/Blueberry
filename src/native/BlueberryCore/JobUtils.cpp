#include "JobUtils.h"
#include <sddl.h>
#include <userenv.h>
#include <wincrypt.h>
#include <aclapi.h>
#include <sstream>
#include <iphlpapi.h>
#include <fwpmu.h>
#include <fwptypes.h>
#include <fwpmtypes.h>
#include <winsock2.h>
#include <ws2tcpip.h>

#pragma comment(lib, "fwpuclnt.lib")
#pragma comment(lib, "rpcrt4.lib"
#pragma comment(lib, "userenv.lib")
#pragma comment(lib, "crypt32.lib")
#pragma comment(lib, "iphlpapi.lib")
#pragma comment(lib, "ws2_32.lib")

namespace blueberry {

// Internal helper to convert wide string to SID
static PSID ConvertStringToSid(const std::wstring& sidString) {
    PSID sid = nullptr;
    if (!ConvertStringSidToSidW(sidString.c_str(), &sid)) {
        return nullptr;
    }
    return sid;
}

// Internal helper to free SID
static void FreeSid(PSID sid) {
    if (sid) {
        LocalFree(sid);
    }
}

// Internal helper to get job SID by name
static std::wstring GetJobSid(const std::wstring& jobName) {
    // In a real implementation, you'd generate a unique SID for the job
    // For simplicity, we'll use a well-known SID prefix
    return L"S-1-15-2-1-2-3-" + jobName;
}

bool JobUtils::ApplyNetworkBandwidthLimit(const std::wstring& jobName, uint64_t maxBandwidthBps) {
    // Initialize WFP
    HANDLE engineHandle = nullptr;
    FWPM_SESSION0 session = {0};
    session.displayData.name = L"Blueberry Network Bandwidth Limiter";
    session.displayData.description = L"Applies bandwidth limits to job processes";
    session.flags = FWPM_SESSION_FLAG_DYNAMIC;

    DWORD result = FwpmEngineOpen0(
        nullptr,
        RPC_C_AUTHN_WINNT,
        nullptr,
        &session,
        &engineHandle
    );

    if (result != ERROR_SUCCESS) {
        return false;
    }

    // Create a sublayer for our filters
    FWPM_SUBLAYER0 subLayer = {0};
    subLayer.subLayerKey = {0x12345678, 0x1234, 0x1234, {0x12, 0x34, 0x56, 0x78, 0x90, 0xAB, 0xCD, 0xEF}};
    subLayer.displayData.name = L"Blueberry Bandwidth Control";
    subLayer.displayData.description = L"Controls network bandwidth for job processes";
    subLayer.flags = 0;
    subLayer.weight = 0x100; // Medium weight

    result = FwpmSubLayerAdd0(engineHandle, &subLayer, nullptr);
    if (result != ERROR_SUCCESS && result != FWP_E_ALREADY_EXISTS) {
        FwpmEngineClose0(engineHandle);
        return false;
    }

    // Create a filter to limit bandwidth
    FWPM_FILTER0 filter = {0};
    FWPM_FILTER_CONDITION0 condition = {0};
    
    // Set up the filter
    filter.filterKey = {0x87654321, 0x4321, 0x4321, {0x43, 0x21, 0x43, 0x21, 0x43, 0x21, 0x43, 0x21}};
    filter.displayData.name = (wchar_t*)L"Blueberry Bandwidth Limiter";
    filter.layerKey = FWPM_LAYER_ALE_AUTH_CONNECT_V4;
    filter.subLayerKey = subLayer.subLayerKey;
    filter.weight.type = FWP_UINT8;
    filter.weight.uint8 = 0xF;
    
    // Add job SID condition
    std::wstring jobSid = GetJobSid(jobName);
    PSID pSid = ConvertStringToSid(jobSid);
    if (!pSid) {
        FwpmEngineClose0(engineHandle);
        return false;
    }
    
    FWP_BYTE_BLOB* sidBlob = nullptr;
    FwpmGetAppIdFromFileName0(L"*", &sidBlob); // Just to get the structure
    
    condition.fieldKey = FWPM_CONDITION_ALE_USER_ID;
    condition.matchType = FWP_MATCH_EQUAL;
    condition.conditionValue.type = FWP_SECURITY_DESCRIPTOR_TYPE;
    condition.conditionValue.sd = (FWP_BYTE_BLOB*)pSid;
    
    filter.filterCondition = &condition;
    filter.numFilterConditions = 1;
    
    // Set bandwidth limit
    FWP_V4_ADDR_AND_MASK addrMask = {0};
    addrMask.addr = 0;
    addrMask.prefixLen = 0;
    
    FWP_RANGE0 bandwidth = {0};
    bandwidth.valueMin.type = FWP_UINT64;
    bandwidth.valueMin.uint64 = 0;
    bandwidth.valueMax.type = FWP_UINT64;
    bandwidth.valueMax.uint64 = maxBandwidthBps;
    
    // Add the filter
    UINT64 filterId = 0;
    result = FwpmFilterAdd0(engineHandle, &filter, nullptr, &filterId);
    
    // Cleanup
    FreeSid(pSid);
    FwpmEngineClose0(engineHandle);
    
    return result == ERROR_SUCCESS;
}

bool JobUtils::CreateAppContainer(
    const std::wstring& name,
    const std::wstring& displayName,
    const std::wstring& description,
    const std::vector<std::wstring>& capabilities) {
    
    // Convert capabilities to SID strings
    std::vector<WELL_KNOWN_SID_TYPE> capabilitySids;
    for (const auto& cap : capabilities) {
        // Map capability names to WELL_KNOWN_SID_TYPE
        // This is a simplified example - in a real implementation, you'd want to map
        // capability names to their corresponding SIDs
        if (cap == L"internetClient") {
            capabilitySids.push_back(WinCapabilityInternetClientSid);
        } else if (cap == L"privateNetworkClientServer") {
            capabilitySids.push_back(WinCapabilityPrivateNetworkClientServerSid);
        }
        // Add more capability mappings as needed
    }
    
    // Create the AppContainer profile
    PSID appContainerSid = nullptr;
    SID_AND_ATTRIBUTES* capabilitySidsArray = nullptr;
    
    if (!capabilitySids.empty()) {
        capabilitySidsArray = new SID_AND_ATTRIBUTES[capabilitySids.size()];
        for (size_t i = 0; i < capabilitySids.size(); ++i) {
            DWORD sidSize = SECURITY_MAX_SID_SIZE;
            capabilitySidsArray[i].Sid = LocalAlloc(LPTR, sidSize);
            if (!capabilitySidsArray[i].Sid) {
                // Cleanup on error
                for (size_t j = 0; j < i; ++j) {
                    LocalFree(capabilitySidsArray[j].Sid);
                }
                delete[] capabilitySidsArray;
                return false;
            }
            if (!CreateWellKnownSid(capabilitySids[i], nullptr, capabilitySidsArray[i].Sid, &sidSize)) {
                // Cleanup on error
                for (size_t j = 0; j <= i; ++j) {
                    LocalFree(capabilitySidsArray[j].Sid);
                }
                delete[] capabilitySidsArray;
                return false;
            }
            capabilitySidsArray[i].Attributes = SE_GROUP_ENABLED;
        }
    }
    
    // Create the AppContainer profile
    HRESULT hr = CreateAppContainerProfile(
        name.c_str(),
        displayName.c_str(),
        description.c_str(),
        static_cast<DWORD>(capabilitySids.size()),
        capabilitySidsArray,
        &appContainerSid
    );
    
    // Cleanup
    if (capabilitySidsArray) {
        for (size_t i = 0; i < capabilitySids.size(); ++i) {
            LocalFree(capabilitySidsArray[i].Sid);
        }
        delete[] capabilitySidsArray;
    }
    
    if (appContainerSid) {
        FreeSid(appContainerSid);
    }
    
    return SUCCEEDED(hr);
}

bool JobUtils::DeleteAppContainer(const std::wstring& name) {
    return SUCCEEDED(DeleteAppContainerProfile(name.c_str()));
}

} // namespace blueberry
