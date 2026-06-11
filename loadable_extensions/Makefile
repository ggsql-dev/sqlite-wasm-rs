# Build every loadable SQLite wasm extension. Each immediate subdirectory that
# contains a Makefile is treated as an extension and built by delegating to it.
#
#   make            # build all extensions
#   make clean      # clean all extensions
#   make <name>     # build a single extension (e.g. `make spatialite`)

EXTS := $(patsubst %/,%,$(dir $(wildcard */Makefile)))

.PHONY: all clean $(EXTS)
all: $(EXTS)

$(EXTS):
	$(MAKE) -C $@

clean:
	@for d in $(EXTS); do $(MAKE) -C $$d clean; done
