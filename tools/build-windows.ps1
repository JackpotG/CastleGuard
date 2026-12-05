param(
    [ValidateSet('all', 'configure', 'build', 'test', 'run')]
    [string]$Action = 'all',
    [ValidateSet('win32', 'wasm')]
    [string]$Platform = 'win32'
)

$ErrorActionPreference = 'Stop'

$repoRoot = (Resolve-Path (Join-Path $PSScriptRoot '..')).Path
$projectRoot = Join-Path $repoRoot 'code\axmol\CastleGuard'
$buildRoot = Join-Path $projectRoot 'build-win'
$axRoot = Join-Path $repoRoot 'engine\axmol'
$vswhere = Join-Path ${env:ProgramFiles(x86)} 'Microsoft Visual Studio\Installer\vswhere.exe'

if (!(Test-Path (Join-Path $axRoot 'core\axmol.cpp') -PathType Leaf)) {
    throw 'Axmol is not installed. Run tools/setup-windows-dev.ps1 first.'
}
if (!(Test-Path $vswhere -PathType Leaf)) {
    throw 'Visual Studio Installer was not found.'
}

$vsRoot = (& $vswhere -latest -products * -requires Microsoft.VisualStudio.Component.VC.Tools.x86.x64 -property installationPath).Trim()
if (!$vsRoot) {
    throw 'Visual Studio 2022 C++ tools were not found.'
}

$cmake = Join-Path $vsRoot 'Common7\IDE\CommonExtensions\Microsoft\CMake\CMake\bin\cmake.exe'
$ninjaBin = Join-Path $vsRoot 'Common7\IDE\CommonExtensions\Microsoft\CMake\Ninja'

if ($Platform -eq 'win32') {
    $vsDevCmd = Join-Path $vsRoot 'Common7\Tools\VsDevCmd.bat'
    $developerEnvironment = & cmd.exe /s /c "`"$vsDevCmd`" -arch=x64 -host_arch=x64 >nul && set"
    if ($LASTEXITCODE -ne 0) {
        throw 'Visual Studio developer environment initialization failed.'
    }
    foreach ($entry in $developerEnvironment) {
        $separator = $entry.IndexOf('=')
        if ($separator -gt 0) {
            [Environment]::SetEnvironmentVariable($entry.Substring(0, $separator), $entry.Substring($separator + 1), 'Process')
        }
    }
}

$env:AX_ROOT = $axRoot
$env:PATH = "$(Join-Path $axRoot 'tools\cmdline');$ninjaBin;$env:PATH"

function Invoke-BuildCommand {
    param(
        [Parameter(Mandatory)]
        [string[]]$Arguments,
        [Parameter(Mandatory)]
        [string]$Name
    )

    New-Item -ItemType Directory -Force -Path $buildRoot | Out-Null
    $stdout = Join-Path $buildRoot "$Name.stdout.log"
    $stderr = Join-Path $buildRoot "$Name.stderr.log"
    $commandLine = ($Arguments | ForEach-Object { if ($_ -match '\s') { '"' + $_ + '"' } else { $_ } }) -join ' '
    $process = Start-Process -FilePath $cmake -ArgumentList $commandLine -WorkingDirectory $projectRoot -NoNewWindow -Wait -PassThru -RedirectStandardOutput $stdout -RedirectStandardError $stderr
    if ($process.ExitCode -ne 0) {
        Write-Host "Command failed. Logs: $stdout and $stderr"
        Get-Content $stderr -Tail 80
        Get-Content $stdout -Tail 80
        throw "$Name failed with exit code $($process.ExitCode)."
    }
    Write-Host "$Name succeeded. Log: $stdout"
}

if ($Platform -eq 'wasm') {
    if ($Action -in @('test', 'run')) {
        throw 'Use all, configure, or build for the WASM target.'
    }
    $buildRoot = Join-Path $projectRoot 'build_wasm'
    $sdkRoot = Join-Path $axRoot 'tools\external\emsdk'
    $toolchain = Join-Path $sdkRoot 'upstream\emscripten\cmake\Modules\Platform\Emscripten.cmake'
    $sdkConfig = Join-Path $sdkRoot '.emscripten'
    if (!(Test-Path $toolchain -PathType Leaf) -or !(Test-Path $sdkConfig -PathType Leaf)) {
        throw 'Emscripten is not installed and activated. Run tools/setup-windows-dev.ps1 -Platform wasm first.'
    }
    $env:EM_CONFIG = $sdkConfig
    $env:EMSDK_PYTHON = (Get-Command python -ErrorAction Stop).Source
    if ($Action -in @('all', 'configure')) {
        Invoke-BuildCommand -Name 'configure' -Arguments @(
            '-S', $projectRoot, '-B', $buildRoot, '-G', 'Ninja',
            "-DCMAKE_TOOLCHAIN_FILE=$toolchain",
            '-DCMAKE_BUILD_TYPE=Release', '-D_AX_TESTS=OFF',
            '-DAX_WASM_THREADS=off', '-DCG_DEBUG_TOOLS=OFF'
        )
    }
    if ($Action -in @('all', 'build')) {
        Invoke-BuildCommand -Name 'build' -Arguments @('--build', $buildRoot, '--target', 'CastleGuard')
    }
    return
}

$needsDesktopConfigure = $Action -in @('build', 'run') -and
    !(Test-Path (Join-Path $buildRoot 'build.ninja') -PathType Leaf)
if ($Action -in @('all', 'configure') -or $needsDesktopConfigure) {
    Invoke-BuildCommand -Name 'configure' -Arguments @(
        '-S', $projectRoot,
        '-B', $buildRoot,
        '-G', 'Ninja',
        '-DCMAKE_BUILD_TYPE=Debug',
        '-D_AX_TESTS=ON',
        '-DCG_DEBUG_TOOLS=ON'
    )
}

if ($Action -in @('all', 'build', 'run')) {
    Invoke-BuildCommand -Name 'build' -Arguments @('--build', $buildRoot, '--target', 'CastleGuard', 'CastleGuard_test')
}

if ($Action -in @('all', 'test')) {
    $testExecutable = Join-Path $buildRoot 'bin\CastleGuard_test\CastleGuard_test.exe'
    if (!(Test-Path $testExecutable -PathType Leaf)) {
        throw 'The test executable is missing. Run tools/build-windows.ps1 -Action build first.'
    }
    Push-Location (Join-Path $projectRoot 'Content')
    try {
        & $testExecutable
        if ($LASTEXITCODE -ne 0) {
            throw "CastleGuard tests failed with exit code $LASTEXITCODE."
        }
    }
    finally {
        Pop-Location
    }
}

if ($Action -eq 'run') {
    $gameExecutable = Join-Path $buildRoot 'bin\CastleGuard\CastleGuard.exe'
    if (!(Test-Path $gameExecutable -PathType Leaf)) {
        throw 'The game executable is missing after the build.'
    }
    Start-Process -FilePath $gameExecutable -WorkingDirectory (Join-Path $projectRoot 'Content')
}
