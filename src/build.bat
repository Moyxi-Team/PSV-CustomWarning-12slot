@echo off
set PATH=C:\vitasdk\bin;%PATH%
cd /d "%~dp0"
echo === gcc ===
arm-vita-eabi-gcc.exe -std=gnu11 -Wl,-q -Wall -O3 -nostdlib -fshort-wchar -Wno-attribute-alias -o custom_warning_time.elf main_time.c -lSceIofilemgr_stub -lSceLibKernel_stub -lSceSysmem_stub -lScePaf_stub_weak -lSceRtc_stub -ltaihen_stub -lgcc
echo gcc_exit=%errorlevel%
if not exist custom_warning_time.elf goto end
echo === elf-create ===
vita-elf-create.exe custom_warning_time.elf custom_warning_time.velf exports.yml
echo elfcreate_exit=%errorlevel%
if not exist custom_warning_time.velf goto end
echo === fself ===
vita-make-fself.exe -c custom_warning_time.velf custom_warning_time.suprx
echo fself_exit=%errorlevel%
:end
dir /b custom_warning_time.* 2>nul
