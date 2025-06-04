CXX := g++ #-fsanitize=address
CXXFLAGS := -std=c++17 -O3 -Wall -Wextra -pipe  #-march=native(cpu optimize for specific cpu hw) -pipe #-MMD # -Waa -Wextra: warning when compiling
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
	$(CXX) $(LIBS) -o $@ $^

$(OBJ_DIR)/%.o: %.cpp
	@mkdir -p $(dir $@)
	$(CXX) $(CXXFLAGS) -c $< -o $@
	
clean:
	rm -rf $(EXEC) $(OBJ_DIR)


