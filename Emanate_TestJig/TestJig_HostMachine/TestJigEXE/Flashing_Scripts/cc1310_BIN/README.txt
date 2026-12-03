
# User has to change path to rfPacketRx_CC1310_LAUNCHXL_nortos_ccs.hex should manually in JLinkCommandFile.jlink

JLinkExe -device CC1310F128 -if cJTAG -jtagconf -1,-1 -speed 4000 -autoconnect 1 -CommanderScript ./JLinkCommandFile.jlink

# Pin Connection: VCC, SWDIO, SWDCLK, RESET, GND



