@echo off
rem Builds the physics core library (../physics-core) for the Unreal game.
rem
rem Run this once after cloning, and again whenever the physics core changes.
rem The game links the result: game\ThirdParty\PhysicsCore\Win64\physics_core.lib
rem
rem Why a separate build: the core needs strict floating-point maths (/fp:strict) so flights repeat
rem exactly; Unreal compiles game code with /fp:fast. See game\docs\b3-physics-adapter.md.
rem
rem It must use the same compiler as Unreal (MSVC 14.44, the "v143" toolset) and Unreal's runtime
rem library (Release, /MD), or Unreal's linker will refuse the library.
setlocal

set "GAME_DIR=%~dp0.."
set "CORE_DIR=%GAME_DIR%\..\physics-core"
set "BUILD_DIR=%GAME_DIR%\Intermediate\PhysicsCoreBuild"
set "OUT_DIR=%GAME_DIR%\ThirdParty\PhysicsCore\Win64"
set "MSVC_VERSION=14.44"

rem Find CMake: the copy inside Visual Studio, via Microsoft's vswhere tool.
set "VSWHERE=%ProgramFiles(x86)%\Microsoft Visual Studio\Installer\vswhere.exe"
if not exist "%VSWHERE%" (
  echo ERROR: vswhere.exe not found. Is Visual Studio installed?
  exit /b 1
)
for /f "usebackq delims=" %%i in (`"%VSWHERE%" -latest -property installationPath`) do set "VS_DIR=%%i"
set "CMAKE=%VS_DIR%\Common7\IDE\CommonExtensions\Microsoft\CMake\CMake\bin\cmake.exe"
if not exist "%CMAKE%" (
  echo ERROR: CMake not found in Visual Studio at "%CMAKE%".
  exit /b 1
)

echo Configuring the physics core with MSVC %MSVC_VERSION% ...
"%CMAKE%" -S "%CORE_DIR%" -B "%BUILD_DIR%" -A x64 -T v143,version=%MSVC_VERSION%
if errorlevel 1 (
  echo ERROR: CMake configure failed. Is the MSVC %MSVC_VERSION% build tools component installed?
  exit /b 1
)

echo Building the physics_core library (Release) ...
"%CMAKE%" --build "%BUILD_DIR%" --config Release --target physics_core
if errorlevel 1 (
  echo ERROR: the physics core library did not build.
  exit /b 1
)

if not exist "%OUT_DIR%" mkdir "%OUT_DIR%"
copy /y "%BUILD_DIR%\Release\physics_core.lib" "%OUT_DIR%\physics_core.lib" >nul
if errorlevel 1 (
  echo ERROR: could not copy the library to "%OUT_DIR%".
  exit /b 1
)

echo.
echo SUCCESS: physics core library ready at
echo   %OUT_DIR%\physics_core.lib
exit /b 0
