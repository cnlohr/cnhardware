all : flash

TARGET:=coloroled
TARGET_MCU:=CH32V208
TARGET_MCU_PACKAGE:=CH32V208GBU6

include ../../../ch32v003fun/ch32fun/ch32fun.mk

gentable : gentable.c
	gcc -o gentable gentable.c -lm

piggy.h : gentable
	./gentable

flash : cv_flash
clean : cv_clean

