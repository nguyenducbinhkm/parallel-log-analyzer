param([string]$Output = "results/machine_$($env:COMPUTERNAME).json")

# Ghi cau hinh may de doi chieu voi bo so lieu benchmark.
$disk = Get-PhysicalDisk -ErrorAction SilentlyContinue | Select-Object -First 1 FriendlyName, MediaType, BusType
$info = [ordered]@{
    machine_id     = $env:COMPUTERNAME
    captured_at    = (Get-Date).ToString("o")
    cpu            = @(Get-CimInstance Win32_Processor |
        Select-Object Name, NumberOfCores, NumberOfLogicalProcessors, MaxClockSpeed)
    os             = Get-CimInstance Win32_OperatingSystem |
        Select-Object Caption, Version, BuildNumber, OSArchitecture
    ram_bytes      = (Get-CimInstance Win32_ComputerSystem).TotalPhysicalMemory
    disk           = $disk
    compiler       = (& g++ --version 2>&1 | Select-Object -First 1) -join ""
    cmake          = (& cmake --version 2>&1 | Select-Object -First 1) -join ""
    commit         = (& git rev-parse --short HEAD 2>&1) -join ""
    omp_num_threads = $env:OMP_NUM_THREADS
    omp_proc_bind  = $env:OMP_PROC_BIND
}

# Chap nhan ca duong dan tuyet doi lan tuong doi.
$full = $ExecutionContext.SessionState.Path.GetUnresolvedProviderPathFromPSPath($Output)
$parent = Split-Path -Parent $full
if ($parent) {
    New-Item -ItemType Directory -Force $parent | Out-Null
}
# UTF-8 khong BOM de Python doc duoc truc tiep.
$json = $info | ConvertTo-Json -Depth 5
try {
    [System.IO.File]::WriteAllText($full, $json + "`n", (New-Object System.Text.UTF8Encoding($false)))
} catch {
    Write-Error "Khong ghi duoc ${full}: $($_.Exception.Message)"
    exit 1
}
Write-Output "Da ghi: $full"
