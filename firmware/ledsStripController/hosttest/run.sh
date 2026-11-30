#!/bin/zsh
# usage: run.sh <path to Core>. Builds the host tests from the real sources and runs them.
# needs zsh and clang with AddressSanitizer. HOSTFLAGS adds compiler flags, for example HOSTFLAGS=-DGW_CAC_VERIFIED=1
C=$1; D=${0:A:h}
{ awk '/^void floatToStr\(/{f=1} f{print} f&&/^}/{exit}' $C/Src/functions_Common.c
  awk '/^\tvoid buildLineWithFormat\(/{f=1} /^\tuint8_t removePatterns\(/{f=0} f{print}' $C/Src/functions_C1baccable.c
  awk '/^\tvoid compress_to_uint16\(/{f=1} /^\tvoid readShownParamsFromFlash\(/{f=0} f{print}' $C/Src/functions_C1baccable.c; } > $D/extracted.inc
clang ${=HOSTFLAGS} -fsyntax-only -Wno-everything -Werror=initializer-overrides -DRELEASE_FLAVOR=C1_FLAVOR -DC1_FLAVOR=1 -I$D/stub -I$C/Inc $C/Src/uds_parameters.c || exit 1 # fails on two entries with the same [index]
clang ${=HOSTFLAGS} -w -g -fsanitize=address,undefined -DRELEASE_FLAVOR=C1_FLAVOR -DC1_FLAVOR=1 -I$D/stub -I$D -I$C/Inc -o $D/test_screens $D/test_screens.c $C/Src/uds_parameters.c $C/Src/giulia_watch.c $C/Src/page_order.c $C/Src/menu_nav.c -lm && $D/test_screens
clang ${=HOSTFLAGS} -Wall -g -fsanitize=address,undefined -I$D/stub -I$C/Inc -o $D/test_warnings $D/test_warnings.c $C/Src/warnings.c && $D/test_warnings
clang ${=HOSTFLAGS} -Wall -g -fsanitize=address,undefined -I$D/stub -I$C/Inc -o $D/test_sniffer_tx $D/test_sniffer_tx.c $C/Src/sniffer_host_tx.c && $D/test_sniffer_tx
