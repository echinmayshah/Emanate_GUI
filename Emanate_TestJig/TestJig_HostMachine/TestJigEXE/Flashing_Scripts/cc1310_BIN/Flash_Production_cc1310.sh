#!/bin/bash 
# Absolute path to this script, e.g. /home/user/bin/foo.sh
SCRIPT=$(readlink -f "$0")
# Absolute path this script is in, thus /home/user/bin
SCRIPTPATH=$(dirname "$SCRIPT")
#echo $SCRIPTPATH
cd "$SCRIPTPATH"


Production_CC1310_Binary=$(ls ./rfPacketRx_CC1310_LAUNCHXL_nortos_ccs.hex)
if [ -z "$Production_CC1310_Binary" ]; then
	echo "Flashing Result: FAILURE : Production Binary not found for Sub-1 GHz module!"
else
	Testjig_CC1310_Binary=$(ls ./Testjig_rfPacketRx_CC1310_LAUNCHXL_nortos_ccs.hex)
	md5sum_production_bin=$(md5sum $Production_CC1310_Binary |awk '{print $1}')
	md5sum_testjig_bin=$(md5sum $Testjig_CC1310_Binary |awk '{print $1}')
	if [ "$md5sum_production_bin" = "$md5sum_testjig_bin" ]; then
		echo "Flashing Result: SUCCESS : OK : Production Binary is already installed for Sub-1 GHz module!"
	else
		JLinkExe JLink_Production_cc1310.jlink
	fi
fi



