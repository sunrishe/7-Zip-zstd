param(
  [Parameter(Mandatory = $true)]
  [string] $LangDir
)

$ErrorActionPreference = "Stop"

$fragmentDir = Join-Path $PSScriptRoot "smart-extract-lang"
$utf8 = New-Object System.Text.UTF8Encoding($false)

function Read-LangFragment {
  param([string] $Path)

  $lines = [System.IO.File]::ReadAllLines($Path, $utf8)
  $entries = [System.Collections.Generic.List[object]]::new()
  $seen = @{}
  for ($i = 0; $i -lt $lines.Length; $i++) {
    if ([string]::IsNullOrWhiteSpace($lines[$i])) {
      continue
    }
    if ($lines[$i] -notmatch '^\d+$') {
      throw "Expected a numeric ID in $Path near line $($i + 1)"
    }
    $id = [int]$lines[$i]
    if ($seen.ContainsKey($id)) {
      throw "Duplicate language ID $id in $Path"
    }
    if (++$i -ge $lines.Length -or [string]::IsNullOrWhiteSpace($lines[$i])) {
      throw "Missing translation text for language ID $id in $Path"
    }
    $seen[$id] = $true
    $entries.Add([pscustomobject]@{ Id = $id; Text = $lines[$i] })
  }
  return @($entries | Sort-Object Id)
}

function Get-LangLineInfo {
  param($Lines)

  $info = [System.Collections.Generic.List[object]]::new()
  $id = -1024
  for ($i = 0; $i -lt $Lines.Count; $i++) {
    $line = $Lines[$i]
    if ($line -match '^\d+$') {
      $newId = [int]$line
      if ($newId -lt $id) {
        throw "Language IDs are not ascending near line $($i + 1): $newId < $id"
      }
      $id = $newId
      $info.Add([pscustomobject]@{ Index = $i; IsId = $true; Id = $id })
    } else {
      $info.Add([pscustomobject]@{ Index = $i; IsId = $false; Id = $id })
      $id++
    }
  }
  return $info.ToArray()
}

foreach ($fragmentFile in Get-ChildItem -LiteralPath $fragmentDir -File |
    Where-Object { $_.Extension -in '.txt', '.ttt' }) {
  $targetFile = Join-Path $LangDir $fragmentFile.Name
  if (-not (Test-Path -LiteralPath $targetFile)) {
    throw "Language file not found: $targetFile"
  }

  $entries = @(Read-LangFragment $fragmentFile.FullName)
  $targetText = [System.IO.File]::ReadAllText($targetFile, $utf8)
  $newLine = if ($targetText.Contains("`r`n")) { "`r`n" } else { "`n" }
  $hasFinalNewLine = $targetText.EndsWith("`n") -or $targetText.EndsWith("`r")
  $lines = [System.Collections.Generic.List[string]]::new()
  foreach ($line in [regex]::Split($targetText, "\r\n|\n|\r")) {
    $lines.Add($line)
  }
  if ($hasFinalNewLine -and $lines.Count -gt 0 -and $lines[$lines.Count - 1] -eq "") {
    $lines.RemoveAt($lines.Count - 1)
  }

  # A numeric line starts a block; following text lines consume consecutive IDs.
  $info = @(Get-LangLineInfo $lines)
  foreach ($anchor in @(2400, 2900)) {
    $anchorCount = @($info | Where-Object { $_.IsId -and $_.Id -eq $anchor }).Count
    if ($anchorCount -ne 1) {
      throw "Language anchor $anchor must occur exactly once: $targetFile"
    }
  }

  # Replace existing slots in place. Missing IDs are inserted before the first
  # line whose effective ID is larger, keeping the language file ascending.
  $byId = @{}
  foreach ($entry in $entries) {
    $byId[$entry.Id] = $entry
  }
  $present = @{}
  foreach ($line in $info) {
    if (-not $line.IsId -and $byId.ContainsKey($line.Id)) {
      $lines[$line.Index] = $byId[$line.Id].Text
      $present[$line.Id] = $true
    }
  }

  $insertions = @{}
  foreach ($entry in $entries) {
    if ($present.ContainsKey($entry.Id)) {
      continue
    }
    $insertAt = $lines.Count
    foreach ($line in $info) {
      if ($line.Id -gt $entry.Id) {
        $insertAt = $line.Index
        break
      }
    }
    if (-not $insertions.ContainsKey($insertAt)) {
      $insertions[$insertAt] = [System.Collections.Generic.List[object]]::new()
    }
    $insertions[$insertAt].Add($entry)
  }

  foreach ($insertAt in @($insertions.Keys | Sort-Object -Descending)) {
    $block = [System.Collections.Generic.List[string]]::new()
    foreach ($entry in @($insertions[$insertAt] | Sort-Object Id)) {
      $block.Add([string]$entry.Id)
      $block.Add($entry.Text)
    }
    # An implicit following entry needs an explicit ID to resume its original
    # number after the inserted block.
    if ($insertAt -lt $info.Count -and -not $info[$insertAt].IsId) {
      $block.Add([string]$info[$insertAt].Id)
    }
    $lines.InsertRange($insertAt, $block)
  }

  $null = @(Get-LangLineInfo $lines)
  $updatedText = $lines -join $newLine
  if ($hasFinalNewLine) {
    $updatedText += $newLine
  }
  if ($updatedText -ne $targetText) {
    [System.IO.File]::WriteAllText($targetFile, $updatedText, $utf8)
  }
}
