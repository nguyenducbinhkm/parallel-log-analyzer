# gen_datasets.ps1 - sinh cac bo du lieu tong hop D1-D10 (tai lieu 14 muc 3-4) bang loggen.
#
# Cach dung (tu thu muc goc cua kho, sau khi build loggen):
#   powershell -ExecutionPolicy Bypass -File scripts\gen_datasets.ps1            # tat ca
#   powershell -ExecutionPolicy Bypass -File scripts\gen_datasets.ps1 -Only D1,D2,D3
#   powershell -ExecutionPolicy Bypass -File scripts\gen_datasets.ps1 -Force     # sinh lai ca file da co
#
# - Danh sach bo du lieu duoi day la NGUON DUY NHAT: muon them bo moi thi them dong vao $Datasets.
# - File da co va file meta ghi dung lenh sinh + phien ban loggen -> bo qua (khong sinh lai).
# - Cuoi cung ghi lai data\README.md: ten file, lenh sinh, kich thuoc, SHA-256 (de chung minh tai lap).
# - Thu muc data\ khong commit (tru README.md) - ai cung sinh lai duoc dung tung byte tu seed.
param(
    [string[]]$Only = @(),
    [switch]$Force,
    [string]$Loggen = "build\loggen.exe"
)
$ErrorActionPreference = "Stop"
# Khi chay bang -File, "-Only D1,D2" den day la MOT chuoi -> tach theo dau phay.
$Only = @($Only | ForEach-Object { $_ -split "," } | ForEach-Object { $_.Trim() } | Where-Object { $_ -ne "" })

# Ma, ten file, tham so (tai lieu 14 muc 3.1-3.2). V1 dung phan phoi deu (uniform).
$Datasets = @(
    @{ Id = "D1";  Name = "synthetic_1e4_uniform_seed42.log"; Args = "--lines 10000 --dist uniform --seed 42" },
    @{ Id = "D2";  Name = "synthetic_1e5_uniform_seed42.log"; Args = "--lines 100000 --dist uniform --seed 42" },
    @{ Id = "D3";  Name = "synthetic_1e6_uniform_seed42.log"; Args = "--lines 1000000 --dist uniform --seed 42" },
    @{ Id = "D4";  Name = "synthetic_1e7_uniform_seed42.log"; Args = "--lines 10000000 --dist uniform --seed 42" },
    @{ Id = "D5";  Name = "synthetic_1e5_uniform_seed42_malformed.log"; Args = "--lines 100000 --dist uniform --seed 42 --malformed-rate 0.2 --blank-rate 0.05" },
    @{ Id = "D6";  Name = "synthetic_1e5_uniform_seed42_crlf.log"; Args = "--lines 100000 --dist uniform --seed 42 --eol crlf" },
    @{ Id = "D7";  Name = "synthetic_1e5_uniform_seed42_shuffled.log"; Args = "--lines 100000 --dist uniform --seed 42 --order shuffled" },
    @{ Id = "D8";  Name = "synthetic_1e5_uniform_seed42_sorted.log"; Args = "--lines 100000 --dist uniform --seed 42 --order sorted" },
    @{ Id = "D9";  Name = "synthetic_1e5_uniform_seed42_fewkeys.log"; Args = "--lines 100000 --dist uniform --seed 42 --codes 5 --users 5 --sessions 5" }
)
# D10: 20 file nho, seed 1..20, so dong 50..500 (xac dinh, khong ngau nhien).
for ($s = 1; $s -le 20; $s++) {
    $n = 50 + (($s * 97) % 451)
    $Datasets += @{ Id = "D10"; Name = ("synthetic_small_seed{0:D2}.log" -f $s); Args = "--lines $n --dist zipf --seed $s --malformed-rate 0.1 --blank-rate 0.05" }
}

if (-not (Test-Path $Loggen)) {
    throw "Khong thay $Loggen. Hay build truoc: cmake -S . -B build -G Ninja -DLOGSTAT_BUILD_LOGGEN=ON ; cmake --build build"
}
New-Item -ItemType Directory -Force -Path data | Out-Null
$version = "0.1.0"

foreach ($d in $Datasets) {
    if ($Only.Count -gt 0 -and $Only -notcontains $d.Id) { continue }
    $out = "data/" + $d.Name
    $meta = $out + ".meta.json"
    $cmd = "loggen --out $out " + $d.Args
    if (-not $Force -and (Test-Path $out) -and (Test-Path $meta)) {
        $m = Get-Content $meta -Raw | ConvertFrom-Json
        if ($m.command_line -eq $cmd -and $m.generator_version -eq $version) {
            Write-Host "bo qua $($d.Id) $out (da co, dung tham so)"
            continue
        }
    }
    Write-Host "sinh $($d.Id): $cmd"
    $argList = @("--out", $out) + ($d.Args -split " ")
    & $Loggen @argList
    if ($LASTEXITCODE -ne 0) { throw "loggen loi (ma $LASTEXITCODE) khi sinh $out" }
}

# --- Ghi data\README.md tu cac file dang co ---
$lines = @(
    "# Du lieu tong hop (synthetic)",
    "",
    "Moi file trong thu muc nay do ``loggen`` sinh ra (du lieu TONG HOP, khong phai log that) bang ``scripts/gen_datasets.ps1``.",
    "File .log va .meta.json khong duoc commit; sinh lai bang lenh o cot 'Lenh' se ra file giong het (cung SHA-256).",
    "",
    "Cap nhat: $((Get-Date).ToString('yyyy-MM-dd HH:mm')) - loggen $version",
    "",
    "| Ma | File | Lenh | Kich thuoc (byte) | SHA-256 |",
    "|---|---|---|---|---|"
)
foreach ($d in $Datasets) {
    $out = "data/" + $d.Name
    if (-not (Test-Path $out)) { continue }
    $size = (Get-Item $out).Length
    $hash = (Get-FileHash $out -Algorithm SHA256).Hash.ToLower()
    $lines += "| $($d.Id) | ``$($d.Name)`` | ``loggen --out $out $($d.Args)`` | $size | ``$hash`` |"
}
$utf8NoBom = New-Object System.Text.UTF8Encoding($false)
[System.IO.File]::WriteAllText((Join-Path (Get-Location) "data/README.md"), (($lines -join "`n") + "`n"), $utf8NoBom)
Write-Host "da ghi data/README.md"
