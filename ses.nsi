Target amd64-unicode
Unicode true
!include "MUI2.nsh"
!include "x64.nsh"
!include "LogicLib.nsh"
Name "Candilix Session"
OutFile "/home/claude/ses2/pk/Candilix Session 1.2 Update.exe"
InstallDir "$PROGRAMFILES64\DJ Candilix\Candilix Session"
RequestExecutionLevel admin
SetCompressor lzma
BrandingText "DJ Candilix  -  Genres Bow to No One"
VIProductVersion "1.2.0.0"
VIAddVersionKey "ProductName" "Candilix Session"
VIAddVersionKey "CompanyName" "DJ Candilix"
VIAddVersionKey "FileDescription" "Candilix Session 1.2 Update"
VIAddVersionKey "FileVersion" "1.2.0.0"
VIAddVersionKey "LegalCopyright" "DJ Candilix. GNU AGPL v3."
!define UN "Software\Microsoft\Windows\CurrentVersion\Uninstall\CandilixSession"
!define MUI_ICON "/home/claude/ses2/bw/Session_artefacts/Release/VST3/Candilix Session.vst3/Plugin.ico"
!define MUI_UNICON "/home/claude/ses2/bw/Session_artefacts/Release/VST3/Candilix Session.vst3/Plugin.ico"
!define MUI_WELCOMEPAGE_TITLE "Welcome to Candilix Session"
!define MUI_WELCOMEPAGE_TEXT "This updates Candilix Session to 1.2 and adds 232 sounds: 22 real instruments, a world percussion set, 19 beat kits and 190 beat sounds.$\r$\n$\r$\nYour old sounds, songs and other Candilix plugins stay as they are.$\r$\n$\r$\nBefore you go on, save your song and close FL Studio."
!define MUI_FINISHPAGE_TEXT "Next step in FL Studio:$\r$\nOptions > Manage plugins > Find installed plugins."
!insertmacro MUI_PAGE_WELCOME
!insertmacro MUI_PAGE_INSTFILES
!insertmacro MUI_PAGE_FINISH
!insertmacro MUI_UNPAGE_CONFIRM
!insertmacro MUI_UNPAGE_INSTFILES
!insertmacro MUI_LANGUAGE "English"
!macro CHECK un
Function ${un}Check
 again:
  FindWindow $0 "TFruityLoopsMainForm"
  ${If} $0 <> 0
    MessageBox MB_OKCANCEL|MB_ICONEXCLAMATION "FL Studio is open. Save your song and close it, then press OK." /SD IDCANCEL IDOK again
    Abort
  ${EndIf}
FunctionEnd
!macroend
!insertmacro CHECK ""
!insertmacro CHECK "un."
Section
  Call Check
  SetRegView 64
  SetShellVarContext all
  ${IfNot} ${FileExists} "$APPDATA\DJ Candilix\Candilix Session\Instruments\Keys\*.*"
    MessageBox MB_OK|MB_ICONEXCLAMATION "Please install Candilix Session 1.0 first, then run this update." /SD IDOK
    Abort
  ${EndIf}
  SetOutPath "$COMMONFILES64\VST3\Candilix Session.vst3"
  File /r "/home/claude/ses2/bw/Session_artefacts/Release/VST3/Candilix Session.vst3/*"
  SetOutPath "$APPDATA\DJ Candilix\Candilix Session\Instruments"
  SetCompress off
  File /r "/home/claude/ses2/out/Instruments/*"
  SetCompress auto
  SetOutPath "$INSTDIR"
  File "/home/claude/ses2/out/Instruments/Credits.txt"
  File "/home/claude/ses2/plug/Open source licences.txt"
  File "/home/claude/ses2/plug/READ ME.txt"
  File "/oname=Licence.txt" "/home/claude/ses2/plug/LICENSE"
  WriteUninstaller "$INSTDIR\Uninstall.exe"
  WriteRegStr HKLM "${UN}" "DisplayName" "Candilix Session"
  WriteRegStr HKLM "${UN}" "Publisher" "DJ Candilix"
  WriteRegStr HKLM "${UN}" "DisplayVersion" "1.2"
  WriteRegStr HKLM "${UN}" "UninstallString" '"$INSTDIR\Uninstall.exe"'
SectionEnd
Section "Uninstall"
  Call un.Check
  SetRegView 64
  SetShellVarContext all
  RMDir /r "$COMMONFILES64\VST3\Candilix Session.vst3"
  Delete "$INSTDIR\READ ME.txt"
  Delete "$INSTDIR\Licence.txt"
  Delete "$INSTDIR\Credits.txt"
  Delete "$INSTDIR\Open source licences.txt"
  RMDir /r "$APPDATA\DJ Candilix\Candilix Session\Instruments"
  RMDir "$APPDATA\DJ Candilix\Candilix Session"
  Delete "$INSTDIR\Uninstall.exe"
  RMDir "$INSTDIR"
  DeleteRegKey HKLM "${UN}"
SectionEnd
