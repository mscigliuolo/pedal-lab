; Installer di Pedal Lab Desktop (Inno Setup 6).
; Compila prima la build Release:  cmake --build desktop/build --config Release
; Poi:  ISCC.exe desktop\installer\pedallab.iss   → desktop\installer\Output\PedalLab-Setup.exe
; Il nome del file resta fisso: il link di download delle Release non cambia mai.

#define AppName "Pedal Lab"
#define AppVersion "0.6.0"
#define Build "..\build"
#define Artefacts Build + "\PedalLab_artefacts\Release"

[Setup]
; AppId fisso: non cambiarlo, serve agli aggiornamenti e alla disinstallazione.
AppId={{83D13D7B-A811-4E36-AB6A-DA368A3CF73D}
AppName={#AppName}
AppVersion={#AppVersion}
AppVerName={#AppName} {#AppVersion} beta
VersionInfoVersion={#AppVersion}
AppPublisher=Pedal Lab
DefaultDirName={autopf}\Pedal Lab
DefaultGroupName=Pedal Lab
DisableProgramGroupPage=yes
OutputDir=Output
OutputBaseFilename=PedalLab-Setup
Compression=lzma2
SolidCompression=yes
ArchitecturesAllowed=x64compatible
ArchitecturesInstallIn64BitMode=x64compatible
PrivilegesRequired=admin
UninstallDisplayIcon={app}\Pedal Lab.exe
WizardStyle=modern

[Languages]
Name: "it"; MessagesFile: "compiler:Languages\Italian.isl"

[Tasks]
Name: "vst3"; Description: "Installa il plugin VST3 (per Reaper e altre DAW)"
Name: "desktopicon"; Description: "Crea un'icona sul desktop"; Flags: unchecked

[Files]
Source: "{#Artefacts}\Standalone\Pedal Lab.exe"; DestDir: "{app}"; Flags: ignoreversion
Source: "{#Build}\Release\pedallab-render.exe"; DestDir: "{app}"; Flags: ignoreversion
Source: "{#Artefacts}\VST3\Pedal Lab.vst3\*"; DestDir: "{commoncf64}\VST3\Pedal Lab.vst3"; Tasks: vst3; Flags: ignoreversion recursesubdirs createallsubdirs
Source: "..\README.md"; DestDir: "{app}"; DestName: "LEGGIMI.md"; Flags: ignoreversion
Source: "..\..\LICENSE"; DestDir: "{app}"; DestName: "LICENZA.txt"; Flags: ignoreversion
Source: "..\LICENZE-TERZE-PARTI.txt"; DestDir: "{app}"; Flags: ignoreversion

[Icons]
Name: "{group}\Pedal Lab"; Filename: "{app}\Pedal Lab.exe"
Name: "{group}\Disinstalla Pedal Lab"; Filename: "{uninstallexe}"
Name: "{autodesktop}\Pedal Lab"; Filename: "{app}\Pedal Lab.exe"; Tasks: desktopicon

[Run]
Filename: "{app}\Pedal Lab.exe"; Description: "Avvia Pedal Lab"; Flags: nowait postinstall skipifsilent

[Code]
const
  WebView2Key = 'Microsoft\EdgeUpdate\Clients\{F3017226-FE2A-4295-8BDF-00C3A9A7E4C5}';
  WebView2Url = 'https://developer.microsoft.com/microsoft-edge/webview2/';

{ Il runtime WebView2 serve all'interfaccia. Di solito è già in Windows 11. }
function HasWebView2: Boolean;
var
  Version: String;
begin
  Result :=
    (RegQueryStringValue(HKLM, 'SOFTWARE\WOW6432Node\' + WebView2Key, 'pv', Version) and (Version <> '') and (Version <> '0.0.0.0')) or
    (RegQueryStringValue(HKLM, 'SOFTWARE\' + WebView2Key, 'pv', Version) and (Version <> '') and (Version <> '0.0.0.0')) or
    (RegQueryStringValue(HKCU, 'Software\' + WebView2Key, 'pv', Version) and (Version <> '') and (Version <> '0.0.0.0'));
end;

function InitializeSetup: Boolean;
var
  ErrorCode: Integer;
begin
  Result := True;
  if not HasWebView2 then
  begin
    if MsgBox('Manca il componente Microsoft Edge WebView2 Runtime, che serve per l''interfaccia di Pedal Lab.' + #13#10 + #13#10 +
              'Vuoi aprire la pagina ufficiale Microsoft per scaricarlo? Dopo averlo installato, avvia di nuovo questo programma.',
              mbConfirmation, MB_YESNO) = IDYES then
      ShellExecAsOriginalUser('open', WebView2Url, '', '', SW_SHOWNORMAL, ewNoWait, ErrorCode);
    Result := False;
  end;
end;
