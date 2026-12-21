@echo off
rem ===========================================================================
rem build_rom_tester.bat (25/11) - ROM PARA TESTERS (con medidor de CPU en los niveles)
rem ===========================================================================
rem Uso:  tools\mapper\build_rom_tester.bat          -> FULL (mapper SSF)  -> out\tmnt_megadrive_port_<ver>_full_tester(_pad5mb).bin
rem       tools\mapper\build_rom_tester.bat lite     -> LITE (sin mapper)  -> out\tmnt_megadrive_port_<ver>_lite_tester.bin
rem Igual que build_rom_ssf.bat / build_rom_plain.bat pero con -DTMNT_TESTER=1 (ver src\build_config.h):
rem arriba a la izquierda de los niveles se ve "C123 P187" (carga de CPU promedio y pico, en %; mas de
rem 100 = camara lenta) y el menu dice "TESTER" junto a la version. NO es la ROM que se publica.
rem Hace "clean" antes; los otros scripts tambien lo hacen, asi que no se mezclan objetos con el flag
rem de testers.
rem ===========================================================================
setlocal
if "%GDK_WIN%"=="" set "GDK_WIN=C:\SGDK"
set "GDK=%GDK_WIN:\=/%"
set "PATH=%GDK_WIN%\bin;%PATH%"

pushd "%~dp0..\.."
if /I "%1"=="lite" goto LITE

if not exist "%GDK_WIN%\lib_ssf\libmd.a" (
    echo Falta %GDK_WIN%\lib_ssf\libmd.a: correr primero tools\mapper\build_sgdk_lib_ssf.bat
    popd
    exit /b 1
)
make -f "%GDK_WIN%\makefile.gen" clean
make -f "%GDK_WIN%\makefile.gen" "EXTRA_FLAGS=-DENABLE_BANK_SWITCH=1 -DTMNT_TESTER=1" "LIBMD=%GDK%/lib_ssf/libmd.a" release
set ERR=%ERRORLEVEL%
if "%ERR%"=="0" python tools\mapper\check_mapper.py
if "%ERR%"=="0" set ERR=%ERRORLEVEL%
if "%ERR%"=="0" python tools\mapper\check_edition.py full tester
if "%ERR%"=="0" set ERR=%ERRORLEVEL%
goto FIN

:LITE
make -f "%GDK_WIN%\makefile.gen" clean
rem (07/12) LITE: ver tools\gen_lite_res.py
python tools\gen_lite_res.py lite
if errorlevel 1 (
    set ERR=1
    goto LITE_FIN
)
make -f "%GDK_WIN%\makefile.gen" "EXTRA_FLAGS=-DTMNT_TESTER=1" release
set ERR=%ERRORLEVEL%
if "%ERR%"=="0" python tools\mapper\check_edition.py lite tester
if "%ERR%"=="0" set ERR=%ERRORLEVEL%
:LITE_FIN
python tools\gen_lite_res.py full

:FIN
popd
exit /b %ERR%
