; The setup program: unpacks everything into a temporary folder and runs install.ps1 there, which does the work.
; Made by package.ps1. /S installs without a window. For a test, /DARGS="..." gives install.ps1 other places.
!ifndef ARGS
    !define ARGS ""
!endif
Unicode true
!include MUI2.nsh
!include x64.nsh
Name "Bloody Code"
OutFile "${OUT}"
RequestExecutionLevel user
SetCompressor /SOLID lzma
; Sharp on screens with scaling. Without this Windows draws the window small and stretches it.
ManifestDPIAware true
ShowInstDetails show
BrandingText "Bloody Code ${VERSION}"
VIProductVersion "${VERSION}.0"
VIAddVersionKey "ProductName" "Bloody Code"
VIAddVersionKey "ProductVersion" "${VERSION}"
VIAddVersionKey "FileVersion" "${VERSION}"
VIAddVersionKey "FileDescription" "Bloody Code Setup"
VIAddVersionKey "LegalCopyright" "MIT License"
!define MUI_ICON "${ICON}"
; Made by tools/logo.sh. They are twice as large as they show, for screens with scaling.
!define MUI_WELCOMEFINISHPAGE_BITMAP "${ART}\installer-side.bmp"
!define MUI_HEADERIMAGE
!define MUI_HEADERIMAGE_RIGHT
!define MUI_HEADERIMAGE_BITMAP "${ART}\installer-header.bmp"
!define MUI_WELCOMEPAGE_TEXT "This installs Bloody Code ${VERSION} for you alone. It needs no administrator rights.$\r$\n$\r$\nIt adds an entry to the Start menu, the command bloody-code for terminals, and $\"Open with$\" in the Explorer. It does not change which program opens your files.$\r$\n$\r$\nTo remove it later, use Settings > Apps."
!define MUI_FINISHPAGE_NOAUTOCLOSE
!define MUI_FINISHPAGE_RUN "$LOCALAPPDATA\Programs\Bloody Code\bloody-code.exe"
!insertmacro MUI_PAGE_WELCOME
!insertmacro MUI_PAGE_INSTFILES
!insertmacro MUI_PAGE_FINISH
!insertmacro MUI_LANGUAGE "English"

Section
    ${IfNot} ${RunningX64}
        MessageBox MB_ICONSTOP "Bloody Code needs a 64-bit Windows." /SD IDOK
        SetErrorLevel 1
        Abort "Bloody Code needs a 64-bit Windows."
    ${EndIf}
    InitPluginsDir
    SetOutPath "$PLUGINSDIR\app"
    SetDetailsPrint none
    File /r "${STAGE}\*"
    SetDetailsPrint both
    ; Out of the folder, or it could not be deleted at the end.
    SetOutPath "$TEMP"
    ; This program is a 32-bit one, and Sysnative is where it finds the 64-bit PowerShell.
    ; Started from PowerShell 7, it would look for its modules in the wrong place.
    System::Call 'kernel32::SetEnvironmentVariable(t "PSModulePath", p 0)'
    nsExec::ExecToLog '"$WINDIR\Sysnative\WindowsPowerShell\v1.0\powershell.exe" -NoProfile -ExecutionPolicy Bypass -File "$PLUGINSDIR\app\install.ps1" ${ARGS}'
    Pop $0
    StrCmp $0 "0" done
    SetErrorLevel 1
    Abort "Bloody Code was not installed."
done:
SectionEnd
