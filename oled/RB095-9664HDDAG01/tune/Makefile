all : flash

TARGET:=tuneisler
TARGET_MCU:=CH32V208
TARGET_MCU_PACKAGE:=CH32V208GBU6

include ../../../ch32v003fun/ch32fun/ch32fun.mk

flash_fresh :
	$(MINICHLINK)/minichlink -P
	make all

flash : cv_flash
clean : cv_clean
