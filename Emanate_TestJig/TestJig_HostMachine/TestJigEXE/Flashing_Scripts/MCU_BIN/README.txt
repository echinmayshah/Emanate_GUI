
# User has to change path to sbs-mcu.bin should manually in JLinkCommandFile.jlink

JLinkExe -device STM32L476ZE -if SWD -speed 4000 -autoconnect 1 -CommanderScript ./JLinkCommandFile.jlink


