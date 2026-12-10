COMPILER = clang
GLSLANG_VALIDATOR = glslangValidator

BUILD ?= release
BUILD_DIR = build/$(BUILD)
SHADER_DIR = build/shaders

COMMON_FLAGS = -std=c99 -Wall -Wextra -Wpedantic -Wno-unused -Wconversion -Wno-sign-conversion -Wshadow -Wformat=2 -Wnull-dereference -Wdouble-promotion -Wstrict-prototypes -Wmissing-prototypes -Wold-style-definition -Wundef -Wcast-qual -Wwrite-strings

SOURCES = $(wildcard src/*.c) $(wildcard vc/*.c)
SHADERS = $(wildcard shaders/*.comp)
SPIRV   = $(patsubst shaders/%.comp,$(SHADER_DIR)/%.spv,$(SHADERS))
OBJECTS = $(addprefix $(BUILD_DIR)/,$(notdir $(SOURCES:.c=.o)))
SHADER_HEADERS = $(patsubst shaders/%.comp,$(SHADER_DIR)/%.shader,$(SHADERS))

TARGET = build/$(BUILD)/main

DEPFLAGS = -MMD -MP
DEPS = $(OBJECTS:.o=.d)

ifeq ($(BUILD),debug)
	OPT_FLAGS = -O0 -g3 -fno-omit-frame-pointer
	SAN_FLAGS = -fsanitize=address,undefined -fno-sanitize-recover=all

else ifeq ($(BUILD),release)
	OPT_FLAGS = -O3 -DNDEBUG
	SAN_FLAGS = 
	LTO_FLAGS = -flto

else ifeq ($(BUILD),relwithdebinfo)
	OPT_FLAGS = -O2 -g
	SAN_FLAGS = 

else ifeq ($(BUILD),valgrind)
    OPT_FLAGS = -O0 -g3 -fno-omit-frame-pointer
    SAN_FLAGS =
	
else
	$(error Unknown build config: $(BUILD))
endif

INCLUDE_DIRS = -I./vc -I./$(SHADER_DIR)
CFLAGS  = $(COMMON_FLAGS) $(OPT_FLAGS) $(SAN_FLAGS) $(LTO_FLAGS) $(INCLUDE_DIRS)
LDFLAGS = $(LTO_FLAGS) $(SAN_FLAGS)
LDLIBS  = -lm -lvulkan

.PHONY: all shaders clean run valgrind

all: $(TARGET)

$(BUILD_DIR)/%.o: src/%.c
	@mkdir -p $(BUILD_DIR)
	@$(COMPILER) $(CFLAGS) $(DEPFLAGS) -c $< -o $@

$(BUILD_DIR)/%.o: vc/%.c
	@mkdir -p $(BUILD_DIR)
	@$(COMPILER) $(CFLAGS) $(DEPFLAGS) -c $< -o $@

.PRECIOUS: $(SHADER_DIR)/%.spv

$(SHADER_DIR)/%.spv: shaders/%.comp
	@mkdir -p $(dir $@)
	@$(GLSLANG_VALIDATOR) -V --quiet $< -o $@

$(SHADER_DIR)/%.shader: $(SHADER_DIR)/%.spv
	@mkdir -p $(dir $@)
	@{ \
		echo "#ifndef SHADER_$(notdir $(basename $@))_H"; \
		echo "#define SHADER_$(notdir $(basename $@))_H"; \
		echo ""; \
		xxd -n shader_$(notdir $(basename $@)) -i $<; \
		echo ""; \
		echo "#endif"; \
	} > $@

$(OBJECTS): $(SHADER_HEADERS)

$(TARGET): $(OBJECTS)
	@mkdir -p $(dir $@)
	@$(COMPILER) $(LDFLAGS) $(OBJECTS) $(LDLIBS) -o $@

shaders: $(SPIRV) $(SHADER_HEADERS)

ifeq ($(BUILD),valgrind)
run: $(TARGET)
	@valgrind --undef-value-errors=no --leak-check=full ./$(TARGET)
else
run: $(TARGET)
	@ASAN_OPTIONS=detect_leaks=0 ./$(TARGET)
endif

valgrind:
	@$(MAKE) BUILD=valgrind run

clean:
	@rm -rf build

-include $(DEPS)