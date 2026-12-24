; Опис інсталятора Peremyk для NSIS. Запускай через make_installer.bat
Unicode true
SetCompressor /SOLID lzma

!ifndef VERSION
  !define VERSION "1.0.0"
!endif
!define UNINSTALL_KEY "Software\Microsoft\Windows\CurrentVersion\Uninstall\Peremyk"

!include "MUI2.nsh"

Name "Peremyk"
OutFile "${OUTPUT}"
RequestExecutionLevel user        ; ставимо лише для себе, права адміністратора не потрібні

VIProductVersion "${VERSION}.0"
VIAddVersionKey /LANG=0 "ProductName" "Peremyk"
VIAddVersionKey /LANG=0 "FileDescription" "Peremyk Setup"
VIAddVersionKey /LANG=0 "FileVersion" "${VERSION}"
VIAddVersionKey /LANG=0 "ProductVersion" "${VERSION}"
VIAddVersionKey /LANG=0 "LegalCopyright" "Vadym Prystach"

!define MUI_ICON "..\icons\peremyk.ico"
!define MUI_UNICON "..\icons\peremyk.ico"
!define MUI_FINISHPAGE_RUN "$INSTDIR\Peremyk.exe"

!insertmacro MUI_PAGE_WELCOME
!insertmacro MUI_PAGE_COMPONENTS
!insertmacro MUI_PAGE_INSTFILES
!insertmacro MUI_PAGE_FINISH
!insertmacro MUI_UNPAGE_CONFIRM
!insertmacro MUI_UNPAGE_INSTFILES

; NSIS сам вибирає мову Windows, а якщо її тут немає, бере першу
!insertmacro MUI_LANGUAGE "English"
!insertmacro MUI_LANGUAGE "Ukrainian"

LangString DesktopName ${LANG_ENGLISH} "Desktop shortcut"
LangString DesktopName ${LANG_UKRAINIAN} "Ярлик на робочому столі"
LangString Running ${LANG_ENGLISH} "Peremyk is running. Close it and press Retry."
LangString Running ${LANG_UKRAINIAN} "Peremyk зараз відкрито. Закрийте програму й натисніть «Повторити»."

; Папка завжди та сама. Це важливо: під час видалення ми стираємо її цілком,
; тож вона не може виявитися папкою з чужими файлами
!macro SetFolder
  StrCpy $INSTDIR "$LOCALAPPDATA\Programs\Peremyk"
!macroend

; відкриту програму Windows не дає замінити, тому її треба закрити
!macro WaitUntilClosed
  ${If} ${FileExists} "$INSTDIR\Peremyk.exe"
    ExecWait '"$INSTDIR\Peremyk.exe" --quit'  ; спершу просимо програму закритися самій
    ${Do}
      ClearErrors
      FileOpen $0 "$INSTDIR\Peremyk.exe" a
      ${IfNot} ${Errors}
        FileClose $0
        ${ExitDo}
      ${EndIf}
      MessageBox MB_RETRYCANCEL|MB_ICONEXCLAMATION "$(Running)" /SD IDCANCEL IDRETRY +2
      Abort
    ${Loop}
  ${EndIf}
!macroend

Function .onInit
  !insertmacro SetFolder
FunctionEnd

Function un.onInit
  !insertmacro SetFolder
FunctionEnd

Section "Peremyk"
  SectionIn RO                    ; саму програму вимкнути не можна
  !insertmacro WaitUntilClosed
  RMDir /r "$INSTDIR"             ; прибираємо попередню версію
  SetOutPath "$INSTDIR"
  File /r "${SOURCE}\*.*"
  WriteUninstaller "$INSTDIR\Uninstall.exe"
  CreateShortcut "$SMPROGRAMS\Peremyk.lnk" "$INSTDIR\Peremyk.exe"

  ; рядок у Параметри -> Програми
  WriteRegStr HKCU "${UNINSTALL_KEY}" "DisplayName" "Peremyk"
  WriteRegStr HKCU "${UNINSTALL_KEY}" "DisplayVersion" "${VERSION}"
  WriteRegStr HKCU "${UNINSTALL_KEY}" "DisplayIcon" "$INSTDIR\Peremyk.exe"
  WriteRegStr HKCU "${UNINSTALL_KEY}" "Publisher" "Vadym Prystach"
  WriteRegStr HKCU "${UNINSTALL_KEY}" "UninstallString" '"$INSTDIR\Uninstall.exe"'
  WriteRegDWORD HKCU "${UNINSTALL_KEY}" "NoModify" 1
  WriteRegDWORD HKCU "${UNINSTALL_KEY}" "NoRepair" 1
  SectionGetSize 0 $0
  WriteRegDWORD HKCU "${UNINSTALL_KEY}" "EstimatedSize" $0
SectionEnd

Section "$(DesktopName)"
  CreateShortcut "$DESKTOP\Peremyk.lnk" "$INSTDIR\Peremyk.exe"
SectionEnd

Section "Uninstall"
  !insertmacro WaitUntilClosed
  Delete "$SMPROGRAMS\Peremyk.lnk"
  Delete "$DESKTOP\Peremyk.lnk"
  RMDir /r "$INSTDIR"
  DeleteRegKey HKCU "${UNINSTALL_KEY}"
  DeleteRegKey HKCU "Software\Peremyk"  ; налаштування програми
  DeleteRegValue HKCU "Software\Microsoft\Windows\CurrentVersion\Run" "Peremyk"
SectionEnd
