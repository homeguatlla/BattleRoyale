@echo off
rem Two standalone games side by side on this PC, with LAN sessions instead of Steam.
rem First window: Crear partida. Second window: Jugar.
rem Extra arguments are passed to both games. Save in the editor first: they load what is on disk.

set "UE_EXE=C:\Programas\Epic Games\UE_5.4\Engine\Binaries\Win64\UnrealEditor-Win64-DebugGame.exe"
set "PROJECT=%~dp0BattleRoyale.uproject"
set GAME_ARGS=-game -nosteam "-ini:Engine:[OnlineSubsystem]:DefaultPlatformService=Null" -windowed -ResX=960 -ResY=540 -WinY=40 -log

if not exist "%UE_EXE%" (
    echo Unreal not found: %UE_EXE%
    pause
    exit /b 1
)

start "" "%UE_EXE%" "%PROJECT%" %GAME_ARGS% -WinX=0 %*
start "" "%UE_EXE%" "%PROJECT%" %GAME_ARGS% -WinX=960 %*
