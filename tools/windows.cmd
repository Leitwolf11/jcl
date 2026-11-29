@rem SPDX-FileCopyrightText: 2026 JCL's Contributors
@rem SPDX-License-Identifier: GPL-2.0-only WITH Classpath-exception-2.0
@echo off
setlocal

set "compiler=%~1"
set "target_arch=%~2"
set "target_triple=%~3"
set "build=build-windows"
if not defined compiler exit /b 2
if not defined target_triple exit /b 2

for /f "usebackq delims=" %%I in (`"%ProgramFiles(x86)%\Microsoft Visual Studio\Installer\vswhere.exe" -latest -products * -requires Microsoft.VisualStudio.Component.VC.Llvm.Clang -property installationPath`) do set "vs=%%I"
if not defined vs exit /b 2
call "%vs%\Common7\Tools\VsDevCmd.bat" -arch=%target_arch% -host_arch=%target_arch% || exit /b 1

rem Use the Clang bundled with the selected MSVC STL rather than the runner's LLVM.
set "llvm=%vs%\VC\Tools\Llvm\%target_arch%\bin"
if not exist "%llvm%\%compiler%.exe" set "llvm=%vs%\VC\Tools\Llvm\bin"
if exist "%llvm%\%compiler%.exe" set "compiler=%llvm%\%compiler%.exe"
"%compiler%" --version || exit /b 1

cmake -S . -B "%build%" -G Ninja -DCMAKE_BUILD_TYPE=Release -DCMAKE_CXX_COMPILER="%compiler%" -DCMAKE_CXX_FLAGS="--target=%target_triple%" || exit /b 1
cmake --build "%build%" || exit /b 1
ctest --test-dir "%build%" --output-on-failure || exit /b 1
cmake --install "%build%" --prefix "%CD%\build-stage" || exit /b 1
