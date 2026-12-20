$ErrorActionPreference = 'Stop'
$vcvars = 'C:\Program Files\Microsoft Visual Studio\2022\Community\VC\Auxiliary\Build\vcvars64.bat'
$root = Split-Path -Parent $PSScriptRoot
New-Item -ItemType Directory -Force -Path (Join-Path $root 'tests\bin') | Out-Null
$cmd = "`"$vcvars`" >nul 2>&1 && cd /d `"$root`" && " +
  "cl /nologo /W3 /TC /Iinclude /Isrc\common tests\test_analog_math.c src\common\diagnostics.c /link /out:tests\bin\test_analog_math.exe >nul && " +
  "tests\bin\test_analog_math.exe && " +
  "cl /nologo /W3 /TC /Iinclude /Isrc\common tests\test_circle_accuracy.c src\common\diagnostics.c /link /out:tests\bin\test_circle_accuracy.exe >nul && " +
  "tests\bin\test_circle_accuracy.exe && " +
  "cl /nologo /W3 /TC /I. /Isrc src\localization\localization.c src\localization\en.c src\localization\ru.c src\localization\pt_br.c tests\test_localization.c /link /out:tests\bin\test_localization.exe >nul && " +
  "tests\bin\test_localization.exe"
cmd /c $cmd
if ($LASTEXITCODE -ne 0) { throw "host tests failed ($LASTEXITCODE)" }
