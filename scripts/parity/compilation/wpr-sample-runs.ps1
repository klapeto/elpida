# Single-thread C++ compilation (CopyInput, one thread on CPU 4 = core 2 on the i9-10900K) on Windows, sampled with
# WPR every 1,000,000 instructions and then every 1,000,000 cycles (wpr-sample.wprp), decoded with tracerpt for
# wpr-profile.py. Run as an administrator from the package's directory (where elpida-cli.exe is).
# Writes OUT\instructions.xml, OUT\cycles.xml, OUT\results.csv: event,result.
# Usage: wpr-sample-runs.ps1 OUT PROFILE DURATION
param([string]$Out, [string]$WprProfile, [double]$Duration)
$ErrorActionPreference = 'Stop'
$comp = Join-Path (Get-Location) 'Benchmarks\compilation-benchmarks.exe'
$inv = [Globalization.CultureInfo]::InvariantCulture
New-Item -ItemType Directory -Force -Path $Out | Out-Null
Set-Content -Path "$Out\results.csv" -Value 'event,result' -Encoding ascii
foreach ($p in @(@('instructions', 'Instr'), @('cycles', 'Cycles'))) {
	& wpr -start "$WprProfile!$($p[1])" -filemode | Out-Null
	$json = & $comp --index=0 --concurrency-mode=CopyInput --affinity=4 "--microtask-duration=$($Duration.ToString($inv))" --format=json | Out-String
	& wpr -stop "$Out\$($p[0]).etl" | Out-Null
	& tracerpt "$Out\$($p[0]).etl" -o "$Out\$($p[0]).xml" -of XML -y -lr | Out-Null
	Remove-Item "$Out\$($p[0]).etl"
	Add-Content -Path "$Out\results.csv" -Value "$($p[0]),$([regex]::Match($json, '"result":([0-9.e+]+)').Groups[1].Value)" -Encoding ascii
}
