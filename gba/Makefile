# Builds the program from objects and compares its checksum with that of the original.
TOOLS    ?= $(abspath ../../gc-audiator/build)
SHA1     := ed58c46f9ca56399701f42e4f2a9039bfe681293
LEVEL    ?= 2
BUILD    := build
# Functions are in the program in this order.
OBJECTS  := $(addprefix $(BUILD)/,Vectors.o Main.o NextProgram.o Key.o)

check: $(BUILD)/gba.bin
	@echo "$(SHA1)  $<" | sha1sum -c -

$(BUILD)/gba.bin: $(OBJECTS)
	$(TOOLS)/gc-dspld $^ -o $@

$(BUILD)/%.o: %.c Gba.h ../Protocol.h
	@mkdir -p $(BUILD)
	$(TOOLS)/gc-dspcc -O$(LEVEL) -c $< -o $@

clean:
	rm -rf $(BUILD)

.PHONY: check clean
