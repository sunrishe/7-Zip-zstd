$ErrorActionPreference = "Stop"

$repoRoot = Split-Path -Parent $PSScriptRoot
$patchScript = Join-Path $repoRoot ".github\workflows\patch-smart-extract-lang.ps1"
$fragmentDir = Join-Path $repoRoot ".github\workflows\smart-extract-lang"
$tempName = "7z-smart-lang-" + [guid]::NewGuid().ToString("N")
$tempRoot = Join-Path ([System.IO.Path]::GetTempPath()) $tempName
$utf8 = New-Object System.Text.UTF8Encoding($false)

function Write-LangFixture {
  param(
    [string] $Dir,
    [string[]] $OmitAnchors = @()
  )

  New-Item -ItemType Directory -Force -Path $Dir | Out-Null
  $text = "100`nExisting item`n"
  if ($OmitAnchors -notcontains "2400") {
    $text += "2400`n2400 item`n"
  }
  if ($OmitAnchors -notcontains "2900") {
    $text += "2900`n2900 item`n"
  }

  foreach ($name in @("en.ttt", "zh-cn.txt", "zh-tw.txt")) {
    [System.IO.File]::WriteAllText(
        (Join-Path $Dir $name), $text, $utf8)
  }
}

function Assert-LangPatch {
  param([string] $Dir)

  foreach ($name in @("en.ttt", "zh-cn.txt", "zh-tw.txt")) {
    $path = Join-Path $Dir $name
    $text = [System.IO.File]::ReadAllText($path, $utf8)
    $expectedIds = @(104, 1019, 1067, 1068, 1084, 1085, 1086, 1092, 1094,
        1096, 1097) + @(1099..1104) + @(4047..4049) +
        @(4058, 4059, 7504, 7715) +
        @(2331..2336) + @(2338..2341) + @(2509..2518) + @(3104) +
        @(50000..50036)
    foreach ($id in $expectedIds) {
      $count = [regex]::Matches($text, "(?m)^$id\s*$").Count
      if ($count -ne 1) {
        throw "$name must contain id $id exactly once, got $count"
      }
    }
    foreach ($anchor in @("2400", "2900")) {
      if ([regex]::Matches($text, "(?m)^$anchor\s*$").Count -ne 1) {
        throw "$name must preserve insertion point $anchor exactly once"
      }
    }

    $map = @{}
    $id = -1024
    foreach ($line in ($text -split "\r?\n")) {
      if ($line -match '^\d+$') {
        $nextId = [int]$line
        if ($nextId -lt $id) {
          throw "$name language IDs are not ascending: $nextId after $id"
        }
        $id = $nextId
        continue
      }
      $map[$id] = $line
      $id++
    }
    foreach ($id in $expectedIds) {
      if ([string]::IsNullOrWhiteSpace($map[$id])) {
        throw "$name must map id $id to a non-empty translation"
      }
    }
    foreach ($id in @(50000, 50006, 50010, 50023)) {
      $formatCount = [regex]::Matches($map[$id], [regex]::Escape("%s")).Count
      if ($formatCount -ne 1) {
        throw "$name must keep exactly one %s placeholder in installer id $id"
      }
    }
  }
}

try {
  $fragmentNames = @(Get-ChildItem -LiteralPath $fragmentDir -File |
      Sort-Object Name | ForEach-Object { $_.Name })
  if (($fragmentNames -join ",") -ne "en.ttt,zh-cn.txt,zh-tw.txt") {
    throw "Expected one language fragment per language file, got: $($fragmentNames -join ', ')"
  }

  $langDir = Join-Path $tempRoot "lang"
  Write-LangFixture -Dir $langDir

  & $patchScript -LangDir $langDir
  Assert-LangPatch -Dir $langDir

  $first = foreach ($name in @("en.ttt", "zh-cn.txt", "zh-tw.txt")) {
    [System.IO.File]::ReadAllText(
        (Join-Path $langDir $name), $utf8)
  }
  & $patchScript -LangDir $langDir
  $second = foreach ($name in @("en.ttt", "zh-cn.txt", "zh-tw.txt")) {
    [System.IO.File]::ReadAllText(
        (Join-Path $langDir $name), $utf8)
  }
  if (($first -join "`0") -ne ($second -join "`0")) {
    throw "Language patch is not idempotent."
  }
  Assert-LangPatch -Dir $langDir

  foreach ($anchor in @("2400", "2900")) {
    $invalidDir = Join-Path $tempRoot "invalid-$anchor"
    Write-LangFixture -Dir $invalidDir -OmitAnchors @($anchor)
    $failed = $false
    try {
      & $patchScript -LangDir $invalidDir
    } catch {
      $failed = $true
    }
    if (-not $failed) {
      throw "Language patch must fail when insertion point $anchor is missing."
    }
  }

  Write-Output "Language patch tests passed."
}
finally {
  if (Test-Path -LiteralPath $tempRoot) {
    $resolvedTempRoot = (Resolve-Path -LiteralPath $tempRoot).Path
    $systemTemp = [System.IO.Path]::GetTempPath().TrimEnd("\") + "\"
    $isUnderTemp = $resolvedTempRoot.StartsWith(
        $systemTemp, [System.StringComparison]::OrdinalIgnoreCase)
    $hasExpectedName = (Split-Path -Leaf $resolvedTempRoot) -like "7z-smart-lang-*"
    if (-not $isUnderTemp -or -not $hasExpectedName) {
      throw "Refusing to remove unexpected test directory: $resolvedTempRoot"
    }
    Remove-Item -LiteralPath $resolvedTempRoot -Recurse -Force
  }
}
