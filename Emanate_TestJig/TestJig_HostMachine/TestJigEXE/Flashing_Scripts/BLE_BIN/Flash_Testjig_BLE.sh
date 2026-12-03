#!/bin/bash 
# Absolute path to this script, e.g. /home/user/bin/foo.sh
SCRIPT=$(readlink -f "$0")
# Absolute path this script is in, thus /home/user/bin
SCRIPTPATH=$(dirname "$SCRIPT")
#echo $SCRIPTPATH
cd "$SCRIPTPATH"

nrfjprog --eraseall -f nrf52 --log logs_BLE.txt
echo $?
nrfjprog --family NRF52 --program Testjig_Common.hex --reset --verify --chiperase --log logs_BLE.txt
echo $?

