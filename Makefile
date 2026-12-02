UNAME := $(shell uname)

ifeq ($(UNAME), Darwin)
MKDIR 			= mkdir
else
MKDIR 			= mkdir -p
endif

PATHU			= libs/unity/
PATHO_RELEASE 	= build/objs/release/
PATHO_DEBUG 	= build/objs/debug/
PATHO_TEST		= build/objs/test/

# Declare my gcc commands
LINK			= gcc
COMPILE			= gcc -Wall -I. -Isrc/ -I$(PATHU) -c
DEPEND			= gcc -MM -MG -MT

RELEASE_FLAGS 	= -O2 -DNDEBUG
TEST_FLAGS 		= -g -O0 -DDEBUG -DTEST 
DEBUG_FLAGS		= -g -O0 -DDEBUG

.PHONY: clean

rwildcard 		= $(wildcard $1$2) $(foreach d,$(wildcard $1*),$(call rwildcard,$d/,$2))
PATHS 			= src/
PATHT 			= test/
SRC 			= $(call rwildcard,$(PATHS),*.c)
SRCT 			= $(wildcard $(PATHT)*.c)
TEST_OBJ 		= $(patsubst $(PATHT)%.c,$(PATHO_TEST)%.o,$(SRCT))

OBJ_RELEASE		= $(patsubst $(PATHS)%.c,$(PATHO_RELEASE)%.o,$(SRC))
OBJ_DEBUG   	= $(patsubst $(PATHS)%.c,$(PATHO_DEBUG)%.o,$(SRC))
OBJ_TEST    	= $(patsubst $(PATHS)%.c,$(PATHO_TEST)%.o,$(SRC))

.PHONY: main test debug

main: build/main
test: build/test
debug: build/debug

build/main: $(OBJ_RELEASE) 
	$(LINK) $^ -lcurl -o build/main

build/debug: $(OBJ_DEBUG)
	$(LINK) $^ -lcurl -o build/debug

build/test: $(OBJ_TEST) $(TEST_OBJ) $(PATHO_TEST)unity.o
# 	need to remove the main.o call
	$(LINK) $(subst $(PATHO_TEST)main.o,,$^) -lcurl -o build/test

$(OBJ_RELEASE): $(SRC)
	$(MKDIR) $(dir $@)
	$(eval SRC_FILE := $(subst .o,.c,$(subst $(PATHO_RELEASE),$(PATHS),$@)))
	$(COMPILE) $(RELEASE_FLAGS) $(SRC_FILE) -o $@

$(OBJ_DEBUG): $(SRC)
	$(MKDIR) $(dir $@)
	$(eval SRC_FILE := $(subst .o,.c,$(subst $(PATHO_DEBUG),$(PATHS),$@)))
	$(COMPILE) $(DEBUG_FLAGS) $(SRC_FILE) -o $@

$(OBJ_TEST): $(SRC)
	$(MKDIR) $(dir $@)
	$(eval SRC_FILE := $(subst .o,.c,$(subst $(PATHO_TEST),$(PATHS),$@)))
	$(COMPILE) $(TEST_FLAGS) $(SRC_FILE) -o $@

$(TEST_OBJ): $(SRCT)
	$(MKDIR) $(dir $@)
	$(eval SRC_FILE := $(subst .o,.c,$(subst $(PATHO_TEST),$(PATHT),$@)))
	$(COMPILE) $(TEST_FLAGS) $(SRC_FILE) -o $@

$(PATHO_TEST)unity.o: $(PATHU)unity.c | $(PATHO_TEST)
	$(COMPILE) $(CFLAGS) $(TEST_FLAGS) $< -o $@

clean:
	rm -rf build