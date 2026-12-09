# A/B of builds of compilation-benchmarks.exe on Windows: C++ compilation (CopyInput) at one thread (CPU 4 = core 2
# on the i9-10900K) and at 20 threads (no affinity, as the full run), each run recorded with WPR and the hardware
# counters at every context switch (wpr-pmc.wprp) and decoded with tracerpt for wpr-pmc.py. Each variant is
# name=path-to-exe; rounds rotate the variant order. Run as an administrator (WPR's kernel logger).
# Writes OUT\<variant>-<layout>-<run>.xml, OUT\results.csv: variant,layout,run,result and OUT\done.
# Usage: variants.ps1 OUT PROFILE RUNS DURATION VARIANT...
param([string]$Out, [string]$WprProfile, [int]$Runs, [double]$Duration,
	[Parameter(ValueFromRemainingArguments)][string[]]$Variants)
$ErrorActionPreference = 'Stop'
$inv = [Globalization.CultureInfo]::InvariantCulture
$layouts = [ordered]@{ t1 = '--affinity=4'; t20 = '' }
New-Item -ItemType Directory -Force -Path $Out | Out-Null
Set-Content -Path "$Out\results.csv" -Value 'variant,layout,run,result' -Encoding ascii
for ($run = 1; $run -le $Runs; $run++) {
	$k = ($run - 1) % $Variants.Count
	for ($i = 0; $i -lt $Variants.Count; $i++) {
		$name, $exe = $Variants[($i + $k) % $Variants.Count] -split '=', 2
		foreach ($l in $layouts.Keys) {
			$arguments = @('--index=0', '--concurrency-mode=CopyInput', "--microtask-duration=$($Duration.ToString($inv))", '--format=json')
			if ($layouts[$l]) { $arguments += $layouts[$l] }
			$file = "$Out\$name-$l-$run"
			& wpr -start "$WprProfile!Pmc" -filemode | Out-Null
			$json = & $exe @arguments | Out-String
			& wpr -stop "$file.etl" | Out-Null
			& tracerpt "$file.etl" -o "$file.xml" -of XML -y -lr | Out-Null
			Remove-Item "$file.etl"
			$result = [regex]::Match($json, '"result":([0-9.e+]+)').Groups[1].Value
			Add-Content -Path "$Out\results.csv" -Value "$name,$l,$run,$result" -Encoding ascii
		}
	}
}
Set-Content -Path "$Out\done" -Value '' -Encoding ascii
