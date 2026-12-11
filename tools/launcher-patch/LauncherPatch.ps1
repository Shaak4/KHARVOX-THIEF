[CmdletBinding(DefaultParameterSetName='Apply')]
param(
    [Parameter(Mandatory, ParameterSetName='Apply')][string]$Original,
    [Parameter(Mandatory, ParameterSetName='Apply')][string]$Output,
    [Parameter(ParameterSetName='Apply')][string]$Bundle = $PSScriptRoot,
    [Parameter(Mandatory, ParameterSetName='Build')][switch]$Build,
    [Parameter(Mandatory, ParameterSetName='Build')][string]$BaseLauncher,
    [Parameter(Mandatory, ParameterSetName='Build')][string]$CommunityLauncher,
    [Parameter(Mandatory, ParameterSetName='Build')][string]$BaseVersion,
    [Parameter(Mandatory, ParameterSetName='Build')][string]$Destination
)

$ErrorActionPreference = 'Stop'
if (-not ('Shaak4.LauncherDelta' -as [type])) {
    Add-Type -TypeDefinition @"
using System;
using System.ComponentModel;
using System.IO;
using System.Runtime.InteropServices;

namespace Shaak4 {
    public static class LauncherDelta {
        [StructLayout(LayoutKind.Sequential)]
        private struct Input {
            public IntPtr Buffer;
            public UIntPtr Size;
            public int Editable;
        }

        [DllImport("msdelta.dll", CharSet = CharSet.Unicode, SetLastError = true)]
        private static extern bool CreateDeltaW(long types, long setFlags, long resetFlags,
            string source, string target, string sourceOptions, string targetOptions,
            Input globalOptions, IntPtr targetTime, uint hashAlgorithm, string delta);
        [DllImport("msdelta.dll", CharSet = CharSet.Unicode, SetLastError = true)]
        private static extern bool ApplyDeltaW(long flags, string source, string delta, string target);

        private const int ChunkSize = 4 * 1024 * 1024;
        private const int Magic = 0x31504854;

        private static string NewScratch() {
            string path = Path.Combine(Path.GetTempPath(), "thief-delta-" + Guid.NewGuid().ToString("N"));
            Directory.CreateDirectory(path);
            return path;
        }

        private static void CleanScratch(string folder, string source, string target, string delta) {
            File.Delete(source);
            File.Delete(target);
            File.Delete(delta);
            Directory.Delete(folder);
        }

        public static void Build(string source, string target, string delta) {
            string folder = NewScratch();
            string oldPart = Path.Combine(folder, "old"), newPart = Path.Combine(folder, "new");
            string deltaPart = Path.Combine(folder, "delta");
            try {
                using (var original = new BinaryReader(File.OpenRead(source)))
                using (var updated = new BinaryReader(File.OpenRead(target)))
                using (var output = new BinaryWriter(new FileStream(delta, FileMode.CreateNew))) {
                    output.Write(Magic);
                    output.Write(updated.BaseStream.Length);
                    while (updated.BaseStream.Position < updated.BaseStream.Length) {
                        File.WriteAllBytes(oldPart, original.ReadBytes(ChunkSize));
                        File.WriteAllBytes(newPart, updated.ReadBytes(ChunkSize));
                        if (!CreateDeltaW(1, 0, 0, oldPart, newPart, null, null, new Input(), IntPtr.Zero, 0, deltaPart))
                            throw new Win32Exception(Marshal.GetLastWin32Error());
                        byte[] bytes = File.ReadAllBytes(deltaPart);
                        output.Write(bytes.Length);
                        output.Write(bytes);
                        File.Delete(deltaPart);
                    }
                }
            } finally { CleanScratch(folder, oldPart, newPart, deltaPart); }
        }
        public static void Apply(string source, string delta, string target) {
            string folder = NewScratch();
            string oldPart = Path.Combine(folder, "old"), newPart = Path.Combine(folder, "new");
            string deltaPart = Path.Combine(folder, "delta");
            try {
                using (var original = new BinaryReader(File.OpenRead(source)))
                using (var input = new BinaryReader(File.OpenRead(delta)))
                using (var output = new FileStream(target, FileMode.CreateNew)) {
                    if (input.ReadInt32() != Magic) throw new InvalidDataException("Invalid patch signature.");
                    long remaining = input.ReadInt64();
                    if (remaining <= 0 || remaining > int.MaxValue) throw new InvalidDataException("Invalid output length.");
                    while (remaining > 0) {
                        int size = input.ReadInt32();
                        if (size <= 0 || size > ChunkSize * 2) throw new InvalidDataException("Invalid patch chunk length.");
                        byte[] bytes = input.ReadBytes(size);
                        if (bytes.Length != size) throw new EndOfStreamException();
                        File.WriteAllBytes(oldPart, original.ReadBytes(ChunkSize));
                        File.WriteAllBytes(deltaPart, bytes);
                        if (!ApplyDeltaW(0, oldPart, deltaPart, newPart))
                            throw new Win32Exception(Marshal.GetLastWin32Error());
                        int expected = (int)Math.Min(remaining, ChunkSize);
                        if (new FileInfo(newPart).Length != expected) throw new InvalidDataException("Invalid reconstructed chunk length.");
                        using (var part = File.OpenRead(newPart)) part.CopyTo(output);
                        File.Delete(newPart);
                        remaining -= expected;
                    }
                    if (input.BaseStream.Position != input.BaseStream.Length) throw new InvalidDataException("Trailing patch data.");
                }
            } finally { CleanScratch(folder, oldPart, newPart, deltaPart); }
        }
    }
}
"@
}

