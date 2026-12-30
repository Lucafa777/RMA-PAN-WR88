@echo off
setlocal
set "ORIGEM=%~dp0build\RMAPANWR88_artefacts\Release\VST3\RMA PAN-WR88.vst3"
set "DESTINO=%CommonProgramFiles%\VST3\RMA PAN-WR88.vst3"

if not exist "%ORIGEM%" (
  echo O plugin ainda nao foi compilado. Rode compilar.bat primeiro.
  pause
  exit /b 1
)

rem A pasta de plugins exige administrador: pede a permissao do Windows e continua na nova janela.
net session >nul 2>nul
if errorlevel 1 (
  powershell -NoProfile -Command "Start-Process -FilePath '%~f0' -Verb RunAs"
  exit /b 0
)

echo Instalando o RMA PAN-WR88. Deixe o Reaper fechado.
robocopy "%ORIGEM%" "%DESTINO%" /MIR /R:2 /W:1 >nul
if errorlevel 8 (
  echo Nao consegui copiar. Feche o Reaper e tente de novo.
  pause
  exit /b 1
)
echo Pronto. No Reaper, faca um Re-scan em Preferences, Plug-ins, VST.
pause
exit /b 0
