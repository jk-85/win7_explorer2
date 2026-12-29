"""Static installer contract checks; not a substitute for makensis or Windows."""
from pathlib import Path
import re
import ast
import runpy
import sys

root = Path(__file__).resolve().parent.parent
installer = root / "installer"
sys.path.insert(0, str(root / "scripts"))
nsi = (installer / 'Explorer2.nsi').read_text()
cmd = (root / 'build-installer.cmd').read_text()
files = re.findall(r'^\s*File "([^"\n]+)"', nsi, re.M)
assert '..\\bin\\Explorer2.exe' in files
assert not any('Explorer2-unbundled-template.exe' in f for f in files)
assert {'..\\LICENSE', '..\\README.md', '..\\docs\\screenshot.jpg',
        '..\\third_party\\7zip-26.06\\License.txt', '..\\third_party\\7zip-26.06\\LGPL-2.1.txt',
        '..\\third_party\\7zip-26.06\\NOTICE.txt'} <= set(files)
for name in files:
    assert (installer / name.replace('\\', '/')).is_file(), name
# SetOutPath controls the installed path, which differs from the source path.
main_section = nsi.split('Section "Explorer2"', 1)[1].split('SectionEnd', 1)[0]
for kind, name in re.findall(r'^\s*(SetOutPath|File) "([^"\n]+)"', main_section, re.M):
    if kind == 'SetOutPath':
        destination = name
    else:
        installed = destination + '\\' + name.rsplit('\\', 1)[-1]
        assert f'Delete "{installed}"' in nsi, installed
assert 'OutFile "..\\bin\\Explorer2-Setup-x64.exe"' in nsi
for macro in ('MUI_ICON', 'MUI_PAGE_LICENSE'):
    path = re.search(r'^!(?:define|insertmacro) ' + macro + r' "([^"\n]+)"', nsi, re.M).group(1)
    assert (installer / path.replace('\\', '/')).is_file(), path
assert 'if not exist "bin\\Explorer2.exe"' in cmd
assert 'if not exist "bin\\Explorer2-Setup-x64.exe"' in cmd
assert '"scripts\\build-windows.py"' in (root / 'build-windows.cmd').read_text()
assert r'InstallDir "$PROGRAMFILES64\Explorer2"' in nsi
assert 'RequestExecutionLevel admin' in nsi and 'SetShellVarContext all' in nsi
assert 'HKCU "${UNINSTALL_KEY}"' not in nsi
assert 'InstallDirRegKey HKLM "${UNINSTALL_KEY}" "InstallLocation"' in nsi
assert '${RunningX64}' in nsi and '${AtLeastWin7}' in nsi and '${AtLeastServicePack} 1' in nsi
assert 'RMDir /r' not in nsi and 'DeleteRegKey HKCU "Software\\Explorer2"' not in nsi
assert 'WriteUninstaller "$INSTDIR\\Uninstall.exe"' in nsi
assert 'CreateShortCut "$SMPROGRAMS\\Explorer2\\Explorer2.lnk"' in nsi
# NSIS 3.08 version enforcement is in the preprocessor, not a nested cmd.exe.
assert '!if "${NSIS_VERSION}" != "v3.08"' in nsi
assert '!if "${NSIS_VERSION}" != "3.08"' in nsi and '!error "Explorer2 requires NSIS 3.08' in nsi
assert '/VERSION' not in cmd and not re.search(r'^\s*(?:if .*? )?for /f\b', cmd, re.M | re.I)
assert '%%~$PATH:I' in cmd
assert 'pushd "%~dp0"' in cmd and '"%MAKENSIS%" /V3 "installer\\Explorer2.nsi"' in cmd
assert 'if errorlevel 1 goto failed_compile' in cmd and 'exit /b 1' in cmd
print(f'Installer static contract: {len(files)} payload files present, explicit uninstall, machine scope, version and output checks passed.')

# Build recipes must agree on all imported DLLs, API names and target options.
win = runpy.run_path(str(root / 'scripts/build-windows.py'))
legacy = (root / 'scripts/build.sh').read_text()
expected = {}
for line in legacy.splitlines():
    if line.startswith('make_lib '):
        _, dll, *exports = line.split()
        expected[dll] = ' '.join(exports)
assert win['IMPORTS'] == expected
assert all(flag in legacy for flag in win['COMPILE'] + win['LINK'])
for filename in ('build-installer.cmd', 'build-windows.cmd', 'build-all.cmd'):
    data = (root / filename).read_bytes()
    assert b'\r\n' in data and b'\n' not in data.replace(b'\r\n', b'')
    data.decode('ascii')
    assert b'DisableDelayedExpansion' in data
all_cmd = (root / 'build-all.cmd').read_text()
assert 'call build-windows.cmd\nif errorlevel 1 goto failed\ncall build-installer.cmd %*' in all_cmd
assert 'if errorlevel 1 goto failed' in all_cmd
print('Windows build contract: matching import libraries/flags, CRLF batch files, no nested version command, rebuild-before-package.')
