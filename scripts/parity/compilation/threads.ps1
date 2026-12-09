# C++ compilation multi-thread (CopyInput, as the full run) at several thread counts on Windows; the same runs as
# threads.sh on Linux. Each layout is name=cpulist: the process is limited to those CPUs with --affinity (threads
# not pinned individually; one thread per CPU); name=all runs without affinity, as the full run. Rounds rotate the
# layout order. Run from the package's directory (where elpida-cli.exe is).
# Writes OUT\results.csv: layout,threads,run,result (CPU lists in OUT\layouts.txt) and OUT\done.
# Usage: threads.ps1 OUT RUNS DURATION LAYOUT...
#   i9-10900K on Windows (CPUs 2n and 2n+1 share a core):
#   t1=4 t2=4,6 t5=0,2,4,6,8 t10=0,2,4,6,8,10,12,14,16,18 t20=all
param([string]$Out, [int]$Runs, [double]$Duration, [Parameter(ValueFromRemainingArguments)][string[]]$Layouts)
$ErrorActionPreference = 'Stop'
$comp = Join-Path (Get-Location) 'Benchmarks\compilation-benchmarks.exe'
New-Item -ItemType Directory -Force -Path $Out | Out-Null
Set-Content -Path "$Out\results.csv" -Value 'layout,threads,run,result' -Encoding ascii
Set-Content -Path "$Out\layouts.txt" -Value $Layouts -Encoding ascii
$inv = [Globalization.CultureInfo]::InvariantCulture
function One([string]$layout, [int]$run) {
	$name, $cpus = $layout -split '=', 2
	$arguments = @('--index=0', '--concurrency-mode=CopyInput', "--microtask-duration=$($Duration.ToString($inv))", '--format=json')
	if ($cpus -eq 'all') { $threads = [Environment]::ProcessorCount }
	else { $threads = ($cpus -split ',').Count; $arguments += "--affinity=$cpus" }
	$json = & $comp @arguments | Out-String
	$result = [regex]::Match($json, '"result":([0-9.e+]+)').Groups[1].Value
	Add-Content -Path "$Out\results.csv" -Value "$name,$threads,$run,$result" -Encoding ascii
}
for ($run = 1; $run -le $Runs; $run++) {
	$k = ($run - 1) % $Layouts.Count
	for ($i = 0; $i -lt $Layouts.Count; $i++) { One $Layouts[($i + $k) % $Layouts.Count] $run }
}
Set-Content -Path "$Out\done" -Value '' -Encoding ascii
