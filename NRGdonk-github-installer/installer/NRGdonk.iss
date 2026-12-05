#ifndef AppVersion
  #define AppVersion "1.0.0"
#endif
#define AppName "NRGdonk"
#define Publisher "Aron H"
#define PublisherURL "https://www.instagram.com/aronh.official"
#define BuildDir "..\build\NRGdonk_artefacts\Release"

[Setup]
AppId={{6F2B7C1E-3A54-4D8B-9C0A-5E1D7A4B2F93}
AppName={#AppName}
AppVersion={#AppVersion}
AppPublisher={#Publisher}
AppPublisherURL={#PublisherURL}
DefaultDirName={autopf}\{#AppName}
DefaultGroupName={#AppName}
ArchitecturesAllowed=x64compatible
ArchitecturesInstallIn64BitMode=x64compatible
PrivilegesRequired=admin
OutputDir=..\dist
OutputBaseFilename={#AppName}-Setup-{#AppVersion}
Compression=lzma2
SolidCompression=yes
WizardStyle=modern
DisableProgramGroupPage=yes
UninstallDisplayName={#AppName}

[Types]
Name: "full"; Description: "Full installation"
Name: "custom"; Description: "Custom installation"; Flags: iscustom

[Components]
Name: "vst3"; Description: "VST3 plugin"; Types: full custom; Flags: fixed
Name: "standalone"; Description: "Standalone application"; Types: full

[Files]
Source: "{#BuildDir}\VST3\{#AppName}.vst3\*"; DestDir: "{commoncf64}\VST3\{#AppName}.vst3"; Components: vst3; Flags: ignoreversion recursesubdirs createallsubdirs
Source: "{#BuildDir}\Standalone\{#AppName}.exe"; DestDir: "{app}"; Components: standalone; Flags: ignoreversion

[Icons]
Name: "{group}\{#AppName}"; Filename: "{app}\{#AppName}.exe"; Components: standalone
Name: "{group}\Uninstall {#AppName}"; Filename: "{uninstallexe}"

[Run]
Filename: "{#PublisherURL}"; Description: "Visit {#Publisher} on Instagram"; Flags: postinstall shellexec skipifsilent unchecked

[Code]
const
  WebView2Key = 'SOFTWARE\Microsoft\EdgeUpdate\Clients\{F3017226-FE2A-4295-8BDF-00C3A9A7E4C5}';

function WebView2Installed: Boolean;
var
  v: String;
begin
  Result := (RegQueryStringValue(HKLM32, WebView2Key, 'pv', v)
          or RegQueryStringValue(HKCU, WebView2Key, 'pv', v))
          and (v <> '') and (v <> '0.0.0.0');
end;

function OnDownloadProgress(const Url, FileName: String; const Progress, ProgressMax: Int64): Boolean;
begin
  Result := True;
end;

// The plugin UI needs the Microsoft WebView2 runtime (already present on Windows 11
// and up-to-date Windows 10). Install it silently if it is missing.
function PrepareToInstall(var NeedsRestart: Boolean): String;
var
  setupExe: String;
  rc: Integer;
begin
  Result := '';
  if WebView2Installed then Exit;

  try
    DownloadTemporaryFile('https://go.microsoft.com/fwlink/p/?LinkId=2124703',
      'MicrosoftEdgeWebview2Setup.exe', '', @OnDownloadProgress);
    setupExe := ExpandConstant('{tmp}\MicrosoftEdgeWebview2Setup.exe');
    Exec(setupExe, '/silent /install', '', SW_HIDE, ewWaitUntilTerminated, rc);
  except
    MsgBox('Could not install the Microsoft WebView2 runtime automatically.' + #13#10 +
           'If the plugin window is blank, install it from:' + #13#10 +
           'https://developer.microsoft.com/microsoft-edge/webview2/',
           mbInformation, MB_OK);
  end;
end;
