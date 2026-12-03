echo "###Host Machine:Interface Board Reset\r\n" > /dev/ttyACM
 
echo "###Interface Board:Test Start\r\n" > /dev/ttyACM

echo "###Interface Board:I & V Test not to be done\r\n" > /dev/ttyACM
echo "###Interface Board:I & V Test to be done\r\n" > /dev/ttyACM

echo "###Interface Board:Flash MPU\r\n" > /dev/ttyACM
echo "###Interface Board:Flash MCU\r\n" > /dev/ttyACM
echo "###Interface Board:Flash BLE\r\n" > /dev/ttyACM
echo "###Interface Board:Flash Sub-1 GHz\r\n" > /dev/ttyACM

echo "###Interface Board:Flash Complete\r\n" > /dev/ttyACM

echo "###Interface Board:Vehicle Power:Set All High\r\n" > /dev/ttyACM
echo "###Interface Board:Vehicle Power:Set All Low\r\n" > /dev/ttyACM

echo "###Interface Board:Panel Mount USB:Set All High\r\n" > /dev/ttyACM
echo "###Interface Board:Panel Mount USB:Set All Low\r\n" > /dev/ttyACM

echo "###Interface Board:Test Complete\r\n" > /dev/ttyACM


Steps to Discharge Battery:
echo "###Host Machine:Interface Board Reset\r\n" > /dev/ttyACM0 
echo "###Interface Board:Test Start\r\n" > /dev/ttyACM0 
echo "###Interface Board:I & V Test not to be done\r\n" > /dev/ttyACM0 
echo "###Interface Board:Flash Complete\r\n" > /dev/ttyACM0 
while true; do echo test cycle; echo "###Interface Board:Vehicle Power:Set All Low\r\n" > /dev/ttyACM0; sleep 240; echo "###Interface Board:Vehicle Power:Set All High\r\n" > /dev/ttyACM0; sleep 5; done

