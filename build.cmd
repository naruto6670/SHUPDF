@echo off
setlocal
python "%~dp0prepare.py" || exit /b 1
set "SHUPDF_CN_PACK=%~dp0source\.work\translations-cn.txt"
cd /d "%~dp0source"
set CL=/MP4
MSBuild.exe vs2022\SumatraPDF-static.vcxproj /m:3 /p:Configuration=Release /p:Platform=x64 /p:PlatformToolset=v143 /p:WindowsTargetPlatformVersion=10.0.26100.0 /v:minimal /nologo
if errorlevel 1 exit /b 1
if not exist ..\release105g mkdir ..\release105g
copy /y out\rel64\SumatraPDF-static.exe ..\release105g\ShuPDF.exe

