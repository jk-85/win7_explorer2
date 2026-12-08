; Explorer2 per-user x64 setup. Compatible with NSIS 3.08 (Unicode).
; Compile this script with normal NSIS directory handling, or use the root build-installer.cmd.
; Enforce the compiler version even when invoked directly from the NSIS GUI.
!if "${NSIS_VERSION}" != "v3.08"
    !if "${NSIS_VERSION}" != "3.08"
        !error "Explorer2 requires NSIS 3.08; detected ${NSIS_VERSION}."
    !endif
!endif
Unicode true
!include "MUI2.nsh"
!include "x64.nsh"
!include "WinVer.nsh"

!define PRODUCT "Explorer2"
!define UNINSTALL_KEY "Software\Microsoft\Windows\CurrentVersion\Uninstall\Explorer2"
Name "${PRODUCT} (x64)"
OutFile "..\bin\Explorer2-Setup-x64.exe"
InstallDir "$LOCALAPPDATA\Programs\Explorer2"
; Keep the default registry view for both InstallDirRegKey and registry writes.
InstallDirRegKey HKCU "${UNINSTALL_KEY}" "InstallLocation"
RequestExecutionLevel user
SetCompressor /SOLID lzma
ShowInstDetails show
ShowUninstDetails show

!define MUI_ABORTWARNING
!define MUI_ICON "..\resources\program_icon.ico"
!define MUI_FINISHPAGE_RUN "$INSTDIR\Explorer2.exe"
!define MUI_FINISHPAGE_RUN_NOTCHECKED
!insertmacro MUI_PAGE_WELCOME
!insertmacro MUI_PAGE_LICENSE "..\LICENSE"
!insertmacro MUI_PAGE_DIRECTORY
!insertmacro MUI_PAGE_INSTFILES
!insertmacro MUI_PAGE_FINISH
!insertmacro MUI_UNPAGE_CONFIRM
!insertmacro MUI_UNPAGE_INSTFILES
!insertmacro MUI_LANGUAGE "English"
!insertmacro MUI_LANGUAGE "German"

LangString UnsupportedOS ${LANG_ENGLISH} "Explorer2 requires Windows 7 SP1 or later (x64)."
LangString UnsupportedOS ${LANG_GERMAN} "Explorer2 benoetigt Windows 7 SP1 oder neuer (x64)."
LangString InstallFailed ${LANG_ENGLISH} "Setup could not complete. Close Explorer2 and retry the installation."
LangString InstallFailed ${LANG_GERMAN} "Installation fehlgeschlagen. Explorer2 schliessen und Installation wiederholen."
LangString CloseExplorer ${LANG_ENGLISH} "Explorer2 could not be removed. Close it and retry the uninstaller."
LangString CloseExplorer ${LANG_GERMAN} "Explorer2 konnte nicht entfernt werden. Explorer2 schliessen und Deinstallation wiederholen."

Function .onInit
    SetShellVarContext current
    ${IfNot} ${RunningX64}
        Goto unsupported
    ${EndIf}
    ${IfNot} ${AtLeastWin7}
        Goto unsupported
    ${EndIf}
    ${If} ${IsWin7}
    ${AndIfNot} ${AtLeastServicePack} 1
        Goto unsupported
    ${EndIf}
    Return
unsupported:
    MessageBox MB_OK|MB_ICONSTOP "$(UnsupportedOS)" /SD IDOK
    SetErrorLevel 1
    Abort
FunctionEnd

