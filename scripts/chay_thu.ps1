param(
    [string]$LogFile = "tests/data/sample.log",
    [int]$Threads = 4,
    [string]$OutDir = "out/chay_thu"
)

# Chay thu logstat: build neu chua co, chay seq va par, so ket qua, thu mot ca loi.
# Chay duoc tu bat ky thu muc nao, vi du tu goc kho:
#   powershell -ExecutionPolicy Bypass -File scripts\chay_thu.ps1

$root = Split-Path -Parent $PSScriptRoot
Set-Location $root

if (-not (Get-Command g++ -ErrorAction SilentlyContinue) -and (Test-Path "C:\msys64\ucrt64\bin")) {
    $env:PATH = "C:\msys64\ucrt64\bin;" + $env:PATH
}

function Write-Step([string]$text) {
    Write-Host ""
    Write-Host "=== $text ===" -ForegroundColor Cyan
}

function Stop-Demo([string]$text) {
    Write-Host "THAT BAI: $text" -ForegroundColor Red
    exit 1
}

$exe = Join-Path $root "build\logstat.exe"

Write-Step "1. Build (Release)"
if (-not (Test-Path "build\CMakeCache.txt")) {
    cmake -S . -B build -G Ninja -DCMAKE_BUILD_TYPE=Release
    if ($LASTEXITCODE -ne 0) { Stop-Demo "cmake cau hinh loi" }
}
cmake --build build
if ($LASTEXITCODE -ne 0) { Stop-Demo "build loi" }
if (-not (Test-Path $exe)) { Stop-Demo "khong thay $exe" }

if (-not (Test-Path $LogFile)) { Stop-Demo "khong thay file input $LogFile" }
$seqDir = Join-Path $OutDir "seq"
$parDir = Join-Path $OutDir "par"

Write-Step "2. Che do tuan tu: logstat --input $LogFile --mode seq"
& $exe --input $LogFile --mode seq --out-dir $seqDir
if ($LASTEXITCODE -ne 0) { Stop-Demo "seq tra ma $LASTEXITCODE" }

Write-Step "3. Che do song song: logstat --input $LogFile --mode par --threads $Threads"
& $exe --input $LogFile --mode par --threads $Threads --chunks-per-thread 4 --out-dir $parDir --quiet --max-warnings 0
if ($LASTEXITCODE -ne 0) { Stop-Demo "par tra ma $LASTEXITCODE" }

Write-Step "4. So ket qua seq va par tung byte"
python scripts/compare.py $seqDir $parDir
if ($LASTEXITCODE -ne 0) { Stop-Demo "seq va par khac nhau" }

Write-Step "5. Ca loi: file khong ton tai (mong doi ma thoat 3)"
& $exe --input "khong_co_file_nay.log" --out-dir (Join-Path $OutDir "loi")
$code = $LASTEXITCODE
Write-Host "ma thoat = $code"
if ($code -ne 3) { Stop-Demo "mong doi ma 3" }

Write-Step "Xong"
Write-Host "Ket qua seq: $seqDir"
Get-ChildItem $seqDir | ForEach-Object { Write-Host ("  " + $_.Name) }
Write-Host "Mo thu mot file, vi du: Get-Content $seqDir\topk_code.csv"
Write-Host "Xoa ket qua chay thu: Remove-Item -Recurse $OutDir"
exit 0
