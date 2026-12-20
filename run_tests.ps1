$ErrorActionPreference = "Continue"
Set-Location C:\codagem\ias\compilador\MinGW\chibicc
$chibicc = "C:\codagem\ias\compilador\MinGW\chibicc\chibicc.exe"

$expected = @{
    "test_simple" = 42
    "test_simple_ret" = 30
    "test_add" = 30
    "test_cmp" = 1
    "test_cmp2" = 2
    "test_cmp3" = 1
    "test_cmp4" = 2
    "test_const" = 2
    "test_retcmp" = 0
    "test_ifconst" = 2
    "test_ifconst2" = 1
    "test_return" = 2
    "test_mvp1" = 30
    "test_while" = 45
    "test_cport" = 0
    "test_print" = 0
    "test_nested" = 20
    "test_pass" = 0
    "test_demo" = 0
    "test_arith" = 54
    "test_logic" = 11
    "test_two" = 30
    "test_simple_assign" = 10
    "test_def_two" = 30
    "test_new" = 35
    "test_float" = 0
    "test_str" = 0
    "test_implicit_return" = 0
    "test_script" = 0
    "test_int" = 42
    "test_const_fold" = 21
    "test_dce" = 1
    "test_tco" = 120
    "test_tco2" = 120
    "test_tco_deep" = 100000
    "test_tco_pad" = 50005000
    "test_float_builtin" = 3
    "test_str_builtin" = 0
    "test_bool_builtin" = 0
    "test_len_builtin" = 5
}

# Tests that require stdin input
$stdinTests = @{
    "test_input" = @{
        input = "Teste`n"
        expected = 0
    }
}

$pass = 0
$fail = 0
$compileFail = 0

foreach ($name in $expected.Keys | Sort-Object) {
    $fe = "$name.fe"
    $exe = "$name.exe"
    if (-not (Test-Path $fe)) { continue }
    
    & $chibicc $fe -o $exe 2>$null | Out-Null
    if ($LASTEXITCODE -ne 0) {
        Write-Host "[COMPILE FAIL] $fe"
        $compileFail++
        continue
    }
    
    & .\$exe | Out-Null
    $code = $LASTEXITCODE
    $exp = $expected[$name]
    
    if ($code -eq $exp) {
        Write-Host "[PASS] $fe -> exit=$code"
        $pass++
    } else {
        Write-Host "[FAIL] $fe -> exit=$code (expected $exp)"
        $fail++
    }
}

# Tests that read from stdin
foreach ($name in $stdinTests.Keys | Sort-Object) {
    $fe = "$name.fe"
    $exe = "$name.exe"
    if (-not (Test-Path $fe)) { continue }
    
    & $chibicc $fe -o $exe 2>$null | Out-Null
    if ($LASTEXITCODE -ne 0) {
        Write-Host "[COMPILE FAIL] $fe"
        $compileFail++
        continue
    }
    
    $spec = $stdinTests[$name]
    $spec.input | & .\$exe | Out-Null
    $code = $LASTEXITCODE
    $exp = $spec.expected
    
    if ($code -eq $exp) {
        Write-Host "[PASS] $fe (stdin) -> exit=$code"
        $pass++
    } else {
        Write-Host "[FAIL] $fe (stdin) -> exit=$code (expected $exp)"
        $fail++
    }
}

Write-Host ""
Write-Host "Results: $pass passed, $fail failed, $compileFail compile errors"
if ($fail -eq 0 -and $compileFail -eq 0) {
    Write-Host "ALL TESTS PASSED!"
} else {
    Write-Host "SOME TESTS FAILED!"
}
