all: $(testjig_gui.build)

testjig_gui.build:
	@echo "[$(d)]"
	make -C sdk/tools/src/host-tools/testjig_gui_LS

testjig_gui.clean:
	make -C sdk/tools/src/host-tools/testjig_gui_LS clean
