@echo off
chibicc.exe %1 -o %~n1.exe 2>nul
%~n1.exe
echo Exit code: %ERRORLEVEL%
