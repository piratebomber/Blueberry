#pragma once
#include <windows.h>
#include <string>
#include <memory>
#include <optional>
#include "NamespaceManager.h"

namespace blueberry::detail {
    struct HandleCloser { 
        void operator()(HANDLE h) const { 
            if (h) CloseHandle(h); 
        } 
    };
}

namespace blueberry {

using unique_handle = std::unique_ptr<std::remove_pointer<HANDLE>::type, detail::HandleCloser>;

class JobUtils {
public:
    // Creates a job object with the specified name and applies resource limits
    static unique_handle CreateJobWithLimits(
        const std::wstring& name,
        const ResourceLimits& limits) {
        
        HANDLE hJob = CreateJobObjectW(nullptr, name.c_str());
        if (!hJob) return unique_handle(nullptr);
        
        JOBOBJECT_EXTENDED_LIMIT_INFORMATION extInfo{};
        extInfo.BasicLimitInformation.LimitFlags = JOB_OBJECT_LIMIT_KILL_ON_JOB_CLOSE;
        
        // Apply memory limits if specified
        if (limits.maxMemoryBytes.has_value()) {
            extInfo.ProcessMemoryLimit = limits.maxMemoryBytes.value();
            extInfo.BasicLimitInformation.LimitFlags |= JOB_OBJECT_LIMIT_PROCESS_MEMORY;
        }
        
        // Apply process count limit if specified
        if (limits.maxProcesses.has_value()) {
            extInfo.BasicLimitInformation.ActiveProcessLimit = static_cast<DWORD>(limits.maxProcesses.value());
            extInfo.BasicLimitInformation.LimitFlags |= JOB_OBJECT_LIMIT_ACTIVE_PROCESS;
        }
        
        // Apply CPU rate limit if specified
        if (limits.cpuRate.has_value()) {
            extInfo.BasicLimitInformation.LimitFlags |= JOB_OBJECT_LIMIT_CPU_RATE_CONTROL;
            extInfo.CpuRateControlHeader.Revision = JOB_OBJECT_CPU_RATE_CONTROL_V1;
            extInfo.CpuRateControlHeader.Size = sizeof(JOBOBJECT_CPU_RATE_CONTROL_INFORMATION);
            extInfo.CpuRateControlHeader.ControlFlags = 
                JOB_OBJECT_CPU_RATE_CONTROL_ENABLE | 
                JOB_OBJECT_CPU_RATE_CONTROL_HARD_CAP;
            extInfo.CpuRate = static_cast<DWORD>(limits.cpuRate.value());
        }
        
        if (!SetInformationJobObject(hJob, JobObjectExtendedLimitInformation, &extInfo, sizeof(extInfo))) {
            CloseHandle(hJob);
            return unique_handle(nullptr);
        }
        
        // Set UI restrictions
        JOBOBJECT_BASIC_UI_RESTRICTIONS uiRestrictions{};
        uiRestrictions.UIRestrictionsClass = 
            JOB_OBJECT_UILIMIT_DESKTOP |
            JOB_OBJECT_UILIMIT_DISPLAYSETTINGS |
            JOB_OBJECT_UILIMIT_EXITWINDOWS |
            JOB_OBJECT_UILIMIT_GLOBALATOMS |
            JOB_OBJECT_UILIMIT_HANDLES |
            JOB_OBJECT_UILIMIT_READCLIPBOARD |
            JOB_OBJECT_UILIMIT_SYSTEMPARAMETERS |
            JOB_OBJECT_UILIMIT_WRITECLIPBOARD;
            
        SetInformationJobObject(hJob, JobObjectBasicUIRestrictions, &uiRestrictions, sizeof(uiRestrictions));
        
        return unique_handle(hJob);
    }
    
    // Backward compatibility
    static unique_handle CreateJobWithKillOnClose(const std::wstring& name) {
        ResourceLimits limits;
        return CreateJobWithLimits(name, limits);
    }
    
    // Applies network bandwidth limit using Windows Filtering Platform (WFP)
    static bool ApplyNetworkBandwidthLimit(const std::wstring& jobName, uint64_t maxBandwidthBps);
    
    // Creates an AppContainer for process isolation
    static bool CreateAppContainer(
        const std::wstring& name,
        const std::wstring& displayName,
        const std::wstring& description,
        const std::vector<std::wstring>& capabilities);
        
    // Deletes an AppContainer
    static bool DeleteAppContainer(const std::wstring& name);
};

} // namespace blueberry
