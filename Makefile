#
# Makefile for libcs4270.a
#
# Build Circle first (configure + makeall), then:
#   make CIRCLEHOME=/path/to/circle
#

CIRCLEHOME ?= ../circle

OBJS	= src/cs4270.o

INCLUDE	+= -I include

EXTRACLEAN = src/*.o src/*.d

libcs4270.a: $(OBJS)
	@echo "  AR    $@"
	@rm -f $@
	@$(AR) cr $@ $(OBJS)

include $(CIRCLEHOME)/Rules.mk

-include $(DEPS)
