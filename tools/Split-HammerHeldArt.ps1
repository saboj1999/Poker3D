param([string]$InputModel='assets/models/prize-prop-pack/squeaky-hammer-centered.glb')
$ErrorActionPreference='Stop'
$source=(Resolve-Path -LiteralPath $InputModel).Path
$b=[IO.File]::ReadAllBytes($source)
if([BitConverter]::ToUInt32($b,0)-ne 0x46546c67){throw 'Expected GLB'}
$len=[BitConverter]::ToInt32($b,12)
$json=[Text.Encoding]::UTF8.GetString($b,20,$len)
$offset=28+$len
foreach($side in 'head','handle') {
    $d=$json|ConvertFrom-Json -AsHashtable
    if($d.meshes.Count-ne 1 -or $d.nodes.Count-ne 1 -or $d.buffers.Count-ne 1){throw 'Expected flattened canonical hammer'}
    $prims=@();$faces=0
    $blob=[Collections.Generic.List[byte]]::new()
    $blob.AddRange([byte[]]$b[$offset..($b.Length-1)])
    foreach($pr in $d.meshes[0].primitives) {
        $mat=$d.materials[$pr.material].name
        if($mat -in @('WH Hammer Molded Graphite Rubber','WH Hammer Oxblood Rubber')) {
            if($side -eq 'head'){$prims+=,$pr;$faces+=$d.accessors[$pr.indices].count/3};continue
        }
        if($mat -in @('WH Hammer Deep Charcoal Grip','WH Hammer Dark Resin')) {
            if($side -eq 'handle'){$prims+=,$pr;$faces+=$d.accessors[$pr.indices].count/3};continue
        }
        if($mat -ne 'WH Prize Aged Brass'){throw "Unexpected material $mat"}
        $a=$d.accessors[$pr.attributes.POSITION];$v=$d.bufferViews[$a.bufferView]
        $vo=$offset+$v.byteOffset+$a.byteOffset;$stride=$v.byteStride;if(!$stride){$stride=12}
        $ix=$d.accessors[$pr.indices];$iv=$d.bufferViews[$ix.bufferView];$io=$offset+$iv.byteOffset+$ix.byteOffset
        if($ix.componentType -ne 5123 -or $ix.count % 3){throw 'Unexpected brass index layout'}
        $subset=[Collections.Generic.List[uint16]]::new()
        for($i=0;$i -lt $ix.count;$i+=3){
            $ids=@();$high=0
            for($k=0;$k -lt 3;$k++){
                $id=[BitConverter]::ToUInt16($b,$io+2*($i+$k));$ids+=,$id
                if([BitConverter]::ToSingle($b,$vo+$id*$stride+4) -ge .05){++$high}
            }
            if($high -ne 0 -and $high -ne 3){throw 'Unexpected crossing triangle in the brass primitive'}
            if(($high -eq 3) -eq ($side -eq 'head')){foreach($id in $ids){$subset.Add($id)}}
        }
        $expected=if($side -eq 'head'){142}else{84}
        if($subset.Count -ne 3*$expected){throw 'Canonical brass split unexpectedly changed'}
        while($blob.Count % 4){$blob.Add(0)}
        $view=@{buffer=0;byteOffset=$blob.Count;byteLength=$subset.Count*2;target=34963}
        foreach($id in $subset){$blob.AddRange([BitConverter]::GetBytes([uint16]$id))}
        $start=$d.bufferViews.Count
        $d.bufferViews=@($d.bufferViews)+@($view)
        $pr.indices=$d.accessors.Count
        $d.accessors=@($d.accessors)+@(@{bufferView=$start;componentType=5123;count=$subset.Count;type='SCALAR'})
        $prims+=,$pr;$faces+=$expected
    }
    $expectedFaces=if($side -eq 'head'){790}else{406}
    if($faces -ne $expectedFaces){throw "Unexpected $side triangle count: $faces"}
    $d.meshes[0].primitives=$prims
    while($blob.Count % 4){$blob.Add(0)}
    $d.buffers[0].byteLength=$blob.Count
    $text=$d|ConvertTo-Json -Depth 90 -Compress -WarningAction Stop
    $jsonBytes=[Text.Encoding]::UTF8.GetBytes($text+(' '*((4-([Text.Encoding]::UTF8.GetByteCount($text)%4))%4)))
    $out=Join-Path (Split-Path $source) "squeaky-hammer-held-$side.glb"
    $f=[IO.BinaryWriter]::new([IO.File]::Open($out,[IO.FileMode]::Create))
    try{
        foreach($u in @(0x46546c67,2,(28+$jsonBytes.Length+$blob.Count),$jsonBytes.Length,0x4e4f534a)){$f.Write([uint32]$u)}
        $f.Write($jsonBytes);$f.Write([uint32]$blob.Count);$f.Write([uint32]0x004e4942);$f.Write($blob.ToArray())
    }finally{$f.Dispose()}
    Write-Output "$side : $faces original triangles"
}
