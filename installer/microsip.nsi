Unicode True
!include "MUI2.nsh"

!define APP "MicroSIP Multi-Line"
!define VERSION "3.23.7"
!define APP_EXE "MicroSIP-MultiLine.exe"
!define APP_KEY "Software\MicroSIP Multi-Line"
!define UNINSTALL_KEY "Software\Microsoft\Windows\CurrentVersion\Uninstall\MicroSIP-MultiLine"

Name "${APP}"
OutFile "..\dist\MicroSIP-MultiLine-Setup.exe"
InstallDir "$LOCALAPPDATA\Programs\${APP}"
InstallDirRegKey HKCU "${APP_KEY}" ""
RequestExecutionLevel user
SetCompressor /SOLID lzma
ShowInstDetails show
ShowUninstDetails show
VIProductVersion "3.23.7.0"
VIAddVersionKey "LegalCopyright" "Copyright (C) 2011-2026 MicroSIP contributors"
VIAddVersionKey "ProductName" "${APP}"
VIAddVersionKey "FileDescription" "${APP} Setup"
VIAddVersionKey "FileVersion" "${VERSION}"
VIAddVersionKey "ProductVersion" "${VERSION}"

!define MUI_ABORTWARNING
!insertmacro MUI_PAGE_WELCOME
!insertmacro MUI_PAGE_INSTFILES
!define MUI_FINISHPAGE_RUN "$INSTDIR\${APP_EXE}"
!define MUI_FINISHPAGE_RUN_NOTCHECKED
!insertmacro MUI_PAGE_FINISH
!insertmacro MUI_UNPAGE_CONFIRM
!insertmacro MUI_UNPAGE_INSTFILES
!insertmacro MUI_LANGUAGE "English"

Section "Install"
    SetShellVarContext current
    SetOutPath "$INSTDIR"
    ClearErrors
    File "..\portable\${APP_EXE}"
    IfErrors installError
    WriteUninstaller "$INSTDIR\Uninstall.exe"
    WriteRegStr HKCU "${APP_KEY}" "" "$INSTDIR"
    WriteRegStr HKCU "${UNINSTALL_KEY}" "DisplayName" "${APP}"
    WriteRegStr HKCU "${UNINSTALL_KEY}" "DisplayVersion" "${VERSION}"
    WriteRegStr HKCU "${UNINSTALL_KEY}" "DisplayIcon" "$INSTDIR\${APP_EXE}"
    WriteRegStr HKCU "${UNINSTALL_KEY}" "InstallLocation" "$INSTDIR"
    WriteRegStr HKCU "${UNINSTALL_KEY}" "UninstallString" '"$INSTDIR\Uninstall.exe"'
    WriteRegStr HKCU "${UNINSTALL_KEY}" "QuietUninstallString" '"$INSTDIR\Uninstall.exe" /S'
    WriteRegDWORD HKCU "${UNINSTALL_KEY}" "NoModify" 1
    WriteRegDWORD HKCU "${UNINSTALL_KEY}" "NoRepair" 1
    CreateShortCut "$SMPROGRAMS\${APP}.lnk" "$INSTDIR\${APP_EXE}"
    IfErrors installError
    Goto done

installError:
    MessageBox MB_OK|MB_ICONSTOP "Setup could not finish. Close MicroSIP Multi-Line and run Setup again." /SD IDOK
    SetErrorLevel 2
    Quit
done:
SectionEnd

Section "Uninstall"
    SetShellVarContext current
    Delete "$INSTDIR\${APP_EXE}"
    IfFileExists "$INSTDIR\${APP_EXE}" uninstallError
    Delete "$SMPROGRAMS\${APP}.lnk"
    DeleteRegKey HKCU "${UNINSTALL_KEY}"
    ReadRegStr $0 HKCU "${APP_KEY}" ""
    StrCmp "$0" "$INSTDIR" 0 +2
        DeleteRegValue HKCU "${APP_KEY}" ""
    DeleteRegKey /ifempty HKCU "${APP_KEY}"
    Delete "$INSTDIR\Uninstall.exe"
    SetOutPath "$TEMP"
    RMDir "$INSTDIR"
    Goto done

uninstallError:
    MessageBox MB_OK|MB_ICONSTOP "Close MicroSIP Multi-Line before uninstalling." /SD IDOK
    SetErrorLevel 2
    Quit
done:
SectionEnd
