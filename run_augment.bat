@echo off
set "PATH=C:\Qt\6.12.1\msvc2022_64\bin;%PATH%"
cd /d "D:\project\finale\ImageAnnotation\build\Desktop_Qt_6_12_1_MSVC2022_64bit_Debug"
ImageAnnotation.exe --config "D:\project\finale\ImageAnnotation\augment.cfg"
pause