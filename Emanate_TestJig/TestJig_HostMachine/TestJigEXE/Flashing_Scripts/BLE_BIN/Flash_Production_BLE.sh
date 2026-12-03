#!/bin/bash
# Absolute path to this script, e.g. /home/user/bin/foo.sh
SCRIPT=$(readlink -f "$0")
# Absolute path this script is in, thus /home/user/bin
SCRIPTPATH=$(dirname "$SCRIPT")
#echo $SCRIPTPATH
cd "$SCRIPTPATH"


Production_BLE_Binary=$(ls ./Test_Common.hex)
if [ -z "$Production_BLE_Binary" ]; then
	echo "Flashing Result: FAILURE : Production Binary not found for BLE module!"
else
	Testjig_BLE_Binary=$(ls ./Testjig_Common.hex)
	md5sum_production_bin=$(md5sum $Production_BLE_Binary |awk '{print $1}')
	md5sum_testjig_bin=$(md5sum $Testjig_BLE_Binary |awk '{print $1}')
	if [ "$md5sum_production_bin" = "$md5sum_testjig_bin" ]; then
		echo "Flashing Result: SUCCESS : OK : Production Binary is already installed for BLE module!"
	else
		nrfjprog --eraseall -f nrf52 --log logs_BLE.txt
		echo $?
		nrfjprog --family NRF52 --program Test_Common.hex --reset --verify --chiperase --log logs_BLE.txt
		echo $?
	fi
fi
