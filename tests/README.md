# Host tests

These tests validate portable diagnostic logic only. They do **not** validate
PS2 hardware access, libpad behavior, libmc behavior, fileXio behavior, or the
PS2SDK build.

## Windows / MSVC

```bat
call "C:\Program Files\Microsoft Visual Studio\2022\Community\VC\Auxiliary\Build\vcvars64.bat"
cd /d C:\Users\mcmco\Desktop\sla\ps2test
if not exist tests\bin mkdir tests\bin
cl /nologo /W3 /TC /Iinclude /Isrc\common tests\test_analog_math.c src\common\diagnostics.c /link /out:tests\bin\test_analog_math.exe
tests\bin\test_analog_math.exe
cl /nologo /W3 /TC /Iinclude /Isrc\common tests\test_circle_accuracy.c src\common\diagnostics.c /link /out:tests\bin\test_circle_accuracy.exe
tests\bin\test_circle_accuracy.exe
cl /nologo /W3 /TC /I. /Isrc src\localization\localization.c src\localization\en.c src\localization\ru.c src\localization\pt_br.c tests\test_localization.c /link /out:tests\bin\test_localization.exe
tests\bin\test_localization.exe
```

## POSIX / gcc

```sh
mkdir -p tests/bin
gcc -std=c11 -Wall -Wextra -Iinclude -Isrc/common tests/test_analog_math.c src/common/diagnostics.c -lm -o tests/bin/test_analog_math
gcc -std=c11 -Wall -Wextra -Iinclude -Isrc/common tests/test_circle_accuracy.c src/common/diagnostics.c -lm -o tests/bin/test_circle_accuracy
gcc -std=c11 -Wall -Wextra -I. -Isrc tests/test_localization.c src/localization/*.c -o tests/bin/test_localization
tests/bin/test_analog_math
tests/bin/test_circle_accuracy
tests/bin/test_localization
```

Validation tiers remain separate: host tests, PS2SDK compile/link, PCSX2 run,
and real-hardware run are not equivalent.
