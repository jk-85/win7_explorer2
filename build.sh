#!/usr/bin/env bash
set -euo pipefail
cd "$(dirname "$0")"
# Generate small Windows import libraries from exported system API names.
# Requires clang and lld-link; no Windows SDK or external runtime required.
mkdir -p obj
# A resource-free template is deliberately not a finished portable release.
# Build a release with the official x64 7za.exe and its accompanying License.txt.
resources=()
if [[ "${1:-}" == --template && $# == 1 ]]; then
  target=Explorer2-unbundled-template.exe
elif [[ $# == 2 ]]; then
  python3 make_7zip_resource.py "$1" "$2" obj/embedded_7zip.res
  resources=(obj/embedded_7zip.res)
  target=Explorer2.exe
else
  echo "Usage: bash build.sh /path/to/x64/7za.exe /path/to/License.txt (or --template)" >&2
  exit 2
fi
make_lib() {
  local dll="$1"; shift
  { printf 'LIBRARY %s.dll\nEXPORTS\n' "$dll"; printf ' %s\n' "$@"; } > "obj/$dll.def"
  lld-link /lib "/def:obj/$dll.def" /machine:x64 "/out:obj/$dll.lib"
}
make_lib kernel32 FindResourceW LoadResource SizeofResource LockResource GetModuleHandleW ExitProcess GetCommandLineW LocalFree lstrlenW lstrcpynW lstrcmpW lstrcmpiW GetFileAttributesW CreateDirectoryW GetLastError ExpandEnvironmentStringsW FindFirstFileW FindNextFileW FindClose GetTickCount CreateFileW CloseHandle DeleteFileW GetUserDefaultUILanguage GetLocalTime TzSpecificLocalTimeToSystemTime SystemTimeToFileTime CreateThread WaitForSingleObject CancelSynchronousIo SetThreadErrorMode GetVolumeInformationW CreateProcessW GetExitCodeProcess ReadFile WriteFile GetFileSizeEx GetFileInformationByHandle CopyFileExW CreatePipe SetHandleInformation MoveFileExW RemoveDirectoryW SetFileAttributesW GetTempPathW MultiByteToWideChar WideCharToMultiByte GlobalAlloc GlobalLock GlobalUnlock GlobalFree
make_lib ntdll RtlGetVersion
make_lib user32 RegisterClassExW CreateWindowExW DefWindowProcW DestroyWindow ShowWindow UpdateWindow InvalidateRect DestroyIcon GetClientRect MoveWindow LoadIconW LoadImageW CreateIconFromResourceEx GetSystemMetrics LoadCursorW SetCursor GetDoubleClickTime GetMessageTime GetFocus SetFocus SetCapture GetCapture ReleaseCapture IsChild GetKeyState SetWindowTextW GetWindowTextW SendMessageW MessageBoxW GetMessageW TranslateMessage DispatchMessageW PostQuitMessage SetTimer KillTimer PostMessageW GetClassNameW CreateMenu CreatePopupMenu AppendMenuW SetMenu DestroyMenu IsWindow IsWindowVisible IsWindowEnabled GetSysColorBrush DrawFocusRect TrackMouseEvent ClientToScreen ScreenToClient TrackPopupMenu LoadMenuIndirectW GetMenuItemCount GetMenuItemInfoW SetMenuItemInfoW RemoveMenu InsertMenuItemW DrawMenuBar GetWindow GetCursorPos GetWindowRect MonitorFromRect GetMonitorInfoW SetForegroundWindow AdjustWindowRectEx BeginPaint EndPaint FillRect DrawTextW DrawIconEx DialogBoxParamW DialogBoxIndirectParamW EndDialog GetDlgItem GetDlgCtrlID GetDlgItemInt SetDlgItemInt EnableWindow GetWindowLongW SetWindowLongW GetScrollInfo SetScrollInfo WindowFromPoint SetParent GetDC ReleaseDC GetAsyncKeyState SetWindowPos GetShellWindow FindWindowExW GetWindowThreadProcessId GetComboBoxInfo GetSysColor OpenClipboard CloseClipboard EmptyClipboard SetClipboardData
make_lib gdi32 GetStockObject CreateSolidBrush DeleteObject SelectObject SetBkMode SetTextColor CreateFontW CreateCompatibleDC DeleteDC CreateCompatibleBitmap BitBlt GetTextExtentPoint32W
make_lib comctl32 InitCommonControlsEx SetWindowSubclass RemoveWindowSubclass DefSubclassProc ImageList_Create ImageList_ReplaceIcon ImageList_Destroy ImageList_GetIcon PropertySheetW
make_lib ole32 OleInitialize OleUninitialize CoCreateInstance CoTaskMemFree CoTaskMemAlloc RegisterDragDrop RevokeDragDrop PropVariantClear CoCreateGuid ReleaseStgMedium DoDragDrop
make_lib propsys PSGetPropertyKeyFromName PSGetPropertyDescription
make_lib shell32 SHParseDisplayName SHGetNameFromIDList SHGetKnownFolderIDList SHGetKnownFolderPath SHGetPropertyStoreFromIDList CommandLineToArgvW ShellExecuteW ShellAboutW SHCreateItemFromIDList SHGetSpecialFolderLocation SHGetIDListFromObject SHCreateItemFromParsingName SHGetFileInfoW SHGetDesktopFolder SHBindToParent ILClone ILGetSize ILCombine ILIsEqual ILIsParent ILRemoveLastID ExtractIconExW SHCreateShellItemArrayFromDataObject SHCreateShellItemArrayFromIDLists SHGetStockIconInfo SHObjectProperties SHGetImageList DragQueryFileW SHCreateDataObject ILFindLastID
make_lib shlwapi SHAutoComplete
make_lib uxtheme SetWindowTheme
make_lib mpr WNetConnectionDialog WNetDisconnectDialog
make_lib advapi32 RegGetValueW RegSetKeyValueW CryptAcquireContextW CryptCreateHash CryptHashData CryptGetHashParam CryptDestroyHash CryptReleaseContext
clang --target=x86_64-pc-windows-msvc -std=c11 -O2 -ffreestanding -fno-builtin -fno-stack-protector -funwind-tables -Wall -Wextra -Werror -c explorer2.c -o obj/explorer2.obj
lld-link /nologo /machine:x64 /nodefaultlib /entry:WinMainCRTStartup /subsystem:windows,6.01 /osversion:6.01 /dynamicbase /nxcompat /highentropyva:no /manifest:embed '/manifestdependency:type="win32" name="Microsoft.Windows.Common-Controls" version="6.0.0.0" processorArchitecture="amd64" publicKeyToken="6595b64144ccf1df" language="*"' "/out:$target" obj/explorer2.obj program_icon.res "${resources[@]}" obj/*.lib
