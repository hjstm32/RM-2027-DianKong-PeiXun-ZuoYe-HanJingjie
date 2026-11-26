@echo off
chcp 65001 >nul
setlocal

rem ============================================================
rem  一键烧录：OpenOCD + ST-Link V2
rem  用法：把板子和 ST-Link 接好，双击本文件即可
rem ============================================================

set "TOOLCHAIN=D:\CLion\CLion2026.2.2\arm\bin"
set "OPENOCD=D:\OpenOCD\bin\openocd.exe"
set "MAKE=D:\CLion\CLion2026.2.2\bin\mingw\bin\mingw32-make.exe"

set "PATH=%TOOLCHAIN%;%PATH%"

cd /d "%~dp0"

echo [1/2] 编译...
"%MAKE%" || goto :err

echo.
echo [2/2] 烧录...
if not exist "%OPENOCD%" (
    echo 找不到 OpenOCD: %OPENOCD%
    echo 请改成你自己机器上的路径
    goto :err
)

"%OPENOCD%" -f interface/stlink.cfg -f target/stm32f1x.cfg ^
    -c "program build/firmware.elf verify reset exit"
if errorlevel 1 goto :err

echo.
echo 烧录完成，板子已复位运行。
pause
exit /b 0

:err
echo.
echo 出错了，看上面的提示。
pause
exit /b 1
