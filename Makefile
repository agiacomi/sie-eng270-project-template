# Makefile : "make" refait tout (données, programme C, expériences, figures).
# Test rapide : make RAPIDE=--rapide
# Sous Linux : python3 ; sous Windows avec le venv activé, mettre PYTHON=python
PYTHON ?= python3
CC ?= gcc
RAPIDE ?=

all: donnees compile experiences figures

donnees:
	$(PYTHON) src/prepare_data.py

compile:
	mkdir -p bin
	$(CC) -O2 -Wall -Wextra -o bin/sir src/sir.c -lm

experiences: compile
	$(PYTHON) src/run_experiments.py $(RAPIDE)

figures:
	$(PYTHON) src/plot_experiments.py

nettoyer:
	rm -f bin/sir bin/sir.exe results/*.csv results/*.png results/*.txt

.PHONY: all donnees compile experiences figures nettoyer