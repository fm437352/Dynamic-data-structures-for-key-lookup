
CXX = g++
CXXFLAGS = -std=c++17 -Wall -Wextra -O3

# Rutas
SRC1 = src/solucion1/main1.cpp
SRC2 = src/solucion2/main2.cpp
SRC3 = src/solucion3/main3.cpp

TARGET1 = bin/solucion1
TARGET2 = bin/solucion2
TARGET3 = bin/solucion3

# Parámetros por defecto
K ?= 32
REP ?= 100

all: $(TARGET1) $(TARGET2) $(TARGET3)

$(TARGET1): $(SRC1)
	mkdir -p bin
	$(CXX) $(CXXFLAGS) $(SRC1) -o $(TARGET1)

$(TARGET2): $(SRC2)
	mkdir -p bin
	$(CXX) $(CXXFLAGS) $(SRC2) -o $(TARGET2)

$(TARGET3): $(SRC3)
	mkdir -p bin
	$(CXX) $(CXXFLAGS) $(SRC3) -o $(TARGET3)

# Ejecutar Solución 1 (arreglo dinámico)
run1: $(TARGET1)
	@echo "ejecutando solución 1"
	./$(TARGET1)

# Ejecutar Solución 2 (lista circular doblemente enlazada)
run2: $(TARGET2)
	@echo "ejecutando solución 2"
	./$(TARGET2) $(K) $(REP)

# Ejecutar Solución 3 (árbol K-ario)
run3: $(TARGET3)
	@echo "ejecutando solución 3 (K=$(K), REP=$(REP))"
	./$(TARGET3) $(K) $(REP)

# Ejecutar todas las soluciones de forma secuencial
run_all: $(TARGET1) $(TARGET2) $(TARGET3)
	@echo "ejecutando solución 1"
	./$(TARGET1)
	@echo ""
	@echo "ejecutando solución 2"
	./$(TARGET2) $(K) $(REP)
	@echo ""
	@echo "ejecutando solución 3"
	./$(TARGET3) $(K) $(REP)

clean:
	rm -rf bin
