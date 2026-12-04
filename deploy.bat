@echo off
chcp 65001 >nul
REM ============================================================
REM VisionHost 一键部署脚本
REM 作用：把 Release exe 及其所有依赖收集到 publish 目录，可直接拷贝到其他机器运行
REM 用法：先用 QtCreator 或命令行编译出 Release 版 exe，再双击本脚本
REM ============================================================

setlocal enabledelayedexpansion

set QT_BIN=C:\Qt\Qt5.14.1\5.14.1\msvc2017_64\bin
set OPENCV_BIN=D:\opencv\opencv\build\x64\vc16\bin
set SRC_EXE=..\build-VisionHost-Desktop_Qt_5_14_1_MSVC2017_64bit-Release\release\VisionHost.exe
set PUBLISH=publish

echo ============================================
echo  VisionHost 部署脚本
echo ============================================

REM 1. 检查 exe 是否存在
if not exist "%SRC_EXE%" (
    echo [错误] 找不到 Release exe: %SRC_EXE%
    echo 请先用 QtCreator 切换到 Release 构建并编译
    pause
    exit /b 1
)

REM 2. 清理并创建发布目录
if exist "%PUBLISH%" rd /s /q "%PUBLISH%"
mkdir "%PUBLISH%"

REM 3. 拷贝主程序
copy /Y "%SRC_EXE%" "%PUBLISH%\" >nul
echo [1/4] 主程序已拷贝

REM 4. windeployqt 自动收集 Qt 依赖（dll/插件/translations）
echo [2/4] 运行 windeployqt 收集 Qt 依赖...
"%QT_BIN%\windeployqt.exe" --release --no-compiler-runtime "%PUBLISH%\VisionHost.exe"
if errorlevel 1 (
    echo [警告] windeployqt 执行有警告，请检查上方输出
)

REM 5. 拷贝 OpenCV 运行时 DLL（用 .pri 里同一套）
echo [3/4] 拷贝 OpenCV DLL...
copy /Y "%OPENCV_BIN%\opencv_world4100.dll" "%PUBLISH%\" >nul
copy /Y "%OPENCV_BIN%\opencv_videoio_ffmpeg4100_64.dll" "%PUBLISH%\" >nul
copy /Y "%OPENCV_BIN%\opencv_videoio_msmf4100_64.dll" "%PUBLISH%\" >nul

REM 6. 拷贝配置文件模板（如有）
if exist "config.ini" copy /Y "config.ini" "%PUBLISH%\" >nul

echo [4/4] 完成！
echo.
echo ============================================
echo  发布目录: %cd%\%PUBLISH%
echo  把整个 publish 文件夹拷贝到目标机器即可运行
echo ============================================
pause
