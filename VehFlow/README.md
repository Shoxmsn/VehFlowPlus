# VehFlowPlus 1.5 (C++ rewrite) - Stage 1 / Estagio 1

Languages: **English** | [Português](docs/README.pt-BR.md) | [Русский](docs/README.ru.md) | [Bahasa Indonesia](docs/README.id.md)

**EN:** Rewrite of the lost VehFlow+ mod. Stage 1 = push the motorcycle (animations, hand IK, INI, `VehFlowPlus.log`). Cars, flip, running, bicycles and compatibility come in the next stages.
**PT:** Reescrita do mod VehFlow+ (codigo perdido). Estagio 1 = empurrar moto (animacoes, IK das maos, INI, `VehFlowPlus.log`). Carros, desvirar, correr, bicicleta e compatibilidade vem nos proximos estagios.

## Install / Instalar
1. Remove the old `libVehFlow+64.so` from `mods/` (do not run both). / Tire o antigo `libVehFlow+64.so` da pasta `mods/` (nao rode os dois).
2. Put `libVehFlowPlus64.so` in `mods/`. Put `configs/VehFlow+.ini` in the game `configs/` folder. / Coloque `libVehFlowPlus64.so` em `mods/` e `configs/VehFlow+.ini` na pasta `configs/` do jogo.
3. Crouch next to a parked bike (on its left side) to grab / release it. Left stick: forward / back / steer. / Agache ao lado de uma moto parada (lado esquerdo) para pegar / soltar. Analogico: frente / tras / virar.

## Build
GitHub Actions (`.github/workflows/build.yml`) with ndk-build, arm64-v8a. Needs libGTASA 2.10 64-bit (the mod disables itself on another version and logs why).

MIT License.
