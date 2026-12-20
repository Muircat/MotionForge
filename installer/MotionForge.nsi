; MotionForge Windows installer (NSIS)
; Build: makensis /DVERSION=1.0.0 /DSRC=<folder with MotionForge.vst3 and MotionForge.exe> installer\MotionForge.nsi

Unicode true
!include "MUI2.nsh"
!include "x64.nsh"

!ifndef VERSION
  !define VERSION "1.0.0"
!endif
!ifndef SRC
  !define SRC "..\dist"
!endif
!ifndef OUTFILE
  !define OUTFILE "..\MotionForge-Setup.exe"
!endif

Name "MotionForge ${VERSION}"
OutFile "${OUTFILE}"
InstallDir "$PROGRAMFILES64\MotionForge"
RequestExecutionLevel admin
SetCompressor /SOLID lzma
BrandingText "MotionForge ${VERSION}"

!define MUI_ABORTWARNING
!define MUI_WELCOMEPAGE_TITLE "MotionForge ${VERSION}"
!define MUI_WELCOMEPAGE_TEXT "This installs the MotionForge VST3 plugin and the standalone app.$\r$\n$\r$\nClose your DAW before you continue. When setup finishes, open your DAW and rescan plugins."
!define MUI_FINISHPAGE_TEXT "MotionForge is installed.$\r$\n$\r$\nVST3 plugin: $COMMONFILES64\VST3\MotionForge.vst3$\r$\n$\r$\nOpen your DAW and rescan plugins. MotionForge is listed under Fx / Modulation."
!define MUI_FINISHPAGE_RUN "$INSTDIR\MotionForge.exe"
!define MUI_FINISHPAGE_RUN_TEXT "Launch the standalone app"
!define MUI_FINISHPAGE_RUN_NOTCHECKED

!insertmacro MUI_PAGE_WELCOME
!insertmacro MUI_PAGE_COMPONENTS
!insertmacro MUI_PAGE_INSTFILES
!insertmacro MUI_PAGE_FINISH
!insertmacro MUI_UNPAGE_CONFIRM
!insertmacro MUI_UNPAGE_INSTFILES
!insertmacro MUI_LANGUAGE "English"

Function .onInit
  ${IfNot} ${RunningX64}
    MessageBox MB_ICONSTOP "MotionForge needs 64-bit Windows."
    Abort
  ${EndIf}
  SetRegView 64
FunctionEnd

Section "VST3 plugin (required)" SecVST3
  SectionIn RO
  SetOutPath "$COMMONFILES64\VST3"
  File /r "${SRC}\MotionForge.vst3"

  SetOutPath "$INSTDIR"
  WriteUninstaller "$INSTDIR\Uninstall.exe"
  WriteRegStr HKLM "Software\Microsoft\Windows\CurrentVersion\Uninstall\MotionForge" "DisplayName" "MotionForge"
  WriteRegStr HKLM "Software\Microsoft\Windows\CurrentVersion\Uninstall\MotionForge" "DisplayVersion" "${VERSION}"
  WriteRegStr HKLM "Software\Microsoft\Windows\CurrentVersion\Uninstall\MotionForge" "Publisher" "MotionForge Audio"
  WriteRegStr HKLM "Software\Microsoft\Windows\CurrentVersion\Uninstall\MotionForge" "UninstallString" '"$INSTDIR\Uninstall.exe"'
  WriteRegStr HKLM "Software\Microsoft\Windows\CurrentVersion\Uninstall\MotionForge" "InstallLocation" "$INSTDIR"
  WriteRegDWORD HKLM "Software\Microsoft\Windows\CurrentVersion\Uninstall\MotionForge" "NoModify" 1
  WriteRegDWORD HKLM "Software\Microsoft\Windows\CurrentVersion\Uninstall\MotionForge" "NoRepair" 1
SectionEnd

Section "Standalone app + Start menu shortcut" SecApp
  SetOutPath "$INSTDIR"
  File "${SRC}\MotionForge.exe"
  CreateDirectory "$SMPROGRAMS\MotionForge"
  CreateShortcut "$SMPROGRAMS\MotionForge\MotionForge.lnk" "$INSTDIR\MotionForge.exe"
  CreateShortcut "$SMPROGRAMS\MotionForge\Uninstall MotionForge.lnk" "$INSTDIR\Uninstall.exe"
SectionEnd

!insertmacro MUI_FUNCTION_DESCRIPTION_BEGIN
  !insertmacro MUI_DESCRIPTION_TEXT ${SecVST3} "Installs MotionForge.vst3 into the standard VST3 folder, where every DAW looks."
  !insertmacro MUI_DESCRIPTION_TEXT ${SecApp} "A standalone MotionForge app for trying it without a DAW."
!insertmacro MUI_FUNCTION_DESCRIPTION_END

Section "Uninstall"
  SetRegView 64
  RMDir /r "$COMMONFILES64\VST3\MotionForge.vst3"
  Delete "$INSTDIR\MotionForge.exe"
  Delete "$INSTDIR\Uninstall.exe"
  RMDir "$INSTDIR"
  Delete "$SMPROGRAMS\MotionForge\MotionForge.lnk"
  Delete "$SMPROGRAMS\MotionForge\Uninstall MotionForge.lnk"
  RMDir "$SMPROGRAMS\MotionForge"
  DeleteRegKey HKLM "Software\Microsoft\Windows\CurrentVersion\Uninstall\MotionForge"
SectionEnd
