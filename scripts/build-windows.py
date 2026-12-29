#!/usr/bin/env python3
"""Native Windows 7 SP1 x64 source build (Python 3.8, Clang and LLD).
Also runnable on Linux for cross-build verification. No shell, SDK or CRT.
"""
import argparse
import hashlib
import os
from pathlib import Path
import re
import shutil
import struct
import subprocess
import sys
import tempfile

from make_7zip_resource import make_resource
from read_resources import resources

ROOT = Path(__file__).resolve().parent.parent
BIN = ROOT / "bin"
BUNDLE = ROOT / "third_party" / "7zip-26.06"
# Same DLL exports as build.sh. The regression test checks that they agree.
IMPORTS = {
    'kernel32': 'FindResourceW LoadResource SizeofResource LockResource GetModuleHandleW ExitProcess GetCommandLineW LocalFree lstrlenW lstrcpynW lstrcmpW lstrcmpiW GetFileAttributesW CreateDirectoryW GetLastError ExpandEnvironmentStringsW FindFirstFileW FindNextFileW FindClose GetTickCount CreateFileW CloseHandle DeleteFileW GetUserDefaultUILanguage GetLocalTime TzSpecificLocalTimeToSystemTime SystemTimeToFileTime CreateThread WaitForSingleObject CancelSynchronousIo SetThreadErrorMode GetVolumeInformationW CreateProcessW GetExitCodeProcess ReadFile WriteFile GetFileSizeEx GetFileInformationByHandle CopyFileExW CreatePipe SetHandleInformation MoveFileExW RemoveDirectoryW SetFileAttributesW GetTempPathW MultiByteToWideChar WideCharToMultiByte GlobalAlloc GlobalLock GlobalUnlock GlobalFree',
    'ntdll': 'RtlGetVersion',
    'user32': 'RegisterClassExW CreateWindowExW DefWindowProcW DestroyWindow ShowWindow UpdateWindow InvalidateRect DestroyIcon GetClientRect MoveWindow LoadIconW LoadImageW CreateIconFromResourceEx GetSystemMetrics LoadCursorW SetCursor GetDoubleClickTime GetMessageTime GetFocus SetFocus SetCapture GetCapture ReleaseCapture IsChild GetKeyState SetWindowTextW GetWindowTextW SendMessageW MessageBoxW GetMessageW TranslateMessage DispatchMessageW PostQuitMessage SetTimer KillTimer PostMessageW GetClassNameW CreateMenu CreatePopupMenu AppendMenuW SetMenu DestroyMenu IsWindow IsWindowVisible IsWindowEnabled GetSysColorBrush DrawFocusRect TrackMouseEvent ClientToScreen ScreenToClient TrackPopupMenu LoadMenuIndirectW GetMenuItemCount GetMenuItemInfoW SetMenuItemInfoW RemoveMenu InsertMenuItemW DrawMenuBar GetWindow GetCursorPos GetWindowRect MonitorFromRect GetMonitorInfoW SetForegroundWindow AdjustWindowRectEx BeginPaint EndPaint FillRect DrawTextW DrawIconEx DialogBoxParamW DialogBoxIndirectParamW EndDialog GetDlgItem GetDlgCtrlID GetDlgItemInt SetDlgItemInt EnableWindow GetWindowLongW SetWindowLongW GetScrollInfo SetScrollInfo WindowFromPoint SetParent GetDC ReleaseDC GetAsyncKeyState SetWindowPos GetShellWindow FindWindowExW GetWindowThreadProcessId GetComboBoxInfo GetSysColor OpenClipboard CloseClipboard EmptyClipboard SetClipboardData',
    'gdi32': 'GetStockObject CreateSolidBrush DeleteObject SelectObject SetBkMode SetTextColor CreateFontW CreateCompatibleDC DeleteDC CreateCompatibleBitmap BitBlt GetTextExtentPoint32W',
    'comctl32': 'InitCommonControlsEx SetWindowSubclass RemoveWindowSubclass DefSubclassProc ImageList_Create ImageList_ReplaceIcon ImageList_Destroy ImageList_GetIcon PropertySheetW',
    'ole32': 'OleInitialize OleUninitialize CoCreateInstance CoTaskMemFree CoTaskMemAlloc RegisterDragDrop RevokeDragDrop PropVariantClear CoCreateGuid ReleaseStgMedium DoDragDrop',
    'propsys': 'PSGetPropertyKeyFromName PSGetPropertyDescription',
    'shell32': 'SHParseDisplayName SHGetNameFromIDList SHGetKnownFolderIDList SHGetKnownFolderPath SHGetPropertyStoreFromIDList CommandLineToArgvW ShellExecuteW ShellAboutW SHCreateItemFromIDList SHGetSpecialFolderLocation SHGetIDListFromObject SHCreateItemFromParsingName SHGetFileInfoW SHGetDesktopFolder SHBindToParent ILClone ILGetSize ILCombine ILIsEqual ILIsParent ILRemoveLastID ExtractIconExW SHCreateShellItemArrayFromDataObject SHCreateShellItemArrayFromIDLists SHGetStockIconInfo SHObjectProperties SHGetImageList DragQueryFileW SHCreateDataObject ILFindLastID ILFindChild',
    'shlwapi': 'SHAutoComplete',
    'uxtheme': 'SetWindowTheme',
    'mpr': 'WNetConnectionDialog WNetDisconnectDialog',
    'advapi32': 'RegGetValueW RegSetKeyValueW CryptAcquireContextW CryptCreateHash CryptHashData CryptGetHashParam CryptDestroyHash CryptReleaseContext',
}
COMPILE = ["--target=x86_64-pc-windows-msvc", "-std=c11", "-O2",
           "-ffreestanding", "-fno-builtin", "-fno-stack-protector",
           "-funwind-tables", "-Wall", "-Wextra", "-Werror", "-c"]
