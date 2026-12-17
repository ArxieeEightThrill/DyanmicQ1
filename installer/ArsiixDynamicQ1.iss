#ifndef MyAppVersion
  #define MyAppVersion "1.0.0"
#endif

#ifndef SourceVst3Dir
  #define SourceVst3Dir "..\dist\Arsiix Dynamic Q1.vst3"
#endif

#ifndef OutputDir
  #define OutputDir "..\dist"
#endif

[Setup]
AppId={{8F4C2A1E-6D3B-4A9E-9C12-5B7E3F0A1D24}
AppName=Arsiix Dynamic Q1
AppVersion={#MyAppVersion}
AppPublisher=Arsiix
DefaultDirName={commoncf64}\VST3
DisableDirPage=no
DirExistsWarning=no
UsePreviousAppDir=no
DisableProgramGroupPage=yes
ArchitecturesAllowed=x64compatible
ArchitecturesInstallIn64BitMode=x64compatible
PrivilegesRequired=admin
PrivilegesRequiredOverridesAllowed=dialog
UninstallFilesDir={commonpf64}\Arsiix\Dynamic Q1
OutputDir={#OutputDir}
OutputBaseFilename=Arsiix-Dynamic-Q1-Setup
Compression=lzma2/max
SolidCompression=yes
WizardStyle=modern

[Languages]
Name: "english"; MessagesFile: "compiler:Default.isl"

[Messages]
SelectDirLabel3=Setup will install Arsiix Dynamic Q1 (VST3) into the following VST3 folder.
SelectDirBrowseLabel=To continue, click Next. For FL Studio, keep the default VST3 folder (C:\Program Files\Common Files\VST3).

[Files]
Source: "{#SourceVst3Dir}\*"; DestDir: "{app}\Arsiix Dynamic Q1.vst3"; Flags: ignoreversion recursesubdirs createallsubdirs

[UninstallDelete]
Type: filesandordirs; Name: "{app}\Arsiix Dynamic Q1.vst3"
