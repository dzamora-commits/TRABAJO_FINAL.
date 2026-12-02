
@echo off
title Iniciar juego
cd /d "%~dp0"

echo Iniciando el servidor del juego...
start "Servidor Java" cmd /k "cd /d "%~dp0" && java -cp .\JAVA Comunicacion"

timeout /t 3 /nobreak >nul

echo Abriendo el juego...
start "" "%~dp0CPP\main.exe"

exit
