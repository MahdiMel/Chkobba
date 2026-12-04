@echo off
rem ============================================================
rem  Chkobba : lance le serveur (cache) puis ouvre le jeu dans une
rem  fenetre "application" (Edge ou Chrome, sans barre d'adresse).
rem  Le serveur s'arrete tout seul 15 s apres la fermeture du jeu.
rem  Lancement normal : double-clic sur Lancer_Chkobba.vbs (ou le raccourci Bureau).
rem ============================================================
cd /d "%~dp0"
set "PORT=8080"
set "URL=http://localhost:%PORT%"
set "LOG=%TEMP%\chkobba_server.log"

if not exist "bin\Release\chkobba_server.exe" goto missing

rem 1) Serveur en arriere-plan. --no-open : on ouvre nous-memes la fenetre application (sinon 2 fenetres).
rem    --no-pause : jamais de fenetre invisible bloquee. Journal : %TEMP%\chkobba_server.log
start "" /B "bin\Release\chkobba_server.exe" --bind 0.0.0.0 --port %PORT% --no-open --no-pause --auto-exit 15 >"%LOG%" 2>&1

rem 2) Attendre que le port soit ouvert (10 s maximum). "ping -n 2" = pause d'environ 1 seconde.
set /a TRIES=0
:wait
netstat -ano | findstr /R /C:":%PORT% *0\.0\.0\.0:0" >nul && goto ready
set /a TRIES+=1
if %TRIES% GEQ 10 goto ready
ping -n 2 127.0.0.1 >nul
goto wait
:ready

rem 3) Navigateur : Edge, sinon Chrome, sinon le navigateur par defaut (avec barre d'adresse).
set "BROWSER="
for %%B in ("%ProgramFiles(x86)%\Microsoft\Edge\Application\msedge.exe" "%ProgramFiles%\Microsoft\Edge\Application\msedge.exe" "%ProgramFiles%\Google\Chrome\Application\chrome.exe" "%ProgramFiles(x86)%\Google\Chrome\Application\chrome.exe" "%LocalAppData%\Google\Chrome\Application\chrome.exe") do if not defined BROWSER if exist "%%~B" set "BROWSER=%%~B"
if defined BROWSER start "" "%BROWSER%" --app=%URL% --window-size=1150,800
if not defined BROWSER start "" %URL%
exit /b

:missing
echo Le jeu n'est pas encore compile.
echo Ouvrez Chkobba.cbp avec Code::Blocks, choisissez la cible Serveur, puis Build ^> Build ^(Ctrl+F9^).
pause
exit /b
