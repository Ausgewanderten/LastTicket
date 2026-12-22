$ErrorActionPreference = "Stop"
$exe = (Resolve-Path "$PSScriptRoot\..\build\lastticket.exe").Path
$temp = New-Item -ItemType Directory -Path (Join-Path ([System.IO.Path]::GetTempPath()) ([guid]::NewGuid().ToString()))
New-Item -ItemType Directory -Path "$temp/data" | Out-Null
Copy-Item -LiteralPath "$PSScriptRoot/../data/demo.txt" -Destination "$temp/data/demo.txt"
Copy-Item -LiteralPath "$PSScriptRoot/../data/short.route" -Destination "$temp/data/short.route"
Push-Location $temp.FullName
try {
    $first = @("3", "1 3", "01A", "y", "3", "3 5", "01A", "y", "6") | & $exe
    if ($LASTEXITCODE -ne 0 -or !($first -match "Booked ticket #2")) { throw "Booking failed" }
    $second = @("4", "5", "1", "6") | & $exe
    if ($LASTEXITCODE -ne 0 -or !($second -match "2 active tickets") -or !($second -match "Cancelled ticket #1")) { throw "Restore failed" }
    $third = @("3","1 5","01A","2","1 5","n","6") | & $exe
    if ($LASTEXITCODE -ne 0 -or !($third -match "1 active tickets") -or !($third -match "Seat unavailable") -or !($third -match "No booking made")) { throw "Cancellation or preview failed" }
    $original = Get-Content -Raw -LiteralPath "ningbo-tickets.ltk"
    $start = @("2","1+5","3","1,5","2","1 5 3","2","abc","2","1 1","2","5 1","2","1 +5","2","1 99999999999999","2"," 1   5 ","y","6") | & $exe --demo-fresh
    if ($LASTEXITCODE -or ($start -match "Invalid route").Count -ne 8 -or !($start -match "Booked ticket #11")) { throw "Route validation failed" }
    $resume = @("4","5","11","6") | & $exe --demo-resume
    if ($LASTEXITCODE -or !($resume -match "11 active tickets") -or !($resume -match "Cancelled ticket #11")) { throw "Rehearsal restore failed" }
    $fresh = @("2","1 5","y","6") | & $exe --demo-fresh
    if ($LASTEXITCODE -or !($fresh -match "Booked ticket #11") -or (Get-Content -Raw -LiteralPath "ningbo-tickets.ltk") -cne $original) { throw "Rehearsal isolation failed" }
    $local = @("3","2 4","B","y","2","1 2","y","6") | & $exe --route data/short.route
    if ($LASTEXITCODE -or !($local -match "B   West Lake -> River Park")) { throw "Short trip allocation failed" }
    $long = @("2","1 4","n","6") | & $exe --route data/short.route
    if ($LASTEXITCODE -or !($long -match "2 active tickets") -or !($long -match "A   West Lake -> Harbor")) { throw "Through seat lost" }
    Set-Content -LiteralPath "ningbo-tickets.ltk" -Value "broken" -Encoding Ascii
    # Windows PowerShell 5 treats redirected stderr as an error record.
    $ErrorActionPreference = "Continue"
    $fourth = "6" | & $exe 2>&1
    $ErrorActionPreference = "Stop"
    if ($LASTEXITCODE -ne 1 -or !($fourth -match "Cannot load") -or (Get-Content -LiteralPath "ningbo-tickets.ltk") -ne "broken") { throw "Corrupt file handling failed" }
    Write-Output "PASS  Strict input, restart, isolated rehearsal, custom route and corrupt save protection"
} finally {
    Pop-Location
    foreach ($name in @("ningbo-tickets.ltk","rehearsal.ltk","route-R200.ltk","data/demo.txt","data/short.route","data")) {
        $item = Join-Path $temp.FullName $name
        if (Test-Path -LiteralPath $item) { Remove-Item -LiteralPath $item }
    }
    Remove-Item -LiteralPath $temp.FullName
}
