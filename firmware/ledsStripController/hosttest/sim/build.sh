#!/bin/zsh
# builds the three board simulators from the real firmware sources: build.sh [extra compiler flags, for example -DLARGE_DISPLAY]
S=${0:A:h}; R=${ROOT:-$S/../..}; O=${OUT:-$S/out}; mkdir -p $O
# the firmware headers are copied so that the one fixed flash address can be moved into the mapped range
rm -rf $O/fwinc; mkdir -p $O/fwinc; cp $R/Core/Inc/*.h $O/fwinc/
sed -i '' 's/#define USB_FLASH_START_ADDRESS 0x8010000/#define USB_FLASH_START_ADDRESS 0x300008010000ULL/' $O/fwinc/compile_time_defines.h
# device header with the flash and peripheral addresses moved to a range a 64 bit macOS process can map
D=$R/Drivers/CMSIS/Device/ST/STM32F0xx/Include; mkdir -p $O/inc; cp $D/stm32f0xx.h $D/system_stm32f0xx.h $O/inc/
sed -e 's/#define FLASH_BASE            0x08000000UL/#define FLASH_BASE            0x300008000000ULL/' -e 's/#define FLASH_BANK1_END       0x0801FFFFUL/#define FLASH_BANK1_END       0x30000801FFFFULL/' -e 's/#define PERIPH_BASE           0x40000000UL/#define PERIPH_BASE           0x300040000000ULL/' -e 's/0x1FFFF7CCUL/0x30001FFFF7CCULL/' -e 's/0x1FFFF7ACUL/0x30001FFFF7ACULL/' $D/stm32f072xb.h > $O/inc/stm32f072xb.h
grep -q 0x300040000000ULL $O/inc/stm32f072xb.h || { echo "device header layout changed"; exit 1; }
INC=(-I$S/inc -I$O/inc -I$O/fwinc -I$R/Drivers/STM32F0xx_HAL_Driver/Inc -I$R/Drivers/CMSIS/Device/ST/STM32F0xx/Include -I$R/Drivers/CMSIS/Include -I$R/USB_DEVICE/App -I$R/USB_DEVICE/Target -I$R/Middlewares/ST/STM32_USB_Device_Library/Core/Inc -I$R/Middlewares/ST/STM32_USB_Device_Library/Class/CDC/Inc -I$R/Middlewares/ST/STM32_USB_Device_Library/Class/MSC/Inc)
SKIP="stm32f0xx_hal_msp.c stm32f0xx_it.c syscalls.c sysmem.c system_stm32f0xx.c main.c diskio.c"
# diskio.c keeps flash addresses in 32 bit integers: widened for the 64 bit host
sed 's/uint32_t/uintptr_t/g' $R/Core/Src/diskio.c > $O/diskio_sim.c; sed -i '' 's/uint32_t/uintptr_t/g' $O/fwinc/diskio.h
sed 's/^\twhile (1){$/\twhile (1){ sim_loop_hook();/' $R/Core/Src/main.c > $O/main_sim.c
grep -q sim_loop_hook $O/main_sim.c || { echo "main loop not found"; exit 1; }
for fl in C1 C2 BH; do
  srcs=($O/main_sim.c $O/diskio_sim.c $S/sim_hal.c $S/sim_usb.c)
  for f in $R/Core/Src/*.c; do [[ " $SKIP " == *" ${f:t} "* ]] || srcs+=($f); done
  clang -g -O1 -w -std=gnu11 -fno-strict-aliasing -Dmain=fw_main -DSIM_BOARD=\"$fl\" -DBUILD_VERSION=\"SIM\" -DRELEASE_FLAVOR=${fl}_FLAVOR -D${fl}_FLAVOR=1 -DUSE_HAL_DRIVER -DSTM32F072xB -DINTERNAL_OSCILLATOR -DGIT_VERSION=\"sim\" -DGIT_REMOTE=\"sim\" "$@" $INC -include $S/inc/sim_pre.h -o $O/$fl $srcs -lm 2>&1 | grep -E "error|Undefined|\"_|ld:" | sort | uniq | head -${ERRS:-40}
done
