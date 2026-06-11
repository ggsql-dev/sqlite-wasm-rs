# Build mod_spatialite.wasm — a runtime-loadable PIC WebAssembly SQLite
# extension (SpatiaLite + GEOS + PROJ + librttopo + zlib).
#
# Pipeline:
#   fetch deps      -> download + sha256-verify + extract upstream tarballs
#                      (incl. LLVM for libc++; SpatiaLite gets patches/ applied)
#   dep objects     -> build/sysroot/{zlib,rttopo,proj,geos}/*.o
#   libc++ objects  -> build/sysroot/{cxx,cxxabi}/*.o (+ charconv)
#   link            -> compile SpatiaLite + shims, archive libc++, link
#
# Everything generated lives under build/ — `make clean` removes it all.
#
# Common usage:
#   make            # incrementally (re)build mod_spatialite.wasm
#   make clean      # remove all build artifacts and the wasm
#   make deps       # force-rebuild the GEOS/PROJ/zlib/rttopo .o trees
#   make libcxx     # force-rebuild the libc++/libc++abi .o trees
#   make fetch      # force re-fetch + cmake-configure the dep sources

HERE      := $(patsubst %/,%,$(dir $(abspath $(lastword $(MAKEFILE_LIST)))))
REPO_ROOT := $(abspath $(HERE)/../..)
.DEFAULT_GOAL := all

SHIMS_DIR      := $(HERE)/wasm
BUILD_DIR      := $(HERE)/build
GEN_INC        := $(BUILD_DIR)/include
SYSROOT        := $(BUILD_DIR)/sysroot
MOD            := $(HERE)/mod_spatialite.wasm

# ---------- toolchain ----------
CC      := clang
CXX     := clang++
AR      := llvm-ar
WASM_LD := $(shell rustc --print sysroot)/lib/rustlib/$(shell rustc -vV | grep host | cut -d' ' -f2)/bin/gcc-ld/wasm-ld

# ---------- dependency source/header locations ----------
WORK       ?= $(BUILD_DIR)/work
SRC        := $(WORK)/src
LLVM       := $(SRC)/llvm-project-21.1.8.src
SPATIALITE_SRC := $(SRC)/libspatialite-5.1.0
GEOS_SRC   := $(SRC)/geos-3.14.1
GEOS_BLD   := $(WORK)/build-geos
PROJ_SRC   := $(SRC)/proj-9.7.1
PROJ_BLD   := $(WORK)/build-proj
ZLIB_SRC   := $(SRC)/zlib-1.3.1
RTTOPO_SRC := $(SRC)/librttopo

# ---------- pinned upstream sources (url + sha256) ----------
ZLIB_TARBALL       := $(SRC)/zlib-1.3.1.tar.gz
PROJ_TARBALL       := $(SRC)/proj-9.7.1.tar.gz
GEOS_TARBALL       := $(SRC)/geos-3.14.1.tar.bz2
RTTOPO_TARBALL     := $(SRC)/librttopo-1.1.0.tar.gz
SPATIALITE_TARBALL := $(SRC)/libspatialite-5.1.0.tar.gz
LLVM_TARBALL       := $(SRC)/llvm-project-21.1.8.src.tar.xz

# SpatiaLite version, read from the AC_INIT line of the fetched source.
SPATIALITE_VERSION = $(shell sed -n 's/^AC_INIT([^,]*,[[:space:]]*\([^,)]*\).*/\1/p' \
  $(SPATIALITE_SRC)/configure.ac | tr -d '[]')

