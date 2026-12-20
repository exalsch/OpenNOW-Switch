#Requires -Version 7.2
# Checks what scripts/test-host.ps1 reports when a requirement is missing. A
# stand-in for wsl.exe plays the states of WSL, so no distribution is needed.
$ErrorActionPreference = "Stop"
$PSNativeCommandUseErrorActionPreference = $false

$repo = Split-Path -Parent $PSScriptRoot
$out = Join-Path $env:TEMP "opennow-script-test-$(New-Guid)"
$path = $env:PATH
$failures = 0

# Runs the script in this session, where a caller sees only $LASTEXITCODE.
function Test-Script([string]$Name, [string]$Script, [hashtable]$Arguments, [int]$ExitCode, [string[]]$Expected, [string[]]$Unexpected) {
    & $env:ComSpec /c "exit 0"
    $thrown = ""
    $text = ""
    try {
        $text = & $Script @Arguments *>&1 | Out-String -Width 1000
    } catch {
        $thrown = "$_"
    }
    $actual = $LASTEXITCODE
    $problems = @()
    if ($thrown) { $problems += "uncaught error: $thrown" }
    if ($actual -ne $ExitCode) { $problems += "exit code $actual, expected $ExitCode" }
    foreach ($part in $Expected) {
        if (-not $text.Contains($part)) { $problems += "output lacks: $part" }
    }
    foreach ($part in $Unexpected) {
        if ($text.Contains($part)) { $problems += "output must not have: $part" }
    }
    if ($problems.Count -eq 0) {
        Write-Host "PASS $Name"
        return
    }
    $script:failures++
    Write-Host "FAIL $Name"
    $problems | ForEach-Object { Write-Host "  $_" }
    Write-Host $text
}

try {
    New-Item -ItemType Directory -Path "$out\bin", "$out\repo\scripts", "$out\repo\tests" | Out-Null
    & g++ -std=c++20 -Wall -Wextra -Werror -static (Join-Path $PSScriptRoot "wsl_stand_in.cpp") -o "$out\bin\wsl.exe"
    if ($LASTEXITCODE -ne 0) { throw "The stand-in for wsl.exe does not build." }
    $env:PATH = "$out\bin;$path"

    $script = Join-Path $repo "scripts\test-host.ps1"
    $suite = "suite: bash scripts/test-host.sh"
    $install = "apt-get"
    $stopped = "The virtual machine could not be started."
    foreach ($case in @(
        @{ State = "ready"; ExitCode = 7; Expected = $suite; Unexpected = $install }
        @{ State = "ready"; Arguments = @{ Streaming = $true; Sanitizers = "address", "undefined" }; ExitCode = 7
            Expected = "suite: OPENNOW_SANITIZERS=address,undefined bash scripts/test-streaming-host.sh" }
        @{ State = "warning"; ExitCode = 7; Expected = $suite, "distribution 'Ubuntu'"; Unexpected = $install }
        @{ State = "held-package"; ExitCode = 7; Expected = $suite; Unexpected = $install }
        @{ State = "unknown-package"; ExitCode = 2; Expected = "--no-install-recommends cmake"; Unexpected = "suite:" }
        @{ State = "removed-package"; ExitCode = 2; Expected = "--no-install-recommends cmake"; Unexpected = "suite:" }
        @{ State = "no-distribution"; ExitCode = 2
            Expected = "wsl --install", "has no installed distributions."; Unexpected = $install }
        @{ State = "ready"; Arguments = @{ Distribution = "Other" }; ExitCode = 2
            Expected = "no distribution 'Other'"; Unexpected = $install }
        @{ State = "no-start"; ExitCode = 2; Expected = "does not start", $stopped; Unexpected = $install }
        @{ State = "no-start"; Arguments = @{ Distribution = "Ubuntu" }; ExitCode = 2
            Expected = "'Ubuntu' does not start", $stopped; Unexpected = $install }
        @{ State = "no-dpkg"; ExitCode = 2
            Expected = "dpkg-query does not run", "execvpe(dpkg-query) failed"; Unexpected = $install }
        @{ State = "broken-database"; ExitCode = 2
            Expected = "dpkg-query does not run", "failed to open package info file"; Unexpected = $install }
    )) {
        $env:WSL_STAND_IN = $case.State
        $arguments = if ($case.Arguments) { $case.Arguments } else { @{} }
        $name = (@($case.State) + @($arguments.Keys | Sort-Object)) -join " -"
        Test-Script $name $script $arguments $case.ExitCode $case.Expected $case.Unexpected
    }

    # A copy, because these cases need a broken list of tests.
    Copy-Item -LiteralPath $script -Destination "$out\repo\scripts"
    $copy = "$out\repo\scripts\test-host.ps1"
    $list = "$out\repo\tests\header_only_tests.txt"
    Test-Script "quick, no list" $copy @{ Quick = $true } 1 "header_only_tests.txt" "passed"
    Set-Content -LiteralPath $list -Value "# no tests"
    Test-Script "quick, empty list" $copy @{ Quick = $true } 1 "names no tests" "passed"
    Set-Content -LiteralPath $list -Value "other some_name"
    Test-Script "quick, malformed list" $copy @{ Quick = $true } 1 "other some_name" "passed"
} finally {
    $env:PATH = $path
    Remove-Item -LiteralPath Env:\WSL_STAND_IN -ErrorAction SilentlyContinue
    Remove-Item -LiteralPath $out -Recurse -Force -ErrorAction SilentlyContinue
}

if ($failures -gt 0) {
    Write-Host "$failures checks of scripts/test-host.ps1 failed."
    exit 1
}
Write-Host "All checks of scripts/test-host.ps1 passed."
exit 0
