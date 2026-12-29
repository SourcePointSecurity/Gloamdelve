@echo off
setlocal EnableExtensions DisableDelayedExpansion
rem Keep this one file in a short, writable folder. Run it again to resume.
rem The text below the marker is the installer. Only this file supplies code.
set "GLOAMDELVE_INSTALLER=%~f0"
"%SystemRoot%\System32\WindowsPowerShell\v1.0\powershell.exe" -NoLogo -NoProfile -NonInteractive -Command "$ErrorActionPreference='Stop'; $text=[IO.File]::ReadAllText($env:GLOAMDELVE_INSTALLER); $blocks=$text -split '(?m)^# Begin installer\r?$'; if ($blocks.Count -ne 2) { throw 'Incomplete installer.' }; & ([scriptblock]::Create($blocks[1]))"
set "INSTALL_STATUS=%ERRORLEVEL%"
if not defined GLOAMDELVE_NO_PAUSE pause
exit /b %INSTALL_STATUS%

# Begin installer
$ErrorActionPreference = 'Stop'
$release = 'https://github.com/SourcePointSecurity/Gloamdelve/releases/download/v2.0/'
$archive = 'Gloamdelve-2.0-Windows-x64.zip'
$folder = 'Gloamdelve 2.0'
[long]$partSize = 1992294400
$parts = @(1..8 | ForEach-Object { $archive + '.' + $_.ToString('000') })
$root = [IO.Path]::GetDirectoryName($env:GLOAMDELVE_INSTALLER)
$target = Join-Path $root $folder
$cache = Join-Path $root '.gloamdelve-2.0-download'
$marker = Join-Path $cache 'installer.lock'
$owned = 'Gloamdelve 2.0 download cache v1'
$curl = Join-Path $env:SystemRoot 'System32\curl.exe'
$tar = Join-Path $env:SystemRoot 'System32\tar.exe'
$network = @('-q', '--fail', '--location', '--proto', '=https', '--proto-redir', '=https',
             '--connect-timeout', '30', '--speed-limit', '1024', '--speed-time', '120', '--retry', '3')
$required = @('Gloamdelve.exe', 'Gloamdelve/Binaries/Win64/Gloamdelve-Win64-Shipping.exe',
              'Gloamdelve/Content/Paks/Gloamdelve-Windows.ucas')

function Assert-RegularPath([string]$path) {
    if (([IO.File]::GetAttributes($path) -band [IO.FileAttributes]::ReparsePoint) -ne 0) {
        throw "A link was found at $path. Choose a new installation folder."
    }
}

function Read-Checksums {
    $filename = 'SHA256SUMS.txt'
    $local = Join-Path $root $filename
    if ([IO.File]::Exists($local)) {
        Write-Host 'Using SHA256SUMS.txt beside the installer.'
        $lines = [IO.File]::ReadAllLines($local)
    } else {
        Write-Host 'Reading the 2.0 checksums from GitHub...'
        $lines = & $curl @network --silent --show-error ($release + $filename)
        if ($LASTEXITCODE -ne 0) { throw 'Could not download SHA256SUMS.txt.' }
    }
    $sums = @{}
    $needed = $parts + @($archive)
    foreach ($line in $lines) {
        if ($line -cmatch '^([0-9a-f]{64})  (.+)$' -and $needed -ccontains $Matches[2]) {
            $name = $Matches[2]
            if ($sums.ContainsKey($name)) { throw "Duplicate checksum for $name." }
            $sums[$name] = $Matches[1]
        }
    }
    foreach ($name in $needed) {
        if (!$sums.ContainsKey($name)) { throw "Missing or invalid checksum for $name." }
    }
    return $sums
}

function Open-DownloadCache {
    if (Test-Path -LiteralPath $cache) {
        Assert-RegularPath $cache
        if (![IO.File]::Exists($marker)) { throw "Unrecognized folder at $cache. Choose a new folder." }
        Assert-RegularPath $marker
        if ([IO.File]::ReadAllText($marker) -cne $owned) { throw "Unrecognized folder at $cache." }
    } else {
        [void][IO.Directory]::CreateDirectory($cache)
        $create = [IO.File]::Open($marker, 'CreateNew', 'Write', 'None')
        try {
            $bytes = [Text.Encoding]::ASCII.GetBytes($owned)
            $create.Write($bytes, 0, $bytes.Length)
        } finally { $create.Dispose() }
    }
    try { return [IO.File]::Open($marker, 'Open', 'Read', 'None') }
    catch { throw 'Another installer is running or the cache is locked.' }
}

