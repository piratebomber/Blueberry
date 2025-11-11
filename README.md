# Blueberry

Blueberry is an experimental Windows project that brings Linux-like namespace concepts to Windows using supported primitives:

- Process/resource isolation via Job Objects and restricted tokens
- Optional registry redirection for per-namespace HKCU using RegOverridePredefKey
- Per-namespace base directory and temp paths
- CLI, PowerShell module, and a WPF UI for orchestration
- Kernel driver skeleton (for future filesystem and advanced isolation work)

Warning: This is a proof-of-concept. Full Linux parity (e.g., complete PID/NET/MNT namespaces) requires deep kernel work and/or Windows container/Hyper-V features. This repo scaffolds the system and implements user-mode isolation building blocks with room to extend.

## Layout

- `src/native/BlueberryCore` – C++ library that implements namespace creation and process launch in a namespace
- `src/native/BlueberryCLI` – CLI that exposes core features
- `src/dotnet/Blueberry.UI` – WPF UI for managing namespaces
- `scripts/Blueberry.psm1` – PowerShell module for scripting
- `drivers/BlueberryDrv` – KMDF driver skeleton (not built by default)

## Build (native)

- Prereqs: CMake 3.20+, Visual Studio with Desktop development with C++
- Configure + build:
  - PowerShell: `./build.ps1 -Configuration Release`

## Run

- CLI examples:
  - Create a namespace: `out/bin/BlueberryCLI.exe create --name demo`
  - List namespaces: `out/bin/BlueberryCLI.exe list`
  - Start process: `out/bin/BlueberryCLI.exe start --ns <id> -- cmd.exe /k ver`
  - Shell: `out/bin/BlueberryCLI.exe shell --ns <id>`

- PowerShell Module:
  - `Import-Module ./scripts/Blueberry.psm1`
  - `New-BlueberryNamespace -Name demo`
  - `Get-BlueberryNamespace`
  - `Start-BlueberryProcess -NamespaceId <id> -FilePath powershell.exe -ArgumentList '-NoLogo'`

## Notes

- Registry isolation redirects HKCU for the process tree to a dedicated subtree; it does not create a separate hive file by default. This is intentional to avoid requiring SeRestorePrivilege/SeBackupPrivilege.
- Filesystem isolation is modeled via per-namespace base directories and environment; complete path virtualization would require a minifilter or container/silo; the driver skeleton is provided for future work.
- Network isolation is not implemented; consider Windows containers/Hyper-V/WFP for real isolation.

## Driver

See `drivers/BlueberryDrv/README.md` for notes. Building drivers requires the Windows Driver Kit (WDK).