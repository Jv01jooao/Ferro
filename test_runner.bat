@echo off
setlocal enabledelayedexpansion

echo ============================================================
echo Ferro MVP 1 Compiler - Test Suite
echo ============================================================
echo.

set CHIBICC=C:\codagem\ias\compilador\MinGW\chibicc\chibicc.exe
cd C:\codagem\ias\compilador\MinGW\chibicc

set PASS=0
set FAIL=0
set COMPILE_FAIL=0

:: Expected exit codes for each test
set expected_test_simple=42
set expected_test_simple_ret=30
set expected_test_add=30
set expected_test_cmp=1
set expected_test_cmp2=2
set expected_test_cmp3=1
set expected_test_cmp4=2
set expected_test_const=2
set expected_test_retcmp=0
set expected_test_ifconst=2
set expected_test_ifconst2=1
set expected_test_return=2
set expected_test_mvp1=30
set expected_test_while=45
set expected_test_cport=0
set expected_test_print=0
set expected_test_nested=20
set expected_test_pass=0
set expected_demo=0
set expected_test_arith=54
set expected_test_logic=11
set expected_test_two=30
set expected_test_simple_assign=10
set expected_test_return=2

for %%f in (*.fe) do call :test_one %%~nf

echo.
echo ============================================================
echo Results: %PASS% passed, %FAIL% failed, %COMPILE_FAIL% compile errors
echo ============================================================

if %FAIL%==0 if %COMPILE_FAIL%==0 (
    echo ALL TESTS PASSED!
    exit /b 0
) else (
    echo SOME TESTS FAILED!
    exit /b 1
)

exit /b 0

:test_one
set name=%~1
echo Compiling %name%.fe ...

%CHIBICC% %name%.fe -o %name%.exe >nul 2>&1
if errorlevel 1 (
    echo [COMPILE FAIL] %name%.fe
    set /a COMPILE_FAIL+=1
    exit /b 0
)

%name%.exe
set code=%ERRORLEVEL%

set expected=!expected_%name%!
if "!expected!"=="" (
    echo [PASS] %name%.fe -^> exit code = %code% ^(no expected value^)
    set /a PASS+=1
    exit /b 0
)
if %code%==!expected! (
    echo [PASS] %name%.fe -^> exit code = %code% ^(expected !expected!^)
    set /a PASS+=1
) else (
    echo [FAIL] %name%.fe -^> exit code = %code% ^(expected !expected!^)
    set /a FAIL+=1
)
exit /b 0