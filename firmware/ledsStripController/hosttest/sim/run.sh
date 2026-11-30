#!/bin/zsh
# builds the simulators (18 and 24 character line) and runs every check: run.sh
S=${0:A:h}; cd $S
OUT=$S/out18 ./build.sh || exit 1
OUT=$S/out24 ./build.sh -DLARGE_DISPLAY || exit 1
rc=0
for v in 18 24; do
  echo "== $v characters: slow and silent ECUs, ECM watch, zero bytes"; python3 -u stress.py out$v $v 2>/dev/null | grep -E "FAIL|fails" ; [[ ${pipestatus[1]} == 0 ]] || rc=1
  echo "== $v characters: every page"; python3 -u pages.py out$v $v 2>/dev/null | tail -2
  echo "== $v characters: Hold Mode, Auto Scroll, deferred save, Params Setup, jingle row"; python3 -u features.py out$v $v 2>/dev/null | grep -E "FAIL|fails"; [[ ${pipestatus[1]} == 0 ]] || rc=1
  echo "== $v characters: menu order, group jumps, SAVE&EXIT star, second press, 4WD note"; python3 -u nav.py out$v $v 2>/dev/null | grep -E "FAIL|fails"; [[ ${pipestatus[1]} == 0 ]] || rc=1
  echo "== $v characters: slow ECU and the watch, flash writes, warning in setup, idle and 80-120 pages"; python3 -u fixes.py out$v $v 2>/dev/null | grep -E "FAIL|fails"; [[ ${pipestatus[1]} == 0 ]] || rc=1
  echo "== $v characters: menus and Screen Rate"; python3 -u menus.py out$v $v 2>/dev/null | grep -E "reverse|values|flash writes|period|stored"
done
exit $rc