$(ZLIB_TARBALL):   URL := https://github.com/madler/zlib/releases/download/v1.3.1/zlib-1.3.1.tar.gz
$(ZLIB_TARBALL):   SHA := 9a93b2b7dfdac77ceba5a558a580e74667dd6fede4585b91eefb60f03b72df23
$(PROJ_TARBALL):   URL := https://download.osgeo.org/proj/proj-9.7.1.tar.gz
$(PROJ_TARBALL):   SHA := 6c097dc803c561929cdfcc46e4bf9945ea977611fb31493ad14e88edaeae260f
$(GEOS_TARBALL):   URL := https://download.osgeo.org/geos/geos-3.14.1.tar.bz2
$(GEOS_TARBALL):   SHA := 3c20919cda9a505db07b5216baa980bacdaa0702da715b43f176fb07eff7e716
$(RTTOPO_TARBALL): URL := https://git.osgeo.org/gitea/rttopo/librttopo/archive/librttopo-1.1.0.tar.gz
$(RTTOPO_TARBALL): SHA := 60b49acb493c1ab545116fb0b0d223ee115166874902ad8165eb39e9fd98eaa9
$(SPATIALITE_TARBALL): URL := https://www.gaia-gis.it/gaia-sins/libspatialite-sources/libspatialite-5.1.0.tar.gz
$(SPATIALITE_TARBALL): SHA := 43be2dd349daffe016dd1400c5d11285828c22fea35ca5109f21f3ed50605080
$(LLVM_TARBALL):       URL := https://github.com/llvm/llvm-project/releases/download/llvmorg-21.1.8/llvm-project-21.1.8.src.tar.xz
$(LLVM_TARBALL):       SHA := 4633a23617fa31a3ea51242586ea7fb1da7140e426bd62fc164261fe036aa142

# PROJ needs a host sqlite3 to build proj.db from the .sql sources.
SQLITE_PREFIX ?= sqlite
PROJ_SQLITE := $(if $(wildcard $(SQLITE_PREFIX)),\
  -DSQLite3_INCLUDE_DIR=$(SQLITE_PREFIX)/include \
  -DSQLite3_LIBRARY=$(SQLITE_PREFIX)/lib/libsqlite3.dylib \
  -DEXE_SQLITE3=$(shell command -v sqlite3))

# ---------- compile flags ----------
# SpatiaLite C sources: built WITH config.h, WITHOUT wasm-shim.h.
CFLAGS := -target wasm32-unknown-unknown -fPIC -nostdlib -Oz -w \
  -Wno-error=implicit-function-declaration -MMD -MP \
  -include $(GEN_INC)/config.h \
  -I$(GEN_INC) \
  -I$(SHIMS_DIR) \
  -I$(SPATIALITE_SRC)/src/headers \
  -I$(SPATIALITE_SRC)/src/topology \
  -I$(REPO_ROOT)/sqlite3 \
  -I$(REPO_ROOT)/shim/musl/include \
  -I$(REPO_ROOT)/shim/musl/arch/generic \
  -I$(GEOS_BLD)/capi -I$(GEOS_BLD)/include -I$(GEOS_SRC)/include -I$(GEOS_SRC)/capi \
  -I$(PROJ_BLD)/src -I$(PROJ_SRC)/include -I$(PROJ_SRC)/src \
  -I$(ZLIB_SRC) \
  -I$(RTTOPO_SRC)/headers -I$(RTTOPO_SRC)/src \
  -DLOADABLE_EXTENSION

# Link-level shim / printf / musl objects: built WITHOUT config.h or wasm-shim.h,
# so their standard C names are not macro-renamed.
SHIM_CFLAGS := -target wasm32-unknown-unknown -fPIC -nostdlib -Oz -w -MMD -MP \
  -isystem $(REPO_ROOT)/shim/musl/include \
  -isystem $(REPO_ROOT)/shim/musl/arch/generic

# ---------- SpatiaLite source selection ----------
SL := $(SPATIALITE_SRC)/src

# gaiageo: exclude the XML/GML/KML and lexer/parser-only units.
GAIAGEO_EXCLUDE := gg_xml.c Gml.c lex.Gml.c Kml.c gg_kml.c lex.Kml.c \
  lex.Ewkt.c lex.GeoJson.c lex.VanuatuWkt.c Ewkt.c geoJSON.c vanuatuWkt.c

