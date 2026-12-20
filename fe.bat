@echo off
:: fe.bat <arquivo.fe> - compila e executa um arquivo Ferro
:: Uso: fe.bat demo.fe
setlocal
set CHIBICC=C:\codagem\ias\compilador\MinGW\chibicc\chibicc_test.exe
cd C:\codagem\ias\compilador\MinGW\chibicc

if "%~1"=="" (
    echo Uso: fe.bat ^<arquivo.fe^>
    echo.
    echo Arquivos .fe disponiveis:
    dir /b *.fe
    exit /b 1
)

set FILE=%~1
set NAME=%~n1

echo [1/2] Compilando %FILE% ...
%CHIBICC% %FILE% -o %NAME%.exe
if errorlevel 1 (
    echo.
    echo ERRO DE COMPILACAO
    exit /b 1
)

echo [2/2] Executando %NAME%.exe ...
echo ------------------------------------------------------------
%NAME%.exe
echo ------------------------------------------------------------
echo Exit code: %ERRORLEVEL%