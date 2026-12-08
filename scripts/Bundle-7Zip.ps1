<#
.SYNOPSIS
  Make a single-file Explorer2.exe with the official x64 7za.exe embedded.
.DESCRIPTION
  Supply the unchanged x64\7za.exe and License.txt from the same official
  7-Zip Extra release. No compiler, installer or admin rights required.
  The resource-free template is never modified. The destination must not exist.
  Use this only with a trusted official engine; PE checks are not signatures.
.EXAMPLE
  .\scripts\Bundle-7Zip.ps1 -EnginePath 'C:\7zip-extra\x64\7za.exe' -LicensePath 'C:\7zip-extra\License.txt'
#>
param(
    [Parameter(Mandatory=$true)][string]$EnginePath,
    [Parameter(Mandatory=$true)][string]$LicensePath,
    [string]$OutputPath
)
$ErrorActionPreference = 'Stop'
$here = Split-Path -Parent $MyInvocation.MyCommand.Path
$root = Split-Path -Parent $here
$template = Join-Path $root 'bin\Explorer2-unbundled-template.exe'
if (!$OutputPath) { $OutputPath = Join-Path $root 'bin\Explorer2.exe' }
$OutputPath = $ExecutionContext.SessionState.Path.GetUnresolvedProviderPathFromPSPath($OutputPath)
if ([IO.File]::Exists($OutputPath) -or [IO.Directory]::Exists($OutputPath)) { throw 'Output already exists. Choose a new output file.' }
$engineFile = Get-Item -LiteralPath $EnginePath
$licenseFile = Get-Item -LiteralPath $LicensePath
if ($engineFile.Name -ine '7za.exe' -or $engineFile.PSIsContainer -or $engineFile.Length -lt 94 -or $engineFile.Length -gt 33554432) { throw 'Select official x64 7za.exe from 7-Zip Extra.' }
if ($licenseFile.PSIsContainer -or $licenseFile.Length -lt 1 -or $licenseFile.Length -gt 1048576) { throw 'Select the original accompanying license text.' }
$engine = [IO.File]::ReadAllBytes($engineFile.FullName)
$license = [IO.File]::ReadAllBytes($licenseFile.FullName)
$off = [BitConverter]::ToUInt32($engine,60)
if ($engine[0] -ne 77 -or $engine[1] -ne 90 -or $off -lt 64 -or $off -gt ($engine.Length - 94)) { throw 'Invalid PE header.' }
$i = [int]$off
if ([BitConverter]::ToUInt32($engine,$i) -ne 0x4550 -or [BitConverter]::ToUInt16($engine,$i+4) -ne 0x8664 -or [BitConverter]::ToUInt16($engine,$i+20) -lt 70 -or ([BitConverter]::ToUInt16($engine,$i+22) -band 0x2002) -ne 2 -or [BitConverter]::ToUInt16($engine,$i+24) -ne 0x20b -or [BitConverter]::ToUInt16($engine,$i+92) -ne 3) { throw 'Not an x64 Windows console executable.' }
if (-not ('Explorer2.ResourceBundler' -as [type])) {
    Add-Type -TypeDefinition @'
using System;
using System.ComponentModel;
using System.Runtime.InteropServices;
namespace Explorer2 {
    public static class ResourceBundler {
        [DllImport("kernel32.dll", CharSet=CharSet.Unicode, SetLastError=true, ExactSpelling=true)]
        private static extern IntPtr BeginUpdateResourceW(string file, bool deleteExisting);
        [DllImport("kernel32.dll", CharSet=CharSet.Unicode, SetLastError=true, ExactSpelling=true)]
        private static extern bool UpdateResourceW(IntPtr update, IntPtr type, IntPtr name, ushort language, byte[] data, uint length);
        [DllImport("kernel32.dll", CharSet=CharSet.Unicode, SetLastError=true, ExactSpelling=true)]
        private static extern bool EndUpdateResourceW(IntPtr update, bool discard);
        [DllImport("kernel32.dll", CharSet=CharSet.Unicode, SetLastError=true, ExactSpelling=true)]
        private static extern IntPtr LoadLibraryExW(string file, IntPtr reserved, uint flags);
        [DllImport("kernel32.dll", CharSet=CharSet.Unicode, SetLastError=true, ExactSpelling=true)]
        private static extern IntPtr FindResourceW(IntPtr module, IntPtr name, IntPtr type);
        [DllImport("kernel32.dll", SetLastError=true)]
        private static extern uint SizeofResource(IntPtr module, IntPtr resource);
        [DllImport("kernel32.dll", SetLastError=true)]
        private static extern IntPtr LoadResource(IntPtr module, IntPtr resource);
        [DllImport("kernel32.dll")]
        private static extern IntPtr LockResource(IntPtr resource);
        [DllImport("kernel32.dll")]
        private static extern bool FreeLibrary(IntPtr module);
        private static void Put(IntPtr h, int id, byte[] data) {
            if (!UpdateResourceW(h, new IntPtr(10), new IntPtr(id), 0, data, (uint)data.Length))
                throw new Win32Exception(Marshal.GetLastWin32Error());
        }
        private static void Verify(IntPtr module, int id, byte[] expected) {
            IntPtr res = FindResourceW(module, new IntPtr(id), new IntPtr(10));
            if (res == IntPtr.Zero || SizeofResource(module, res) != expected.Length) throw new InvalidOperationException("Resource length mismatch");
            IntPtr loaded = LoadResource(module, res);
            IntPtr ptr = loaded == IntPtr.Zero ? IntPtr.Zero : LockResource(loaded);
            if (ptr == IntPtr.Zero) throw new InvalidOperationException("Cannot read embedded resource");
            byte[] actual = new byte[expected.Length]; Marshal.Copy(ptr, actual, 0, actual.Length);
            for (int i=0; i<actual.Length; ++i) if (actual[i] != expected[i]) throw new InvalidOperationException("Resource bytes mismatch");
        }
        public static void Bundle(string file, byte[] engine, byte[] license) {
            IntPtr h = BeginUpdateResourceW(file, false);
            if (h == IntPtr.Zero) throw new Win32Exception(Marshal.GetLastWin32Error());
            bool commit = false;
            try { Put(h, 7001, engine); Put(h, 7002, license); commit = true; }
            finally { if (!EndUpdateResourceW(h, !commit) && commit) throw new Win32Exception(Marshal.GetLastWin32Error()); }
            // Load as data, not executable code. Validate exact bytes before publishing.
            IntPtr m = LoadLibraryExW(file, IntPtr.Zero, 2);
            if (m == IntPtr.Zero) throw new Win32Exception(Marshal.GetLastWin32Error());
            try { Verify(m,7001,engine); Verify(m,7002,license); }
            finally { FreeLibrary(m); }
        }
    }
}
'@
}
$temp = $OutputPath + '.' + [Guid]::NewGuid().ToString('N') + '.tmp.exe'
try {
    [IO.File]::Copy($template, $temp, $false)
    [Explorer2.ResourceBundler]::Bundle($temp, $engine, $license)
    [IO.File]::Move($temp, $OutputPath)
    Write-Host ('Created ' + $OutputPath)
    Write-Host 'Keep the original 7-Zip license and matching source with any redistribution.'
} finally {
    if ([IO.File]::Exists($temp)) { [IO.File]::Delete($temp) }
}
