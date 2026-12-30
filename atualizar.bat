@echo off
setlocal
cd /d "%~dp0"
echo Vou compilar e instalar o RMA PAN-WR88. Feche o Reaper antes de continuar.
pause

call compilar.bat auto
if errorlevel 1 (
  echo.
  echo A compilacao falhou, entao nada foi instalado. O plugin antigo continua no lugar.
  pause
  exit /b 1
)

call instalar.bat
