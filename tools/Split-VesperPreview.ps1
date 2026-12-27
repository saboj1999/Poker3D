param([string]$Model = "assets/models/prize-vesper/vesper-caldera.glb")
$ErrorActionPreference='Stop'
$source=(Resolve-Path -LiteralPath $Model).Path
$bytes=[IO.File]::ReadAllBytes($source)
if([BitConverter]::ToUInt32($bytes,0) -ne 0x46546c67 -or [BitConverter]::ToUInt32($bytes,4) -ne 2){throw 'Expected GLB 2'}
$jsonLength=[BitConverter]::ToUInt32($bytes,12)
$json=[Text.Encoding]::UTF8.GetString($bytes,20,$jsonLength)
$binary=28+$jsonLength
foreach($part in ([ordered]@{'vesper-shell'=@(0,1);'vesper-reel'=@(2)}).GetEnumerator()) {
    $d=$json|ConvertFrom-Json -AsHashtable
    if($d.meshes.Count -ne 1 -or $d.meshes[0].primitives.Count -ne 3 -or $d.buffers.Count -ne 1){throw 'Unexpected Vesper GLB layout'}
    $accessors=[Collections.Generic.List[object]]::new()
    $views=[Collections.Generic.List[object]]::new()
    $packed=[IO.MemoryStream]::new()
    $prim=@($d.meshes[0].primitives[$part.Value])
    foreach($p in $prim) {
        $keys=@($p.attributes.Keys)
        foreach($entry in @($keys)+@('indices')) {
            $i=if($entry -eq 'indices'){$p.indices}else{$p.attributes[$entry]}
            $a=$d.accessors[$i]
            $v=$d.bufferViews[$a.bufferView]
            if($v.buffer -ne 0 -or $a.sparse){throw 'Unsupported buffer layout'}
            while($packed.Length%4){$packed.WriteByte(0)}
            $from=$binary+$v.byteOffset
            $v.byteOffset=$packed.Length
            $packed.Write($bytes,$from,$v.byteLength)
            $a.bufferView=$views.Count
            $views.Add($v)
            if($entry -eq 'indices'){$p.indices=$accessors.Count}else{$p.attributes[$entry]=$accessors.Count}
            $accessors.Add($a)
        }
    }
    $d.meshes[0].primitives=$prim
    $d.accessors=$accessors.ToArray()
    $d.bufferViews=$views.ToArray()
    $d.buffers[0].byteLength=$packed.Length
    while($packed.Length%4){$packed.WriteByte(0)}
    $new=$d|ConvertTo-Json -Depth 90 -Compress -WarningAction Stop
    $j=[Text.Encoding]::UTF8.GetBytes($new+(' '*((4-([Text.Encoding]::UTF8.GetByteCount($new)%4))%4)))
    $dest=Join-Path (Split-Path -Parent $source) ($part.Key+'.glb')
    $f=[IO.BinaryWriter]::new([IO.File]::Open($dest,[IO.FileMode]::Create))
    try {
        foreach($u in @(0x46546c67,2,(28+$j.Length+$packed.Length),$j.Length,0x4e4f534a)){$f.Write([uint32]$u)}
        $f.Write($j);$f.Write([uint32]$packed.Length);$f.Write([uint32]0x004e4942);$f.Write($packed.ToArray())
    } finally {$f.Dispose();$packed.Dispose()}
}