# Read only the current slice of the combined ZIP. When appending, hash the
# exact bytes we write. Memory use is independent of the 15 GB archive size.
function Get-SliceHash([IO.Stream]$stream, [long]$length, [IO.Stream]$copy) {
    $sha = [Security.Cryptography.SHA256]::Create()
    $buffer = New-Object byte[] (4MB)
    try {
        while ($length -gt 0) {
            $read = $stream.Read($buffer, 0, [int][Math]::Min([long]$buffer.Length, $length))
            if (!$read) { throw 'Unexpected end of a ZIP part.' }
            [void]$sha.TransformBlock($buffer, 0, $read, $null, 0)
            if ($copy) { $copy.Write($buffer, 0, $read) }
            $length -= $read
        }
        [void]$sha.TransformFinalBlock($buffer, 0, 0)
        return [BitConverter]::ToString($sha.Hash).Replace('-', '')
    } finally { $sha.Dispose() }
}

function Get-ArchiveHash([string]$path) {
    $reader = [IO.File]::OpenRead($path)
    try { return Get-SliceHash $reader $reader.Length }
    finally { $reader.Dispose() }
}

function Get-RemotePart([string]$name, [string]$path, [string]$wanted) {
    $resume = @()
    if ([IO.File]::Exists($path)) {
        Assert-RegularPath $path
        $length = ([IO.FileInfo]$path).Length
        if ($length -le $partSize -and (Get-ArchiveHash $path) -eq $wanted) {
            return
        }
        if ($length -ge $partSize) {
            [IO.File]::Delete($path)
        } elseif ($length -gt 0) {
            Write-Host ('Resuming at byte ' + $length)
            $resume = @('--continue-at', '-')
        }
    }
    & $curl @network @resume --progress-bar --output $path ($release + $name)
    if ($LASTEXITCODE -ne 0) {
        # If a stale partial cannot be resumed, request a fresh copy next time.
        if ($resume.Count -gt 0 -and $LASTEXITCODE -in 22, 33, 36) {
            [IO.File]::Delete($path)
        }
        throw "Download failed for $name. Run this installer again to resume."
    }
}

function Join-Parts([string]$zip, [hashtable]$sums) {
    if ([IO.File]::Exists($zip)) { Assert-RegularPath $zip }
    $out = [IO.File]::Open($zip, 'OpenOrCreate', 'ReadWrite', 'None')
    try {
        for ($i = 0; $i -lt $parts.Count; $i++) {
            $name = $parts[$i]
            $last = $i -eq ($parts.Count - 1)
            $offset = [long]$i * $partSize
            $local = Join-Path $root $name
            $download = Join-Path $cache ($name + '.download')
            if (Test-Path -LiteralPath $download) { Assert-RegularPath $download }
            Write-Host ('[' + ($i + 1) + '/' + $parts.Count + '] ' + $name)
            if ($out.Length -gt $offset) {
                $out.Position = $offset
                $n = [Math]::Min($partSize, ($out.Length - $offset))
                if (($last -or $n -eq $partSize) -and
                    (Get-SliceHash $out $n) -eq $sums[$name]) {
                    if ($last -and $out.Length -gt $out.Position) { $out.SetLength($out.Position) }
                    Write-Host 'Already verified.'
                    if ([IO.File]::Exists($download)) { [IO.File]::Delete($download) }
                    continue
                }
                # Only this installer's private assembly file can be shortened.
                $out.SetLength($offset)
            }
            $manual = [IO.File]::Exists($local)
            if ($manual) {
                Write-Host 'Using the part beside the installer.'
                $source = $local
            } else {
                $source = $download
                Get-RemotePart $name $source $sums[$name]
            }
            Write-Host 'Checking part against SHA256SUMS.txt...'
            $piece = [IO.File]::OpenRead($source)
            try {
                $n = $piece.Length
                $out.Position = $offset
                $valid = ($n -gt 0 -and $n -le $partSize -and ($last -or $n -eq $partSize) -and
                          (Get-SliceHash $piece $n $out) -eq $sums[$name])
            } finally { $piece.Dispose() }
            if (!$valid) {
                $out.SetLength($offset)
                if ($manual) { throw "Bad local part $name. Move it aside and run the installer again." }
                [IO.File]::Delete($download)
                throw "Downloaded part $name failed verification. Please try again."
            }
            $out.Flush($true)
            if (!$manual) { [IO.File]::Delete($download) }
        }
    } finally { $out.Dispose() }
}

function Confirm-Archive([string]$zip, [string]$wanted) {
    Write-Host 'Checking the combined ZIP. This can take a few minutes...'
    if ((Get-ArchiveHash $zip) -ne $wanted) {
        throw 'Combined ZIP checksum mismatch. Check that all files are from release 2.0.'
    }
    Add-Type -AssemblyName System.IO.Compression.FileSystem
    $package = [IO.Compression.ZipFile]::OpenRead($zip)
    $files = @{}
    try {
        foreach ($entry in $package.Entries) {
            $path = $entry.FullName
            $type = ($entry.ExternalAttributes -shr 16) -band 0xF000
            if (($entry.ExternalAttributes -band 0x400) -or
                !$path.StartsWith($folder + '/', [StringComparison]::Ordinal) -or
                $type -notin 0, 0x8000 -or $files.ContainsKey($path) -or
                $path -match '(^|/)(\.\.?|[. ]+|con|prn|aux|nul|com\d|lpt\d)([./]|$)|[\x00-\x1F\\:*?"<>|]|[ .](/|$)|//|/$') {
                throw "Unexpected entry in the ZIP: $path"
            }
            $files[$path] = $entry.Length
        }
        foreach ($item in $required) {
            if ($files[$folder + '/' + $item] -le 0) { throw "Missing in game archive: $item" }
        }
    } finally { $package.Dispose() }
    return $files
}