Section "Explorer2" SEC_MAIN
    SectionIn RO
    SetShellVarContext current
    SetOverwrite on
    ClearErrors
    SetOutPath "$INSTDIR"
    ; Package the bundled release, never the resource-free template.
    File "..\bin\Explorer2.exe"
    IfErrors install_failed
    File "..\LICENSE"
    File "..\README.md"
    SetOutPath "$INSTDIR\docs"
    File "..\docs\screenshot.jpg"
    SetOutPath "$INSTDIR\third_party\7zip-26.06"
    File "..\third_party\7zip-26.06\License.txt"
    File "..\third_party\7zip-26.06\LGPL-2.1.txt"
    File "..\third_party\7zip-26.06\NOTICE.txt"
    File "..\third_party\7zip-26.06\readme.txt"
    File "..\third_party\7zip-26.06\history.txt"
    IfErrors install_failed
    SetOutPath "$INSTDIR"
    WriteUninstaller "$INSTDIR\Uninstall.exe"
    IfErrors install_failed
    CreateDirectory "$SMPROGRAMS\Explorer2"
    CreateShortCut "$SMPROGRAMS\Explorer2\Explorer2.lnk" "$INSTDIR\Explorer2.exe"
    IfErrors install_failed
    WriteRegStr HKCU "${UNINSTALL_KEY}" "DisplayName" "${PRODUCT} (x64)"
    WriteRegStr HKCU "${UNINSTALL_KEY}" "InstallLocation" "$INSTDIR"
    WriteRegStr HKCU "${UNINSTALL_KEY}" "DisplayIcon" "$INSTDIR\Explorer2.exe,0"
    WriteRegStr HKCU "${UNINSTALL_KEY}" "UninstallString" '$\"$INSTDIR\Uninstall.exe$\"'
    WriteRegStr HKCU "${UNINSTALL_KEY}" "QuietUninstallString" '$\"$INSTDIR\Uninstall.exe$\" /S'
    WriteRegDWORD HKCU "${UNINSTALL_KEY}" "NoModify" 1
    WriteRegDWORD HKCU "${UNINSTALL_KEY}" "NoRepair" 1
    IfErrors install_failed
    Goto install_done
install_failed:
    MessageBox MB_OK|MB_ICONSTOP "$(InstallFailed)" /SD IDOK
    SetErrorLevel 1
    Abort
install_done:
SectionEnd

Function un.onInit
    SetShellVarContext current
FunctionEnd

Section "Uninstall"
    ; Fail before removing registration if the executable is still locked.
    Delete "$INSTDIR\Explorer2.exe"
    IfFileExists "$INSTDIR\Explorer2.exe" uninstall_failed
    Delete "$INSTDIR\LICENSE"
    Delete "$INSTDIR\README.md"
    Delete "$INSTDIR\docs\screenshot.jpg"
    RMDir "$INSTDIR\docs"
    ; Clean up the screenshot from older installations as well.
    Delete "$INSTDIR\screenshot.jpg"
    Delete "$INSTDIR\third_party\7zip-26.06\License.txt"
    Delete "$INSTDIR\third_party\7zip-26.06\LGPL-2.1.txt"
    Delete "$INSTDIR\third_party\7zip-26.06\NOTICE.txt"
    Delete "$INSTDIR\third_party\7zip-26.06\readme.txt"
    Delete "$INSTDIR\third_party\7zip-26.06\history.txt"
    RMDir "$INSTDIR\third_party\7zip-26.06"
    RMDir "$INSTDIR\third_party"
    ; Do not remove the registration or shortcut for a newer install elsewhere.
    ReadRegStr $0 HKCU "${UNINSTALL_KEY}" "InstallLocation"
    StrCmp $0 $INSTDIR 0 uninstall_files_done
    Delete "$SMPROGRAMS\Explorer2\Explorer2.lnk"
    RMDir "$SMPROGRAMS\Explorer2"
    DeleteRegKey HKCU "${UNINSTALL_KEY}"
uninstall_files_done:
    ; Leave user preferences in HKCU\Software\Explorer2 and any unknown files.
    Delete "$INSTDIR\Uninstall.exe"
    RMDir "$INSTDIR"
    Goto uninstall_done
uninstall_failed:
    MessageBox MB_OK|MB_ICONSTOP "$(CloseExplorer)" /SD IDOK
    SetErrorLevel 1
    Abort
uninstall_done:
SectionEnd
