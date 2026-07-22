$ErrorActionPreference = "Stop"

$RepositoryRoot = Split-Path -Parent $PSScriptRoot
$UnrealRoot = Join-Path $RepositoryRoot "InkpotDemo"
$ToolDll = Join-Path $RepositoryRoot "Tools/ProsettaSync/publish/Prosetta.SyncTool.dll"
$ConfigDir = Join-Path $UnrealRoot "Saved/ProsettaSync"
$ConfigPath = Join-Path $ConfigDir "prosetta-sync.config.json"
$MirrorPath = Join-Path $UnrealRoot "Saved/Prosetta"
$UnrealProjectPath = Join-Path $UnrealRoot "InkpotDemo.uproject"
$BaseUrl = if ($env:PROSETTA_BASE_URL) { $env:PROSETTA_BASE_URL } else { "https://app.prosetta.dev" }
$ProjectId = $env:PROSETTA_PROJECT_ID
$Token = $env:PROSETTA_PROJECT_TOKEN

function Get-CachePath {
    $key = if ($ProjectId) { [string]$ProjectId } else { "default" }
    if (-not $ProjectId -and (Test-Path $ConfigPath)) {
        try {
            $config = Get-Content -Raw $ConfigPath | ConvertFrom-Json
            if ($config.projectId) { $key = [string]$config.projectId }
            elseif ($config.projectIdentifier) { $key = [string]$config.projectIdentifier }
        } catch { }
    }
    $key = $key -replace '[^A-Za-z0-9._-]', '_'
    $localAppData = [Environment]::GetFolderPath([Environment+SpecialFolder]::LocalApplicationData)
    Join-Path $localAppData "Prosetta\SyncTool\cache\$key"
}

function Initialize-Config {
    New-Item -ItemType Directory -Force -Path $ConfigDir | Out-Null
    if ($ProjectId) { dotnet $ToolDll config set project-id $ProjectId --config $ConfigPath | Out-Null }
    dotnet $ToolDll config set base-url $BaseUrl --config $ConfigPath | Out-Null
    dotnet $ToolDll config set cache (Get-CachePath) --config $ConfigPath | Out-Null
    dotnet $ToolDll config set unreal-project $UnrealProjectPath --config $ConfigPath | Out-Null
    dotnet $ToolDll config set mirror $MirrorPath --config $ConfigPath | Out-Null
}

if (-not (Test-Path $ToolDll)) { throw "Missing published Prosetta sync tool: $ToolDll" }
$Command = if ($args.Length) { $args[0] } else { "help" }
$RemainingArgs = if ($args.Length -gt 1) { $args[1..($args.Length - 1)] } else { @() }

switch ($Command) {
    "help" { Write-Output "Usage: ./Scripts/prosetta-sync.ps1 init|sync|verify|whoami|config ..." }
    "-h" { Write-Output "Usage: ./Scripts/prosetta-sync.ps1 init|sync|verify|whoami|config ..." }
    "--help" { Write-Output "Usage: ./Scripts/prosetta-sync.ps1 init|sync|verify|whoami|config ..." }
    "init" {
        if (-not $Token) { throw "PROSETTA_PROJECT_TOKEN is required for init." }
        Initialize-Config
        dotnet $ToolDll init --base-url $BaseUrl --token $Token --cache (Get-CachePath) --unreal-project $UnrealProjectPath --mirror $MirrorPath --config $ConfigPath
        Initialize-Config
    }
    { $_ -in "sync", "verify", "whoami", "config" } {
        Initialize-Config
        $ToolArgs = @($Command, "--config", $ConfigPath)
        if ($Token -and $Command -ne "config") { $ToolArgs += @("--token", $Token) }
        $ToolArgs += $RemainingArgs
        dotnet $ToolDll @ToolArgs
    }
    default { throw "Unknown command: $Command" }
}
