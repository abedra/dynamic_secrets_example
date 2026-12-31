.DEFAULT_GOAL := main

CONFIG_FILE ?= config.json
COMPOSE = CONFIG_FILE="$(abspath $(CONFIG_FILE))" docker compose -f docker/docker-compose.yml

.PHONY: main clean docker up vault postgres setup vault-setup run docker-run demo down test

main:
	cmake -S . -B build
	cmake --build build --parallel

clean:
	cmake -E rm -rf build

docker:
	$(COMPOSE) build app

up:
	$(COMPOSE) up -d --wait vault postgres

vault:
	$(COMPOSE) up -d --wait vault

postgres:
	$(COMPOSE) up -d --wait postgres

setup: vault-setup

vault-setup: up
	./vault/setup

run:
	$(COMPOSE) run --build --rm app

docker-run: run

demo: setup
	$(MAKE) run

down:
	$(COMPOSE) down

test:
	./script/test
