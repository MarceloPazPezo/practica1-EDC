# Práctica: Sumas Parciales con `sdsl-lite` (C++11)

Este proyecto implementa sumas parciales para secuencias de enteros positivos usando tres estructuras de `sdsl-lite`:

- `bit_vector` + `rank_support_v` + `select_support_mcl`
- `rrr_vector` + `rank_support_rrr` + `select_support_rrr`
- `sd_vector` + `rank_support_sd` + `select_support_sd`

El ejecutable principal es `practica` y soporta tres modos: `demo`, `generate` y `run`.

## Requerimientos

- `g++` con soporte para C++11
- `sdsl-lite`
- `libdivsufsort`
- `libdivsufsort64`
- Python 3 para generar gráficos

## Compilación

Desde esta carpeta:

```bash
make
```

Alternativa manual:

```bash
g++ -std=c++11 -O3 -DNDEBUG practica.cpp generar.cpp -o practica -lsdsl -ldivsufsort -ldivsufsort64
```

Si necesitas incluir los headers desde una copia local de `sdsl-lite`, puedes compilar manualmente así:

```bash
g++ -std=c++11 -O3 -DNDEBUG -I ../../sdsl-lite/include practica.cpp generar.cpp -o practica -lsdsl -ldivsufsort -ldivsufsort64
```

## Uso

### 1) Demo

Muestra un ejemplo pequeño paso a paso con el arreglo `[2,4,1,1]`.

```bash
./practica demo
./practica demo 10000 --i 3
```

- `10000`: cantidad de consultas para la medición.
- `--i 3`: índice a revisar en detalle.

### 2) Generate

Genera archivos de entrada con tamaños `2^i`.

```bash
./practica generate data 6 10 1 100
```

- `data`: carpeta de salida
- `6 10`: exponentes mínimo y máximo
- `1 100`: rango de valores aleatorios

Nota: si quieres observar mejor el comportamiento de `sd_vector`, conviene usar rangos altos, por ejemplo `90 100`, porque la codificación unaria genera muchos `0` y pocos `1`.

### 3) Run

Ejecuta el benchmark sobre todos los `.txt` de una carpeta, muestra una tabla en pantalla y además guarda `resultados.csv`.

```bash
./practica run data
./practica run data 10000
./practica run data 10000 --out mi_resultado.csv
```

El CSV contiene estas columnas:

`file,n,structure,size_mb,avg_sum_us`

## Gráficos con Python

### 1) Instalar dependencias

En Ubuntu conviene usar entorno virtual:

```bash
python3 -m venv .venv
source .venv/bin/activate
python -m pip install --upgrade pip
python -m pip install matplotlib
```

### 2) Generar gráficos

```bash
python graficar_resultados.py
```

Archivos generados:

- `grafico_memoria.pdf`
- `grafico_tiempo.pdf`
- `grafico_memoria.png`
- `grafico_tiempo.png`
- `figuras_practica.tex`

Para salir del entorno virtual:

```bash
deactivate
```
