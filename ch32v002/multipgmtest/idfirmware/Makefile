all : flash

TARGET:=idfirmware

LINKER_SCRIPT:=linkerscript.ld

TARGET_MCU?=CH32V003
include ../../../ch32v003fun/ch32fun/ch32fun.mk

flash : cv_flash
clean : cv_clean