SOURCES := \
  $(SL)/versioninfo/version.c \
  $(wildcard $(SL)/connection_cache/*.c) \
  $(filter-out $(addprefix $(SL)/gaiageo/,$(GAIAGEO_EXCLUDE)),$(wildcard $(SL)/gaiageo/*.c)) \
  $(wildcard $(SL)/gaiaaux/*.c) \
  $(wildcard $(SL)/gaiaexif/*.c) \
  $(filter-out $(SL)/spatialite/spatialite_init.c,$(wildcard $(SL)/spatialite/*.c)) \
  $(wildcard $(SL)/md5/*.c) \
  $(wildcard $(SL)/srsinit/*.c) \
  $(wildcard $(SL)/stored_procedures/*.c) \
  $(wildcard $(SL)/wfs/*.c) \
  $(wildcard $(SL)/dxf/*.c) \
  $(wildcard $(SL)/shapefiles/*.c) \
  $(wildcard $(SL)/control_points/*.c) \
  $(wildcard $(SL)/cutter/*.c) \
  $(wildcard $(SL)/sqlite_bulk_rtree/*.c) \
  $(wildcard $(SL)/geopackage/*.c) \
  $(wildcard $(SL)/topology/*.c) \
  $(wildcard $(SL)/virtualtext/*.c)

# Objects are flattened into build/ by basename (no SpatiaLite basename collides).
OBJECTS := $(addprefix $(BUILD_DIR)/,$(notdir $(SOURCES:.c=.o)))
vpath %.c $(sort $(dir $(SOURCES)))

# ---------- shim / printf / musl objects ----------
MUSL_MATH := round lround asinh atanh log1p
MUSL_STR  := memchr strncpy strncat strrchr stpncpy memrchr
SHIM_OBJECTS := \
  $(BUILD_DIR)/shims.o \
  $(BUILD_DIR)/printf.o \
  $(addprefix $(BUILD_DIR)/musl_,$(addsuffix .o,$(MUSL_MATH))) \
  $(addprefix $(BUILD_DIR)/musl_str_,$(addsuffix .o,$(MUSL_STR)))

# ---------- build stamps ----------
# The fetch stamp lives alongside the fetched sources under $(WORK): the sources
# are scratch and may be wiped, and the stamp must share their lifetime so a
# wipe re-triggers the fetch.
FETCH_STAMP  := $(WORK)/.fetch.stamp
DEPS_STAMP   := $(SYSROOT)/.deps.stamp
LIBCXX_STAMP := $(SYSROOT)/.libcxx.stamp
LIBCXX_A     := $(BUILD_DIR)/libcxx.a

# ---------- dependency object trees (zlib, librttopo, PROJ, GEOS) ----------
# Built from pristine upstream source into build/sysroot/{zlib,rttopo,proj,geos};
# the link step gathers them with `find`. The PROJ/GEOS source lists come from
# the cmake DependInfo.cmake files (the authoritative, configured per-library
# lists), which exist only after the fetch stage — hence the recursive make at
# the deps stamp below, which re-parses with them present.

DEP_MUSL     := -isystem $(REPO_ROOT)/shim/musl/include -isystem $(REPO_ROOT)/shim/musl/arch/generic
DEP_CXXSTD   := -nostdinc++ -isystem $(HERE)/include/libcxx -isystem $(LLVM)/libcxx/include -isystem $(LLVM)/libcxxabi/include
DEP_CBASE    := -target wasm32-unknown-unknown -fPIC -nostdlib -Oz -w
DEP_CXXBASE  := -target wasm32-unknown-unknown -fPIC -nostdlib -Oz -w -std=c++17 -fwasm-exceptions
DEP_PROJ_INC := -I$(PROJ_BLD)/src -I$(PROJ_SRC)/src -I$(PROJ_SRC)/include -I$(REPO_ROOT)/sqlite3
DEP_PROJ_DEF := -DEMBED_RESOURCE_FILES=1 -DUSE_ONLY_EMBEDDED_RESOURCE_FILES=1
DEP_GEOS_INC := -I$(GEOS_BLD)/include -I$(GEOS_BLD)/capi -I$(GEOS_SRC)/include -I$(GEOS_SRC)/capi -I$(GEOS_SRC)/src/deps

# librttopo's configure would generate src/rttopo_config.h; produce it from the
# include/ template instead (versions from the librttopo/GEOS sources), placed
# on the include path rather than written into the pristine tree. Deferred (=):
# the sources only exist after the fetch stage has run.
RTTOPO_VERSION      = $(shell sed -n 's/^AC_INIT([^,]*,[[:space:]]*\([^,)]*\).*/\1/p' \
  $(RTTOPO_SRC)/configure.ac | tr -d '[]')
RTGEOM_GEOS_VERSION = $(shell sed -n 's/^GEOS_VERSION_MAJOR=//p' $(GEOS_SRC)/Version.txt)$(shell sed -n 's/^GEOS_VERSION_MINOR=//p' $(GEOS_SRC)/Version.txt)
RTTOPO_CONFIG       := $(SYSROOT)/rttopo/rttopo_config.h

$(RTTOPO_CONFIG): $(HERE)/include/rttopo_config.h.in
	@mkdir -p $(@D)
	sed -e 's/@VERSION@/$(RTTOPO_VERSION)/' -e 's/@GEOS_VERSION@/$(RTGEOM_GEOS_VERSION)/' $< > $@

# absolute source path -> object subpath (no extension), collision-free: prefer
# text after the last /src/, else capi/<base>, else <base>.
relobj = $(basename $(if $(findstring /src/,$1),$(lastword $(subst /src/, ,$1)),$(if $(findstring /capi/,$1),capi/$(notdir $1),$(notdir $1))))

# DependInfo.cmake -> list of .cpp/.c source paths (skip the .o entries).
depsrcs = $(shell grep -hoE '"[^"]+\.(cpp|c)"' $(1) 2>/dev/null | tr -d '"' | grep -vE '\.o$$' | sort -u)

# zlib (flat basename; skip the gz* stdio units)
ZLIB_SRCS := $(filter-out $(wildcard $(ZLIB_SRC)/gz*.c),$(wildcard $(ZLIB_SRC)/*.c))
ZLIB_OBJS := $(patsubst $(ZLIB_SRC)/%.c,$(SYSROOT)/zlib/%.o,$(ZLIB_SRCS))
$(ZLIB_OBJS): $(SYSROOT)/zlib/%.o: $(ZLIB_SRC)/%.c | $(FETCH_STAMP)
	@mkdir -p $(@D)
	$(CC) $(DEP_CBASE) $(DEP_MUSL) -I$(ZLIB_SRC) -c $< -o $@

# librttopo (flat basename)
RTTOPO_SRCS := $(wildcard $(RTTOPO_SRC)/src/*.c)
RTTOPO_OBJS := $(patsubst $(RTTOPO_SRC)/src/%.c,$(SYSROOT)/rttopo/%.o,$(RTTOPO_SRCS))
$(RTTOPO_OBJS): $(SYSROOT)/rttopo/%.o: $(RTTOPO_SRC)/src/%.c $(RTTOPO_CONFIG) | $(FETCH_STAMP)
	@mkdir -p $(@D)
	$(CC) $(DEP_CBASE) $(DEP_MUSL) -I$(@D) -I$(RTTOPO_SRC)/headers -I$(RTTOPO_SRC)/src \
	    -I$(GEOS_BLD)/capi -I$(GEOS_BLD)/include -I$(GEOS_SRC)/include -I$(GEOS_SRC)/capi \
	    -c $< -o $@

# PROJ (from DependInfo; nested object paths; .cpp via clang++)
PROJ_SRCS := $(call depsrcs,$(PROJ_BLD)/src/CMakeFiles/proj.dir/DependInfo.cmake $(PROJ_BLD)/src/CMakeFiles/proj_resources.dir/DependInfo.cmake)
PROJ_OBJS :=
define PROJ_rule
PROJ_OBJS += $(SYSROOT)/proj/$(call relobj,$1).o
$(SYSROOT)/proj/$(call relobj,$1).o: $1 | $(FETCH_STAMP)
	@mkdir -p $$(@D)
	$(if $(filter %.cpp,$1),$(CXX) $(DEP_CXXBASE) $(DEP_CXXSTD) $(DEP_MUSL) $(DEP_PROJ_INC) $(DEP_PROJ_DEF),$(CC) $(DEP_CBASE) $(DEP_MUSL) $(DEP_PROJ_INC) $(DEP_PROJ_DEF)) -c $$< -o $$@
endef
$(foreach s,$(PROJ_SRCS),$(eval $(call PROJ_rule,$s)))

# GEOS (from DependInfo; skip WKTFileReader; .cpp needs -include ctype.h)
GEOS_SRCS := $(filter-out %/io/WKTFileReader.cpp,$(call depsrcs,$(GEOS_BLD)/CMakeFiles/geos.dir/DependInfo.cmake $(GEOS_BLD)/CMakeFiles/geos_c.dir/DependInfo.cmake $(GEOS_BLD)/src/deps/CMakeFiles/ryu.dir/DependInfo.cmake))
GEOS_OBJS :=
define GEOS_rule
GEOS_OBJS += $(SYSROOT)/geos/$(call relobj,$1).o
$(SYSROOT)/geos/$(call relobj,$1).o: $1 | $(FETCH_STAMP)
	@mkdir -p $$(@D)
	$(if $(filter %.cpp,$1),$(CXX) $(DEP_CXXBASE) $(DEP_CXXSTD) $(DEP_MUSL) -include ctype.h $(DEP_GEOS_INC),$(CC) $(DEP_CBASE) $(DEP_MUSL) $(DEP_GEOS_INC)) -c $$< -o $$@
endef
$(foreach s,$(GEOS_SRCS),$(eval $(call GEOS_rule,$s)))

# ---------- libc++ / libc++abi PIC objects ----------
# Built from the fetched LLVM source; objects are flattened by basename into
# build/sysroot/{cxx,cxxabi}
LIBCXX_FLAGS := -target wasm32-unknown-unknown -fPIC -nostdlib -Oz -w \
  -std=c++23 -fwasm-exceptions \
  -D_LIBCPP_BUILDING_LIBRARY -DLIBCXX_BUILDING_LIBCXXABI \
  -D_LIBCPP_HAS_NO_THREADS=1 -D_LIBCXXABI_HAS_NO_THREADS=1 \
  -nostdinc++ \
  -isystem $(HERE)/include/libcxx \
  -isystem $(LLVM)/libcxx/include \
  -isystem $(LLVM)/libcxxabi/include \
  -I$(LLVM)/libcxx/src \
  -isystem $(REPO_ROOT)/shim/musl/include \
  -isystem $(REPO_ROOT)/shim/musl/arch/generic

# Curated subset of libcxx/src
LIBCXX_SRCS := \
  algorithm.cpp any.cpp bind.cpp call_once.cpp error_category.cpp exception.cpp \
  functional.cpp hash.cpp ios.cpp ios.instantiations.cpp iostream.cpp locale.cpp \
  memory.cpp memory_resource.cpp new.cpp new_handler.cpp new_helpers.cpp \
  optional.cpp ostream.cpp print.cpp random_shuffle.cpp regex.cpp stdexcept.cpp \
  string.cpp strstream.cpp system_error.cpp typeinfo.cpp valarray.cpp \
  variant.cpp vector.cpp verbose_abort.cpp \
  ryu/d2s.cpp ryu/d2fixed.cpp ryu/f2s.cpp

# Curated subset of libcxxabi/src
LIBCXXABI_SRCS := \
  abort_message.cpp cxa_aux_runtime.cpp cxa_default_handlers.cpp \
  cxa_exception_storage.cpp cxa_exception.cpp cxa_guard.cpp cxa_handlers.cpp \
  cxa_personality.cpp cxa_vector.cpp cxa_virtual.cpp fallback_malloc.cpp \
  private_typeinfo.cpp stdlib_exception.cpp stdlib_new_delete.cpp \
  stdlib_stdexcept.cpp stdlib_typeinfo.cpp

# charconv.o provides out-of-line std::to_chars(double)
CHARCONV_OBJ := $(SYSROOT)/cxx/charconv.o

# Per-source rules
LIBCXX_OBJS :=
define LIBCXX_rule
LIBCXX_OBJS += $(SYSROOT)/cxx/$(notdir $(1:.cpp=.o))
$(SYSROOT)/cxx/$(notdir $(1:.cpp=.o)): $(LLVM)/libcxx/src/$(1) | $(FETCH_STAMP)
	@mkdir -p $$(@D)
	$(CXX) $(LIBCXX_FLAGS) -c $$< -o $$@
endef
$(foreach s,$(LIBCXX_SRCS),$(eval $(call LIBCXX_rule,$s)))

LIBCXXABI_OBJS :=
define LIBCXXABI_rule
LIBCXXABI_OBJS += $(SYSROOT)/cxxabi/$(notdir $(1:.cpp=.o))
$(SYSROOT)/cxxabi/$(notdir $(1:.cpp=.o)): $(LLVM)/libcxxabi/src/$(1) | $(FETCH_STAMP)
	@mkdir -p $$(@D)
	$(CXX) $(LIBCXX_FLAGS) -c $$< -o $$@
endef
$(foreach s,$(LIBCXXABI_SRCS),$(eval $(call LIBCXXABI_rule,$s)))

$(CHARCONV_OBJ): $(LLVM)/libcxx/src/charconv.cpp | $(FETCH_STAMP)
	@mkdir -p $(@D)
	$(CXX) $(LIBCXX_FLAGS) -I$(LLVM)/libcxx/src/include -I$(LLVM)/libc -c $< -o $@

.PHONY: all clean deps libcxx fetch
all: $(FETCH_STAMP)
	@$(MAKE) --no-print-directory $(MOD)

# ---------- link ----------
# GEOS/PROJ/zlib/rttopo are linked as loose objects; libc++/libc++abi go into one
# archive linked LAST so wasm-ld pulls only referenced members.
$(MOD): $(OBJECTS) $(SHIM_OBJECTS) $(LIBCXX_A) $(DEPS_STAMP)
	@test -n "$(strip $(OBJECTS))" \
	    || { echo "error: no SpatiaLite sources (cold tree?); run plain 'make'"; exit 1; }
	@echo "Linking $(notdir $@)..."
	$(WASM_LD) \
	    --shared --no-entry --import-memory --import-table \
	    --unresolved-symbols=import-dynamic \
	    --export=sqlite3_modspatialite_init \
	    --export=__wasm_call_ctors \
	    -o $@ \
	    $(OBJECTS) $(SHIM_OBJECTS) \
	    $$(find $(SYSROOT)/geos $(SYSROOT)/proj \
	            $(SYSROOT)/zlib $(SYSROOT)/rttopo -name '*.o') \
	    $(LIBCXX_A)
	@echo "Built: $@ ($$(( $$(wc -c < $@) / 1024 / 1024 )) MB)"

# ---------- generated config headers ----------
# config.h and spatialite/gaiaconfig.h are produced from the .in templates in
# include/, substituting the version from configure.ac
$(GEN_INC)/config.h: $(HERE)/include/config.h.in $(SRC)/.spatialite.extracted
	@mkdir -p $(@D)
	sed 's/@VERSION@/$(SPATIALITE_VERSION)/' $< > $@

$(GEN_INC)/spatialite/gaiaconfig.h: $(HERE)/include/gaiaconfig.h.in $(SRC)/.spatialite.extracted
	@mkdir -p $(@D)
	sed 's/@VERSION@/$(SPATIALITE_VERSION)/' $< > $@

# ---------- compile rules ----------
$(OBJECTS): $(BUILD_DIR)/%.o: %.c $(GEN_INC)/config.h $(GEN_INC)/spatialite/gaiaconfig.h \
            | $(BUILD_DIR) $(FETCH_STAMP)
	$(CC) $(CFLAGS) -c $< -o $@

$(BUILD_DIR)/shims.o: $(SHIMS_DIR)/shims.c | $(BUILD_DIR)
	$(CC) $(SHIM_CFLAGS) -c $< -o $@

$(BUILD_DIR)/printf.o: $(REPO_ROOT)/shim/printf/printf.c | $(BUILD_DIR)
	$(CC) $(SHIM_CFLAGS) -I$(REPO_ROOT)/shim -c $< -o $@

$(BUILD_DIR)/musl_%.o: $(REPO_ROOT)/shim/musl/math/%.c | $(BUILD_DIR)
	$(CC) $(SHIM_CFLAGS) -c $< -o $@

$(BUILD_DIR)/musl_str_%.o: $(REPO_ROOT)/shim/musl/string/%.c | $(BUILD_DIR)
	$(CC) $(SHIM_CFLAGS) -c $< -o $@

# ---------- libc++ archive ----------
$(LIBCXX_A): $(LIBCXX_STAMP) | $(BUILD_DIR)
	rm -f $@
	$(AR) qc $@ $(SYSROOT)/cxxabi/*.o $(SYSROOT)/cxx/*.o

# ---------- fetch + configure upstream dependency sources ----------
$(ZLIB_TARBALL) $(PROJ_TARBALL) $(GEOS_TARBALL) $(RTTOPO_TARBALL) $(SPATIALITE_TARBALL) $(LLVM_TARBALL):
	@mkdir -p $(@D)
	curl -fL --retry 5 --retry-delay 10 --retry-all-errors --progress-bar -o $@ $(URL)
	echo "$(SHA)  $@" | shasum -a 256 -c -

$(SRC)/.zlib.extracted: $(ZLIB_TARBALL)
	rm -rf $(SRC)/zlib-1.3.1 && tar -xzf $< -C $(SRC)
	@touch $@
$(SRC)/.proj.extracted: $(PROJ_TARBALL) $(wildcard $(HERE)/patches/proj_*.patch)
	rm -rf $(PROJ_SRC) && tar -xzf $(PROJ_TARBALL) -C $(SRC)
	@for p in $(HERE)/patches/proj_*.patch; do \
	    [ -e "$$p" ] || continue; \
	    echo "  applying $$(basename $$p)"; \
	    patch -s -p1 -d $(PROJ_SRC) < "$$p" || exit 1; \
	done
	@touch $@
$(SRC)/.geos.extracted: $(GEOS_TARBALL)
	rm -rf $(SRC)/geos-3.14.1 && tar -xjf $< -C $(SRC)
	@touch $@
$(SRC)/.rttopo.extracted: $(RTTOPO_TARBALL)
	rm -rf $(SRC)/librttopo && tar -xzf $< -C $(SRC)
	@touch $@
$(SRC)/.llvm.extracted: $(LLVM_TARBALL)
	rm -rf $(LLVM) && tar -xJf $< -C $(SRC)
	@touch $@

# SpatiaLite: extract, then apply the wasm-port patches
$(SRC)/.spatialite.extracted: $(SPATIALITE_TARBALL) $(wildcard $(HERE)/patches/spatialite_*.patch)
	rm -rf $(SPATIALITE_SRC) && tar -xzf $(SPATIALITE_TARBALL) -C $(SRC)
	@for p in $(HERE)/patches/spatialite_*.patch; do \
	    [ -e "$$p" ] || continue; \
	    echo "  applying $$(basename $$p)"; \
	    patch -s -p1 -d $(SPATIALITE_SRC) < "$$p" || exit 1; \
	done
	@touch $@

# librttopo ships librttopo_geom.h.in; its autotools configure substitutes the
# two SRID bounds (from configure.ac). Generate the header directly.
$(SRC)/librttopo/headers/librttopo_geom.h: $(SRC)/.rttopo.extracted
	srid_max=$$(sed -n 's/^SRID_MAX=\([0-9]*\).*/\1/p' $(SRC)/librttopo/configure.ac); \
	srid_usr_max=$$(sed -n 's/^SRID_USR_MAX=\([0-9]*\).*/\1/p' $(SRC)/librttopo/configure.ac); \
	sed -e "s/@SRID_MAX@/$$srid_max/" -e "s/@SRID_USR_MAX@/$$srid_usr_max/" \
	    $(SRC)/librttopo/headers/librttopo_geom.h.in > $@

# Configure PROJ with embedded resources
$(WORK)/.proj-configured.stamp: $(SRC)/.proj.extracted
	cmake -S $(SRC)/proj-9.7.1 -B $(WORK)/build-proj -G "Unix Makefiles" \
	  -DCMAKE_BUILD_TYPE=Release \
	  -D_TEST_SHARP_EMBED=OFF \
	  -DEMBED_RESOURCE_FILES=ON -DUSE_ONLY_EMBEDDED_RESOURCE_FILES=ON \
	  -DENABLE_TIFF=OFF -DENABLE_CURL=OFF -DBUILD_TESTING=OFF -DBUILD_APPS=OFF -DBUILD_PROJSYNC=OFF \
	  $(PROJ_SQLITE)
	cmake --build $(WORK)/build-proj --target generate_proj_db
	cmake --build $(WORK)/build-proj --target proj_resources
	@touch $@

# Configure GEOS
$(WORK)/.geos-configured.stamp: $(SRC)/.geos.extracted
	cmake -S $(SRC)/geos-3.14.1 -B $(WORK)/build-geos -G "Unix Makefiles" \
	  -DCMAKE_BUILD_TYPE=Release -DBUILD_TESTING=OFF -DBUILD_GEOSOP=OFF -DBUILD_BENCHMARKS=OFF
	@touch $@

$(FETCH_STAMP): $(SRC)/.zlib.extracted \
                $(SRC)/.spatialite.extracted \
                $(SRC)/.llvm.extracted \
                $(SRC)/librttopo/headers/librttopo_geom.h \
                $(WORK)/.proj-configured.stamp \
                $(WORK)/.geos-configured.stamp
	@mkdir -p $(dir $@)
	@touch $@

$(DEPS_STAMP): | $(FETCH_STAMP)
	@mkdir -p $(dir $@)
	@$(MAKE) --no-print-directory deps-objs
	@touch $@

.PHONY: deps-objs
deps-objs: $(ZLIB_OBJS) $(RTTOPO_OBJS) $(PROJ_OBJS) $(GEOS_OBJS)
	@echo "deps: zlib $(words $(ZLIB_OBJS)), rttopo $(words $(RTTOPO_OBJS)), proj $(words $(PROJ_OBJS)), geos $(words $(GEOS_OBJS))"

$(LIBCXX_STAMP): $(LIBCXX_OBJS) $(LIBCXXABI_OBJS) $(CHARCONV_OBJ)
	@mkdir -p $(dir $@)
	@touch $@

# force-rebuild entry points
fetch:
	rm -f $(FETCH_STAMP) $(WORK)/.proj-configured.stamp $(WORK)/.geos-configured.stamp \
	      $(SRC)/.zlib.extracted $(SRC)/.proj.extracted $(SRC)/.geos.extracted \
	      $(SRC)/.rttopo.extracted $(SRC)/.spatialite.extracted $(SRC)/.llvm.extracted
	$(MAKE) $(FETCH_STAMP)
deps:   ; rm -f $(DEPS_STAMP); $(MAKE) $(DEPS_STAMP)
libcxx:
	rm -rf $(SYSROOT)/cxx $(SYSROOT)/cxxabi $(LIBCXX_STAMP) $(LIBCXX_A)
	$(MAKE) $(LIBCXX_A)

$(BUILD_DIR):
	@mkdir -p $@

clean:
	rm -rf $(BUILD_DIR) $(MOD)

-include $(wildcard $(BUILD_DIR)/*.d)
