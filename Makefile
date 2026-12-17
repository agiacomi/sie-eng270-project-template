# Makefile: "make" redoes everything (data, C program, experiments, figures).
# Quick test: make FAST=--fast
# On Linux: python3; on Windows with the venv activated, use PYTHON=python
PYTHON ?= python3
CC ?= gcc
FAST ?=

all: data build experiments figures

data:
	$(PYTHON) src/prepare_data.py

build:
	mkdir -p bin
	$(CC) -O2 -Wall -Wextra -o bin/sir src/sir.c -lm

experiments: data build
	$(PYTHON) src/run_experiments.py $(FAST)

figures: experiments
	$(PYTHON) src/plot_experiments.py

clean:
	rm -f bin/sir bin/sir.exe results/*.csv results/*.png results/*.txt

.PHONY: all data build experiments figures clean