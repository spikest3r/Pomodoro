[Setup]
AppName=Pomodoro
AppVersion=1.2
DefaultDirName={autopf}\PomodoroTimer
DefaultGroupName=Pomodoro
OutputDir=output
OutputBaseFilename=PomodoroTimerInstaller
Compression=lzma
SolidCompression=yes

[Files]
Source: "D:\Projects\Pomodoro\build\Desktop_Qt_6_10_1_MinGW_64_bit-Release\deploy\*"; DestDir: "{app}"; Flags: recursesubdirs createallsubdirs

[Icons]
Name: "{autoprograms}\Pomodoro"; Filename: "{app}\PomodoroTimer.exe"
Name: "{commondesktop}\Pomodoro"; Filename: "{app}\PomodoroTimer.exe"

[Run]
Filename: "{app}\PomodoroTimer.exe"; Description: "Launch Pomodoro Timer"; Flags: nowait postinstall skipifsilent