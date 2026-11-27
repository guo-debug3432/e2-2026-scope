@echo off
set "OPENOCD=C:\ST\STM32CubeIDE_1.19.0\STM32CubeIDE\plugins\com.st.stm32cube.ide.mcu.externaltools.openocd.win32_2.4.200.202505051030\tools\bin\openocd.exe"
set "SCRIPTS=C:\ST\STM32CubeIDE_1.19.0\STM32CubeIDE\plugins\com.st.stm32cube.ide.mcu.debug.openocd_2.3.100.202501240831\resources\openocd\st_scripts"
set "ELF=%~dp0Debug\01_blink.elf"
echo.
echo === Flashing %ELF% ===
"%OPENOCD%" -s "%SCRIPTS%" -f interface/stlink-dap.cfg -f target/stm32f1x.cfg -c "adapter speed 1000" -c "program {%ELF%} verify reset exit"
echo.
echo === Done. Look for "Verified OK" above. ===
pause