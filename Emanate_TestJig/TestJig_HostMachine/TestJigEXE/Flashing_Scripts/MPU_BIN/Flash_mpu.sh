#!/bin/sh

#response=$(command pgrep -fo $0)
#if [ $response = $$ ]; then
	ABO_DUT_DEV=$1
	UDEVADM=""
	if [ -z "$ABO_DUT_DEV" ]; then
		echo "Flashing Result: FAILURE: No ttyUSB device provided as argument!"
		exit
	else
		UDEVADM=$(udevadm info -a -p $(udevadm info -q path -n $ABO_DUT_DEV))
		if [ -z "$UDEVADM" ]; then
			echo "Flashing Result: FAILURE: USB device $ABO_DUT_DEV not found!"
			exit
		fi
	fi

	PROCESS=$(pidof cat $ABO_DUT_DEV)
	if [ ! -z "$PROCESS" ]; then
		kill -9 $(pidof cat $ABO_DUT_DEV)
	fi

	tmpfile=/tmp/ABO_DUT_Boot
	rm -rf $tmpfile

	stty -F $ABO_DUT_DEV 115200 cs8 -cstopb -parenb -iexten -echo -clocal -cread -ignpar
	sleep 1
	stty -F $ABO_DUT_DEV 115200 cs8 -cstopb -parenb -iexten -echo -clocal -cread -ignpar
	sleep 5

	(cat $ABO_DUT_DEV 2> /dev/null )&
	pidPro=$!
	sleep 2
	kill $pidPro

	sudo touch $tmpfile
	(sudo cat $ABO_DUT_DEV > $tmpfile )&
	pidPro=$!

	echo "Capture process PID : $pidPro"

	sleep 2

	IsDUTsMPUConnected=$(lsusb | grep "Freescale Semiconductor, Inc. i.MX 6Solo/6DualLite SystemOnChip in RecoveryMode")

	if [ -z "$IsDUTsMPUConnected" ]; then
		echo "Flashing Result: FAILURE: Device not in Recovery/Flashing mode"
		kill -9 $pidPro
		exit
	else
		Boot_Output=""
		counter=1500;
		cd ./Flashing_Scripts/MPU_BIN/imx_usb_loader
		(sudo ./imx_usb u-boot-with-sdcard-support.imx > /dev/null)&
		sleep 1
		echo "\r\n" > $ABO_DUT_DEV
	        while [ $counter -gt 0 ]
	        do
	                counter=$(( $counter - 1 ))
			Boot_Output=$(command cat $tmpfile | grep "Hit any key to stop autoboot:")
			if [ "$Boot_Output" = "" ];
		        then
				continue
			else
				echo "\r\n" > $ABO_DUT_DEV
				echo "\nEntered Boot Menu!\n"
		                break
		        fi
		done

		if [ $counter -eq 0 ]; then
			if [ "$Boot_Output" = "" ]; then
				echo "Flashing Result: FAILURE: USB Host/DDR: Cannot load u-boot using imx_usb"
				kill -9 $pidPro
				exit
			fi
		fi
	fi

	sleep 2

	echo "ext4ls mmc 1:1" > $ABO_DUT_DEV

	sleep 3

	ABO_DUT_ROOTFS_FILENAME=$(command cat $tmpfile |grep -aie 'core-image-base' |grep -oP '[^\s]*' |tail -1)
	ABO_DUT_UBOOT_FILENAME=$(command cat $tmpfile |grep -aie 'u-boot.imx' |grep -oP '[^\s]*' |tail -1)
	ROOTFS_SIZE_IN_DEC=$(command cat $tmpfile |grep -aie 'core-image-base' |grep -oP '[^\s]*' |head -1)
	UBOOT_SIZE_IN_DEC=$(command cat $tmpfile |grep -aie 'u-boot.imx' |grep -oP '[^\s]*' |head -1)
	
	ROOTFS_SIZE_IN_HEX="0x"`echo "ibase=10;obase=16;$ROOTFS_SIZE_IN_DEC"|bc`	#(493196472)dec = 0x1D6594B8
	UBOOT_SECTORS_COUNT_IN_DEC=`expr $UBOOT_SIZE_IN_DEC / 512` 					#(429056)dec / 512 = (838)dec = (346)hex
	UBOOT_SECTORS_COUNT_IN_HEX=`echo "ibase=10;obase=16;$UBOOT_SECTORS_COUNT_IN_DEC"|bc`


	Boot_Output=$(command cat $tmpfile | grep -aie "core-image-base")
	if [ -z "$Boot_Output" ]; then
		echo "Flashing Result: FAILURE: SDCard: Cannot find rootfs file"
		kill -9 $pidPro
		exit
	else
		Boot_Output=$(command cat $tmpfile | grep -aie "u-boot")
		if [ -z "$Boot_Output" ]; then
			echo "Flashing Result: FAILURE: SDCard: Cannot find U-Boot file"
			kill -9  $pidPro
			exit
		fi
	fi

	echo "Found [$ABO_DUT_ROOTFS_FILENAME ($ROOTFS_SIZE_IN_HEX) $ABO_DUT_UBOOT_FILENAME ($UBOOT_SECTORS_COUNT_IN_HEX)]"

	echo "\r\n" > $ABO_DUT_DEV

	#echo "Flashing Result: SUCCESS"

	#exit 0

	sleep 1

