$ErrorActionPreference = "Stop"
$exe = (Resolve-Path "$PSScriptRoot\..\build\lastticket.exe").Path
$temp = New-Item -ItemType Directory -Path (Join-Path ([System.IO.Path]::GetTempPath()) ([guid]::NewGuid().ToString()))
Push-Location $temp.FullName
try {
    $first = @("3", "1 3", "01A", "y", "3", "3 5", "01A", "y", "6") | & $exe
    if ($LASTEXITCODE -ne 0 -or !($first -match "Booked ticket #2")) { throw "Booking failed" }
    $second = @("4", "5", "1", "6") | & $exe
    if ($LASTEXITCODE -ne 0 -or !($second -match "2 active tickets") -or !($second -match "Cancelled ticket #1")) { throw "Restore failed" }
    $third = @("3","1 5","01A","2","1 5","n","6") | & $exe
    if ($LASTEXITCODE -ne 0 -or !($third -match "1 active tickets") -or !($third -match "Seat unavailable") -or !($third -match "No booking made")) { throw "Cancellation or preview failed" }
    Set-Content -LiteralPath "ningbo-tickets.ltk" -Value "broken" -Encoding Ascii
    # Windows PowerShell 5 treats redirected stderr as an error record.
    $ErrorActionPreference = "Continue"
    $fourth = "6" | & $exe 2>&1
    $ErrorActionPreference = "Stop"
    if ($LASTEXITCODE -ne 1 -or !($fourth -match "Cannot load") -or (Get-Content -LiteralPath "ningbo-tickets.ltk") -ne "broken") { throw "Corrupt file handling failed" }
    Write-Output "PASS  Four process launches, cancellation, rejected booking, declined preview and corrupt save protection"
} finally {
    Pop-Location
    $save = Join-Path $temp.FullName "ningbo-tickets.ltk"
    if (Test-Path -LiteralPath $save) { Remove-Item -LiteralPath $save }
    Remove-Item -LiteralPath $temp.FullName
}
