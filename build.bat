@echo off
rem Builds one program if its code changed, then runs it
rem Use run-main.bat or run-stress.bat, they call this one
setlocal
cd /d "%~dp0"
set "NAME=%~1"
if "%NAME%"=="" set "NAME=main"

rem Find the compiler: MSYS2 first, then Code::Blocks, then whatever is on PATH
if exist "C:\msys64\ucrt64\bin\g++.exe" (
    set "PATH=C:\msys64\ucrt64\bin;%PATH%"
) else if exist "C:\Program Files\CodeBlocks\MinGW\bin\g++.exe" (
    set "PATH=C:\Program Files\CodeBlocks\MinGW\bin;%PATH%"
)
where g++ >nul 2>nul
if errorlevel 1 (
    echo g++ not found. Install MSYS2 or Code::Blocks with MinGW.
    goto done
)

rem The graphs need gnuplot
if exist "C:\Program Files\gnuplot\bin\gnuplot.exe" set "PATH=%PATH%;C:\Program Files\gnuplot\bin"
where gnuplot >nul 2>nul
if errorlevel 1 echo gnuplot not found, so the graphs won't open. Everything else works.

rem Skip the build if the .exe is newer than the code
set "NEWEST="
if exist "%NAME%.exe" for /f "delims=" %%i in ('dir /b /od "%NAME%.cpp" "%NAME%.exe"') do set "NEWEST=%%i"
if /i "%NEWEST%"=="%NAME%.exe" goto run

echo Building %NAME%.cpp, this takes a few seconds...
g++ -std=c++17 "%NAME%.cpp" -o "%NAME%.exe" -static
if errorlevel 1 (
    echo.
    echo Build failed, fix the errors above and try again.
    goto done
)

:run
echo.
".\%NAME%.exe"

:done
echo.
pause
