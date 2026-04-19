CXX := g++
CXXFLAGS := -std=c++11 -O3 -DNDEBUG
LDFLAGS := -lsdsl -ldivsufsort -ldivsufsort64

SRC := practica.cpp generar.cpp
BIN := practica

all: $(BIN)

$(BIN): $(SRC)
	$(CXX) $(CXXFLAGS) $(SRC) -o $(BIN) $(LDFLAGS)

clean:
	rm -f $(BIN)
	rm -f resultados.csv
	rm -f grafico_memoria.pdf grafico_memoria.png
	rm -f grafico_tiempo.pdf grafico_tiempo.png
	rm -f figuras_practica.tex
	rm -rf data

.PHONY: all clean
