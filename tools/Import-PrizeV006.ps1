param([Parameter(Mandatory)][string]$OuterZip,[string]$Destination=(Get-Location).Path)
$ErrorActionPreference='Stop'
Add-Type -AssemblyName System.IO.Compression.FileSystem
$outer=[IO.Compression.ZipFile]::OpenRead((Resolve-Path -LiteralPath $OuterZip).Path)
$mem=[IO.MemoryStream]::new()
try {
    $entry=$outer.GetEntry('White-House-Prize-Items-v006-Clean-Names-REVIEW.zip')
    if(!$entry){throw 'Expected Prize Items v006 nested archive'}
    $stream=$entry.Open();try{$stream.CopyTo($mem)}finally{$stream.Dispose()};$mem.Position=0
    $zip=[IO.Compression.ZipArchive]::new($mem)
    try {
        $read=[IO.StreamReader]::new($zip.GetEntry('legacy-id-alias-map.json').Open())
        try{$aliases=$read.ReadToEnd()|ConvertFrom-Json}finally{$read.Dispose()}
        if(@($aliases).Count -ne 22 -or @($aliases.existingAtlasCellIndex|Sort-Object -Unique).Count -ne 22 -or
           @($aliases.legacyRuntimeId|Sort-Object -Unique).Count -ne 22 -or @($aliases.canonicalId|Sort-Object -Unique).Count -ne 22) {
            throw 'Unexpected v006 alias cardinality'
        }
        $files=[ordered]@{}
        foreach($row in $aliases){
            if($row.canonicalId -notmatch '^[a-z0-9-]+$' -or $row.caldera -cne "caldera/assets/models/prize-items/$($row.canonicalId)-caldera.glb") {
                throw 'Unexpected canonical model path'
            }
            $g=$zip.GetEntry($row.caldera);if(!$g -or $g.Length -gt 20MB){throw 'Missing or oversize approved GLB'}
            $reader=[IO.BinaryReader]::new($g.Open())
            try {
                if($reader.ReadUInt32() -ne 0x46546c67 -or $reader.ReadUInt32() -ne 2){throw 'Invalid GLB'}
                $null=$reader.ReadUInt32();$len=$reader.ReadUInt32();$null=$reader.ReadUInt32()
                if($len -gt $g.Length-20){throw 'GLB JSON beyond archive entry'}
                $doc=[Text.Encoding]::UTF8.GetString($reader.ReadBytes($len))|ConvertFrom-Json
            }finally{$reader.Dispose()}
            $files[$row.caldera.Substring(8)]=$g
            foreach($im in $doc.images){
                if(!$im.uri){continue}
                if($im.uri -notmatch '^\.\./\.\./textures/([a-z0-9_.-]+\.png)$'){throw "Unexpected texture URI: $($im.uri)"}
                $path='assets/textures/'+$Matches[1]
                $image=$zip.GetEntry("caldera/$path");if(!$image -or $image.Length -gt 20MB){throw "Missing or oversize image: $path"}
                $files[$path]=$image
            }
        }
        if($files.Count -ne 95){throw "Expected 22 models plus 73 referenced textures, got $($files.Count)"}
        $root=(Resolve-Path -LiteralPath $Destination).Path
        foreach($pair in $files.GetEnumerator()){
            $path=Join-Path $root $pair.Key
            if(Test-Path -LiteralPath $path){
                $s=$pair.Value.Open();try{$expected=(Get-FileHash -InputStream $s).Hash}finally{$s.Dispose()}
                if((Get-FileHash -LiteralPath $path).Hash -ne $expected){throw "Refusing to overwrite differing asset: $path"}
                continue
            }
            $null=[IO.Directory]::CreateDirectory((Split-Path -Parent $path))
            [IO.Compression.ZipFileExtensions]::ExtractToFile($pair.Value,$path,$false)
        }
        Write-Output 'Prize v006: 22 canonical GLBs and 73 referenced PNGs imported, existing files unchanged.'
    }finally{$zip.Dispose()}
}finally{$outer.Dispose();$mem.Dispose()}
