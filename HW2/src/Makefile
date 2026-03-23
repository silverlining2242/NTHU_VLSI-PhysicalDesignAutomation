CXX := g++ -fsanitize=address
CXXFLAGS := -std=c++17 -O3 -Wall -Wextra -pipe  #-march=native(cpu optimize for specific cpu hw) -pipe #-MMD
# -Waa -Wextra: warning when compiling
LIBS := -lm

EXEC := ../bin/hw2
OBJ_DIR := ../obj
SRC_DIRS := .\
			db\
			data\
			partition\


SRCS := $(wildcard $(SRC_DIRS:=/*.cpp))
OBJS := $(SRCS:%.cpp=$(OBJ_DIR)/%.o)
# OBJS := $(SRCS:.cpp=.o)

.PHONY: all clean
all: $(EXEC)

$(EXEC): $(OBJS)
	$(CXX) $(LIBS) -o $@ $^

$(OBJ_DIR)/%.o: %.cpp
	@mkdir -p $(dir $@)
	$(CXX) $(CXXFLAGS) -c $< -o $@
	
clean:
	rm -rf $(EXEC) $(OBJ_DIR)


