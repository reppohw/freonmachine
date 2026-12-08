@echo off
rem Freon Machine para Windows: copia el programa a tu carpeta de usuario, lo arranca y abre su pantalla en el navegador.
rem Lo tuyo (estado, memorias, ajustes, samples añadidos) vive en %APPDATA%\Freon Machine y nunca se sustituye.
chcp 65001 >nul
title Freon Machine
set "RES=%~dp0programa"
set "SUP=%APPDATA%\Freon Machine"
rem ya en marcha: solo se abre la pantalla
tasklist /fi "imagename eq freon-machine.exe" 2>nul | find /i "freon-machine.exe" >nul && (start "" http://127.0.0.1:8080 & exit /b 0)
for %%d in (bin ui samples breaks) do if not exist "%SUP%\%%d" mkdir "%SUP%\%%d"
rem programa y web: siempre los de esta versión; samples y breaks: solo los que falten
copy /y "%RES%\bin\freon-machine.exe" "%SUP%\bin\" >nul || (echo No pude copiar el programa a "%SUP%". & pause & exit /b 1)
copy /y "%RES%\ui\*" "%SUP%\ui\" >nul
robocopy "%RES%\samples" "%SUP%\samples" /e /xc /xn /xo /r:1 /w:1 /njh /njs /nfl /ndl /np >nul
robocopy "%RES%\breaks" "%SUP%\breaks" /e /xc /xn /xo /r:1 /w:1 /njh /njs /nfl /ndl /np >nul
rem que Windows no vuelva a preguntar por cada archivo bajado de internet
powershell -NoProfile -Command "Get-ChildItem -LiteralPath $env:SUP -Recurse | Unblock-File" >nul 2>&1
cd /d "%SUP%"
rem la pantalla, en cuanto la Freon esté lista (unos segundos)
start "" /min cmd /c "timeout /t 4 /nobreak >nul & start "" http://127.0.0.1:8080"
echo Freon Machine en marcha. Pantalla: http://127.0.0.1:8080
echo Para apagarla, cierra esta ventana (guarda antes lo que tengas).
echo.
"%SUP%\bin\freon-machine.exe" --entrada none
if errorlevel 1 (echo. & echo La Freon se ha cerrado con un error. Haz una foto de esta ventana para Jorge. & pause)
