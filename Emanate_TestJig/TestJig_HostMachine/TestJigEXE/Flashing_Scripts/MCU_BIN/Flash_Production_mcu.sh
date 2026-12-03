#!/bin/bash 
# Absolute path to this script, e.g. /home/user/bin/foo.sh
SCRIPT=$(readlink -f "$0")
# Absolute path this script is in, thus /home/user/bin
SCRIPTPATH=$(dirname "$SCRIPT")
#echo $SCRIPTPATH
cd "$SCRIPTPATH"

Production_MCU_Binary=$(ls ./sbs-mcu.bin)
if [ -z "$Production_MCU_Binary" ]; then
	echo "Flashing Result: FAILURE : Production Binary not found for MCU module!"
else
	Testjig_MCU_Binary=$(ls ./Testjig-sbs-mcu.bin)
	md5sum_production_bin=$(md5sum $Production_MCU_Binary |awk '{print $1}')
	md5sum_testjig_bin=$(md5sum $Testjig_MCU_Binary |awk '{print $1}')
	if [ "$md5sum_production_bin" = "$md5sum_testjig_bin" ]; then
		echo "Flashing Result: SUCCESS : OK : Production Binary is already installed for MCU module!"
	else
		JLinkExe JLink_Production_mcu.jlink
	fi
fi
