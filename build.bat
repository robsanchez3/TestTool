@echo off
REM Create build directories
if not exist "build\obj" mkdir "build\obj"
if not exist "build\exe" mkdir "build\exe"

REM Compile project
cl.exe ^
  /Zi ^
  /EHsc ^
  /nologo ^
  /Dstrtok_r=strtok_s ^
  /I "." ^
  /I "fakes" ^
  /I "C:\Roberto\O3\O3dev_edt_00\Drivers\O3\" ^
  /I "C:\Roberto\O3\O3dev_edt_00\Drivers\O3\Fsm_o3\" ^
  /I "C:\Roberto\O3\O3dev_edt_00\Drivers\O3\Timer\" ^
  /I "C:\Roberto\O3\O3dev_edt_00\Drivers\O3\Syringe\" ^
  /I "C:\Roberto\O3\O3dev_edt_00\Drivers\O3\Protocol\" ^
  /I "C:\Roberto\O3\O3dev_edt_00\Drivers\O3\Dependencies\" ^
  /Fo"build\obj\\" ^
  /Fd"build\obj\\" ^
  /Fe"build\exe\main.exe" ^
  main.c ^
  fakes\Delay_o3.c ^
  fakes\Com_o3.c ^
  fakes\Ticks.c ^
  test\sim_com_o3.c ^
  test\log_parser.c ^
  test\cfg_parser.c ^
  test\event_sim.c ^
  test\test.c ^
  test\test_loader.c ^
  test\test_executor.c ^
  test\test_utils.c ^
  test\test_logger.c ^
  test\debug_print.c ^
  C:\Roberto\O3\O3dev_edt_00\Drivers\O3\Fsm_o3\fsm_o3.c ^
  C:\Roberto\O3\O3dev_edt_00\Drivers\O3\Fsm_o3\fsm_o3_operation.c ^
  C:\Roberto\O3\O3dev_edt_00\Drivers\O3\Timer\Timer.c ^
  C:\Roberto\O3\O3dev_edt_00\Drivers\O3\Syringe\Syringe.c ^
  C:\Roberto\O3\O3dev_edt_00\Drivers\O3\Protocol\Protocol.c

if %ERRORLEVEL% EQU 0 (
  echo.
  echo Build successful: build\exe\main.exe
  echo.
) else (
  echo.
  echo Build failed with error code %ERRORLEVEL%
  exit /b %ERRORLEVEL%
)
