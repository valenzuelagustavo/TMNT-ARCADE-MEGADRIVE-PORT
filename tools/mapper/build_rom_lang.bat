@echo off
rem ===========================================================================
rem build_rom_lang.bat (29/11) - compila la ROM en ESPANOL o PORTUGUES
rem ===========================================================================
rem Uso:  tools\mapper\build_rom_lang.bat es            -> FULL (mapper SSF) en espanol
rem       tools\mapper\build_rom_lang.bat pt            -> FULL en portugues
rem       tools\mapper\build_rom_lang.bat es lite       -> LITE (sin mapper)
rem       tools\mapper\build_rom_lang.bat pt tester     -> FULL con medidor de CPU (build de testers)
rem       (lite y tester se pueden combinar, en cualquier orden)
rem Deja out\tmnt_megadrive_port_<version>_<edicion>_<es|pt>[_tester].bin
rem
rem Una sola base de codigo: el idioma sale de -DTMNT_LANG (1 = es, 2 = pt; ver src\build_config.h y
rem src\text.h) y de las imagenes que tools\gen_lang_res.py deja puestas en los res\*.res (fuentes con
rem acentos, fondo "TURTLES MD"...). Los .res que se suben al repositorio son los de INGLES: este script
rem los cambia antes de compilar y los vuelve a dejar en ingles al terminar, salga como salga.
rem Igual que los otros scripts hace "clean" antes y despues corre check_mapper (FULL) y check_edition,
rem que ademas comprueba que la ROM traiga los textos del idioma pedido.
rem ===========================================================================
setlocal
rem Doble clic (cmd /c "...bat"): la ventana se cerraba sola al terminar o al faltar el idioma; en ese caso se
rem pregunta el idioma y se hace "pause" al final para poder leer el resultado.
set "DBLCLICK="
echo %cmdcmdline% | find /i "%~nx0" >nul && set "DBLCLICK=1"
set "LANGX=%~1"
if "%LANGX%"=="" set /p "LANGX=Idioma (es / pt): "
set "LANGN="
if /I "%LANGX%"=="es" set "LANGN=1"
if /I "%LANGX%"=="pt" set "LANGN=2"
if "%LANGN%"=="" goto USO
if "%~1"=="" if defined DBLCLICK set /p "OPC=Opciones (lite y/o tester, Enter = ninguna): "
if defined OPC for %%O in (%OPC%) do (
    if /I "%%O"=="lite" set "LITE=1"
    if /I "%%O"=="tester" set "TESTER=1"
)

if not defined LITE set "LITE="
if not defined TESTER set "TESTER="
if /I "%~2"=="lite"   set "LITE=1"
if /I "%~3"=="lite"   set "LITE=1"
if /I "%~2"=="tester" set "TESTER=1"
if /I "%~3"=="tester" set "TESTER=1"

if "%GDK_WIN%"=="" set "GDK_WIN=C:\SGDK"
set "GDK=%GDK_WIN:\=/%"
set "PATH=%GDK_WIN%\bin;%PATH%"

set "ED=full"
if defined LITE set "ED=lite"
set "EDARGS=%ED% %LANGX%"
set "LANGFLAGS=-DTMNT_LANG=%LANGN%"
if defined TESTER set "EDARGS=%EDARGS% tester"
if defined TESTER set "LANGFLAGS=%LANGFLAGS% -DTMNT_TESTER=1"

if defined LITE goto NOCHECKLIB
if not exist "%GDK_WIN%\lib_ssf\libmd.a" (
    echo Falta %GDK_WIN%\lib_ssf\libmd.a: correr primero tools\mapper\build_sgdk_lib_ssf.bat
    exit /b 1
)
:NOCHECKLIB

pushd "%~dp0..\.."
python tools\gen_lang_res.py %LANGX%
if errorlevel 1 goto FIN_ERR

make -f "%GDK_WIN%\makefile.gen" clean
if defined LITE goto BUILD_LITE
make -f "%GDK_WIN%\makefile.gen" "EXTRA_FLAGS=-DENABLE_BANK_SWITCH=1 %LANGFLAGS%" "LIBMD=%GDK%/lib_ssf/libmd.a" release
set ERR=%ERRORLEVEL%
if "%ERR%"=="0" python tools\mapper\check_mapper.py
if "%ERR%"=="0" set ERR=%ERRORLEVEL%
goto CHECK

:BUILD_LITE
rem (07/12) LITE: sin voice over / intro cantada / varias pantallas (ver tools\gen_lite_res.py). Se deshace en :FIN.
python tools\gen_lite_res.py lite
if errorlevel 1 goto FIN_ERR
make -f "%GDK_WIN%\makefile.gen" "EXTRA_FLAGS=%LANGFLAGS%" release
set ERR=%ERRORLEVEL%

:CHECK
if "%ERR%"=="0" python tools\mapper\check_edition.py %EDARGS%
if "%ERR%"=="0" set ERR=%ERRORLEVEL%
goto FIN

:FIN_ERR
set ERR=1

:FIN
rem Siempre: los .res vuelven a ser los de FULL (LITE) y despues a ingles (son los que van al repositorio)
python tools\gen_lite_res.py full
python tools\gen_lang_res.py en
popd
echo.
if "%ERR%"=="0" echo LISTO: la ROM esta en la carpeta out
if not "%ERR%"=="0" echo ERROR %ERR%: fallo la compilacion o los chequeos
if defined DBLCLICK pause
exit /b %ERR%

:USO
echo Uso: build_rom_lang.bat es^|pt [lite] [tester]
if defined DBLCLICK pause
exit /b 1
