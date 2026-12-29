all : flash

TARGET:=ch570funprog
TARGET_MCU:=CH570
ADDITIONAL_C_FILES:=../../../ch32v003fun/extralibs/fsusb.c flash_storage.c uart_cdc.c
EXTRA_CFLAGS:=-I../../../ch32v003fun/minichlink/funprog/
include ../../../ch32v003fun/ch32fun/ch32fun.mk

install_udev_rules : 
	sudo cp ./99-ch570funprog.rules /etc/udev/rules.d/
	sudo udevadm control --reload
	sudo udevadm trigger


flash_fresh :
	$(MINICHLINK)/minichlink -P
	make all

# Below this is largely designed around the CH5xx

go_into_bootloader :
	(cd $(CH32FUN)/../examples_usb/USBFS/usbfs_hid/usbhidtool && make VID=1209 PID=570f go_into_bootloader && cd .. )

flash_self : go_into_bootloader flash

monitor_self :
	(cd $(CH32FUN)/../examples_usb/USBFS/usbfs_hid/usbhidtool && make VID=1209 PID=570f  usermonitor && cd .. )

flash : cv_flash
clean : cv_clean

