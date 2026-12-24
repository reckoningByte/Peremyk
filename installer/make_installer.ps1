# Collects Peremyk.exe with everything it needs and packs it into one setup file.
# Before running: build Peremyk in Qt Creator in Release mode.
param([string]$Version = "1.1.0")
$ErrorActionPreference = "Stop"

function Stop-WithMessage($text) {
    Write-Host ""
    Write-Host "ERROR: $text" -ForegroundColor Red
    exit 1
}

$root = Split-Path $PSScriptRoot -Parent

# 1. The Release build made by Qt Creator
$build = Get-ChildItem (Join-Path $root "build") -Directory -ErrorAction SilentlyContinue |
    Where-Object { $_.Name -like "*Release" -and (Test-Path (Join-Path $_.FullName "Peremyk.exe")) } |
    Sort-Object { (Get-Item (Join-Path $_.FullName "Peremyk.exe")).LastWriteTime } -Descending |
    Select-Object -First 1
if (-not $build) { Stop-WithMessage "Release build not found. In Qt Creator choose Release and build the project." }
$exe = Get-Item (Join-Path $build.FullName "Peremyk.exe")
Write-Host "Program:  $($exe.FullName)"

# Old build: the code has changed since then
$newer = Get-ChildItem (Join-Path $root "*") -File -Include *.cpp, *.h, *.rc |
    Where-Object { $_.LastWriteTime -gt $exe.LastWriteTime }
if ($newer) { Stop-WithMessage "The code is newer than Peremyk.exe ($($newer.Name -join ', ')). Build Release again." }

# 2. Tool paths, CMake has already found them
$cache = Get-Content (Join-Path $build.FullName "CMakeCache.txt")
function Get-CacheValue($name) {
    $line = $cache | Where-Object { $_ -match "^${name}:[A-Z]+=" } | Select-Object -First 1
    if ($line) { return $line.Substring($line.IndexOf("=") + 1) }
}
$windeployqt = Get-CacheValue "WINDEPLOYQT_EXECUTABLE"
if (-not $windeployqt -or -not (Test-Path $windeployqt)) { Stop-WithMessage "windeployqt not found." }

$makensis = @("${env:ProgramFiles(x86)}\NSIS\makensis.exe", "$env:ProgramFiles\NSIS\makensis.exe") |
    Where-Object { Test-Path $_ } | Select-Object -First 1
if (-not $makensis) {
    $command = Get-Command makensis -ErrorAction SilentlyContinue
    if ($command) { $makensis = $command.Source }
}
if (-not $makensis) { Stop-WithMessage "NSIS not found. Install it with: winget install NSIS.NSIS" }

# 3. A clean folder with the program
$package = Join-Path $root "build\package"
if (Test-Path $package) { Remove-Item $package -Recurse -Force }
New-Item $package -ItemType Directory | Out-Null
Copy-Item $exe.FullName $package

# 4. Qt libraries
Write-Host "Collecting Qt libraries..."
& $windeployqt --release --no-translations --no-compiler-runtime (Join-Path $package "Peremyk.exe") | Out-Null
if ($LASTEXITCODE -ne 0) { Stop-WithMessage "windeployqt failed." }
# Large graphics libraries that an ordinary window does not use
foreach ($name in "opengl32sw.dll", "D3Dcompiler_47.dll", "dxcompiler.dll", "dxil.dll") {
    $file = Join-Path $package $name
    if (Test-Path $file) { Remove-Item $file }
}

# 5. Microsoft C++ libraries, so that nothing else has to be installed
$compiler = (Get-CacheValue "CMAKE_CXX_COMPILER") -replace "\\", "/"
$vc = $compiler.Substring(0, [Math]::Max(0, $compiler.IndexOf("/Tools/MSVC/")))
if (-not $vc) { Stop-WithMessage "Visual C++ folder not found." }
$crt = Get-ChildItem "$vc/Redist/MSVC/*/x64/Microsoft.VC*.CRT" -Directory -ErrorAction SilentlyContinue |
    Where-Object { $_.Parent.Parent.Name -match "^[0-9.]+$" -and (Test-Path (Join-Path $_.FullName "vcruntime140.dll")) } |
    Sort-Object { [version]$_.Parent.Parent.Name } -Descending | Select-Object -First 1
if (-not $crt) { Stop-WithMessage "Visual C++ runtime files not found in $vc/Redist." }
Copy-Item (Join-Path $crt.FullName "*.dll") $package

Copy-Item (Join-Path $PSScriptRoot "licenses") (Join-Path $package "licenses") -Recurse

# 6. Check that the important files are in place
foreach ($name in "Qt6Core.dll", "Qt6Gui.dll", "Qt6Widgets.dll", "platforms/qwindows.dll",
                  "imageformats/qico.dll", "vcruntime140.dll", "msvcp140.dll") {
    if (-not (Test-Path (Join-Path $package $name))) { Stop-WithMessage "$name is missing in the package." }
}

# 7. The installer
Write-Host "Packing..."
$output = Join-Path $root "build\Peremyk-Setup-$Version.exe"
Push-Location $PSScriptRoot
& $makensis -V2 "-DVERSION=$Version" "-DSOURCE=$package" "-DOUTPUT=$output" "Peremyk.nsi"
$code = $LASTEXITCODE
Pop-Location
if ($code -ne 0) { Stop-WithMessage "NSIS failed." }

Write-Host ""
Write-Host ("Done: {0} ({1:N1} MB)" -f $output, ((Get-Item $output).Length / 1MB)) -ForegroundColor Green
