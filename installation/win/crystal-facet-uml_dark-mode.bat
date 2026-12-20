@echo off
rem when calling crystal-facet-uml.bat, use absolute paths in parameters
rem e.g. crystal-facet-uml.bat -u "%%CD%%\crystal-facet-uml_mod5g-example.cfuJ"
rem To not accidentially load a wrong library, reduce the path:
set OLDPATH=%PATH%
set PATH=bin
set GTK_THEME=Adwaita:dark
start /B bin\crystal-facet-uml.exe %1 %2 %3 %4
set PATH=%OLDPATH%
