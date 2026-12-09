Set-Location C:\Users\klapeto\pinfallback
$a = '--index=5 --config=1024 --config=6 --concurrency-mode=ChunkInput --microtask-duration=1'
Remove-Item -ErrorAction SilentlyContinue stress.txt
foreach ($r in 1..30) {
  $sw = [Diagnostics.Stopwatch]::StartNew()
  cmd /c "image-rel.exe $a --pin-threads > sout.txt 2> serr.txt"
  Add-Content stress.txt "$r $([math]::Round($sw.Elapsed.TotalSeconds, 2)) $LASTEXITCODE $((Get-Content sout.txt, serr.txt) -join ' ')"
}
Add-Content stress.txt done
