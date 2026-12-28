# Shows which functions are meant in a freeze.txt from Candilix DJ. Needs the
# CandilixDJ.exe and CandilixDJ.pdb of the same build.
param([string]$Report, [string]$Exe = "")
if (-not $Exe) { $Exe = (Get-ChildItem build -Recurse -Filter CandilixDJ.exe | Select-Object -First 1).FullName }
$symbolizer = (Get-Command llvm-symbolizer -ErrorAction SilentlyContinue).Source
if (-not $symbolizer) { $symbolizer = "C:/Program Files/LLVM/bin/llvm-symbolizer.exe" }
foreach ($line in Get-Content $Report) {
    if ($line -match "CandilixDJ\.exe\+(0x[0-9a-f]+)") {
        $name = (& $symbolizer --obj=$Exe --relative-address --no-inlines --functions=short $Matches[1] | Where-Object { $_ }) -join " "
        Write-Output "FREEZE: $line  $name"
    } else { Write-Output "FREEZE: $line" }
}