function Install-Game {
    Write-Host 'Gloamdelve 2.0 for Windows x64'
    Write-Host "Destination: $target"
    if (Test-Path -LiteralPath $target) {
        Assert-RegularPath $target
        foreach ($item in $required) {
            if (![IO.File]::Exists((Join-Path $target $item))) {
                throw 'The destination already exists. Nothing was changed. Choose a new installation folder.'
            }
        }
        Write-Host 'An installation is already here. No files were changed.'
        return
    }
    if (![Environment]::Is64BitOperatingSystem -or ![IO.File]::Exists($tar)) {
        throw 'This installer needs 64-bit Windows with the built-in tar.exe.'
    }
    $drive = [IO.DriveInfo]::new([IO.Path]::GetPathRoot($root))
    if ($drive.DriveFormat -eq 'FAT32') { throw 'Choose an NTFS or exFAT drive for the large game files.' }
    $manualZip = Join-Path $root $archive
    $usesLocalZip = [IO.File]::Exists($manualZip)
    $sums = Read-Checksums
    $lock = Open-DownloadCache
    try {
        if ($usesLocalZip) {
            Write-Host 'Using the complete ZIP beside the installer.'
            $zip = $manualZip
        } else {
            $zip = Join-Path $cache ($archive + '.partial')
            $left = $partSize * $parts.Count * 2 + 512MB
            if ([IO.File]::Exists($zip)) { $left -= ([IO.FileInfo]$zip).Length }
            if ($drive.AvailableFreeSpace -lt $left) {
                throw ('Allow ' + [Math]::Ceiling($left / 1e9) + ' GB of free space to finish installing.')
            }
            Join-Parts $zip $sums
        }
        $guard = [IO.File]::OpenRead($zip)
        try {
            $files = Confirm-Archive $zip $sums[$archive]
            $expanded = ($files.Values | Measure-Object -Sum).Sum
            if ($drive.AvailableFreeSpace -lt ($expanded + 256MB)) {
                throw 'Not enough free space for the extracted game. Free space and try again.'
            }
            # A unique stage keeps interrupted extraction separate from player data.
            $stage = Join-Path $cache ([IO.Path]::GetRandomFileName())
            if (Test-Path -LiteralPath $stage) { throw 'Temporary folder already exists.' }
            $maxLength = ($files.Keys | ForEach-Object { $_.Length } | Measure-Object -Maximum).Maximum
            if (($stage.Length + 1 + $maxLength) -ge 260) {
                throw 'Move the installer and its cache to a shorter path, then run it again.'
            }
            [void][IO.Directory]::CreateDirectory($stage)
            Write-Host ('Unpacking ' + $files.Count + ' files. Keep this window open...')
            & $tar -xf $zip -C $stage
            if ($LASTEXITCODE -ne 0) { throw "Extraction failed in $stage." }
            foreach ($path in $files.Keys) {
                $file = [IO.FileInfo]::new([IO.Path]::Combine($stage, $path))
                if (!$file.Exists -or $file.Length -ne $files[$path]) {
                    throw "Failed to extract $path."
                }
            }
            # Commit only a complete tree. Directory.Move refuses existing destinations.
            [IO.Directory]::Move((Join-Path $stage $folder), $target)
        } finally { $guard.Dispose() }
        try {
            [IO.Directory]::Delete($stage)
            if (!$usesLocalZip) { [IO.File]::Delete($zip) }
        } catch {
            Write-Warning "Setup succeeded. Some temporary files remain in $cache."
        }
    } finally { $lock.Dispose() }
    # Remove only the marker and an otherwise empty cache. Never delete a tree.
    try {
        if ([IO.Directory]::GetFileSystemEntries($cache).Length -eq 1) {
            [IO.File]::Delete($marker)
            [IO.Directory]::Delete($cache)
        } else { Write-Warning "An interrupted setup may have left files in $cache." }
    } catch { Write-Warning "Temporary files remain in $cache." }
    Write-Host 'Installation complete.'
}

try {
    Install-Game
    Write-Host 'Back up older saves before your first 2.0 launch.'
    Write-Host ('To play, open ' + (Join-Path $target 'Gloamdelve.exe'))
} catch {
    Write-Host ('Installation stopped. ' + $_.Exception.Message) -ForegroundColor Yellow
    exit 1
}
