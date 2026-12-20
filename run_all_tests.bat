@echo off
setlocal enabledelayedexpansion

set CHIBICC=C:\codagem\ias\compilador\MinGW\chibicc\chibicc_test.exe
cd C:\codagem\ias\compilador\MinGW\chibicc

for %%t in (test_simple test_while test_cport test_print test_nested test_cmp2 test_cmp3 test_cmp4 test_const test_retcmp test_ifconst test_return test_mvp1 test_add) do (
    if exist %%t.fe (
        echo.
        echo === Compiling %%t.fe ===
        %CHIBICC% %%t.fe -o %%t.exe 2>nul
        if exist %%t.exe (
            %%t.exe
            set code=!ERRORLEVEL!
            echo %%t: exit code = !code!
        ) else (
            echo %%t: COMPILE FAILED
        )
    )
)
