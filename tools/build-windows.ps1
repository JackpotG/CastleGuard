param(
    [ValidateSet('all', 'configure', 'build', 'test', 'run')]
    [string]$Action = 'all',
    [ValidateSet('win32', 'wasm')]
    [string]$Platform = 'win32',
    [switch]$GameOnly
)

$ErrorActionPreference = 'Stop'
if ($GameOnly -and ($Action -ne 'build' -or $Platform -ne 'win32')) {
    throw 'Use -GameOnly with -Action build on Windows.'
}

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
        # Windows PowerShell treats assigning an empty value as deletion.
        if ($separator -gt 0 -and $separator -lt $entry.Length - 1) {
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
    Write-Host "Starting $Name. Log: $stdout"
    # -Wait also waits for long-lived MSVC helpers. Only CMake owns the result of this step.
    $process = Start-Process -FilePath $cmake -ArgumentList $commandLine -WorkingDirectory $projectRoot -NoNewWindow -PassThru -RedirectStandardOutput $stdout -RedirectStandardError $stderr
    try {
        # Retain the process handle so Windows PowerShell can read ExitCode after a fast no-op build.
        $null = $process.Handle
        while (!$process.WaitForExit(10000)) {
            $elapsed = [int]((Get-Date) - $process.StartTime).TotalSeconds
            Write-Host "$Name running ($elapsed s). Log: $stdout"
        }
        $process.WaitForExit() # Flush both redirected streams before reading diagnostics.
        $exitCode = $process.ExitCode
    }
    finally {
        $process.Dispose()
    }
    if ($exitCode -ne 0) {
        Write-Host "Command failed. Logs: $stdout and $stderr"
        Get-Content -LiteralPath $stderr -Tail 80 -Encoding UTF8
        # Other Ninja jobs may have printed thousands of include paths since the first error.
        $errors = Select-String -LiteralPath $stdout -Pattern '\berror (C|LNK|MSB)\d+\b' -Encoding UTF8 | Select-Object -First 12
        if ($errors) { $errors | ForEach-Object { Write-Host $_.Line } }
        else { Get-Content -LiteralPath $stdout -Tail 80 -Encoding UTF8 }
        throw "$Name failed with exit code $exitCode."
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

function Test-MissingHeaderDependencies {
    # AppDelegate always includes headers. Zero recorded deps means Ninja missed
    # MSVC's localized /showIncludes prefix and may silently reuse stale objects.
    $deps = Join-Path $buildRoot '.ninja_deps'
    $probe = 'CMakeFiles/CastleGuard.dir/Source/App/AppDelegate.cpp.obj'
    if (!(Test-Path -LiteralPath $deps) -or !(Test-Path (Join-Path $buildRoot $probe))) {
        return $false
    }
    $summary = & (Join-Path $ninjaBin 'ninja.exe') -C $buildRoot -t deps $probe | Select-Object -Index 0
    return $summary -match '#deps 0,'
}

function Reset-DesktopCompilerProbes {
    Write-Host 'Missing MSVC header dependencies. Redetecting the compiler and rebuilding once.'
    # Keep CMakeCache.txt and all project options. Only invalidate the cached
    # C/C++ compiler probes and the bad dependency database.
    $suffix = '.backup-' + [Guid]::NewGuid().ToString('N')
    foreach ($compiler in 'CMakeCCompiler.cmake', 'CMakeCXXCompiler.cmake') {
        Get-ChildItem -Path (Join-Path $buildRoot "CMakeFiles\*\$compiler") -File |
            ForEach-Object { Rename-Item -LiteralPath $_.FullName -NewName ($_.Name + $suffix) }
    }
    Rename-Item -LiteralPath (Join-Path $buildRoot '.ninja_deps') -NewName ('.ninja_deps' + $suffix)
}

if ($Action -ne 'test') {
    # CMake's compiler probe and Ninja must see the same /showIncludes bytes.
    # In VS Code, Windows PowerShell can start with different input/output code pages.
    $inputEncoding = [Console]::InputEncoding
    $outputEncoding = [Console]::OutputEncoding
    try {
        [Console]::InputEncoding = [Text.UTF8Encoding]::new($false)
        [Console]::OutputEncoding = [Text.UTF8Encoding]::new($false)
        $configured = Test-Path (Join-Path $buildRoot 'build.ninja') -PathType Leaf
        $repair = $configured -and (Test-MissingHeaderDependencies)
        if ($repair) { Reset-DesktopCompilerProbes }
        if ($Action -in @('all', 'configure') -or !$configured -or $repair) {
            $options = @('-S', $projectRoot, '-B', $buildRoot, '-G', 'Ninja')
            if (!$configured -or $Action -in @('all', 'configure')) {
                $options += @('-DCMAKE_BUILD_TYPE=Debug', '-D_AX_TESTS=ON', '-DCG_DEBUG_TOOLS=ON')
            }
            Invoke-BuildCommand -Name 'configure' -Arguments $options
        }
        if ($Action -in @('all', 'build', 'run')) {
            $targets = @('CastleGuard')
            if (!$GameOnly) { $targets += 'CastleGuard_test' }
            Invoke-BuildCommand -Name 'build' -Arguments (@('--build', $buildRoot, '--target') + $targets)
            if (Test-MissingHeaderDependencies) {
                throw 'Ninja still recorded no MSVC header dependencies. Check /showIncludes in build.stdout.log.'
            }
        }
    }
    finally {
        [Console]::InputEncoding = $inputEncoding
        [Console]::OutputEncoding = $outputEncoding
    }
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
