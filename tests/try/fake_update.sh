#!/bin/sh
# Prints what recomp-update would, for test_updater.cpp. In --at, "gone" is a program whose update fails.
command=$1
case "$*" in *gone*) fail=1 ;; *) fail= ;; esac
case $command in
clean) echo cleaned ;;
check) echo "update v1.2.0 1000 1" ;;
fetch)
    echo "progress 500 1000"
    [ -z "$fail" ] || { echo "error it came damaged"; exit 1; }
    echo "ready /somewhere new" ;;
install)
    case "$*" in *"--keep 1.0.0"*) echo installed ;; *) echo "error no --keep"; exit 1 ;; esac ;;
esac
