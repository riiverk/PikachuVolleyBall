param(
    [string]$BuildRoot = (Join-Path $env:TEMP 'pikachu-submission-verification'),
    [ValidateSet('Release','Debug')][string[]]$Configurations = @('Release','Debug')
)
$ErrorActionPreference = 'Stop'
$repo = [IO.Path]::GetFullPath((Join-Path $PSScriptRoot '../../..'))
$evidence = Join-Path $PSScriptRoot '../evidence'
New-Item -ItemType Directory -Force -Path $evidence | Out-Null
$vswhere = Join-Path ${env:ProgramFiles(x86)} 'Microsoft Visual Studio/Installer/vswhere.exe'
$msbuild = & $vswhere -latest -products '*' -requires Microsoft.Component.MSBuild -find 'MSBuild\**\Bin\MSBuild.exe' | Select-Object -First 1
if (!$msbuild) { throw 'MSBuild with C++ tools is required.' }
$runs = [Collections.Generic.List[object]]::new()
$sourceHash = (Get-FileHash -LiteralPath (Join-Path $repo 'PikachuVolleyBall/Tests/Source/main.cpp') -Algorithm SHA256).Hash.ToLowerInvariant()
$recordPath = Join-Path $evidence 'verification.json'
if (Test-Path -LiteralPath $recordPath) {
    $previous = Get-Content -Raw -LiteralPath $recordPath | ConvertFrom-Json
    if ($previous.test_source_sha256 -eq $sourceHash -and $previous.build_root -eq $BuildRoot) {
        foreach ($run in $previous.runs) {
            if ($run.configuration -notin $Configurations) { $runs.Add($run) }
        }
    }
}
Push-Location $repo
try {
    foreach ($configuration in $Configurations) {
        foreach ($project in @('Client', 'Server', 'Tests')) {
            $log = "build-$configuration-$project.txt"
            & $msbuild "PikachuVolleyBall/$project/$project.vcxproj" /m /nologo /v:minimal "/p:Configuration=$configuration" /p:Platform=x64 /p:TrackFileAccess=false "/p:IntDir=$BuildRoot/obj/$configuration/$project/" "/p:OutDir=$BuildRoot/bin/$configuration/$project/" *> (Join-Path $evidence $log)
            $runs.Add(@{kind='build'; configuration=$configuration; project=$project; exit_code=$LASTEXITCODE; log=$log})
            if ($LASTEXITCODE -ne 0) { throw "Build failed: $configuration $project" }
        }
        foreach ($kind in @('server', 'tests', 'audio')) {
            $log = "$kind-$configuration.txt"
            if ($kind -eq 'server') { & "$BuildRoot/bin/$configuration/Server/Server.exe" --check *> (Join-Path $evidence $log) }
            elseif ($kind -eq 'audio') {
                # Audio uses the same Resources-relative working directory as Client.exe.
                Push-Location "$BuildRoot/bin/$configuration/Client"
                try { & "$BuildRoot/bin/$configuration/Tests/Tests.exe" --audio-check *> (Join-Path $evidence $log) }
                finally { Pop-Location }
            }
            else { & "$BuildRoot/bin/$configuration/Tests/Tests.exe" *> (Join-Path $evidence $log) }
            $runs.Add(@{kind=$kind; configuration=$configuration; exit_code=$LASTEXITCODE; log=$log})
            if ($LASTEXITCODE -ne 0) { throw "Verification failed: $configuration $kind" }
        }
    }
}
finally {
    $metadata = @{base_commit=(git rev-parse HEAD); branch=(git branch --show-current); platform='x64'; build_root=$BuildRoot; test_source_sha256=$sourceHash; completed_at=([DateTimeOffset]::UtcNow.ToOffset([TimeSpan]::FromHours(9)).ToString('o')); runs=$runs}
    $metadata | ConvertTo-Json -Depth 6 | Set-Content -LiteralPath (Join-Path $evidence 'verification.json') -Encoding utf8
    Pop-Location
}
Write-Host 'Build, server initialization, functional tests and audio API checks passed.'
& (Join-Path $PSScriptRoot 'verify_faults.ps1') -BuildRoot $BuildRoot -Configurations $Configurations
