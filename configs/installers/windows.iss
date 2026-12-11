#ifndef SourceDir
#error SourceDir is required
#endif
#ifndef OutputDir
#error OutputDir is required
#endif
#ifndef ReleaseVersion
#error ReleaseVersion is required
#endif
#ifndef NumericVersion
#error NumericVersion is required
#endif

[Setup]
AppId={{7F4D8C12-9A3E-4E81-B7C5-3D61A0E2F904}
AppName=AstroController
AppPublisher=NorthBoundWisdom
AppVersion={#ReleaseVersion}
VersionInfoVersion={#NumericVersion}
DefaultDirName={autopf}\AstroController
DefaultGroupName=AstroController
OutputDir={#OutputDir}
OutputBaseFilename=AstroController-v{#ReleaseVersion}-Windows-x64-Setup
ArchitecturesAllowed=x64compatible
ArchitecturesInstallIn64BitMode=x64compatible
PrivilegesRequired=admin
Compression=lzma2
SolidCompression=yes
LicenseFile={#SourceDir}\licenses\LICENSE
SetupIconFile={#SourceDir}\app-icon.ico
UninstallDisplayIcon={app}\bin\AstroControllerQt.exe

[Files]
Source: "{#SourceDir}\*"; DestDir: "{app}"; Flags: ignoreversion recursesubdirs createallsubdirs

[Icons]
Name: "{group}\AstroController"; Filename: "{app}\bin\AstroControllerQt.exe"
Name: "{autodesktop}\AstroController"; Filename: "{app}\bin\AstroControllerQt.exe"; Tasks: desktopicon

[Tasks]
Name: "desktopicon"; Description: "Create a desktop shortcut"; GroupDescription: "Additional icons:"; Flags: unchecked

[Run]
#ifdef IncludeVCRedist
Filename: "{app}\vc_redist.x64.exe"; Parameters: "/install /passive /norestart"; StatusMsg: "Installing Microsoft Visual C++ Runtime..."; Flags: waituntilterminated
#endif
Filename: "{app}\bin\AstroControllerQt.exe"; Description: "Launch AstroController"; Flags: nowait postinstall skipifsilent
