; Instalador de Windows para Don-Key GM (Inno Setup 6).
; Copia "Don-Key GM.vst3" (con sus sonidos) a la carpeta estándar de VST3 de 64 bits:
;   C:\Program Files\Common Files\VST3\
;
; Compilar (lo hace el workflow de CI):
;   ISCC.exe /DAppVersion=0.1.0 /DSourceDir="<ruta>\VST3" /DOutputDir="<ruta>" installer\DonKeyGM.iss

#ifndef AppVersion
  #define AppVersion "0.0.0"
#endif
#ifndef SourceDir
  #define SourceDir "..\build\DonKeyGM_artefacts\Release\VST3"
#endif
#ifndef OutputDir
  #define OutputDir "..\dist"
#endif

[Setup]
AppId={{6D4A7379-4447-4D31-ABCD-EF0191820003}
AppName=Don-Key GM
AppVersion={#AppVersion}
AppVerName=Don-Key GM {#AppVersion}
AppPublisher=Don-Key Audio (Manuel Camargo)
DefaultDirName={commonpf64}\Don-Key\Don-Key GM
DisableDirPage=yes
DirExistsWarning=no
UsePreviousAppDir=no
DisableProgramGroupPage=yes
DisableReadyPage=no
LicenseFile=..\LICENSE
OutputDir={#OutputDir}
OutputBaseFilename=Don-Key GM {#AppVersion} (Windows x64) Instalador
Compression=lzma2
SolidCompression=yes
ArchitecturesAllowed=x64compatible
ArchitecturesInstallIn64BitMode=x64compatible
PrivilegesRequired=admin
WizardStyle=modern
UninstallDisplayName=Don-Key GM {#AppVersion} (VST3)
UninstallFilesDir={commonpf64}\Don-Key\Don-Key GM
VersionInfoCompany=Don-Key Audio
VersionInfoDescription=Instalador de Don-Key GM
VersionInfoProductName=Don-Key GM
VersionInfoProductVersion={#AppVersion}

[Languages]
Name: "spanish"; MessagesFile: "compiler:Languages\Spanish.isl"
Name: "english"; MessagesFile: "compiler:Default.isl"

[Files]
Source: "{#SourceDir}\Don-Key GM.vst3\*"; DestDir: "{commoncf64}\VST3\Don-Key GM.vst3"; Flags: ignoreversion recursesubdirs createallsubdirs

[InstallDelete]
Type: filesandordirs; Name: "{commoncf64}\VST3\Don-Key GM.vst3"

[UninstallDelete]
Type: filesandordirs; Name: "{commoncf64}\VST3\Don-Key GM.vst3"
