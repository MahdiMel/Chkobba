@echo off
cd /d "%~dp0"
if exist "bin\Release\chkobba_server.exe" (
    start "Chkobba - serveur" "bin\Release\chkobba_server.exe"
    exit /b
)
echo.
echo Le jeu n'est pas encore compile. Une seule fois :
echo   1) Ouvrez Chkobba.cbp avec Code::Blocks
echo   2) En haut, choisissez la cible "Serveur"
echo   3) Menu Build ^> Build   (ou Ctrl+F9)
echo   4) Relancez ce fichier JOUER.bat
echo.
pause
