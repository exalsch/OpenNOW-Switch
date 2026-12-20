#Requires -Version 7.2
<#
.SYNOPSIS
Runs the host tests from Windows.

.DESCRIPTION
Without -Quick the bash suite runs inside WSL on this working copy. The script
only checks the requirements. When something is missing it prints the command
that installs it and exits with code 2. Otherwise it returns the exit code of
the suite.

-Quick builds and runs the header-only tests with the g++ found in PATH. That is
a subset: a green quick run is not a green host suite.

.PARAMETER Streaming
Runs scripts/test-streaming-host.sh instead of the full scripts/test-host.sh.

.PARAMETER Sanitizers
Value for OPENNOW_SANITIZERS, for example address,undefined.

.PARAMETER Distribution
WSL distribution to use. The default is the default distribution of WSL.

.PARAMETER Quick
Runs only the tests of tests/header_only_tests.txt, without WSL.

.EXAMPLE
.\scripts\test-host.ps1

.EXAMPLE
.\scripts\test-host.ps1 -Streaming -Sanitizers address,undefined
#>
[CmdletBinding(DefaultParameterSetName = "Suite")]
param(
    [Parameter(ParameterSetName = "Suite")]
    [switch]$Streaming,
    [Parameter(ParameterSetName = "Suite")]
    [ValidatePattern("^[a-z-]+(,[a-z-]+)*$")]
    [string[]]$Sanitizers,
    [Parameter(ParameterSetName = "Suite")]
    [string]$Distribution,
    [Parameter(ParameterSetName = "Quick", Mandatory = $true)]
    [switch]$Quick
)

$ErrorActionPreference = "Stop"
# The exit codes of programs are checked by hand.
$PSNativeCommandUseErrorActionPreference = $false

# Only cmdlets and core types below: an application control policy can put
# PowerShell into the constrained language mode.
$repo = Split-Path -Parent $PSScriptRoot

# Same list as .github/workflows/host-tests.yml.
$packages = @(
    "g++", "libjansson-dev", "libcurl4-openssl-dev", "libsrtp2-dev", "libusrsctp-dev",
    "libavcodec-dev", "libavutil-dev", "libmbedtls-dev", "libegl-dev", "libgl1-mesa-dri", "ffmpeg",
    "python3", "openssl", "cmake", "pkg-config"
)

function Write-Missing([string[]]$Lines) {
    foreach ($line in $Lines) {
        Write-Host $line
    }
}

# Runs wsl.exe and returns its output lines. The exit code is in $LASTEXITCODE.
# wsl.exe prints its own messages as UTF-16, which arrives here with NUL characters.
function Read-Wsl([string[]]$Arguments) {
    & wsl.exe @Arguments 2>$null | ForEach-Object { ($_ -replace "`0", "").Trim() } | Where-Object { $_ }
}

