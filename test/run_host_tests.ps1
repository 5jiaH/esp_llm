# 宿主单元测试：用 MinGW-w64 + Ninja + CTest 构建并运行纯逻辑测试。
# 用法： powershell -ExecutionPolicy Bypass -File test\run_host_tests.ps1
$ErrorActionPreference = 'Stop'

$mingw = 'D:\Toolchains\mingw64\bin'
$ninja = 'D:\Espressif\.espressif\tools\ninja\1.12.1'
if (-not (Test-Path (Join-Path $mingw 'gcc.exe'))) {
    throw "未找到 MinGW gcc：$mingw"
}
$env:PATH = "$mingw;$ninja;$env:PATH"

$root = Split-Path -Parent $PSScriptRoot
$testDir = Join-Path $root 'test'
$build = Join-Path $testDir 'build-host'

cmake -S $testDir -B $build -G Ninja -DCMAKE_BUILD_TYPE=Debug -DCMAKE_C_COMPILER=gcc
if ($LASTEXITCODE -ne 0) { throw 'cmake 配置失败' }

cmake --build $build
if ($LASTEXITCODE -ne 0) { throw '编译失败' }

ctest --test-dir $build --output-on-failure
if ($LASTEXITCODE -ne 0) { throw '测试失败' }
