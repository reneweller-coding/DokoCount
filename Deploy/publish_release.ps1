<#
.SYNOPSIS
    DokoCount -- publishes a built release on GitHub: the tag v<version>, the assets with their checksums, and the text
    from docs\RELEASE_NOTES.md. After Sunstreak's Deploy\publish_release.ps1.

.DESCRIPTION
    Run after `build.ps1 -Test`, `build.ps1 android`, tools/build_linux.sh (WSL) and `python tools/package.py`, with
    everything committed. Needs the GitHub CLI (gh), logged in.

      1. the version from the project() line of CMakeLists.txt, the one source of truth
      2. the checks: docs\RELEASE_NOTES.md has a section "## <version>", README.md links no other version's downloads,
         every asset is there, the working tree is clean
      3. the assets in work\publish\v<version>, SHA256SUMS.txt of them, and the release text: the notes' section, the
         downloads, the footer
      4. git push, the tag v<version>, gh release create --verify-tag

    -DryRun stops after step 3 (nothing leaves the machine; the text is work\publish\v<version>\release.md). -Draft
    publishes the release as a draft.

.EXAMPLE
    powershell -ExecutionPolicy Bypass -File Deploy\publish_release.ps1 -DryRun
    powershell -ExecutionPolicy Bypass -File Deploy\publish_release.ps1
#>
param([switch]$DryRun, [switch]$Draft)
$ErrorActionPreference = "Stop"
$Name = "DokoCount"
$Repo = "reneweller-coding/DokoCount"
# The assets: where the build leaves each file (relative to the repository; {v} is the version), the name it is
# published under, and what the release text says about it.
$Assets = @(
    @{ From = "dist\DokoCount-{v}-windows.zip"; As = "DokoCount-{v}-windows-x64.zip";
       Says = "Windows 10 und 11 (x64): entpacken und DokoCount.exe starten, nichts zu installieren" },
    @{ From = "dist\DokoCount-{v}-linux.tar.gz"; As = "DokoCount-{v}-linux-x86_64.tar.gz";
       Says = "Linux (x86-64) und Steam Deck: entpacken und in Steam als Nicht-Steam-Spiel hinzufügen" },
    @{ From = "dist\DokoCount-{v}.apk"; As = "DokoCount-{v}-android.apk";
       Says = "Android 7 oder neuer: auf dem Telefon öffnen und die Installation aus dieser Quelle erlauben" },
    @{ From = "docs\manual\DokoCount-Handbuch.pdf"; As = "DokoCount-{v}-Handbuch.pdf";
       Says = "jede Lektion und jeder Bildschirm, mit Bildern aus der App (auch in den Archiven für Windows und Linux)" }
)
# Below the downloads.
$Footer = @'
Voraussetzungen: eine Grafikkarte mit OpenGL 3.3 (Windows, Linux) bzw. OpenGL ES 2 (Android); Maus, Touch oder Gamepad.
Das Programm ist nicht signiert: Windows' SmartScreen warnt beim ersten Start vielleicht („Weitere Informationen“,
„Trotzdem ausführen“). Lizenz: AGPL-3.0; Herkunft aller Bestandteile in CREDITS.txt in den Archiven. Alle Figuren sind
erfunden. Die Regeln folgen den Turnierspielregeln des DDV; DokoCount ist kein Angebot des DDV.
'@

$root = Split-Path -Parent $PSScriptRoot
$project = Get-Content (Join-Path $root "CMakeLists.txt") -Raw
if ($project -notmatch ('project\(\s*' + $Name + '\s+VERSION\s+([0-9.]+)')) { throw "no version in CMakeLists.txt" }
$Version = $Matches[1]
$tag = "v$Version"
Write-Host "$Name $Version"

