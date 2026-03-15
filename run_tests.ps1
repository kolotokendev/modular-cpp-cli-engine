$ErrorActionPreference = "Stop"

$scriptDir = Split-Path -Parent $MyInvocation.MyCommand.Path
$exePath = Join-Path $scriptDir "cmake-build-debug\untitled135.exe"
$workDir = Join-Path $scriptDir ".autotest_tmp"

if (-not (Test-Path $exePath)) {
    Write-Host "[NETACNO] Nije pronadjen exe: $exePath"
    exit 1
}

if (-not (Test-Path $workDir)) {
    New-Item -ItemType Directory -Path $workDir | Out-Null
}

function Invoke-App {
    param([string]$InputText)

    $previous = $ErrorActionPreference
    try {
        $ErrorActionPreference = "Continue"
        $raw = $InputText | & $exePath 2>&1 | ForEach-Object { $_.ToString() } | Out-String
        return $raw
    }
    finally {
        $ErrorActionPreference = $previous
    }
}

function Normalize-Output {
    param([string]$OutputText)
    $result = $OutputText -replace "(?m)^\$\s?", ""
    return $result.Trim()
}

$tests = @(
    @{
        Name   = "wc -w sa navodnicima"
        Setup  = {}
        Input  = 'wc -w "Lorem ipsum dolor sit amet"'
        Assert = {
            param($out, $dir)
            return ($out -notmatch "Error -") -and ($out -match "(^|\D)5(\D|$)")
        }
    },
    @{
        Name   = "touch pravi fajl"
        Setup  = {}
        Input  = "touch test.txt"
        Assert = {
            param($out, $dir)
            return ($out -notmatch "Error -") -and (Test-Path (Join-Path $dir "test.txt"))
        }
    },
    @{
        Name   = "touch prijavi postojeci"
        Setup  = { New-Item -ItemType File -Path (Join-Path $workDir "test.txt") | Out-Null }
        Input  = "touch test.txt"
        Assert = {
            param($out, $dir)
            return $out -match "Error - Fajl vec postoji"
        }
    },
    @{
        Name   = "truncate brise sadrzaj"
        Setup  = { Set-Content -Path (Join-Path $workDir "t.txt") -Value "abc`ndef" -NoNewline }
        Input  = "truncate t.txt"
        Assert = {
            param($out, $dir)
            $path = Join-Path $dir "t.txt"
            if (-not (Test-Path $path)) { return $false }
            $content = Get-Content -Path $path -Raw
            return ($out -notmatch "Error -") -and ($content.Length -eq 0)
        }
    },
    @{
        Name   = "rm brise fajl"
        Setup  = { New-Item -ItemType File -Path (Join-Path $workDir "r.txt") | Out-Null }
        Input  = "rm r.txt"
        Assert = {
            param($out, $dir)
            return ($out -notmatch "Error -") -and (-not (Test-Path (Join-Path $dir "r.txt")))
        }
    },
    @{
        Name   = "tr zamena"
        Setup  = {}
        Input  = 'tr "a:b:c" -":" "."'
        Assert = {
            param($out, $dir)
            return ($out -notmatch "Error -") -and ($out -match "a\.b\.c")
        }
    },
    @{
        Name   = "head prvih 2 reda"
        Setup  = { Set-Content -Path (Join-Path $workDir "h.txt") -Value "line1`nline2`nline3" -NoNewline }
        Input  = "head -n2 h.txt"
        Assert = {
            param($out, $dir)
            return ($out -notmatch "Error -") -and ($out -match "line1") -and ($out -match "line2") -and ($out -notmatch "line3")
        }
    },
    @{
        Name   = "pipeline tr+wc"
        Setup  = {}
        Input  = 'echo "ab:cd" | tr -":" "." | wc -c'
        Assert = {
            param($out, $dir)
            return ($out -notmatch "Error -") -and ($out -match "(^|\D)5(\D|$)")
        }
    },
    @{
        Name   = "nedozvoljen znak van navodnika"
        Setup  = {}
        Input  = "prompt *"
        Assert = {
            param($out, $dir)
            return $out -match "Error - Nedozvoljen znak"
        }
    },
    @{
        Name   = "dozvoljen znak u navodnicima"
        Setup  = {}
        Input  = 'prompt "*@*E"'
        Assert = {
            param($out, $dir)
            return $out -notmatch "Error -"
        }
    }
)

[int]$passed = 0
[int]$failed = 0

foreach ($test in $tests) {
    Get-ChildItem -Path $workDir -Force | Remove-Item -Recurse -Force

    Push-Location $workDir
    try {
        & $test.Setup
        $rawOutput = Invoke-App -InputText $test.Input
        $output = Normalize-Output -OutputText $rawOutput

        $ok = & $test.Assert $output $workDir
        if ($ok) {
            Write-Host "[TACNO] $($test.Name)"
            $passed++
        }
        else {
            Write-Host "[NETACNO] $($test.Name)"
            Write-Host "  Izlaz:"
            Write-Host $output
            $failed++
        }
    }
    catch {
        Write-Host "[NETACNO] $($test.Name)"
        Write-Host "  Exception: $($_.Exception.Message)"
        $failed++
    }
    finally {
        Pop-Location
    }
}

Write-Host ""
Write-Host "Rezultat: TACNO=$passed NETACNO=$failed UKUPNO=$($tests.Count)"

if ($failed -gt 0) { exit 1 }
exit 0
