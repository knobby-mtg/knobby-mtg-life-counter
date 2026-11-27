$ErrorActionPreference = "Stop"
$repoRoot = Split-Path -Parent $MyInvocation.MyCommand.Path

function Invoke-Checked {
  param(
    [string]$Command,
    [string[]]$Arguments
  )

  & $Command @Arguments
  if ($LASTEXITCODE -ne 0) {
    throw "$Command failed with exit code $LASTEXITCODE"
  }
}

Push-Location $repoRoot
try {
  Invoke-Checked "git" @("diff", "--check")
  Invoke-Checked "arduino-cli" @(
    "compile",
    "--fqbn",
    "esp32:esp32:esp32s3:FlashSize=16M,PSRAM=opi,USBMode=hwcdc,CDCOnBoot=cdc,FlashMode=qio,PartitionScheme=custom",
    "knobby"
  )

  $lvglPath = $env:LVGL_PATH
  if (-not $lvglPath) {
    $lvglPath = Join-Path $HOME "Documents/Arduino/libraries/lvgl"
  }
  if (-not (Test-Path -LiteralPath $lvglPath)) {
    throw "LVGL not found at '$lvglPath'. Set LVGL_PATH before running."
  }

  $lvglPath = (Resolve-Path -LiteralPath $lvglPath).Path.Replace("\", "/")
  New-Item -ItemType Directory -Force -Path (Join-Path $repoRoot "sim/build") |
    Out-Null
  Invoke-Checked "make" @("-C", "sim", "LVGL_PATH=$lvglPath")

  $simBinary = Join-Path $repoRoot "sim/knobby_sim"
  if ($env:OS -eq "Windows_NT") {
    $simBinary += ".exe"
  }
  if (-not (Test-Path -LiteralPath $simBinary)) {
    throw "Simulator build did not produce '$simBinary'."
  }
  Invoke-Checked $simBinary @("--help")
}
finally {
  Pop-Location
}