function Invoke-Suite {
    if (-not (Get-Command wsl.exe -CommandType Application -ErrorAction SilentlyContinue)) {
        Write-Missing "WSL was not found. Install it from an administrator PowerShell:", "  wsl --install -d Ubuntu-24.04"
        return
    }
    $installed = @(Read-Wsl "--list", "--quiet")
    if ($LASTEXITCODE -ne 0 -or $installed.Count -eq 0) {
        Write-Missing "WSL has no distribution. Install one:", "  wsl --install -d Ubuntu-24.04"
        return
    }
    $name = $Distribution
    if (-not $name) {
        $name = Read-Wsl "--exec", "printenv", "WSL_DISTRO_NAME" | Select-Object -First 1
        if (-not $name) {
            Write-Missing "The default WSL distribution does not start. Name one with -Distribution: $($installed -join ', ')"
            return
        }
    } elseif ($installed -notcontains $name) {
        Write-Missing "WSL has no distribution '$name'. Installed: $($installed -join ', ')"
        return
    }

    # A package that was removed or is only known by name is listed too, so the state counts.
    $states = @(Read-Wsl (@("-d", $name, "--exec", "dpkg-query", "-W", "-f", '${db:Status-Abbrev} ${Package}\n') + $packages))
    # dpkg-query exits with 1 when it does not know one of the packages.
    if ($LASTEXITCODE -gt 1) {
        Write-Missing "dpkg-query does not run in the WSL distribution '$name'. Use Ubuntu 24.04 and name it with -Distribution."
        return
    }
    $missing = @($packages | Where-Object { $states -notcontains "ii  $_" })
    if ($missing.Count -gt 0) {
        Write-Missing "The WSL distribution '$name' lacks packages for the host tests. Install them:",
            "  wsl -d $name -- sudo apt-get update",
            "  wsl -d $name -- sudo apt-get install -y --no-install-recommends $($missing -join ' ')"
        return
    }

    # A working copy from before .gitattributes keeps its CRLF scripts after an update.
    $crlf = @(Get-ChildItem -Path (Join-Path $repo "scripts"), (Join-Path $repo "tests") -File |
        Where-Object { $_.Extension -eq ".sh" -or $_.Name -eq "header_only_tests.txt" } |
        Where-Object { (Get-Content -LiteralPath $_.FullName -Raw) -match "`r" } |
        ForEach-Object { "$($_.Directory.Name)/$($_.Name)" })
    if ($crlf.Count -gt 0) {
        Write-Missing "These files have CRLF line endings and bash cannot run them. Convert them:",
            "  wsl -d $name --cd `"$repo`" --exec sed -i 's/\r$//' $($crlf -join ' ')"
        return
    }

    $script = if ($Streaming) { "scripts/test-streaming-host.sh" } else { "scripts/test-host.sh" }
    $command = @("-d", $name, "--cd", $repo, "--exec", "env")
    if ($Sanitizers) {
        $command += "OPENNOW_SANITIZERS=$($Sanitizers -join ',')"
    }
    $command += "bash", $script
    Write-Host "Running $script in the WSL distribution '$name'."
    & wsl.exe @command
    $script:exitCode = $LASTEXITCODE
}

function Invoke-Quick {
    $compiler = Get-Command g++ -CommandType Application -ErrorAction SilentlyContinue | Select-Object -First 1
    if (-not $compiler) {
        Write-Missing "g++ was not found in PATH. Install a MinGW-w64 g++ with C++20, or run the suite in WSL without -Quick."
        return
    }

    $names = @()
    foreach ($line in Get-Content -LiteralPath (Join-Path $repo "tests\header_only_tests.txt")) {
        if ($line -match "^\s*(#|$)") {
            continue
        }
        if ($line -notmatch "^\s*(streaming|host)\s+(\S+)\s*$") {
            throw "tests/header_only_tests.txt: expected 'streaming <name>' or 'host <name>': $line"
        }
        $names += $Matches[2]
    }
    if ($names.Count -eq 0) {
        throw "tests/header_only_tests.txt names no tests."
    }

    $out = Join-Path $env:TEMP "opennow-tests-$(New-Guid)"
    $path = $env:PATH
    New-Item -ItemType Directory -Path $out | Out-Null
    Push-Location -LiteralPath $repo
    try {
        # The tests import the runtime DLLs of this compiler, not those of another one in PATH.
        $env:PATH = (Split-Path -Parent $compiler.Source) + ";" + $path
        Write-Host "Building $($names.Count) header-only tests with $($compiler.Source)."

        # The tests run one after the other when all compilers are done, because some check timers.
        $builds = @{}
        $names | ForEach-Object -ThrottleLimit $env:NUMBER_OF_PROCESSORS -Parallel {
            $log = & $using:compiler.Source -std=c++20 -Wall -Wextra -Werror -Iapp/src -pthread `
                "tests/${_}_test.cpp" -o "$using:out\$_.exe" 2>&1 | Out-String
            @{ Name = $_; ExitCode = $LASTEXITCODE; Log = $log }
        } | ForEach-Object { $builds[$_.Name] = $_ }

        $failed = @()
        foreach ($name in $names) {
            if ($builds[$name].ExitCode -ne 0) {
                Write-Host $builds[$name].Log
                Write-Host "FAIL $name (build)"
                $failed += $name
                continue
            }
            & "$out\$name.exe"
            if ($LASTEXITCODE -eq 0) {
                Write-Host "PASS $name"
            } else {
                Write-Host "FAIL $name (exit code $LASTEXITCODE)"
                $failed += $name
            }
        }
    } finally {
        Pop-Location
        $env:PATH = $path
        Remove-Item -LiteralPath $out -Recurse -Force -ErrorAction SilentlyContinue
    }

    Write-Host "$($names.Count - $failed.Count) of $($names.Count) header-only tests passed."
    if ($failed.Count -gt 0) {
        Write-Host "Failed: $($failed -join ', ')"
    }
    Write-Host "This is a subset of the host suite. Run scripts\test-host.ps1 without -Quick for all host tests."
    $script:exitCode = [int]($failed.Count -gt 0)
}

# The functions set this when the tests ran. Until then a requirement is missing.
# They do not return it, so that the output of the tests can be redirected.
$exitCode = 2
if ($Quick) {
    Invoke-Quick
} else {
    Invoke-Suite
}
exit $exitCode
