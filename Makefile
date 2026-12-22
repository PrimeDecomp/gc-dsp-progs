PROGRAMS := card gba

all: $(PROGRAMS)

$(PROGRAMS):
	$(MAKE) -C $@

clean:
	$(foreach program,$(PROGRAMS),$(MAKE) -C $(program) clean;)

.PHONY: all clean $(PROGRAMS)
