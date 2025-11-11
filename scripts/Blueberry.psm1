function New-BlueberryNamespace {
  [CmdletBinding()]
  param(
    [string]$Name,
    [string]$BaseDir
  )
  $exe = Join-Path (Join-Path $PSScriptRoot '..') 'out\bin\BlueberryCLI.exe'
  if (!(Test-Path $exe)) { throw "BlueberryCLI not found at $exe. Build first (./build.ps1)." }
  $args = @('create')
  if ($Name) { $args += @('--name', $Name) }
  if ($BaseDir) { $args += @('--base', $BaseDir) }
  & $exe @args
}

function Get-BlueberryNamespace {
  [CmdletBinding()]
  param([string]$BaseDir)
  $exe = Join-Path (Join-Path $PSScriptRoot '..') 'out\bin\BlueberryCLI.exe'
  $args = @('list')
  if ($BaseDir) { $args += @('--base', $BaseDir) }
  & $exe @args
}

function Remove-BlueberryNamespace {
  [CmdletBinding(SupportsShouldProcess)]
  param(
    [Parameter(Mandatory)] [string]$NamespaceId,
    [string]$BaseDir
  )
  if ($PSCmdlet.ShouldProcess($NamespaceId, 'Delete namespace')) {
    $exe = Join-Path (Join-Path $PSScriptRoot '..') 'out\bin\BlueberryCLI.exe'
    $args = @('delete','--ns', $NamespaceId)
    if ($BaseDir) { $args += @('--base', $BaseDir) }
    & $exe @args
  }
}

function Start-BlueberryProcess {
  [CmdletBinding()]
  param(
    [Parameter(Mandatory)] [string]$NamespaceId,
    [Parameter(Mandatory)] [string]$FilePath,
    [string[]]$ArgumentList,
    [string]$BaseDir
  )
  $exe = Join-Path (Join-Path $PSScriptRoot '..') 'out\bin\BlueberryCLI.exe'
  $args = @('start','--ns', $NamespaceId)
  if ($BaseDir) { $args += @('--base', $BaseDir) }
  $args += '--'
  $args += $FilePath
  if ($ArgumentList) { $args += $ArgumentList }
  & $exe @args
}

function Enter-BlueberryShell {
  [CmdletBinding()]
  param(
    [Parameter(Mandatory)] [string]$NamespaceId,
    [string]$BaseDir
  )
  $exe = Join-Path (Join-Path $PSScriptRoot '..') 'out\bin\BlueberryCLI.exe'
  $args = @('shell','--ns', $NamespaceId)
  if ($BaseDir) { $args += @('--base', $BaseDir) }
  & $exe @args
}

Export-ModuleMember -Function *-Blueberry*
