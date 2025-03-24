CXX := g++
CXXFLAGS := -std=c++17 -O3 -Wall -Wextra  #-march=native -pipe
# -Waa -Wextra: warning when compiling
LIBS := -lm

EXEC := ../bin/hw2
OBJ_DIR := ../obj
SRC_DIRS := .\
			db\
			data\

SRCS := $(wildcard $(SRC_DIRS:=/*.cpp))
OBJS := $(SRCS:%.cpp=$(OBJ_DIR)/%.o)
# OBJS := $(SRCS:.cpp=.o)


all: $(EXEC)

$(EXEC): $(OBJS)
	$(CXX) $(LIBS) -o $@ $^

$(OBJ_DIR)/%.o: %.cpp
	@mkdir -p $(dir $@)
	$(CXX) $(CXXFLAGS) -c $< -o $@


clean:
	rm -rf $(EXEC) $(OBJ_DIR)
