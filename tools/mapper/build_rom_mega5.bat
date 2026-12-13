@echo off
rem ===========================================================================
rem build_rom_mega5.bat (12/12) - compila la edicion MEGA5: ROM CON mapper SSF y tope de 5 MB
rem ===========================================================================
rem MEGA5 = FULL sin el modo ARCADE (ni selector de modo, ni COLOR MODE), sin las paletas COMICS y MIRAGE, sin la intro cantada, sin
rem la cutscene de la ciudad, sin los perfiles y con los SFX parecidos unificados (ver src\build_config.h y tools\gen_lite_res.py mega5).
rem Uso:  tools\mapper\build_rom_mega5.bat              -> ingles
rem       tools\mapper\build_rom_mega5.bat es           -> espanol  (pt = portugues)
rem       tools\mapper\build_rom_mega5.bat pt tester    -> con medidor de CPU (build de testers)
rem Deja out\tmnt_megadrive_port_<version>_mega5[_es^|_pt][_tester].bin y _pad5mb.bin (relleno a 5 MB). Falla si la ROM pasa de 5 MB.
rem Los res\*.res (y el idioma) vuelven a ser los del repositorio al terminar, salga como salga.
rem Hace "clean" antes: los objetos de out\ de otra edicion no se pueden mezclar con estos.
rem ===========================================================================
setlocal
set "LANGX="
set "TESTER="
for %%A in (%*) do (
    if /I "%%A"=="es" set "LANGX=es"
    if /I "%%A"=="pt" set "LANGX=pt"
    if /I "%%A"=="tester" set "TESTER=1"
)
set "LANGFLAGS="
set "EDARGS=mega5"
if /I "%LANGX%"=="es" set "LANGFLAGS=-DTMNT_LANG=1"
if /I "%LANGX%"=="pt" set "LANGFLAGS=-DTMNT_LANG=2"
if defined LANGX set "EDARGS=%EDARGS% %LANGX%"
if defined TESTER set "EDARGS=%EDARGS% tester"
if defined TESTER set "LANGFLAGS=%LANGFLAGS% -DTMNT_TESTER=1"

if "%GDK_WIN%"=="" set "GDK_WIN=C:\SGDK"
set "GDK=%GDK_WIN:\=/%"
set "PATH=%GDK_WIN%\bin;%PATH%"

if not exist "%GDK_WIN%\lib_ssf\libmd.a" (
    echo Falta %GDK_WIN%\lib_ssf\libmd.a: correr primero tools\mapper\build_sgdk_lib_ssf.bat
    exit /b 1
)

pushd "%~dp0..\.."
if defined LANGX python tools\gen_lang_res.py %LANGX%
if errorlevel 1 goto FIN_ERR

make -f "%GDK_WIN%\makefile.gen" clean
python tools\gen_lite_res.py mega5
if errorlevel 1 goto FIN_ERR
make -f "%GDK_WIN%\makefile.gen" "EXTRA_FLAGS=-DENABLE_BANK_SWITCH=1 -DTMNT_MEGA5=1 %LANGFLAGS%" "LIBMD=%GDK%/lib_ssf/libmd.a" release
set ERR=%ERRORLEVEL%
if "%ERR%"=="0" python tools\mapper\check_mapper.py
if "%ERR%"=="0" set ERR=%ERRORLEVEL%
if "%ERR%"=="0" python tools\mapper\check_edition.py %EDARGS%
if "%ERR%"=="0" set ERR=%ERRORLEVEL%
goto FIN

:FIN_ERR
set ERR=1

:FIN
rem Siempre: los .res vuelven a ser los de FULL (y despues a ingles: son los que van al repositorio)
python tools\gen_lite_res.py full
if defined LANGX python tools\gen_lang_res.py en
popd
echo.
if "%ERR%"=="0" echo LISTO: la ROM esta en la carpeta out
if not "%ERR%"=="0" echo ERROR %ERR%: fallo la compilacion o los chequeos
exit /b %ERR%
