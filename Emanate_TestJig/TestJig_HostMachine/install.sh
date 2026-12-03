#!/bin/sh

TestJigBinary=$(ls ./testjig)
WHOAMI=$(whoami)
USERNAME=$(users | awk '{print $1}')

if [ ! -z "$TestJigBinary" ]; then
	chmod 0777 ./testjig
	chmod 0777 ./testjig_gui
	mkdir -p /opt/Volansys/DrovTestJig/
	mkdir -p /home/$USERNAME/Desktop/
	rm -rf /opt/Volansys/DrovTestJig/*
	cp -r ./* /opt/Volansys/DrovTestJig/
	chmod a+x /opt/Volansys/DrovTestJig/Flashing_Scripts/MPU_BIN/imx_usb_loader/imx_usb
	echo "[Desktop Entry]" > /home/$USERNAME/Desktop/drov_testjig.desktop
	echo "Version=1.0" >> /home/$USERNAME/Desktop/drov_testjig.desktop
	echo "Terminal=true" >> /home/$USERNAME/Desktop/drov_testjig.desktop
	echo "Type=Application" >> /home/$USERNAME/Desktop/drov_testjig.desktop
	echo "Exec=sudo -p\"ENTER ROOT PASSWORD:\" /opt/Volansys/DrovTestJig/testjig 1" >> /home/$USERNAME/Desktop/drov_testjig.desktop
	echo "Path=/opt/Volansys/DrovTestJig/" >> /home/$USERNAME/Desktop/drov_testjig.desktop
	echo "Name=Drov Testjig" >> /home/$USERNAME/Desktop/drov_testjig.desktop
	echo "Icon=/opt/Volansys/DrovTestJig/Packages/DrovsIcon.png" >> /home/$USERNAME/Desktop/drov_testjig.desktop
	echo "Comment=Automatic testing utility for Drov ABO DUTs" >> /home/$USERNAME/Desktop/drov_testjig.desktop
	chmod a+x /home/$USERNAME/Desktop/drov_testjig.desktop
	chown $WHOAMI /home/$USERNAME/Desktop/drov_testjig.desktop
	chown $USERNAME /home/$USERNAME/Desktop/drov_testjig.desktop
	sudo apt-get update
	sudo apt-get install sqlite3
	sudo apt-get install sqlitebrowser
	sudo apt-get install curlftpfs
	sudo apt install net-tools
else
	echo "TestJig Binary not found in the TestJigEXE directory for installation"
	echo "Installation failed!!!"
fi
