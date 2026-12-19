#ifndef PackageDir
  #error PackageDir is required
#endif

#ifndef OutputPath
  #error OutputPath is required
#endif

#define AppName "Tudjix Lab Cinema Color"
#define AppVersion "1.0.0"
#define AppPublisher "Tudjix Lab"
#define AppURL "https://github.com/TudjixLab/obs-cinema-color"

[Setup]
AppId=TudjixLab.CinemaColor
AppName={#AppName}
AppVersion={#AppVersion}
AppVerName={#AppName}
AppPublisher={#AppPublisher}
AppPublisherURL={#AppURL}
AppSupportURL={#AppURL}/issues
AppUpdatesURL={#AppURL}/releases
DefaultDirName={code:FindOBS}
DisableDirPage=no
DisableProgramGroupPage=yes
UsePreviousAppDir=yes
OutputDir={#OutputPath}
OutputBaseFilename=TudjixLab-CinemaColor-Setup-x64
SetupIconFile=..\resources\CinemaColor.ico
UninstallDisplayIcon={app}\obs-plugins\64bit\tudjix-cinema-color.dll
UninstallFilesDir={app}\uninstall-cinema-color
UninstallDisplayName={#AppName}
LicenseFile=..\LICENSE
Compression=lzma2/ultra64
SolidCompression=yes
WizardStyle=modern
ArchitecturesAllowed=x64compatible
ArchitecturesInstallIn64BitMode=x64compatible
PrivilegesRequired=admin
CloseApplications=yes
RestartApplications=no
VersionInfoVersion=1.0.0.0
VersionInfoCompany={#AppPublisher}
VersionInfoDescription={#AppName} Installer
VersionInfoProductName={#AppName}
VersionInfoProductVersion=1.0.0

[Languages]
Name: "english"; MessagesFile: "compiler:Default.isl"
Name: "russian"; MessagesFile: "compiler:Languages\Russian.isl"

[CustomMessages]
english.OBSDirectory=Select the OBS Studio installation folder.
russian.OBSDirectory=Выберите каталог установки OBS Studio.
english.InvalidOBS=OBS Studio was not found in the selected folder. Select the folder containing bin\64bit\obs64.exe.
russian.InvalidOBS=OBS Studio не найден в выбранном каталоге. Укажите папку, содержащую bin\64bit\obs64.exe.
english.RunOBS=Launch OBS Studio
russian.RunOBS=Запустить OBS Studio
english.CloseOBS=Close OBS Studio before installing or uninstalling Cinema Color.
russian.CloseOBS=Закройте OBS Studio перед установкой или удалением Cinema Color.

[Files]
Source: "{#PackageDir}\obs-plugins\64bit\tudjix-cinema-color.dll"; DestDir: "{app}\obs-plugins\64bit"; Flags: ignoreversion
Source: "{#PackageDir}\data\obs-plugins\tudjix-cinema-color\*"; DestDir: "{app}\data\obs-plugins\tudjix-cinema-color"; Flags: ignoreversion recursesubdirs createallsubdirs

[Run]
Filename: "{app}\bin\64bit\obs64.exe"; WorkingDir: "{app}\bin\64bit"; Description: "{cm:RunOBS}"; Flags: nowait postinstall skipifsilent runasoriginaluser

[Code]
function IsOBSDirectory(Path: String): Boolean;
begin
  Result :=
    FileExists(AddBackslash(Path) + 'bin\64bit\obs64.exe') and
    DirExists(AddBackslash(Path) + 'obs-plugins\64bit');
end;

function FindOBS(Param: String): String;
var
  Path: String;
begin
  Result := ExpandConstant('{autopf}\obs-studio');

  if RegQueryStringValue(
    HKLM64,
    'SOFTWARE\OBS Studio',
    '',
    Path
  ) then
  begin
    if IsOBSDirectory(Path) then
    begin
      Result := Path;
      Exit;
    end;
  end;

  if RegQueryStringValue(
    HKLM64,
    'SOFTWARE\Microsoft\Windows\CurrentVersion\Uninstall\OBS Studio',
    'InstallLocation',
    Path
  ) then
  begin
    if IsOBSDirectory(Path) then
    begin
      Result := Path;
      Exit;
    end;
  end;
end;

function OBSRunning(): Boolean;
var
  Locator: Variant;
  Services: Variant;
  Processes: Variant;
begin
  Result := True;

  try
    Locator := CreateOleObject('WbemScripting.SWbemLocator');
    Services := Locator.ConnectServer('.', 'root\CIMV2');
    Processes := Services.ExecQuery(
      'SELECT * FROM Win32_Process WHERE Name="obs64.exe"'
    );

    Result := Processes.Count > 0;
  except
    Log('Unable to verify OBS process state');
  end;
end;

procedure InitializeWizard();
begin
  WizardForm.SelectDirLabel.Caption :=
    CustomMessage('OBSDirectory');
end;

function NextButtonClick(CurPageID: Integer): Boolean;
begin
  Result := True;

  if CurPageID = wpSelectDir then
  begin
    if not IsOBSDirectory(WizardDirValue) then
    begin
      MsgBox(
        CustomMessage('InvalidOBS'),
        mbError,
        MB_OK
      );
      Result := False;
    end;
  end;
end;

function PrepareToInstall(var NeedsRestart: Boolean): String;
begin
  Result := '';

  if not IsOBSDirectory(WizardDirValue) then
  begin
    Result := CustomMessage('InvalidOBS');
    Exit;
  end;

  if OBSRunning() then
    Result := CustomMessage('CloseOBS');
end;

function InitializeUninstall(): Boolean;
begin
  Result := not OBSRunning();

  if not Result then
    MsgBox(CustomMessage('CloseOBS'), mbError, MB_OK);
end;