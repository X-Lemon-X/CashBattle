; Usage: makensis -DSOURCE=<folder with CashBattle.exe and its DLLs> -DOUTPUT=<installer.exe> windows-installer.nsi
; Installs for the current user, so no administrator password is needed and the game can save
; the list of used questions next to the question files.
Unicode true
!include "MUI2.nsh"

!define UNINSTALL_KEY "Software\Microsoft\Windows\CurrentVersion\Uninstall\CashBattle"

Name "CashBattle"
OutFile "${OUTPUT}"
InstallDir "$LOCALAPPDATA\Programs\CashBattle"
RequestExecutionLevel user
SetCompressor /SOLID lzma

!define MUI_ICON "..\assets\icon\cashbattle.ico"
!define MUI_UNICON "..\assets\icon\cashbattle.ico"
!define MUI_FINISHPAGE_RUN "$INSTDIR\CashBattle.exe"
!insertmacro MUI_PAGE_DIRECTORY
!insertmacro MUI_PAGE_INSTFILES
!insertmacro MUI_PAGE_FINISH
!insertmacro MUI_UNPAGE_CONFIRM
!insertmacro MUI_UNPAGE_INSTFILES
!insertmacro MUI_LANGUAGE "English"
!insertmacro MUI_LANGUAGE "Polish"

Section
    SetOutPath "$INSTDIR"
    File /r /x questions "${SOURCE}\*"
    ; An update must not overwrite questions that somebody has edited.
    SetOverwrite off
    SetOutPath "$INSTDIR\questions"
    File /r "${SOURCE}\questions\*"
    SetOverwrite on
    SetOutPath "$INSTDIR"
    WriteUninstaller "$INSTDIR\uninstall.exe"
    CreateShortcut "$SMPROGRAMS\CashBattle.lnk" "$INSTDIR\CashBattle.exe"
    CreateShortcut "$DESKTOP\CashBattle.lnk" "$INSTDIR\CashBattle.exe"
    WriteRegStr HKCU "${UNINSTALL_KEY}" "DisplayName" "CashBattle"
    WriteRegStr HKCU "${UNINSTALL_KEY}" "DisplayIcon" "$INSTDIR\CashBattle.exe"
    WriteRegStr HKCU "${UNINSTALL_KEY}" "UninstallString" '"$INSTDIR\uninstall.exe"'
SectionEnd

Section "Uninstall"
    Delete "$SMPROGRAMS\CashBattle.lnk"
    Delete "$DESKTOP\CashBattle.lnk"
    DeleteRegKey HKCU "${UNINSTALL_KEY}"
    ; Only what the installer put there: the user may have chosen a folder with other files,
    ; and the questions folder may hold their own work.
    Delete "$INSTDIR\*.dll"
    Delete "$INSTDIR\CashBattle.exe"
    Delete "$INSTDIR\README.md"
    Delete "$INSTDIR\LICENSE"
    Delete "$INSTDIR\uninstall.exe"
    !macro RemoveQtFolder name
        RMDir /r "$INSTDIR\${name}"
    !macroend
    !insertmacro RemoveQtFolder "generic"
    !insertmacro RemoveQtFolder "iconengines"
    !insertmacro RemoveQtFolder "imageformats"
    !insertmacro RemoveQtFolder "multimedia"
    !insertmacro RemoveQtFolder "networkinformation"
    !insertmacro RemoveQtFolder "platforms"
    !insertmacro RemoveQtFolder "qml"
    !insertmacro RemoveQtFolder "qmltooling"
    !insertmacro RemoveQtFolder "styles"
    !insertmacro RemoveQtFolder "tls"
    !insertmacro RemoveQtFolder "translations"
    RMDir "$INSTDIR"
SectionEnd
