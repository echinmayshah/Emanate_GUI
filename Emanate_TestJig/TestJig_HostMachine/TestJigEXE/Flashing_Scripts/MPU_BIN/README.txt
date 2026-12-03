On new release of Production Binary:
	Copy MPU binary sbs_mb_rev_4_0_x.xx.xx.xx.swu to Flashing_Scripts/MPU_BIN/
	Copy MCU binary sbs-mcu.bin to Flashing_Scripts/MCU_BIN/
	Copy BLE binary Test_Common.hex to Flashing_Scripts/BLE_BIN/ if binary is to be updated on module
	Copy Sub-1 GHz binary rfPacketRx_CC1310_LAUNCHXL_nortos_ccs.hex to Flashing_Scripts/cc1310_BIN/ if binary is to be updated on module

AND
	create a MD5sum.txt file for the MPU binary with below commands:

	i.e.: 	cd Flashing_Scripts/MPU_BIN/
		md5sum sbs_mb_rev_4_0_4.34.1.13.swu > MD5Sum.txt



