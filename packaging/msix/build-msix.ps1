param(
    [switch]$SkipBuild,
    [switch]$Sign,
    [switch]$Install
)

$ErrorActionPreference = "Stop"

$packageName = "RichardWild.Arctracker"
$certificateName = "Arctracker Development Certificate"

$repoRoot = (Resolve-Path "$PSScriptRoot\..\..").Path
$uiDir = Join-Path $repoRoot "arctracker-ui"
$executable = Join-Path $uiDir "src-tauri\target\release\arctracker-ui.exe"

$buildDir = Join-Path $PSScriptRoot "build"
$stagingDir = Join-Path $buildDir "staging"
$unsignedPackage = Join-Path $buildDir "Arctracker.msix"
$signedPackage = Join-Path $buildDir "Arctracker-signed.msix"

# Locate Windows SDK tools.

$sdkBin = "${env:ProgramFiles(x86)}\Windows Kits\10\bin"

$makeAppx = Get-ChildItem $sdkBin -Directory |
    Where-Object {
        Test-Path (Join-Path $_.FullName "x64\MakeAppx.exe")
    } |
    Sort-Object { [version]$_.Name } -Descending |
    Select-Object -First 1 |
    ForEach-Object {
        Join-Path $_.FullName "x64\MakeAppx.exe"
    }

if (-not $makeAppx) {
    throw "MakeAppx.exe not found. Install the Windows SDK."
}

$signTool = Join-Path (Split-Path $makeAppx) "SignTool.exe"

# Build Arctracker.

if (-not $SkipBuild) {
    Write-Host "Building Arctracker..."

    Push-Location $uiDir
    try {
        npm run tauri build -- --no-bundle

        if ($LASTEXITCODE -ne 0) {
            throw "Tauri build failed."
        }
    }
    finally {
        Pop-Location
    }
}

if (-not (Test-Path $executable)) {
    throw "Release executable not found: $executable"
}

# Prepare a clean staging directory.

Write-Host "Preparing staging directory..."

if (Test-Path $buildDir) {
    Remove-Item $buildDir -Recurse -Force
}

New-Item -ItemType Directory -Path $stagingDir | Out-Null

Copy-Item $executable $stagingDir
Copy-Item "$PSScriptRoot\Assets" $stagingDir -Recurse
Copy-Item "$PSScriptRoot\Resources.pri" $stagingDir
Copy-Item "$PSScriptRoot\AppxManifest.xml" $stagingDir

# Generate the MSIX package.

Write-Host "Generating MSIX package..."

& $makeAppx pack /d $stagingDir /p $unsignedPackage

if ($LASTEXITCODE -ne 0) {
    throw "MSIX packaging failed."
}

Write-Host "Unsigned package: $unsignedPackage"

# Sign a copy of the package if requested.

if ($Sign -or $Install) {
    Write-Host "Signing MSIX package..."

    $certificates = @(
        Get-ChildItem Cert:\CurrentUser\My |
            Where-Object {
                $_.FriendlyName -eq $certificateName -and
                $_.HasPrivateKey -and
                $_.NotAfter -gt (Get-Date) -and
                $_.NotBefore -le (Get-Date)
            }
    )

    if ($certificates.Count -ne 1) {
        throw "Expected exactly one valid development certificate."
    }

    $cert = $certificates[0]

    Copy-Item $unsignedPackage $signedPackage

    & $signTool sign /fd SHA256 /sha1 $cert.Thumbprint $signedPackage

    if ($LASTEXITCODE -ne 0) {
        throw "MSIX signing failed."
    }

    Write-Host "Signed package: $signedPackage"
}

# Install the signed package if requested.

if ($Install) {
    Write-Host "Installing Arctracker..."

    Add-AppxPackage -Path $signedPackage -ForceUpdateFromAnyVersion

    Get-AppxPackage -Name $packageName |
        Format-List Name, Version, InstallLocation
}

Write-Host "Done."
