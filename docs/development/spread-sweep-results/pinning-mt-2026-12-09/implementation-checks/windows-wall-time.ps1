Set-Location C:\Users\klapeto\pinfallback
$a = '--index=5 --config=1024 --config=6 --concurrency-mode=ChunkInput --microtask-duration=3'
foreach ($r in 1..3) {
 foreach ($exe in @('C:\Users\klapeto\elpida-ci\1256\Benchmarks\image-benchmarks.exe', 'C:\Users\klapeto\pinfallback\image-rel.exe')) {
  foreach ($case in @(@('unpinned', ''), @('pinned', '--pin-threads'))) {
   $sw = [Diagnostics.Stopwatch]::StartNew()
   cmd /c "`"$exe`" $a $($case[1]) > out.txt 2> err.txt"
   $l = "$(Get-Date -Format HH:mm:ss) $(Split-Path -Leaf $exe) $($case[0]): $([math]::Round($sw.Elapsed.TotalSeconds, 2)) s  $((Get-Content out.txt, err.txt) -join ' ')"
   $l; Add-Content log.txt $l
  }
 }
}
