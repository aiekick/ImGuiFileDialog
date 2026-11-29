# An MCP session on the ImGuiFileDialog demo, run on the machine of the demo :
#  - the token is read from tools/.mcpToken (made at the first run, ignored by git)
#  - the demo is started with its MCP server on 127.0.0.1:<Port> (a build made with -DUSE_DEMO_MCP=ON)
#  - the ssh tunnel brings this port to the client machine, for the time of the session
# Ctrl+C closes the tunnel, and the demo with it.
# On the client machine, once (the token stays the same from one session to the other) :
#   claude mcp add --transport http igfd http://127.0.0.1:<Port>/mcp --header "Authorization: Bearer <token>"
param(
    [int]$Port = 7811,
    [string]$SshHost = "claudeCode",
    [string]$DemoExe = (Join-Path $PSScriptRoot "..\bin\ImGuiFileDialog_DemoApp_Windows_DIRENT_FS.exe")
)

$ErrorActionPreference = "Stop"

# the token : 32 random bytes in hexadecimal, the form ezMcp asks (at least 32 visible characters)
$tokenFile = Join-Path $PSScriptRoot ".mcpToken"
if (-not (Test-Path $tokenFile)) {
    $bytes = New-Object byte[] 32
    $generator = [System.Security.Cryptography.RandomNumberGenerator]::Create()
    $generator.GetBytes($bytes)
    $generator.Dispose()
    $newToken = -join ($bytes | ForEach-Object { $_.ToString("x2") })
    Set-Content -Path $tokenFile -Value $newToken -NoNewline -Encoding ascii
    Write-Host "a new token was made in $tokenFile : declare the server again on the client machine"
}
$token = (Get-Content -Path $tokenFile -Raw).Trim()

if (-not (Test-Path $DemoExe)) {
    Write-Error "the demo is not found : $DemoExe"
}
$demoPath = (Resolve-Path $DemoExe).Path
$demo = Start-Process -FilePath $demoPath -ArgumentList @("--mcp", "$Port", "--mcp-token", $token) -WorkingDirectory (Split-Path $demoPath) -PassThru

Write-Host "the demo runs with its MCP server on 127.0.0.1:$Port"
Write-Host "client side, once : claude mcp add --transport http igfd http://127.0.0.1:$Port/mcp --header `"Authorization: Bearer $token`""
Write-Host "the tunnel to $SshHost is open, Ctrl+C closes it"

try {
    # -R only, never -A : the ssh agent stays on this machine
    ssh -N -R "${Port}:127.0.0.1:${Port}" $SshHost
}
finally {
    if (-not $demo.HasExited) {
        Stop-Process -Id $demo.Id
    }
}
