PYTHON ?= .venv/bin/python
CLANG_FORMAT ?= $(shell xcrun --find clang-format 2>/dev/null || command -v clang-format)

YAML_FILES := *.yaml
CPP_FILES := components/tadiran/tadiran.cpp components/tadiran/tadiran.h components/tornado/tornado.cpp components/tornado/tornado.h

.PHONY: lint fmt ci build

lint:
	$(PYTHON) -m yamllint $(YAML_FILES)
	uvx ruff check

fmt:
	$(CLANG_FORMAT) -i $(CPP_FILES)
	uvx ruff format

ci: lint
	uv run esphome config test_components.yaml

build:
	uv run esphome compile test_components.yaml
