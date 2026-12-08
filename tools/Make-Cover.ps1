param(
 [Parameter(Mandatory=$true,Position=0)][string]$Video,
 [Parameter(Position=1)][string]$Song,
 [ValidateRange(1,60)][int]$Seconds=8,
 [ValidateRange(0,86400)][int]$Start=0
)
$ErrorActionPreference='Stop'
$src=Get-Item -LiteralPath $Video
if($src.PSIsContainer){throw 'Select a video file.'}
if($Song){
 $track=Get-Item -LiteralPath $Song
 if($track.PSIsContainer -or $track.Extension -notin '.mp3','.wav'){throw 'Select an MP3 or WAV file.'}
 $dest=[IO.Path]::ChangeExtension($track.FullName,'.mjpg')
}else{$dest=[IO.Path]::ChangeExtension($src.FullName,'.mjpg')}
if(Test-Path -LiteralPath $dest){throw "Already exists. Move the existing cover first. $dest"}
$tool=(Get-Command ffmpeg -CommandType Application -ErrorAction Stop | Select-Object -First 1).Source
$temp=Join-Path ([IO.Path]::GetDirectoryName($dest)) ([IO.Path]::GetRandomFileName()+'.mjpg')
try{
 & $tool -hide_banner -loglevel error -nostdin -n -ss $Start -i $src.FullName -t $Seconds -map '0:v:0' -an -vf 'fps=10,scale=84:84:force_original_aspect_ratio=increase:flags=lanczos,crop=84:84,setsar=1,format=yuvj420p' -c:v mjpeg -huffman default -q:v 4 -f mjpeg $temp
 if($LASTEXITCODE -ne 0 -or !(Test-Path -LiteralPath $temp) -or (Get-Item -LiteralPath $temp).Length -lt 4){throw 'No frames were converted. Check your clip and start time.'}
 [IO.File]::Move($temp,$dest)
 Write-Host "Cover saved to $dest"
}finally{
 if(Test-Path -LiteralPath $temp){Remove-Item -LiteralPath $temp}
}
