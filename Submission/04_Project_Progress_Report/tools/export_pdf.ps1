$ErrorActionPreference = 'Stop'
$output = [IO.Path]::GetFullPath((Join-Path $PSScriptRoot '..'))
$inputDoc = Join-Path $output '3팀_Project Progress Report.docx'
$outputPdf = Join-Path $output '3팀_Project Progress Report.pdf'
$word = $null
$document = $null
try {
    $word = New-Object -ComObject Word.Application
    $word.Visible = $false
    $word.DisplayAlerts = 0
    $document = $word.Documents.Open($inputDoc, $false, $true)
    $document.Fields.Update() | Out-Null
    $document.Repaginate()
    $document.ExportAsFixedFormat($outputPdf, 17)
    Write-Output ('Exported pages: ' + $document.ComputeStatistics(2))
}
finally {
    if ($document) { $document.Close(0); [Runtime.InteropServices.Marshal]::FinalReleaseComObject($document) | Out-Null }
    if ($word) { $word.Quit(); [Runtime.InteropServices.Marshal]::FinalReleaseComObject($word) | Out-Null }
}
