# pinning-bg.sh for Windows: the full run's multi-thread block (C++ Compilation CopyInput DC s, then Tiled 3D Ray
# Tracing ChunkInput 1024 frame 6x6 samples DR s), unpinned against --pin-threads, each block after REST idle seconds,
# while a background load runs, started 1 s before the block and stopped after it. Each MODE is none or
# name=processes,duty,period: that many PowerShell processes, no affinity, each busy-looping for duty of every period
# seconds (as bgload.py). Rounds rotate the mode order and alternate pinned and unpinned. Run from the package
# directory (the one holding Benchmarks\). Over Windows OpenSSH, keep the session open (closing it ends the job).
# Writes OUT\results.csv: background,variant,run,benchmark,start,result and OUT\done.
# Usage (-File passes the modes as plain strings): powershell -File pinning-bg.ps1 OUT RUNS "MODE MODE..."
#   [-DC 60] [-DR 30] [-Rest 120]
param([string]$Out, [int]$Runs, [string]$ModeList, [int]$DC = 60, [int]$DR = 30, [int]$Rest = 120)
$ErrorActionPreference = 'Stop'
$Modes = @($ModeList -split ' ' | Where-Object { $_ })
New-Item -ItemType Directory -Force -Path $Out | Out-Null
Set-Content -Path "$Out\results.csv" -Value 'background,variant,run,benchmark,start,result' -Encoding ascii
$loadScript = {
	param([double]$duty, [double]$period)
	$w = [Diagnostics.Stopwatch]::new()
	while ($true) {
		$w.Restart()
		while ($w.Elapsed.TotalSeconds -lt $duty * $period) { }
		$restMs = [int](($period - $w.Elapsed.TotalSeconds) * 1000)
		if ($restMs -gt 0) { Start-Sleep -Milliseconds $restMs }
	}
}
$encoded = [Convert]::ToBase64String([Text.Encoding]::Unicode.GetBytes($loadScript.ToString()))
function Run-Bench([string]$exe, [string[]]$arguments) {
	$json = & $exe @arguments | Out-String
	[regex]::Match($json, '"result":([0-9.e+]+)').Groups[1].Value
}
function Block([string]$mode, [string]$variant, [int]$run) {
	$name, $spec = $mode -split '=', 2
	$pin = @(); if ($variant -eq 'pinned') { $pin = @('--pin-threads') }
	Start-Sleep -Seconds $Rest
	$load = @()
	if ($name -ne 'none') {
		$n, $duty, $period = $spec -split ','
		for ($i = 0; $i -lt [int]$n; $i++) {
			$load += Start-Process powershell -PassThru -WindowStyle Hidden -ArgumentList @('-NoProfile', '-Command',
				"& ([scriptblock]::Create([Text.Encoding]::Unicode.GetString([Convert]::FromBase64String('$encoded')))) $duty $period")
		}
		Start-Sleep -Seconds 1
	}
	$ts = [DateTimeOffset]::Now.ToUnixTimeSeconds()
	$r = Run-Bench '.\Benchmarks\compilation-benchmarks.exe' (@('--index=0', '--concurrency-mode=CopyInput',
		"--microtask-duration=$DC", '--format=json') + $pin)
	Add-Content -Path "$Out\results.csv" -Value "$name,$variant,$run,compilation,$ts,$r" -Encoding ascii
	$ts = [DateTimeOffset]::Now.ToUnixTimeSeconds()
	$r = Run-Bench '.\Benchmarks\image-benchmarks.exe' (@('--index=5', '--config=1024', '--config=6',
		'--concurrency-mode=ChunkInput', "--microtask-duration=$DR", '--format=json') + $pin)
	Add-Content -Path "$Out\results.csv" -Value "$name,$variant,$run,raytracing,$ts,$r" -Encoding ascii
	foreach ($p in $load) { Stop-Process -Id $p.Id -Force -ErrorAction SilentlyContinue }
}
for ($run = 1; $run -le $Runs; $run++) {
	$k = ($run - 1) % $Modes.Count
	for ($i = 0; $i -lt $Modes.Count; $i++) {
		$m = $Modes[($i + $k) % $Modes.Count]
		if (($run + $i) % 2) { Block $m 'unpinned' $run; Block $m 'pinned' $run }
		else { Block $m 'pinned' $run; Block $m 'unpinned' $run }
	}
}
Set-Content -Path "$Out\done" -Value '' -Encoding ascii
