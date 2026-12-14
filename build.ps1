# Build script for RoN_ModAmmoNameFix
#
# Requirements:
#   - Visual Studio 2022 (or Build Tools) + Windows SDK
#   - UE4SS v4.0.0 source with deps/first/Unreal (UEPseudo) checked out
#   - Third-party headers: imgui, ImGuiColorTextEdit, IconFontCppHeaders,
#     fmt, zydis, zycore, PolyHook_2_0
#   - UE4SS.lib generated from the game's UE4SS.dll (see tools/make_import_lib.py)
#
# Set the paths below, then run:
#   powershell -ExecutionPolicy Bypass -File build.ps1

$ErrorActionPreference = 'Stop'

# ---------------------------------------------------------------------------
# Paths (edit these)
# ---------------------------------------------------------------------------
$UE4SS_SRC   = 'C:\path\to\RE-UE4SS-4.0.0'      # folder containing UE4SS/ and deps/
$THIRD_PARTY = 'C:\path\to\third_party'          # folder containing imgui-1.92.1, fmt-11.2.0, ...
$UE4SS_LIB   = 'C:\path\to\UE4SS.lib'            # generated from the game's UE4SS.dll

$VCVARS = 'C:\Program Files (x86)\Microsoft Visual Studio\2022\BuildTools\VC\Auxiliary\Build\vcvars64.bat'

# ---------------------------------------------------------------------------
$src = Join-Path $PSScriptRoot 'src\dllmain.cpp'
$out = Join-Path $PSScriptRoot 'main.dll'
$fmt_src = Join-Path $THIRD_PARTY 'fmt-11.2.0\src\format.cc'

if (!(Test-Path $fmt_src)) {
    Write-Error "fmt source not found: $fmt_src"
}

$includes = @()

# UE4SS headers
$includes += (Join-Path $UE4SS_SRC 'UE4SS\include')
$includes += (Join-Path $UE4SS_SRC 'deps\first\Unreal\include')
$includes += (Join-Path $UE4SS_SRC 'deps\first\Unreal\include\Unreal')
$includes += (Join-Path $UE4SS_SRC 'deps\first\Unreal\include\Unreal\Core')
$includes += (Join-Path $UE4SS_SRC 'deps\first\Unreal\generated_include')

# UE4SS first-party helpers (File, String, Input, Helpers, ...)
Get-ChildItem (Join-Path $UE4SS_SRC 'deps\first') -Directory -ErrorAction SilentlyContinue |
    ForEach-Object {
        $inc = Join-Path $_.FullName 'include'
        if (Test-Path $inc) { $includes += $inc }
    }

# Third-party headers
$third = @(
    'imgui-1.92.1',
    'imgui-1.92.1\backends',
    'ImGuiColorTextEdit-1.2.0',
    'IconFontCppHeaders-main',
    'fmt-11.2.0\include',
    'zydis-4.1.1\include',
    'zycore-c-1.5.2\include'
)
foreach ($t in $third) {
    $p = Join-Path $THIRD_PARTY $t
    if (Test-Path $p) { $includes += $p }
}
Get-ChildItem $THIRD_PARTY -Directory -Filter 'PolyHook_2_0-*' -ErrorAction SilentlyContinue |
    ForEach-Object { $includes += $_.FullName }

$incArgs = ($includes | ForEach-Object { '/I"' + $_ + '"' }) -join ' '

$defines = @(
    '/std:c++20', '/EHsc', '/MD', '/O2', '/utf-8',
    '/DNDEBUG', '/DWIN32', '/D_WINDOWS',
    '/DUNICODE', '/D_UNICODE',
    '/DUE_BUILD_SHIPPING=1',
    '/DUBT_COMPILED_PLATFORM=Windows',
    '/DPLATFORM_WINDOWS=1', '/DPLATFORM_MICROSOFT=1', '/DPLATFORM_DESKTOP=1',
    '/DWITH_EDITOR=0',
    '/D_WIN32_WINNT=0x0A00', '/DWINVER=0x0A00', '/DNTDDI_VERSION=0x0A000000',
    '/D_SILENCE_ALL_CXX17_DEPRECATION_WARNINGS'
) -join ' '

$cmd = "call `"$VCVARS`" >nul && cd /d `"$PSScriptRoot`" && cl /nologo $defines $incArgs `"$src`" `"$fmt_src`" /link /DLL /OUT:`"$out`" `"$UE4SS_LIB`""
cmd /c $cmd

if (Test-Path $out) {
    Write-Host "Built: $out"
} else {
    Write-Error "Build failed"
}
