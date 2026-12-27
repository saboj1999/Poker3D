# Only the 24 approved, missing v003 high-denomination images. Existing
# six-denomination manifests and the Standard texture assets remain untouched.
function Get-VerifiedHighChipArt([string] $Manifest, [string] $Root) {
    if ((Get-FileHash -LiteralPath $Manifest).Hash.ToLowerInvariant() -cne 'c3332e3d4422907181986d3d510093493cb3068898d1ae6a45ca5c27b8b18a03') {
        throw 'High chip art manifest differs from the verified release.'
    }
    $rows = @(Get-Content -LiteralPath $Manifest -Raw | ConvertFrom-Json)
    if ($rows.Count -ne 24) { throw 'Expected 24 high chip art files.' }
    $seen = [Collections.Generic.HashSet[string]]::new([StringComparer]::OrdinalIgnoreCase)
    foreach ($row in $rows) {
        if ($row.path -cnotmatch '^assets/textures/chip-looks/(A-heritage|B-deco|C-reserve)/poker3d-chip-(plum|amber|rose|porcelain)-(face|side)\.png$' -or
            !$seen.Add($row.path)) { throw 'Unexpected high chip art path.' }
        $file = Get-Item -LiteralPath (Join-Path $Root $row.path)
        if ($file.PSIsContainer -or $file.LinkType -or $file.Length -ne $row.bytes -or
            (Get-FileHash -LiteralPath $file.FullName).Hash.ToLowerInvariant() -cne $row.sha256) {
            throw "Missing or different approved high chip art: $($row.path)"
        }
    }
    return $rows
}
