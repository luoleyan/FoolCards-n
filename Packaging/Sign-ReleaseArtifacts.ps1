<#
.SYNOPSIS
    FoolCards-n Commercial Authenticode Code Signing & Verification Pipeline (Win64).

.DESCRIPTION
    Supports signing FoolCardsN.exe and the Setup installer using a genuine commercial
    EV / OV Authenticode certificate (PFX file via secure environment variable, Windows
    Certificate Store thumbprint, or hardware HSM token) with RFC 3161 timestamping.
    NEVER creates fake self-signed certificates.

.EXAMPLE
    # Audit environment & inspect existing binary signature status (read-only):
    .\Packaging\Sign-ReleaseArtifacts.ps1 -CheckOnly -Targets "Packaged\Windows\FoolCardsN\Binaries\Win64\FoolCardsN.exe"

.EXAMPLE
    # Sign with a commercial certificate installed in Windows Certificate Store / USB EV Token:
    .\Packaging\Sign-ReleaseArtifacts.ps1 -CertThumbprint "<40-HEX-THUMBPRINT>" -Targets "Packaged\Release-v1.4.0-rc1\FoolCards-n-v1.4.0-rc1-Windows-x64-Setup.exe"

.EXAMPLE
    # Sign with a commercial PFX file (supply password via $env:FOOLCARDS_SIGN_PFX_PASSWORD, never CLI args):
    $env:FOOLCARDS_SIGN_PFX_PASSWORD = "..."
    .\Packaging\Sign-ReleaseArtifacts.ps1 -PfxPath "C:\secure\commercial_codesign.pfx" -Targets "Packaged\Release-v1.4.0-rc1\FoolCards-n-v1.4.0-rc1-Windows-x64-Setup.exe"
#>
[CmdletBinding()]
param(
    [string[]]$Targets = @(),
    [string]$CertThumbprint = "",
    [string]$PfxPath = "",
    [string]$TimestampUrl = "http://timestamp.digicert.com",
    [switch]$CheckOnly
)

$ErrorActionPreference = "Stop"

function Find-SignTool {
    $kitPaths = Get-ChildItem "C:\Program Files (x86)\Windows Kits\10\bin\*\x64\signtool.exe" -ErrorAction SilentlyContinue |
        Sort-Object FullName -Descending
    if ($kitPaths -and $kitPaths.Count -gt 0) {
        return $kitPaths[0].FullName
    }
    $cmd = Get-Command signtool.exe -ErrorAction SilentlyContinue
    if ($cmd) { return $cmd.Source }
    return $null
}

$signTool = Find-SignTool
Write-Host "SignToolPath=$(if ($signTool) { $signTool } else { 'NOT_FOUND' })"

$storeCerts = @(Get-ChildItem Cert:\CurrentUser\My, Cert:\LocalMachine\My -CodeSigningCert -ErrorAction SilentlyContinue)
Write-Host "InstalledCodeSigningCertCount=$($storeCerts.Count)"

if ($CheckOnly) {
    foreach ($t in $Targets) {
        if (-not (Test-Path -LiteralPath $t)) {
            Write-Host "TARGET_MISSING=$t"
            continue
        }
        $sig = Get-AuthenticodeSignature -LiteralPath $t
        $subj = if ($sig.SignerCertificate) { $sig.SignerCertificate.Subject } else { "None" }
        $issuer = if ($sig.SignerCertificate) { $sig.SignerCertificate.Issuer } else { "None" }
        Write-Host "AUDIT_TARGET=$t | Status=$($sig.Status) | Signer=$subj | Issuer=$issuer"
    }
    exit 0
}

if (-not $signTool) {
    Write-Error "signtool.exe not found. Install Windows 10/11 SDK Signing Tools."
    exit 2
}

if ($Targets.Count -eq 0) {
    Write-Error "No target PE files specified via -Targets."
    exit 2
}

if ([string]::IsNullOrWhiteSpace($CertThumbprint) -and [string]::IsNullOrWhiteSpace($PfxPath)) {
    Write-Error "Commercial code signing requires either -CertThumbprint (Windows Store / EV HSM Token) or -PfxPath (with FOOLCARDS_SIGN_PFX_PASSWORD env var). Refusing to generate self-signed placeholder."
    exit 3
}

foreach ($t in $Targets) {
    if (-not (Test-Path -LiteralPath $t)) {
        Write-Error "Target file does not exist: $t"
        exit 2
    }

    $argsList = @("sign", "/fd", "SHA256", "/tr", $TimestampUrl, "/td", "SHA256")
    if (-not [string]::IsNullOrWhiteSpace($CertThumbprint)) {
        $argsList += @("/sha1", $CertThumbprint.Trim())
    } else {
        $pfxPwd = $env:FOOLCARDS_SIGN_PFX_PASSWORD
        if ([string]::IsNullOrWhiteSpace($pfxPwd)) {
            Write-Error "Environment variable FOOLCARDS_SIGN_PFX_PASSWORD must be set when using -PfxPath."
            exit 3
        }
        $argsList += @("/f", $PfxPath, "/p", $pfxPwd)
    }
    $argsList += $t

    Write-Host "Signing: $t"
    & $signTool @argsList
    if ($LASTEXITCODE -ne 0) {
        Write-Error "signtool sign failed for $t (ExitCode=$LASTEXITCODE)"
        exit $LASTEXITCODE
    }

    & $signTool verify /pa /v $t
    if ($LASTEXITCODE -ne 0) {
        Write-Error "signtool verify /pa failed for $t (ExitCode=$LASTEXITCODE)"
        exit $LASTEXITCODE
    }

    $verified = Get-AuthenticodeSignature -LiteralPath $t
    Write-Host "SIGNED_VERIFIED=$t | Status=$($verified.Status) | Signer=$($verified.SignerCertificate.Subject)"
}
