# C++ compilation multi-thread on Windows at 1, 10 (one per core) and 20 threads (i9-10900K numbering), 10 s, 3 rounds:
# user and kernel CPU time, wall time, peak working set and page faults of the benchmark process (Win32_Process
# sampled every 0.5 s). Writes OUT as CSV: layout,run,user_s,kernel_s,wall_s,peak_ws_mb,page_faults,result.
# The 2026-12-08 data was written before the InvariantCulture fix (decimal commas, see the README).
# Usage: kernel-time.ps1 OUT
param([string]$Out)
$comp = 'C:\Users\klapeto\elpida-ci\1256\Benchmarks\compilation-benchmarks.exe'
"layout,run,user_s,kernel_s,wall_s,peak_ws_mb,page_faults,result" | Set-Content -Path $Out -Encoding ascii
$layouts = @{ t1 = '--affinity=4'; t10 = '--affinity=0,2,4,6,8,10,12,14,16,18'; t20 = '' }
foreach ($run in 1..3) { foreach ($l in 't1','t10','t20') {
	$args = @('--index=0','--concurrency-mode=CopyInput','--microtask-duration=10','--format=json')
	if ($layouts[$l]) { $args += $layouts[$l] }
	$tmp = [IO.Path]::GetTempFileName()
	$sw = [Diagnostics.Stopwatch]::StartNew()
	$p = Start-Process -FilePath $comp -ArgumentList $args -NoNewWindow -PassThru -RedirectStandardOutput $tmp
	$pf = 0; $ws = 0
	while (-not $p.HasExited) {
		$c = Get-CimInstance Win32_Process -Filter "ProcessId=$($p.Id)" -ErrorAction SilentlyContinue
		if ($c) { $pf = $c.PageFaults; $ws = [math]::Max($ws, $c.PeakWorkingSetSize) }
		Start-Sleep -Milliseconds 500
	}
	$p.WaitForExit(); $sw.Stop()
	$r = [regex]::Match((Get-Content $tmp -Raw), '"result":([0-9.e+]+)').Groups[1].Value; Remove-Item $tmp
	[string]::Format([Globalization.CultureInfo]::InvariantCulture, "{0},{1},{2:F2},{3:F2},{4:F2},{5:F0},{6},{7}", $l,$run,$p.UserProcessorTime.TotalSeconds,$p.PrivilegedProcessorTime.TotalSeconds,$sw.Elapsed.TotalSeconds,($ws/1024),$pf,$r) | Add-Content -Path $Out -Encoding ascii
} }
