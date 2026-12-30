@echo off
setlocal
cd /d "%~dp0"

where cmake >nul 2>nul
if errorlevel 1 (
  echo CMake nao encontrado. Veja o passo 1 do LEIA-ME.md e abra uma janela nova.
  goto fail
)

echo [1/3] Preparando o projeto. Na primeira vez, baixa o JUCE.
cmake -S . -B build -A x64
if errorlevel 1 goto fail

echo [2/3] Compilando.
cmake --build build --config Release --parallel
if errorlevel 1 goto fail

echo [3/3] Testando o motor de audio.
ctest --test-dir build -C Release --output-on-failure
if errorlevel 1 goto fail

echo.
echo Pronto. O plugin esta em:
echo %cd%\build\RMAPANWR88_artefacts\Release\VST3\RMA PAN-WR88.vst3
if not "%~1"=="auto" pause
exit /b 0

:fail
echo.
echo Algo falhou. Copie as mensagens acima para investigar.
if not "%~1"=="auto" pause
exit /b 1
