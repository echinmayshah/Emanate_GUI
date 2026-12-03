OS := $(shell uname)
ifneq ($(OS), Darwin)
STRIP = -s
endif

TARGET := testjig
TARGET_PATH := TestJigEXE
CC := gcc 
APP_INCLUDE_DIR := ./includes/ -I ./GUI_App/include/
GUI_APP_DIR := ./GUI_App/

TJ_CFLAGS += -g -lpthread -lrt -lsqlite3

all: $(TARGET)

$(TARGET): \
	src/TJ_Host_App.c \
	src/TJ_Host_UARTHandler.c \
	src/TJ_Host_DBHandler.c \
	src/TJ_Host_FlashingHandler.c \
	src/TJ_Host_BarcodeHandler.c \
	src/TJ_Host_CLIHandler.c \
	src/TJ_Host_TimerHandler.c \
	src/TJ_Host_DebugLogHandler.c \
	src/var.c \
	src/TJ_Host_GUIHandler.c

	@echo "[cc] $^"
	mkdir -p $(TARGET_PATH)
	$(AT)$(CC) -isystem $(APP_INCLUDE_DIR) -Wall -Werror -O2 $(STRIP) -o $@ $^ $(TJ_CFLAGS)
	mv $@ $(TARGET_PATH)
	cp -r Flashing_Scripts $(TARGET_PATH)
	cp -r Packages $(TARGET_PATH)
	cp -r Nucleo_InterfaceBoard_Binary $(TARGET_PATH)
	cp -r list_usb_devices.sh $(TARGET_PATH)
	cp -r install.sh $(TARGET_PATH)

	cd $(GUI_APP_DIR) && $(MAKE) && cd -
	cp $(GUI_APP_DIR)testjig_gui $(TARGET_PATH)
	cp $(GUI_APP_DIR)Logo.png $(TARGET_PATH)

clean:
	$(AT)rm -f $(TARGET) *.o
	$(AT)rm -rf $(TARGET_PATH)
	cd $(GUI_APP_DIR) && $(MAKE) clean && cd -
