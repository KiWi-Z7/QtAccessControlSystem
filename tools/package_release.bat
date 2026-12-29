@echo off
setlocal
rem Build AccessControl in Release mode and create a standalone Windows package.
rem Usage: tools\package_release.bat

set "ROOT=%~dp0.."
set "QT_BIN=D:\Qt\Qt5.12.11\5.12.11\mingw73_64\bin"
set "MINGW_BIN=D:\Qt\Qt5.12.11\Tools\mingw730_64\bin"
set "BUILD=%ROOT%\build-release"
set "DIST=%ROOT%\dist\AccessControl"
set "PATH=%QT_BIN%;%MINGW_BIN%;%PATH%"

echo [1/5] Clean build directory...
if exist "%BUILD%" rmdir /s /q "%BUILD%"
mkdir "%BUILD%"
pushd "%BUILD%"

echo [2/5] qmake + mingw32-make (release)...
"%QT_BIN%\qmake.exe" "%ROOT%\AccessControl.pro" CONFIG+=release CONFIG-=debug_and_release
if errorlevel 1 goto fail
"%MINGW_BIN%\mingw32-make.exe" -j4
if errorlevel 1 goto fail
popd

echo [3/5] Collect exe...
if exist "%DIST%" rmdir /s /q "%DIST%"
mkdir "%DIST%"
if exist "%BUILD%\release\AccessControl.exe" (
    copy /y "%BUILD%\release\AccessControl.exe" "%DIST%\AccessControl.exe" >nul
) else (
    copy /y "%BUILD%\AccessControl.exe" "%DIST%\AccessControl.exe" >nul
)
if errorlevel 1 goto fail

echo [4/5] windeployqt...
pushd "%DIST%"
"%QT_BIN%\windeployqt.exe" --release --no-translations AccessControl.exe
if errorlevel 1 goto fail
popd

echo [5/5] Copy MinGW runtime and README...
copy /y "%MINGW_BIN%\libgcc_s_seh-1.dll" "%DIST%\" >nul
copy /y "%MINGW_BIN%\libstdc++-6.dll" "%DIST%\" >nul
copy /y "%MINGW_BIN%\libwinpthread-1.dll" "%DIST%\" >nul
if errorlevel 1 goto fail
copy /y "%ROOT%\README.md" "%DIST%\README.md" >nul

echo.
echo Done: %DIST%
echo Double-click AccessControl.exe to run.
exit /b 0

:fail
echo.
echo Package failed.
exit /b 1
