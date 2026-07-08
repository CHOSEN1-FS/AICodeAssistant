@echo off
chcp 65001 >nul
title AI Code Assistant - SSL 配置工具

echo ============================================
echo  AI Code Assistant - OpenSSL 自动安装
echo ============================================
echo.

set "SCRIPT_DIR=%~dp0"
echo 目标目录: %SCRIPT_DIR%

:: 检查是否已有 DLL
if exist "%SCRIPT_DIR%libeay32.dll" if exist "%SCRIPT_DIR%ssleay32.dll" (
    echo [✓] OpenSSL DLL 已存在，无需安装
    goto :check_exe
)

echo [*] 正在从 GitHub 下载 OpenSSL DLL ...
echo.

powershell -Command "& {
    Write-Host '正在下载 libeay32.dll ...';
    $url1 = 'https://github.com/nicedayzhu/OpenSSL-1.0.2u-Win32/raw/master/libeay32.dll';
    $url2 = 'https://github.com/nicedayzhu/OpenSSL-1.0.2u-Win32/raw/master/ssleay32.dll';
    $out1 = '%SCRIPT_DIR%libeay32.dll';
    $out2 = '%SCRIPT_DIR%ssleay32.dll';
    try {
        [Net.ServicePointManager]::SecurityProtocol = [Net.SecurityProtocolType]::Tls12;
        $wc = New-Object System.Net.WebClient;
        $wc.DownloadFile($url1, $out1);
        Write-Host 'libeay32.dll 下载完成';
        $wc.DownloadFile($url2, $out2);
        Write-Host 'ssleay32.dll 下载完成';
    } catch {
        Write-Host '从 GitHub 下载失败，尝试备用源 ...' -ForegroundColor Yellow;
        try {
            $wc.DownloadFile('https://indy.fulgan.com/SSL/openssl-1.0.2u-i386-win32.zip', '%TEMP%\openssl.zip');
            Expand-Archive '%TEMP%\openssl.zip' -DestinationPath '%TEMP%\openssl' -Force;
            Copy-Item '%TEMP%\openssl\openssl-1.0.2u-i386-win32\*.dll' '%SCRIPT_DIR%' -Force;
            Write-Host '备用源下载成功';
        } catch {
            Write-Host '所有自动下载均失败。' -ForegroundColor Red;
            exit 1;
        }
    }
}"

if errorlevel 1 (
    echo.
    echo [!!] 自动下载失败，请手动操作：
    echo.
    echo 方法一（推荐）：下载 IndySockets 的预编译包
    echo   1. 打开网址：
    echo      https://github.com/IndySockets/OpenSSL-Binaries
    echo   2. 下载 openssl-1.0.2q-i386-win32.zip ^(32位版^)
    echo   3. 解压后把 libeay32.dll 和 ssleay32.dll 复制到
    echo      %SCRIPT_DIR%
    echo.
    echo 方法二：用网页浏览器直接下载
    echo   1. 打开 https://github.com/nicedayzhu/OpenSSL-1.0.2u-Win32
    echo   2. 点 libeay32.dll → 点 Download 按钮
    echo   3. 点 ssleay32.dll → 点 Download 按钮
    echo   4. 两个文件放到 %SCRIPT_DIR%
    echo.
    pause
    exit /b 1
)

:check_exe
echo.
if exist "%SCRIPT_DIR%libeay32.dll" if exist "%SCRIPT_DIR%ssleay32.dll" (
    echo [✓] 配置完成！
    echo     已就绪: libeay32.dll + ssleay32.dll
    echo.
    echo 现在可以正常运行 AICodeAssistant.exe 了
) else (
    echo [!] 仍有文件缺失，请手动下载放置
)

echo.
pause