function Get-Sha256([string]$Path) {
    (Get-FileHash -LiteralPath $Path -Algorithm SHA256).Hash
}

if ($Build) {
    $source = (Resolve-Path -LiteralPath $BaseLauncher).Path
    $target = (Resolve-Path -LiteralPath $CommunityLauncher).Path
    $folder = $ExecutionContext.SessionState.Path.GetUnresolvedProviderPathFromPSPath($Destination)
    if (Test-Path -LiteralPath $folder) { throw 'Choose a new bundle directory.' }
    $sourceHash = Get-Sha256 $source
    $targetHash = Get-Sha256 $target
    if ($sourceHash -eq $targetHash) { throw 'The target launcher matches the original.' }
    $parent = Split-Path -Parent $folder
    $stage = Join-Path $parent ('.thief-bundle-' + [Guid]::NewGuid().ToString('N'))
    [IO.Directory]::CreateDirectory($stage) | Out-Null
    $temporary = Join-Path $stage 'verification.tmp'
    try {
        $delta = Join-Path $stage 'launcher.delta'
        [Shaak4.LauncherDelta]::Build($source, $target, $delta)
        [Shaak4.LauncherDelta]::Apply($source, $delta, $temporary)
        if ((Get-Sha256 $temporary) -ne $targetHash) { throw 'Round-trip verification failed.' }
        Remove-Item -LiteralPath $temporary
        [ordered]@{
            format = 1
            baseVersion = $BaseVersion
            baseSha256 = $sourceHash
            targetSha256 = $targetHash
            deltaSha256 = Get-Sha256 $delta
        } | ConvertTo-Json | Set-Content -LiteralPath (Join-Path $stage 'patch.json') -Encoding UTF8
        Copy-Item -LiteralPath $PSCommandPath -Destination (Join-Path $stage 'LauncherPatch.ps1')
        [IO.Directory]::Move($stage, $folder)
        Write-Output $folder
    } finally {
        if (Test-Path -LiteralPath $stage) {
            foreach ($leaf in 'verification.tmp','patch.json','launcher.delta','LauncherPatch.ps1') {
                $item = Join-Path $stage $leaf
                if ([IO.File]::Exists($item)) { [IO.File]::Delete($item) }
            }
            [IO.Directory]::Delete($stage)
        }
    }
    return
}

$source = (Resolve-Path -LiteralPath $Original).Path
$target = $ExecutionContext.SessionState.Path.GetUnresolvedProviderPathFromPSPath($Output)
if ([IO.Path]::GetExtension($target) -ine '.exe') { throw 'Use an .exe filename for the output.' }
if (Test-Path -LiteralPath $target) { throw 'The output file already exists. Choose a new filename.' }
$folder = (Resolve-Path -LiteralPath $Bundle).Path
$manifest = Get-Content -LiteralPath (Join-Path $folder 'patch.json') -Raw | ConvertFrom-Json
$delta = Join-Path $folder 'launcher.delta'
if ($manifest.format -ne 1 -or $manifest.baseSha256 -notmatch '^[0-9A-F]{64}$' -or
    $manifest.targetSha256 -notmatch '^[0-9A-F]{64}$' -or $manifest.deltaSha256 -notmatch '^[0-9A-F]{64}$') {
    throw 'Invalid patch manifest.'
}
if ((Get-Sha256 $source) -ne $manifest.baseSha256) {
    throw "Unsupported original launcher. This patch requires Cactus KHARVOX THIEF $($manifest.baseVersion)."
}
if ((Get-Sha256 $delta) -ne $manifest.deltaSha256) { throw 'The patch file failed its SHA-256 check.' }
$temporary = Join-Path (Split-Path -Parent $target) ('.thief-' + [Guid]::NewGuid().ToString('N') + '.tmp')
try {
    [Shaak4.LauncherDelta]::Apply($source, $delta, $temporary)
    if ((Get-Sha256 $temporary) -ne $manifest.targetSha256) { throw 'The generated launcher failed its SHA-256 check.' }
    [IO.File]::Move($temporary, $target)
    Write-Output $target
} finally {
    if ([IO.File]::Exists($temporary)) { [IO.File]::Delete($temporary) }
}
