CXX      := g++
CXXFLAGS := -std=c++17 -O2 -Wall -Wextra -Wpedantic -Isource

SRC_DIR  := source
OBJ_DIR  := obj
RES_DIR  := resultados
TARGET   := estudio_grafos

SRCS := $(SRC_DIR)/GrafoDirigido.cpp $(SRC_DIR)/AlgoritmosGrafos.cpp $(SRC_DIR)/Generadores.cpp $(SRC_DIR)/Experimentos.cpp $(SRC_DIR)/main.cpp
OBJS := $(patsubst $(SRC_DIR)/%.cpp,$(OBJ_DIR)/%.o,$(SRCS))

.PHONY: all run test graficas clean

all: $(TARGET)

$(TARGET): $(OBJS)
	$(CXX) $(CXXFLAGS) -o $@ $^

$(OBJ_DIR)/%.o: $(SRC_DIR)/%.cpp | $(OBJ_DIR)
	$(CXX) $(CXXFLAGS) -c $< -o $@

$(OBJ_DIR):
	mkdir -p $(OBJ_DIR)

$(RES_DIR):
	mkdir -p $(RES_DIR)

test: $(TARGET)
	./$(TARGET) --test

run: $(TARGET) | $(RES_DIR)
	./$(TARGET)

graficas:
	python3 generar_graficas.py

clean:
	rm -rf $(OBJ_DIR) $(TARGET)
