# VehFlowPlus 1.5 (reescrita em C++) - Estágio 1

Idiomas: [English](../README.md) | **Português** | [Русский](README.ru.md) | [Bahasa Indonesia](README.id.md)

Reescrita do mod VehFlow+ (código perdido). Estágio 1 = empurrar moto (animações, IK das mãos, INI, `VehFlowPlus.log`). Carros, desvirar, correr, bicicleta e compatibilidade vêm nos próximos estágios.

## Instalação
1. Tire o antigo `libVehFlow+64.so` da pasta `mods/` (não rode os dois).
2. Coloque `libVehFlowPlus64.so` em `mods/` e `configs/VehFlow+.ini` na pasta `configs/` do jogo.
3. Agache ao lado de uma moto parada (lado esquerdo) para pegar / soltar. Analógico: frente / trás / virar. Apertar o botão de entrar cancela a animação e entra na moto.

## Compilação
GitHub Actions (`.github/workflows/build.yml`) com ndk-build, arm64-v8a. Requer libGTASA 2.10 64 bits (o mod se desativa em outra versão e registra o motivo no log).

Licença MIT.
