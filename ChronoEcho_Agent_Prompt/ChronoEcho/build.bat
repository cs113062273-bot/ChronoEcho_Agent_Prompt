@echo off
REM ============================================================
REM  CHRONO ECHO one-click build (Windows + MSYS2 UCRT64)
REM  需求：C:\msys64 已安裝 mingw-w64-ucrt-x86_64-gcc 與 mingw-w64-ucrt-x86_64-allegro
REM  用法：build.bat        編譯遊戲並複製 DLL（之後可直接雙擊 ChronoEcho.exe）
REM        build.bat test   編譯並執行單元測試
REM  不需要 make：直接呼叫 g++，方便在任何電腦上重現。
REM  （有 make 的話也可以用 Makefile：make / make test / make dist）
REM ============================================================
setlocal
set "MSYS=C:\msys64\ucrt64\bin"
if not exist "%MSYS%\g++.exe" (
    echo [ERROR] %MSYS%\g++.exe not found. Install MSYS2 UCRT64 and Allegro 5 first.
    pause
    exit /b 1
)
set "PATH=%MSYS%;%PATH%"
cd /d "%~dp0"

if /i "%1"=="test" goto test

echo Building ChronoEcho.exe ...
g++ -std=c++17 -O2 -Wall -Wextra -Wno-unused-parameter src\*.cpp -o ChronoEcho.exe ^
    -lallegro_main -lallegro_primitives -lallegro_ttf -lallegro_font ^
    -lallegro_acodec -lallegro_audio -lallegro_image -lallegro
if errorlevel 1 (
    echo [ERROR] Build failed.
    exit /b 1
)

REM 複製執行需要的 DLL（清單由 ldd ChronoEcho.exe 取得）
for %%D in (allegro-5.2 allegro_audio-5.2 allegro_acodec-5.2 allegro_font-5.2 allegro_image-5.2 ^
            allegro_primitives-5.2 allegro_ttf-5.2 libgcc_s_seh-1 libstdc++-6 libwinpthread-1 ^
            libdumb libFLAC libopusfile-0 libopus-0 libvorbisfile-3 libvorbis-0 libogg-0 libwebp-7 ^
            libsharpyuv-0 libopenal-1 libfreetype-6 libbrotlidec libbrotlicommon libbz2-1 ^
            libharfbuzz-0 libpng16-16 zlib1 libgraphite2 libglib-2.0-0 libintl-8 libiconv-2 libpcre2-8-0) do (
    if exist "%MSYS%\%%D.dll" copy /y "%MSYS%\%%D.dll" . >nul
)
echo Done. Run ChronoEcho.exe (or run.bat).
goto end

:test
echo Building tests.exe ...
g++ -std=c++17 -O2 -Wall -Wextra -Isrc tests\tests.cpp src\Progress.cpp src\Items.cpp src\TileMap.cpp src\Lang.cpp -o tests.exe
if errorlevel 1 exit /b 1
"%~dp0tests.exe"

:end
endlocal
