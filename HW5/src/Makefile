CXX := g++ #-fsanitize=address
UNAME_S := $(shell uname -s)
ifeq ($(UNAME_S), Darwin) # if macOS, to escape g++ default using Clang, change to g++
	CXX := g++-14
endif

CXXFLAGS := -std=c++17 -O3 -Wall -Wextra -pipe  #-march=native(cpu optimize for specific cpu hw) -pipe #-MMD 
CXXFLAGS += -DDEBUG_MODE=1
LIBS := -lm
EXEC := ../bin/hw5
OBJ_DIR := ../obj
SRC_DIRS := .\
			db\
			data\
			solver\
			
SRCS := $(wildcard $(SRC_DIRS:=/*.cpp))
OBJS := $(SRCS:%.cpp=$(OBJ_DIR)/%.o)

.PHONY: all clean
all: $(EXEC)

$(EXEC): $(OBJS)
	$(CXX) $(CXXFLAGS) $(LIBS) -o $@ $^

$(OBJ_DIR)/%.o: %.cpp
	@mkdir -p $(dir $@)
	$(CXX) $(CXXFLAGS) -c $< -o $@
	
clean:
	rm -rf $(EXEC) $(OBJ_DIR)


