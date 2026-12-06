param([string]$Output = "results/machine_$($env:COMPUTERNAME).json")

# Ghi cấu hình máy để đối chiếu với bộ số liệu benchmark 
$info = [ordered]@{
    captured_at = (Get-Date).ToString("o")
    computer = $env:COMPUTERNAME
    cpu = @(Get-CimInstance Win32_Processor |
        Select-Object Name, NumberOfCores, NumberOfLogicalProcessors, MaxClockSpeed)
    os = Get-CimInstance Win32_OperatingSystem |
        Select-Object Caption, Version, BuildNumber, OSArchitecture
    ram = Get-CimInstance Win32_ComputerSystem |
        Select-Object TotalPhysicalMemory
    compiler = (& g++ --version 2>&1 | Select-Object -First 1)
    cmake = (& cmake --version 2>&1 | Select-Object -First 1)
    commit = (& git rev-parse --short HEAD 2>&1)
}

$parent = Split-Path -Parent $Output
if ($parent) {
    New-Item -ItemType Directory -Force $parent | Out-Null
}
$info | ConvertTo-Json -Depth 5 | Set-Content -Encoding utf8 $Output
Write-Output "Saved: $Output"