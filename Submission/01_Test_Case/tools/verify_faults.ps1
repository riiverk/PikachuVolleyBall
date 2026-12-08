param(
    [string]$BuildRoot = (Join-Path $env:TEMP 'pikachu-submission-verification'),
    [ValidateSet('Release','Debug')][string[]]$Configurations = @('Release','Debug')
)
$ErrorActionPreference = 'Stop'
$repo = [IO.Path]::GetFullPath((Join-Path $PSScriptRoot '../../..'))
$evidence = [IO.Path]::GetFullPath((Join-Path $PSScriptRoot '../evidence'))
$vswhere = Join-Path ${env:ProgramFiles(x86)} 'Microsoft Visual Studio/Installer/vswhere.exe'
$msbuild = & $vswhere -latest -products '*' -requires Microsoft.Component.MSBuild -find 'MSBuild\**\Bin\MSBuild.exe' | Select-Object -First 1
if (!$msbuild) { throw 'MSBuild with C++ tools is required.' }
$runs = [Collections.Generic.List[object]]::new()
$recordPath = Join-Path $evidence 'verification.json'
if (!(Test-Path -LiteralPath $recordPath)) { throw 'Run verify.ps1 before the fault checks.' }
$metadata = Get-Content -Raw -LiteralPath $recordPath | ConvertFrom-Json
foreach ($run in $metadata.runs) {
    if ($run.kind -notin @('faults','faults_build') -or $run.configuration -notin $Configurations) { $runs.Add($run) }
}
Push-Location $repo
try {
    foreach ($configuration in $Configurations) {
        $log = "build-$configuration-Faults.txt"
        & $msbuild ./Submission/01_Test_Case/tools/faults/Faults.vcxproj /m /nologo /v:minimal "/p:Configuration=$configuration" /p:Platform=x64 /p:TrackFileAccess=false "/p:IntDir=$BuildRoot/obj/$configuration/Faults/" "/p:OutDir=$BuildRoot/bin/$configuration/Faults/" *> (Join-Path $evidence $log)
        $runs.Add(@{kind='faults_build'; configuration=$configuration; exit_code=$LASTEXITCODE; log=$log})
        if ($LASTEXITCODE -ne 0) { throw "Fault harness build failed: $configuration" }
        $log = "faults-$configuration.txt"
        & "$BuildRoot/bin/$configuration/Faults/Faults.exe" *> (Join-Path $evidence $log)
        $runs.Add(@{kind='faults'; configuration=$configuration; exit_code=$LASTEXITCODE; log=$log})
        if ($LASTEXITCODE -ne 0) { throw "Fault checks failed: $configuration" }
        Write-Output "$configuration 자동-38 fault checks passed"
    }
}
finally {
    $metadata.runs = $runs
    $metadata | Add-Member -NotePropertyName fault_source_sha256 -NotePropertyValue (Get-FileHash -LiteralPath (Join-Path $PSScriptRoot 'faults/FaultTests.cpp') -Algorithm SHA256).Hash.ToLowerInvariant() -Force
    $metadata | Add-Member -NotePropertyName fault_build_root -NotePropertyValue $BuildRoot -Force
    $metadata.completed_at = [DateTimeOffset]::UtcNow.ToOffset([TimeSpan]::FromHours(9)).ToString('o')
    $metadata | ConvertTo-Json -Depth 6 | Set-Content -LiteralPath $recordPath -Encoding utf8
    Pop-Location
}
