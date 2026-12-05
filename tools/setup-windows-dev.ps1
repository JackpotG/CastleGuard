param(
    [ValidateSet('win32', 'wasm')]
    [string]$Platform = 'win32',
    [switch]$PersistUserEnvironment
)

$ErrorActionPreference = 'Stop'

$repoRoot = (Resolve-Path (Join-Path $PSScriptRoot '..')).Path
$axRoot = Join-Path $repoRoot 'engine\axmol'
$oneKiss = Join-Path $axRoot '1k\1kiss.ps1'
$externalRoot = Join-Path $axRoot 'tools\external'
$profilePath = Join-Path $externalRoot 'castleguard.build.profiles'
$axmolRemote = 'https://gitee.com/simdsoft/axmol.git'
$axmolTag = 'v2.11.5'
$axmolCommit = '6c0dce6db4660feafe29dabb1ab3506ee76b0931'
$emsdkRemote = 'https://gitee.com/try/emsdk.git'
$emsdkVersion = '3.1.73'
$emsdkCommit = '6abe5123c34a7751a2d5b679e856b2591ba04145'

function Invoke-Git {
    param(
        [Parameter(Mandatory)]
        [string[]]$Arguments,
        [string]$SafeDirectory
    )

    $gitArguments = @()
    if ($SafeDirectory) {
        $gitArguments += @('-c', "safe.directory=$($SafeDirectory -replace '\\', '/')")
    }
    $gitArguments += $Arguments
    # Windows PowerShell 5.1 reports Git's normal stderr progress as a native error.
    # Keep it for diagnostics and decide from the Git exit code.
    $ErrorActionPreference = 'Continue'
    $output = & git @gitArguments 2>&1
    if ($LASTEXITCODE -ne 0) {
        throw "git $($Arguments -join ' ') failed:`n$($output -join "`n")"
    }
    $output | Where-Object { $_ -is [string] }
}

function Assert-RemoteTag {
    param(
        [Parameter(Mandatory)]
        [string]$Remote,
        [Parameter(Mandatory)]
        [string]$Tag,
        [Parameter(Mandatory)]
        [string]$ExpectedCommit
    )

    $tagLine = Invoke-Git -Arguments @('ls-remote', '--tags', $Remote, "refs/tags/$Tag")
    $actualCommit = (($tagLine | Select-Object -First 1) -split '\s+')[0]
    if ($actualCommit -ne $ExpectedCommit) {
        throw "Tag $Tag at $Remote resolved to $actualCommit, expected $ExpectedCommit."
    }
}

if (!(Get-Command git -ErrorAction SilentlyContinue)) {
    throw 'Git was not found. Install Git for Windows before running this script.'
}

if (!(Test-Path $oneKiss -PathType Leaf)) {
    Assert-RemoteTag -Remote $axmolRemote -Tag $axmolTag -ExpectedCommit $axmolCommit
    New-Item -ItemType Directory -Force -Path (Split-Path $axRoot -Parent) | Out-Null
    Write-Host "Cloning Axmol $axmolTag into $axRoot"
    Invoke-Git -Arguments @('clone', '--depth', '1', '--branch', $axmolTag, $axmolRemote, $axRoot)
}

if (!(Test-Path $oneKiss -PathType Leaf)) {
    throw "Axmol is missing at $axRoot. Install the v2.11.5 engine before running this script."
}

$installedAxmolCommit = (Invoke-Git -SafeDirectory $axRoot -Arguments @('-C', $axRoot, 'rev-parse', 'HEAD') | Select-Object -First 1).Trim()
if ($installedAxmolCommit -ne $axmolCommit) {
    throw "Axmol at $axRoot is $installedAxmolCommit, expected $axmolTag ($axmolCommit)."
}

$vswhere = Join-Path ${env:ProgramFiles(x86)} 'Microsoft Visual Studio\Installer\vswhere.exe'
if (!(Test-Path $vswhere -PathType Leaf)) {
    throw 'Visual Studio Installer was not found. Install Visual Studio 2022 with Desktop development with C++.'
}

$vsRoot = (& $vswhere -latest -products * -requires Microsoft.VisualStudio.Component.VC.Tools.x86.x64 -property installationPath).Trim()
if (!$vsRoot) {
    throw 'Visual Studio 2022 C++ tools were not found.'
}

$cmakeBin = Join-Path $vsRoot 'Common7\IDE\CommonExtensions\Microsoft\CMake\CMake\bin'
$ninjaBin = Join-Path $vsRoot 'Common7\IDE\CommonExtensions\Microsoft\CMake\Ninja'
if (!(Test-Path (Join-Path $cmakeBin 'cmake.exe')) -or !(Test-Path (Join-Path $ninjaBin 'ninja.exe'))) {
    throw 'Visual Studio CMake or Ninja is missing. Repair the Desktop development with C++ workload.'
}

New-Item -ItemType Directory -Force -Path $externalRoot | Out-Null
[System.IO.File]::WriteAllText($profilePath, "cmake=3.23.0+`nninja=1.10.0+`n")

if ($Platform -eq 'wasm') {
    $emsdkRoot = Join-Path $externalRoot 'emsdk'
    $emsdkGit = Join-Path $emsdkRoot '.git'
    if (!(Test-Path $emsdkGit -PathType Container)) {
        Assert-RemoteTag -Remote $emsdkRemote -Tag $emsdkVersion -ExpectedCommit $emsdkCommit
        Write-Host "Cloning emsdk $emsdkVersion into $emsdkRoot"
        Invoke-Git -Arguments @('clone', '--depth', '1', '--branch', $emsdkVersion, $emsdkRemote, $emsdkRoot)
    }

    $installedEmsdkCommit = (Invoke-Git -SafeDirectory $emsdkRoot -Arguments @('-C', $emsdkRoot, 'rev-parse', 'HEAD') | Select-Object -First 1).Trim()
    if ($installedEmsdkCommit -ne $emsdkCommit) {
        Assert-RemoteTag -Remote $emsdkRemote -Tag $emsdkVersion -ExpectedCommit $emsdkCommit
        Invoke-Git -SafeDirectory $emsdkRoot -Arguments @('-C', $emsdkRoot, 'fetch', '--depth', '1', $emsdkRemote, "refs/tags/$emsdkVersion")
        Invoke-Git -SafeDirectory $emsdkRoot -Arguments @('-C', $emsdkRoot, 'checkout', '--detach', 'FETCH_HEAD')
        $installedEmsdkCommit = (Invoke-Git -SafeDirectory $emsdkRoot -Arguments @('-C', $emsdkRoot, 'rev-parse', 'HEAD') | Select-Object -First 1).Trim()
        if ($installedEmsdkCommit -ne $emsdkCommit) {
            throw "emsdk at $emsdkRoot is $installedEmsdkCommit, expected $emsdkVersion ($emsdkCommit)."
        }
    }
}

$axCli = Join-Path $axRoot 'tools\cmdline'
$env:AX_ROOT = $axRoot
$env:PATH = "$axCli;$cmakeBin;$ninjaBin;$env:PATH"
$Global:is_axmol_engine = Test-Path (Join-Path $axRoot 'core\axmol.cpp') -PathType Leaf
$Global:__1k_user_profile = $profilePath

if ($Platform -eq 'wasm') {
    # Activate the pinned SDK before 1kiss can pull the checkout or choose a newer compiler.
    $python = (Get-Command python -ErrorAction Stop).Source
    $emsdkScript = Join-Path $emsdkRoot 'emsdk.py'
    & $python $emsdkScript install $emsdkVersion
    if ($LASTEXITCODE -ne 0) { throw "emsdk $emsdkVersion installation failed." }
    & $python $emsdkScript activate $emsdkVersion
    if ($LASTEXITCODE -ne 0) { throw "emsdk $emsdkVersion activation failed." }
    . (Join-Path $emsdkRoot 'emsdk_env.ps1')

    $compiler = Join-Path $emsdkRoot 'upstream\emscripten\emcc.bat'
    $compilerVersion = & $compiler --version
    if ($LASTEXITCODE -ne 0 -or ($compilerVersion -join "`n") -notmatch "\b$([regex]::Escape($emsdkVersion))\b") {
        throw "The installed compiler did not report Emscripten $emsdkVersion."
    }
}

if ($PersistUserEnvironment) {
    [Environment]::SetEnvironmentVariable('AX_ROOT', $axRoot, 'User')
    $userPath = [Environment]::GetEnvironmentVariable('Path', 'User')
    $entries = @($userPath -split ';' | Where-Object { $_ })
    if ($entries -notcontains $axCli) {
        [Environment]::SetEnvironmentVariable('Path', "$axCli;$userPath".TrimEnd(';'), 'User')
    }
}

Write-Host "Setting up Axmol $Platform tools from $axRoot"
. $oneKiss -setupOnly -p $Platform -prefix $externalRoot

# Axmol's 1kiss dependency packages are mirrored on Gitee. Create the marker
# only after tool setup succeeds because some axslcc release assets are GitHub-only.
[System.IO.File]::WriteAllText(
    (Join-Path $axRoot '1k\.gitee'),
    "Use Axmol's Gitee-hosted 1kiss dependency mirror for this local build.`n"
)
