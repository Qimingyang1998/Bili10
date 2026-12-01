param([string]$DeviceIp = '169.254.0.1', [switch]$InfoOnly, [string]$PackagePath = '')
$ErrorActionPreference = 'Stop'
$projectRoot = [IO.Path]::GetFullPath((Join-Path $PSScriptRoot '..'))
$barPath = Join-Path $projectRoot 'outputs\Bili10-0.7.0-direct.bar'
if ($PackagePath) { $barPath = [IO.Path]::GetFullPath($PackagePath) }
$deployJar = Join-Path $projectRoot 'tools\BarDeploy.jar'
if (-not (Test-Path -LiteralPath $deployJar)) { throw 'The local BlackBerry deployment utility is missing.' }
if (-not $InfoOnly -and -not (Test-Path -LiteralPath $barPath)) { throw 'Build the native BAR first.' }
$targetAddress = $null
if (-not [Net.IPAddress]::TryParse($DeviceIp, [ref]$targetAddress)) { throw 'Enter the Q10 IPv4 address.' }
$client = New-Object Net.Sockets.TcpClient
try {
    $pending = $client.BeginConnect($DeviceIp, 443, $null, $null)
    if (-not $pending.AsyncWaitHandle.WaitOne(4000)) { throw 'Cannot reach the Q10 development port. Keep the device connected, unlocked, and in development mode.' }
    $client.EndConnect($pending)
} finally { $client.Close() }
if (-not $InfoOnly) {
    Add-Type -AssemblyName System.IO.Compression.FileSystem
    $archive = [IO.Compression.ZipFile]::OpenRead($barPath)
    try {
        $reader = [IO.StreamReader]::new($archive.GetEntry('META-INF/MANIFEST.MF').Open())
        try { $manifest = $reader.ReadToEnd() } finally { $reader.Dispose() }
        if ($manifest -notmatch '(?m)^Package-Name: org\.bili10\.q10\r?$') { throw 'Unexpected application ID; refusing installation.' }
    } finally { $archive.Dispose() }
}
Write-Output 'Enter the Q10 device password locally. It is not saved by this script.'
$securePassword = Read-Host -Prompt 'Q10 device password' -AsSecureString
$passwordPtr = [Runtime.InteropServices.Marshal]::SecureStringToBSTR($securePassword)
try {
    $devicePassword = [Runtime.InteropServices.Marshal]::PtrToStringBSTR($passwordPtr)
    if ($InfoOnly) { & java -jar $deployJar -listDeviceInfo -device $DeviceIp -password $devicePassword }
    else { & java -jar $deployJar -installApp -launchApp -device $DeviceIp -password $devicePassword -package $barPath }
    if ($LASTEXITCODE -ne 0) { throw 'The deployment utility reported an error; inspect its output (including any debug-token requirement).' }
} finally {
    $devicePassword = $null
    [Runtime.InteropServices.Marshal]::ZeroFreeBSTR($passwordPtr)
    $securePassword.Dispose()
}