#	Timeout=250;
#	Boot_Output=""
#	echo "mmc dev 0; mmc erase 0 2000000" > $ABO_DUT_DEV
#        while [ $Timeout -gt 0 ]
#        do
#		#echo "Timeout 1 : $Timeout"
#                Timeout=$(( $Timeout - 1 ))
#		Boot_Output=$(command cat $tmpfile | grep -aie "erased: OK")
#		# "Output trace : $Boot_Output"
#		if [ -z "$Boot_Output" ];
#	        then
#			sleep 1
#			continue
#		else
#			echo "Output : $Boot_Output"
#	                break
#	        fi
#	done
#	if [ $Timeout -eq 0 ]; then
#		if [ "$Boot_Output" = "" ]; then
#			echo "Flashing Result: FAILURE: Cannot erase emmc"
#			kill -9  $pidPro
#			exit
#		fi
#	fi

#	echo "\r\n" > $ABO_DUT_DEV

	sleep 1

	Timeout=50;
	Boot_Output=""
	echo "load mmc 1:1 10008000 $ABO_DUT_ROOTFS_FILENAME" > $ABO_DUT_DEV
	sleep 1
	while [ $Timeout -gt 0 ]
        do
		#echo "Timeout 2 : $Timeout"
                Timeout=$(( $Timeout - 1 ))
		Boot_Output=$(command cat $tmpfile | grep -aie "$ROOTFS_SIZE_IN_DEC bytes read")
		#echo "Output trace : $Boot_Output"
		if [ "$Boot_Output" = "" ];
	        then
			sleep 1
			continue
		else
	                break
	        fi
	done
	if [ $Timeout -eq 0 ]; then
		if [ "$Boot_Output" = "" ]; then
			echo "Flashing Result: FAILURE: DDR: Cannot load core-image-base-mainboard-sbs-*-dual.rootfs.sdcard.gz"
			kill -9  $pidPro
			exit
		fi
	fi
	
	echo "\r\n" > $ABO_DUT_DEV

	sleep 2

	Timeout=545;
	Boot_Output=""
	echo "gzwrite mmc 0 10008000 $ROOTFS_SIZE_IN_HEX 500000 0" > $ABO_DUT_DEV
	sleep 2
        while [ $Timeout -gt 0 ]
        do
		#echo "Timeout 3 : $Timeout"
                Timeout=$(( $Timeout - 1 ))
		Boot_Output=$(command cat $tmpfile | grep -aie "crcs")
		#echo "Output trace : $Boot_Output"
		if [ "$Boot_Output" = "" ];
	        then
			sleep 1
			continue
		else
	                break
	        fi
	done
	if [ $Timeout -eq 0 ]; then
		if [ "$Boot_Output" = "" ]; then
			echo "Flashing Result: FAILURE: eMMC: Cannot write core-image-base-mainboard-sbs-*-dual.rootfs.sdcard.gz"
			kill -9  $pidPro
			exit
		fi
	fi


	Actual=""
	Expected=""
	if [ ! -z "$Boot_Output" ]; then
		Check_Completion=$(command cat $tmpfile | grep -aie "crcs" |grep -oP '[^\s]*' |tail -1)
		Actual=$(echo "$Check_Completion" |sed -E  's/(.*)\/(.*)/\1/')
		Expected=$(echo "$Check_Completion" |sed -E  's/(.*)\/(.*)/\2/')
		echo "Actual : $Actual / Expected : $Expected"
		if [ "$Actual" = "$Expected" ]; then
			echo "CRC matched"
		else
			echo "Flashing Result: FAILURE: eMMC: crc checksum mismatch for core-image-base-*-dual.rootfs.sdcard.gz"
			kill -9  $pidPro
			exit
		fi
	fi

	echo "\r\n" > $ABO_DUT_DEV

	sleep 1

	Timeout=20;
	Boot_Output=""
	UBoot_File_Size=$(cat $tmpfile | grep -aie "$ABO_DUT_UBOOT_FILENAME" | awk '{print $2}')
	echo "mmc dev 1 && load mmc 1:1 30008000 $ABO_DUT_UBOOT_FILENAME" > $ABO_DUT_DEV
        while [ $Timeout -gt 0 ]
        do
		# "Timeout 4 : $Timeout"
                Timeout=$(( $Timeout - 1 ))
		Boot_Output=$(command cat $tmpfile | grep -aie "$UBoot_File_Size bytes read")
		#echo "Output trace : $Boot_Output"
		if [ "$Boot_Output" = "" ];
	        then
			sleep 1
			continue
		else
			echo "Output :\n $Boot_Output"
	                break
	        fi
	done
	if [ $Timeout -eq 0 ]; then
		if [ "$Boot_Output" = "" ]; then
			echo "Flashing Result: FAILURE: DDR: Unable to load Uboot.imx"
			kill -9  $pidPro
			exit
		fi
	fi

	echo "\r\n" > $ABO_DUT_DEV

	sleep 1

	Timeout=20;
	Boot_Output=""
	echo "mmc dev 0 && mmc write 30008000 2 $UBOOT_SECTORS_COUNT_IN_HEX" > $ABO_DUT_DEV
        while [ $Timeout -gt 0 ]
        do
		#echo "Timeout 5 : $Timeout"
                Timeout=$(( $Timeout - 1 ))
		Boot_Output=$(command cat $tmpfile | grep -aie "written: OK")
		#echo "Output trace : $Boot_Output"
		if [ "$Boot_Output" = "" ];
	        then
			sleep 1
			continue
		else
			echo "Output :\n $Boot_Output"
	                break
	        fi
	done
	if [ $Timeout -eq 0 ]; then
		if [ "$Boot_Output" = "" ]; then
			echo "Flashing Result: FAILURE: eMMC: Unable to write Uboot.imx"
			kill -9  $pidPro
			exit
		fi
	fi

	echo "mmc dev 0; saveenv; saveenv" > $ABO_DUT_DEV
	sleep 1
	kill -9 $pidPro
	echo "Flashing Result: SUCCESS"

#else
#	echo "Flashing process already in progress"
#	echo "Flashing Result: FAILURE"
#fi
