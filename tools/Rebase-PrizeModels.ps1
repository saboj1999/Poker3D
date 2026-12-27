param([Parameter(Mandatory)][string]$InputAssets,[string]$OutputAssets='assets',[ValidateSet('Duck','Balls','Novelty','PrizeV006')][string]$Batch='Duck')
$ErrorActionPreference='Stop'
# Values are paired with the collision center/grip notes in PrizeModelRegistry.
$jobs=switch($Batch) {
 'Duck' { [ordered]@{'models/prize-base/rubber-duck'=@(0.0,.055,-.014)} }
 'Balls' { [ordered]@{'models/prize-prop-pack/bouncy-ball-small'=@(0.0,.0225,0.0);'models/prize-prop-pack/bouncy-ball-medium'=@(0.0,.036,0.0);'models/prize-prop-pack/bouncy-ball-large'=@(0.0,.050,0.0)} }
 'PrizeV006' { [ordered]@{'models/prize-items/bouncy-ball-small'=@(0.0,.0225,0.0);'models/prize-items/bouncy-ball-medium'=@(0.0,.036,0.0);'models/prize-items/bouncy-ball-large'=@(0.0,.050,0.0);'models/prize-items/squeaky-hammer'=@(0.0,.1395,0.0);'models/prize-items/rubber-chicken'=@(0.0,.178,0.0);'models/prize-items/paper-airplane'=@(0.0,.0131,0.0)} }
 'Novelty' { [ordered]@{'models/prize-prop-pack/squeaky-hammer'=@(0.0,.1395,0.0);'models/prize-novelty-pack/novelty-rubber-chicken'=@(0.0,.178,0.0);'models/prize-novelty-pack/novelty-paper-airplane'=@(0.0,.0131,0.0)} }
}
foreach($job in $jobs.GetEnumerator()) {
    $in=(Resolve-Path -LiteralPath (Join-Path $InputAssets ($job.Key+'-caldera.glb'))).Path
    $out=Join-Path (Get-Location).Path (Join-Path $OutputAssets ($job.Key+'-centered.glb'))
    $original=[IO.File]::ReadAllBytes($in)
    if([BitConverter]::ToUInt32($original,0) -ne 0x46546c67 -or [BitConverter]::ToUInt32($original,4) -ne 2){throw "Bad GLB: $in"}
    $length=[BitConverter]::ToUInt32($original,12)
    $d=[Text.Encoding]::UTF8.GetString($original,20,$length)|ConvertFrom-Json -AsHashtable
    if($d.meshes.Count -ne 1 -or $d.buffers.Count -ne 1 -or $d.nodes.Count -ne 1 -or
       $d.nodes[0].matrix -or $d.nodes[0].translation -or $d.nodes[0].rotation -or $d.nodes[0].scale) {throw "Expected one flattened GLB: $in"}
    $binStart=28+$length
    $part=[byte[]]$original[$binStart..($original.Length-1)]
    $seen=[Collections.Generic.HashSet[int]]::new()
    foreach($p in $d.meshes[0].primitives) {
        $index=[int]$p.attributes.POSITION
        if(!$seen.Add($index)){continue}
        $a=$d.accessors[$index]
        $v=$d.bufferViews[$a.bufferView]
        if($a.componentType -ne 5126 -or $a.type -ne 'VEC3' -or $a.sparse -or $v.buffer -ne 0){throw "Unsupported POSITION layout: $in"}
        $stride=if($v.byteStride){$v.byteStride}else{12}
        $from=$v.byteOffset+$a.byteOffset
        for($axis=0;$axis -lt 3;++$axis) {
            $lo=[single]::PositiveInfinity;$hi=[single]::NegativeInfinity
            for($i=0;$i -lt $a.count;++$i) {
                $offset=$from+$i*$stride+$axis*4
                $value=[single]([BitConverter]::ToSingle($part,$offset)-$job.Value[$axis])
                [Array]::Copy([BitConverter]::GetBytes($value),0,$part,$offset,4)
                $lo=[Math]::Min($lo,$value);$hi=[Math]::Max($hi,$value)
            }
            $a.min[$axis]=$lo;$a.max[$axis]=$hi
        }
    }
    if(!$seen.Count){throw "Missing POSITION arrays: $in"}
    $text=$d|ConvertTo-Json -Depth 90 -Compress -WarningAction Stop
    $json=[Text.Encoding]::UTF8.GetBytes($text+(' '*((4-([Text.Encoding]::UTF8.GetByteCount($text)%4))%4)))
    [void][IO.Directory]::CreateDirectory((Split-Path -Parent $out))
    $f=[IO.BinaryWriter]::new([IO.File]::Open($out,[IO.FileMode]::Create))
    try {
        foreach($u in @(0x46546c67,2,(28+$json.Length+$part.Length),$json.Length,0x4e4f534a)){$f.Write([uint32]$u)}
        $f.Write($json);$f.Write([uint32]$part.Length);$f.Write([uint32]0x004e4942);$f.Write($part)
    } finally {$f.Dispose()}
    Get-FileHash -LiteralPath $out -Algorithm SHA256
}