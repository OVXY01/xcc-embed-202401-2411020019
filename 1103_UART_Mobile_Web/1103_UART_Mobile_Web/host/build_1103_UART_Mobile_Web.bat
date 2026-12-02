@echo off
REM 1103_UART_Mobile_Web Keil MDK5 命令行构建脚本（双击或在 CMD 中运行）
REM UV4 路径按本机实际安装位置修改；日志输出到本目录 build.log
set UV4=E:\mdk5\UV4\UV4.exe
set PROJ=C:\Users\Adim\Desktop\1103_UART_Mobile_Web\1103_UART_Mobile_Web\MDK-ARM\1103_UART_Mobile_Web.uvprojx
"%UV4%" -j0 -b "%PROJ%" -o "%~dp0build.log"
echo UV4 exit code: %ERRORLEVEL%
echo 请查看 %~dp0build.log
