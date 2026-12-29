@echo off
setlocal
call "%ProgramFiles(x86)%\Microsoft Visual Studio\2022\BuildTools\VC\Auxiliary\Build\vcvars64.bat" > nul
if errorlevel 1 exit /b 1
pushd "%~dp0.."
set "EE=%USERPROFILE%\Epic Games\UE_5.9\Engine\Source\ThirdParty\Intel\Embree\Deploy\embree-4.3.3"
cl /nologo /O2 /std:c++20 /EHsc /MD /openmp /W4 /I"%EE%\include" /Fo"Saved\FinishBake.obj" /Fe"Saved\FinishBake.exe" Tools\finish_bake.cpp "%EE%\VS2015\x64\lib\embree4.lib" windowscodecs.lib ole32.lib
set RC=%errorlevel%
popd
exit /b %RC%
