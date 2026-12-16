@echo off
set "VS_ROOT="
for /f "usebackq tokens=*" %%v in (`"%ProgramFiles(x86)%\Microsoft Visual Studio\Installer\vswhere.exe" -latest -products * -property installationPath`) do set "VS_ROOT=%%v"
if not defined VS_ROOT exit /b 1
set "LAB_ARCH=amd64"
if /i "%RUNNER_ARCH%"=="ARM64" set "LAB_ARCH=arm64"
call "%VS_ROOT%\Common7\Tools\VsDevCmd.bat" -no_logo -arch=%LAB_ARCH% -host_arch=%LAB_ARCH%
if errorlevel 1 exit /b 1
where cl
