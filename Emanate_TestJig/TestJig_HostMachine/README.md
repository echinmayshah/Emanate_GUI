# Drov ABO SBS Test-Jig Host Machine (x86 Machine) source code

### Pre-requisites:

Install the following software for building a binary for the Host Machine:
sudo apt-get install libsqlite3-dev sqlitebrowsers

Install the following software for GUI app compilation
sudo apt-get install qt5-default

### Directory overview:

The main source file is TJ__Host_App.c present in airboxone/TestJig_HostMachine/src which defines the State Machine functioning for the Test-Jig Host Machine.
Different states uses various APIs defined by other source file mentioned below.

* * *
# CLI #
* * *
All the important source C files are located in airboxone/TestJig_HostMachine/src as:

1. TJ__Host_BarcodeHandler.c : Contains APIs for Boarcode reader Init, Read, Verify code.
2. TJ__Host_CLIHandler.c : Contains API for running system commands and reading their output.
3. TJ__Host_DBHandler.c : Contains helper functions for reading/writing to sqlite database, which stores configuration and test results.
4. TJ__Host_FlashingHandler.c : Contains helper functions for flashing DUT components.
5. TJ__Host_UARTHandler.c : Contains helper functions for UART communication with DUT and Interface Board.

All the header files are located in airboxone/TestJig_HostMachine/includes.

* * *
# GUI #
* * *

All the important source C files are located in airboxone/TestJig_HostMachine/GUI_App as:

1. main.cpp
2. mainwindow.cpp
3. moc_mainwindow.cpp
4. mainwindow.h
5. ui_mainwindow.h
6. build.mk

All the header files are located in airboxone/TestJig_HostMachine/GUI_App/include.

### Source code compilation:

1. Open the airboxone/TestJig_HostMachine directory in a terminal.
2. Run 'make' command for compilation.
3. CLI: Output file will be 'testjig'.
4. GUI: Output file will be 'testjig_gui'.

NOTE: make will compile CLI and GUI both
