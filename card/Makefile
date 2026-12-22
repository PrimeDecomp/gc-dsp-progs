# Builds the program from objects and compares its checksum with that of the original.
TOOLS    ?= $(abspath ../../gc-audiator/build)
SHA1     := b86ad22718784aeb82cd7ceb6a98aa9d01cbcba5
LEVEL    ?= 2
BUILD    := build
# Functions are in the program in this order.
OBJECTS  := $(addprefix $(BUILD)/,Vectors.o Main.o NextProgram.o Mail.o Dma.o)

check: $(BUILD)/card.bin
	@echo "$(SHA1)  $<" | sha1sum -c -

$(BUILD)/card.bin: $(OBJECTS)
	$(TOOLS)/gc-dspld $^ -o $@

$(BUILD)/%.o: %.cpp Card.hpp ../Protocol.h
	@mkdir -p $(BUILD)
	$(TOOLS)/gc-dspcc -O$(LEVEL) -c $< -o $@

clean:
	rm -rf $(BUILD)

.PHONY: check clean