LINK = ["/nologo", "/machine:x64", "/nodefaultlib", "/entry:WinMainCRTStartup",
        "/subsystem:windows,6.01", "/osversion:6.01", "/dynamicbase", "/nxcompat",
        "/highentropyva:no", "/manifest:embed",
        '/manifestdependency:type="win32" name="Microsoft.Windows.Common-Controls" version="6.0.0.0" processorArchitecture="amd64" publicKeyToken="6595b64144ccf1df" language="*"']


def tool(name, llvm_bin):
    if llvm_bin:
        candidate = Path(llvm_bin) / (name + (".exe" if os.name == "nt" else ""))
        if candidate.is_file():
            return str(candidate.absolute())
        raise OSError("Missing compiler tool: " + str(candidate))
    found = shutil.which(name)
    if found:
        return found
    raise OSError(name + " not found. Set LLVM_BIN to the LLVM bin directory or add it to PATH.")


def run(args, cwd):
    subprocess.run([str(x) for x in args], cwd=str(cwd), check=True)


def check_pe(path):
    data = path.read_bytes()
    off, = struct.unpack_from("<I", data, 60)
    opt = off + 24
    if (data[:2] != b"MZ" or data[off:off+4] != b"PE\0\0" or
            struct.unpack_from("<H", data, off+4)[0] != 0x8664 or
            struct.unpack_from("<H", data, opt)[0] != 0x20b or
            struct.unpack_from("<HH", data, opt+40) != (6, 1) or
            struct.unpack_from("<HH", data, opt+48) != (6, 1) or
            struct.unpack_from("<H", data, opt+68)[0] != 2):
        raise ValueError("Not a Windows 7-targeted x64 GUI executable: " + str(path))


def build(output, llvm_bin):
    clang = tool("clang", llvm_bin)
    linker = tool("lld-link", llvm_bin)
    engine = (BUNDLE / "x64" / "7za.exe").read_bytes()
    license_bytes = (BUNDLE / "License.txt").read_bytes()
    notice = BUNDLE / "NOTICE.txt"
    output.mkdir(parents=True, exist_ok=True)
    # Fresh temporary directory; never link stale .lib files or publish a partial link.
    with tempfile.TemporaryDirectory(prefix="explorer2-build-", dir=str(output)) as work:
        tmp = Path(work)
        libs = []
        for dll, exports in IMPORTS.items():
            definition = tmp / (dll + ".def")
            library = tmp / (dll + ".lib")
            definition.write_text("LIBRARY " + dll + ".dll\nEXPORTS\n " + "\n ".join(exports.split()) + "\n", encoding="ascii")
            run([linker, "/lib", "/def:" + str(definition), "/machine:x64", "/out:" + str(library)], ROOT)
            libs.append(library)
        obj = tmp / "explorer2.obj"
        embedded = tmp / "embedded_7zip.res"
        embedded.write_bytes(make_resource(engine, license_bytes))
        run([clang] + COMPILE + ["-I", ROOT / "include", ROOT / "src" / "explorer2.c", "-o", obj], ROOT)
        template = tmp / "Explorer2-unbundled-template.exe"
        release = tmp / "Explorer2.exe"
        for path, extra in [(template, []), (release, [embedded])]:
            run([linker] + LINK + ["/out:" + str(path), obj, ROOT / "resources" / "program_icon.res"] + extra + libs, ROOT)
            check_pe(path)
        base_resources = dict(resources(template))
        release_resources = dict(resources(release))
        if (release_resources.pop((10, 7001, 0), None) != engine or
                release_resources.pop((10, 7002, 0), None) != license_bytes or
                release_resources != base_resources):
            raise ValueError("Embedded 7-Zip or original application resources failed verification")
        digest = hashlib.sha256(release.read_bytes()).hexdigest()
        if output == BIN:
            # Keep the distribution's executable checksum accurate after a local rebuild.
            updated, count = re.subn(r"(?m)(^SHA-256 of Explorer2\.exe:\n)[0-9a-f]{64}$", lambda m: m.group(1) + digest, notice.read_text(encoding="utf-8"))
            if count != 1:
                raise ValueError("Cannot update Explorer2.exe SHA-256 in NOTICE.txt")
        os.replace(str(template), str(output / template.name))
        os.replace(str(release), str(output / release.name))
        if output == BIN:
            notice.write_text(updated, encoding="utf-8")
        print("Created " + str(output / release.name))
        print("Verified Windows 7 x64 PE and embedded resources; SHA-256: " + digest)


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--llvm-bin", default=os.environ.get("LLVM_BIN"), help="LLVM bin directory (otherwise PATH)")
    parser.add_argument("--output-dir", type=Path, default=BIN, help="Optional separate output directory")
    args = parser.parse_args()
    try:
        build(args.output_dir.resolve(), args.llvm_bin)
    except (OSError, ValueError, subprocess.CalledProcessError) as exc:
        print("ERROR: " + str(exc), file=sys.stderr)
        return 1
    return 0


if __name__ == "__main__":
    sys.exit(main())
