# Shared profile consistency check; accepts legacy baseline builds without sidecar.
function Test-GuntherV059FullProfile([string] $RuntimeRoot) {
    $exe = Join-Path $RuntimeRoot 'Poker3D.exe'
    if (!(Test-Path -LiteralPath $exe -PathType Leaf)) { throw 'Missing Poker3D executable for profile verification.' }
    $marker = Join-Path $RuntimeRoot 'gunther-profile.txt'
    $markerText = if (Test-Path -LiteralPath $marker -PathType Leaf) { (Get-Content -LiteralPath $marker -Raw).Trim() } else { '' }
    if ($markerText -and $markerText -cne 'baseline' -and $markerText -cne 'v059-full;protocol=0x25') {
        throw 'Unrecognized Gunther build profile marker.'
    }
    # Exact profile string is compiled into and printed by the actual full executable.
    # ASCII string search over local executable bytes; no execution or native engine load.
    $exeText = [Text.Encoding]::ASCII.GetString([IO.File]::ReadAllBytes($exe))
    $embedded = $exeText.Contains('POKER3D_GUNTHER_V059_FULL_PROFILE_0x25_1596')
    $sidecar = $markerText -ceq 'v059-full;protocol=0x25'
    if ($embedded -ne $sidecar) { throw 'Gunther executable/sidecar profile mismatch.' }
    return $embedded
}