# 2. The checks.
$notes = @(Get-Content -Encoding UTF8 (Join-Path $root "docs\RELEASE_NOTES.md"))
$start = -1
for ($i = 0; $i -lt $notes.Count; ++$i) {
    if ($notes[$i] -match ('^## ' + [regex]::Escape($Version) + '(\s|:|$)')) { $start = $i; break }
}
if ($start -lt 0) { throw "docs\RELEASE_NOTES.md has no section '## $Version'" }
$end = $notes.Count
for ($i = $start + 1; $i -lt $notes.Count; ++$i) { if ($notes[$i] -match '^## ') { $end = $i; break } }
$section = ""
if ($end -gt $start + 1) { $section = ($notes[($start + 1)..($end - 1)] -join "`n").Trim() }
if ($section -eq "") { throw "the section '## $Version' of docs\RELEASE_NOTES.md is empty" }
$readme = Get-Content -Encoding UTF8 (Join-Path $root "README.md") -Raw
$stale = @([regex]::Matches($readme, 'releases/download/v([0-9.]+)/') | ForEach-Object { $_.Groups[1].Value } |
           Where-Object { $_ -ne $Version } | Select-Object -Unique)
if ($stale.Count -gt 0) { throw "README.md still links the downloads of v$($stale -join ', v')" }
Push-Location $root
try {
    $dirty = @(& git status --porcelain)
    if ($dirty.Count -gt 0) { throw "the working tree is not clean (commit the build's changes first):`n$($dirty -join "`n")" }
} finally { Pop-Location }

# 3. The assets under their names, the checksums, the text.
$pub = Join-Path $root "work\publish\$tag"
if (Test-Path $pub) { Remove-Item $pub -Recurse -Force }
New-Item -ItemType Directory -Force $pub | Out-Null
$files = @()
$lines = @()
foreach ($a in $Assets) {
    $from = Join-Path $root ($a.From -replace '\{v\}', $Version)
    $as = $a.As -replace '\{v\}', $Version
    if (-not (Test-Path $from)) { throw "missing: $from" }
    $dst = Join-Path $pub $as
    Copy-Item $from $dst -Force
    $files += $dst
    $lines += ("- **{0}** -- {1}." -f $as, ($a.Says -replace '\{v\}', $Version))
}
$sums = Join-Path $pub "SHA256SUMS.txt"
$files | ForEach-Object { "{0}  {1}" -f (Get-FileHash -Algorithm SHA256 $_).Hash.ToLower(), (Split-Path -Leaf $_) } |
    Set-Content -Encoding ascii $sums
$files += $sums
$lines += "- **SHA256SUMS.txt** -- the checksums of all of them."
$text = $section + "`n`n## Downloads`n`n" + ($lines -join "`n") + "`n`n" + $Footer.Trim() + "`n"
$textFile = Join-Path $pub "release.md"
[System.IO.File]::WriteAllText($textFile, $text, (New-Object System.Text.UTF8Encoding($false)))
Write-Host "wrote $pub ($($files.Count) files)"
if ($DryRun) { Write-Host "dry run: nothing pushed, nothing published"; return }

# 4. Push, tag, release.
Push-Location $root
try {
    & git push origin master
    if ($LASTEXITCODE -ne 0) { throw "git push failed" }
    & git rev-parse -q --verify "refs/tags/$tag" | Out-Null
    if ($LASTEXITCODE -ne 0) {
        & git tag $tag
        if ($LASTEXITCODE -ne 0) { throw "git tag failed" }
    }
    $ghArgs = @("release", "create", $tag) + $files + @("--repo", $Repo, "--title", "$Name $Version", "--notes-file", $textFile)
    if ($Draft) { $ghArgs += "--draft" }
    # The tag first (--verify-tag wants it on GitHub), then at once the release: the workflow the tag starts builds for
    # some ten minutes, then finds the assets there and keeps them.
    & git push origin $tag
    if ($LASTEXITCODE -ne 0) { throw "pushing the tag failed" }
    & gh @ghArgs --verify-tag
    if ($LASTEXITCODE -ne 0) { throw "gh release create failed" }
} finally { Pop-Location }
Write-Host "published $($Name) $($Version): https://github.com/$Repo/releases/tag/$tag"
