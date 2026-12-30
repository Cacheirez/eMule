@echo off
setlocal
cd /d "%~dp0\..\.."
if not exist evidence mkdir evidence
call "C:\Program Files\Microsoft Visual Studio\2022\Community\VC\Auxiliary\Build\vcvars64.bat" >nul
if errorlevel 1 exit /b 1
cl /nologo /std:c++14 /EHsc /W4 /WX /O2 /Zi tools\diagnostics\recorder_test.cpp tools\diagnostics\recorder_test_peer.cpp /Fo:evidence\ /Fe:evidence\recorder-test.exe /Fd:evidence\recorder-test.pdb /link /DEBUG >evidence\recorder-build.log 2>&1
if errorlevel 1 exit /b 1
evidence\recorder-test.exe 0
if errorlevel 1 exit /b 1
evidence\recorder-test.exe 1
exit /b %errorlevel%
