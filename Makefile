CC = gcc
CXX = g++
CFLAGS = -Wall -Wextra -O2
CXXFLAGS = $(CFLAGS)

VMTOOLS_BASE = open-vm-tools/open-vm-tools
VMTOOLS_INCLUDE = $(VMTOOLS_BASE)/lib/include
VMTOOLS_DNDCP = $(VMTOOLS_BASE)/services/plugins/dndcp
VMTOOLS_BACKDOOR = $(VMTOOLS_BASE)/lib/backdoor

INCLUDES = -I$(VMTOOLS_INCLUDE) -I$(VMTOOLS_DNDCP)

VMTOOLS_SRCS = $(VMTOOLS_DNDCP)/copyPasteCompat.c \
               $(VMTOOLS_BACKDOOR)/backdoor.c \
               $(VMTOOLS_BACKDOOR)/backdoorGcc64.c

TARGET = vmware-clipboard
SRC = vmware-clipboard.c
COMPILE = $(CC)

.PHONY: all clean

all: $(TARGET)

$(TARGET): $(SRC) $(VMTOOLS_SRCS)
	$(COMPILE) $(CFLAGS) $(INCLUDES) -o $(TARGET) $(SRC) $(VMTOOLS_SRCS)

clean:
	rm -f $(TARGET)

install: $(TARGET)
	install -m 755 $(TARGET) /usr/local/bin/

uninstall:
	rm -f /usr/local/bin/$(TARGET)
