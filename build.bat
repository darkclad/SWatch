@echo off
setlocal enabledelayedexpansion

:: SWatch Build Script
:: Usage: build.bat [Debug|Release] [x86|x64] [clean]

set CONFIG=Release
set PLATFORM=x64
set CLEAN=0

:: Parse arguments
:parse_args
if "%~1"=="" goto :done_args
if /i "%~1"=="Debug" set CONFIG=Debug
if /i "%~1"=="Release" set CONFIG=Release
if /i "%~1"=="x86" set PLATFORM=Win32
if /i "%~1"=="x64" set PLATFORM=x64
if /i "%~1"=="clean" set CLEAN=1
shift
goto :parse_args
:done_args

echo.
echo ========================================
echo  SWatch Build Script
echo ========================================
echo  Configuration: %CONFIG%
echo  Platform:      %PLATFORM%
echo ========================================
echo.

:: Find MSBuild - try multiple methods
set MSBUILD=

:: Method 1: Try vswhere (VS 2017+)
set VSWHERE=%ProgramFiles(x86)%\Microsoft Visual Studio\Installer\vswhere.exe
if exist "%VSWHERE%" (
    echo Searching via vswhere...
    for /f "usebackq tokens=*" %%i in (`"%VSWHERE%" -latest -requires Microsoft.Component.MSBuild -find MSBuild\**\Bin\MSBuild.exe 2^>nul`) do (
        set MSBUILD=%%i
    )
    if not "!MSBUILD!"=="" goto :found_msbuild

    :: Try without requirements filter
    for /f "usebackq tokens=*" %%i in (`"%VSWHERE%" -latest -find MSBuild\**\Bin\MSBuild.exe 2^>nul`) do (
        set MSBUILD=%%i
    )
    if not "!MSBUILD!"=="" goto :found_msbuild
)

:: Method 2: Check common VS Build Tools locations
echo Searching common installation paths...

:: VS 2022 Build Tools
for %%p in (
    "%ProgramFiles%\Microsoft Visual Studio\2022\BuildTools\MSBuild\Current\Bin\MSBuild.exe"
    "%ProgramFiles%\Microsoft Visual Studio\2022\Community\MSBuild\Current\Bin\MSBuild.exe"
    "%ProgramFiles%\Microsoft Visual Studio\2022\Professional\MSBuild\Current\Bin\MSBuild.exe"
    "%ProgramFiles%\Microsoft Visual Studio\2022\Enterprise\MSBuild\Current\Bin\MSBuild.exe"
    "%ProgramFiles(x86)%\Microsoft Visual Studio\2022\BuildTools\MSBuild\Current\Bin\MSBuild.exe"
    "%ProgramFiles(x86)%\Microsoft Visual Studio\2022\Community\MSBuild\Current\Bin\MSBuild.exe"
    "%ProgramFiles(x86)%\Microsoft Visual Studio\2022\Professional\MSBuild\Current\Bin\MSBuild.exe"
    "%ProgramFiles(x86)%\Microsoft Visual Studio\2022\Enterprise\MSBuild\Current\Bin\MSBuild.exe"
) do (
    if exist %%p (
        set MSBUILD=%%~p
        goto :found_msbuild
    )
)

:: VS 2019 Build Tools
for %%p in (
    "%ProgramFiles%\Microsoft Visual Studio\2019\BuildTools\MSBuild\Current\Bin\MSBuild.exe"
    "%ProgramFiles%\Microsoft Visual Studio\2019\Community\MSBuild\Current\Bin\MSBuild.exe"
    "%ProgramFiles%\Microsoft Visual Studio\2019\Professional\MSBuild\Current\Bin\MSBuild.exe"
    "%ProgramFiles%\Microsoft Visual Studio\2019\Enterprise\MSBuild\Current\Bin\MSBuild.exe"
    "%ProgramFiles(x86)%\Microsoft Visual Studio\2019\BuildTools\MSBuild\Current\Bin\MSBuild.exe"
    "%ProgramFiles(x86)%\Microsoft Visual Studio\2019\Community\MSBuild\Current\Bin\MSBuild.exe"
    "%ProgramFiles(x86)%\Microsoft Visual Studio\2019\Professional\MSBuild\Current\Bin\MSBuild.exe"
    "%ProgramFiles(x86)%\Microsoft Visual Studio\2019\Enterprise\MSBuild\Current\Bin\MSBuild.exe"
) do (
    if exist %%p (
        set MSBUILD=%%~p
        goto :found_msbuild
    )
)

:: Method 3: Try PATH
where msbuild.exe >nul 2>&1
if %ERRORLEVEL%==0 (
    for /f "tokens=*" %%i in ('where msbuild.exe') do (
        set MSBUILD=%%i
        goto :found_msbuild
    )
)

:: Method 4: Check VS environment variables
if defined VS170COMNTOOLS (
    set MSBUILD=%VS170COMNTOOLS%..\..\MSBuild\Current\Bin\MSBuild.exe
    if exist "!MSBUILD!" goto :found_msbuild
)
if defined VS160COMNTOOLS (
    set MSBUILD=%VS160COMNTOOLS%..\..\MSBuild\Current\Bin\MSBuild.exe
    if exist "!MSBUILD!" goto :found_msbuild
)

:: Not found
echo.
echo ERROR: MSBuild not found!
echo.
echo Please ensure one of the following is installed:
echo   - Visual Studio 2019/2022 with "Desktop development with C++" workload
echo   - Visual Studio Build Tools 2019/2022 with C++ build tools
echo.
echo Or run this script from a "Developer Command Prompt for VS"
echo.
exit /b 1

:found_msbuild
echo Found MSBuild: %MSBUILD%
echo.

:: Clean if requested
if %CLEAN%==1 (
    echo Cleaning...
    "%MSBUILD%" SWatch.sln /t:Clean /p:Configuration=%CONFIG% /p:Platform=%PLATFORM% /v:minimal
    if exist bin rd /s /q bin
    if exist obj rd /s /q obj
    echo Clean complete.
    echo.
)

:: Build
echo Building %CONFIG%^|%PLATFORM%...
echo.

"%MSBUILD%" SWatch.sln /t:Build /p:Configuration=%CONFIG% /p:Platform=%PLATFORM% /v:minimal /m

if %ERRORLEVEL% neq 0 (
    echo.
    echo ========================================
    echo  BUILD FAILED
    echo ========================================
    exit /b %ERRORLEVEL%
)

echo.
echo ========================================
echo  BUILD SUCCESSFUL
echo ========================================
echo.
echo Output: bin\%PLATFORM%\%CONFIG%\
echo   - SWatch.exe
echo   - faces\AnalogClassic.dll
echo.

:: Show output directory
dir /b "bin\%PLATFORM%\%CONFIG%\*.exe" 2>nul
dir /b "bin\%PLATFORM%\%CONFIG%\faces\*.dll" 2>nul

exit /b 0
