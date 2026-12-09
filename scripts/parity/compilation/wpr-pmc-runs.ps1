# C++ compilation multi-thread (CopyInput) on Windows at 1, 10 (one per core) and 20 threads (i9-10900K numbering:
# CPUs 2n and 2n+1 share core n), each run recorded with WPR and the hardware counters at every context switch
# (wpr-pmc.wprp), then decoded to XML with tracerpt for wpr-pmc.py. Run as an administrator (WPR's kernel logger),
# from the package's directory (where elpida-cli.exe is).
# Writes OUT\<layout>-<run>.xml, OUT\results.csv: layout,run,result and OUT\done.
# Usage: wpr-pmc-runs.ps1 OUT PROFILE RUNS DURATION
param([string]$Out, [string]$WprProfile, [int]$Runs, [double]$Duration)
$ErrorActionPreference = 'Stop'
$comp = Join-Path (Get-Location) 'Benchmarks\compilation-benchmarks.exe'
$inv = [Globalization.CultureInfo]::InvariantCulture
$layouts = [ordered]@{ t1 = '--affinity=4'; t10 = '--affinity=0,2,4,6,8,10,12,14,16,18'; t20 = '' }
New-Item -ItemType Directory -Force -Path $Out | Out-Null
Set-Content -Path "$Out\results.csv" -Value 'layout,run,result' -Encoding ascii
for ($run = 1; $run -le $Runs; $run++) {
	foreach ($l in $layouts.Keys) {
		$arguments = @('--index=0', '--concurrency-mode=CopyInput', "--microtask-duration=$($Duration.ToString($inv))", '--format=json')
		if ($layouts[$l]) { $arguments += $layouts[$l] }
		& wpr -start "$WprProfile!Pmc" -filemode | Out-Null
		$json = & $comp @arguments | Out-String
		& wpr -stop "$Out\$l-$run.etl" | Out-Null
		& tracerpt "$Out\$l-$run.etl" -o "$Out\$l-$run.xml" -of XML -y -lr | Out-Null
		Remove-Item "$Out\$l-$run.etl"
		$result = [regex]::Match($json, '"result":([0-9.e+]+)').Groups[1].Value
		Add-Content -Path "$Out\results.csv" -Value "$l,$run,$result" -Encoding ascii
	}
}
Set-Content -Path "$Out\done" -Value '' -Encoding ascii
