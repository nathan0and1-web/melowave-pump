@echo off
REM ============================================================
REM  MeloWave Pump - installateur Windows
REM  Copie le plugin VST3 dans le dossier VST3 standard.
REM  Lance ce fichier depuis le dossier de la release dezippee
REM  (a cote de "MeloWave Pump.vst3").
REM ============================================================
setlocal
net session >nul 2>&1
if %errorlevel% neq 0 (
    echo Demande des droits administrateur...
    powershell -Command "Start-Process -FilePath '%~f0' -Verb RunAs"
    exit /b
)
set "SRC=%~dp0"
set "DEST=%CommonProgramFiles%\VST3"
if not exist "%SRC%MeloWave Pump.vst3" (
    echo ERREUR : "MeloWave Pump.vst3" introuvable a cote de cet installateur.
    echo Dezippe d'abord l'archive de la release, puis lance ce fichier
    echo depuis le dossier dezippe.
    pause
    exit /b 1
)
echo Installation de MeloWave Pump dans "%DEST%" ...
if not exist "%DEST%" mkdir "%DEST%"
xcopy "%SRC%MeloWave Pump.vst3" "%DEST%\MeloWave Pump.vst3\" /E /I /Y /Q
if %errorlevel% neq 0 (
    echo ERREUR : impossible de copier le plugin.
    pause
    exit /b 1
)
echo.
echo Termine ! MeloWave Pump est installe.
echo Ouvre ton DAW et rescane les plugins :
echo   FL Studio : Options ^> Manage plugins ^> Find installed plugins
echo   Ableton   : Preferences ^> Plug-ins ^> Rescan
echo   Cubase    : Studio ^> VST Plug-in Manager ^> Rescan
echo Le plugin apparait sous le nom "MeloWave Pump" (MeloWave Studio).
echo Essai gratuit 14 jours inclus, toutes fonctions.
echo.
pause
