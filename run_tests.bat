@echo off
setlocal enabledelayedexpansion

for %%t in (test_cmp2 test_cmp3 test_cmp4 test_const test_retcmp test_ifconst test_return) do (
    if exist %%t.exe (
        %%t.exe
        set code=!ERRORLEVEL!
        echo %%t: exit code = !code!
    ) else (
        echo %%t: exe not found
    )
)