@echo off
hello.exe
if %ERRORLEVEL%==42 (
    echo PASS: exit code is 42
) else (
    echo FAIL: exit code is %ERRORLEVEL%
)
