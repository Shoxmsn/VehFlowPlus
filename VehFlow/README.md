# VehFlowPlus 1.5 (C++ rewrite) - Stages 1, 2 & 3

Languages: **English** | [Português](docs/README.pt-BR.md) | [Русский](docs/README.ru.md) | [Bahasa Indonesia](docs/README.id.md)

**EN:** Complete rewrite of the lost VehFlow+ mod.
- **Stage 1**: Push motorcycle (animations, hand IK, INI config, `VehFlowPlus.log`)
- **Stage 2**: Push cars (double-tap to grab, walk to car, push with analog stick)
- **Stage 3**: Flip overturned cars (hold near flipped car, effort animation, physics)

**PT:** Reescrita completa do mod VehFlow+ (código perdido).
- **Estágio 1**: Empurrar moto (animações, IK das mãos, INI config, `VehFlowPlus.log`)
- **Estágio 2**: Empurrar carros (toque duplo para pegar, caminhar até o carro, empurrar com analógico)
- **Estágio 3**: Desvirar carros (segurar perto do carro virado, animação de esforço, física)

---

## Install / Instalar

1. Remove the old `libVehFlow+64.so` from `mods/` (do not run both).
   / Tire o antigo `libVehFlow+64.so` da pasta `mods/` (não rode os dois).
2. Put `libVehFlowPlus64.so` in `mods/`. Put `configs/VehFlow+.ini` in the game `configs/` folder.
   / Coloque `libVehFlowPlus64.so` em `mods/` e `configs/VehFlow+.ini` na pasta `configs/` do jogo.
3. **Controls / Controles:**
   - **Bike Push**: Crouch next to a parked bike (left side) to grab/release. Left stick: forward/back/steer.
     / Agache ao lado de uma moto parada (lado esquerdo) para pegar/soltar. Analógico: frente/trás/virar.
   - **Car Push**: Double-tap (tap twice quickly) near a car's front/rear bumper to grab. Walk to position, then hold forward on left stick to push. Double-tap again to release.
     / Toque duplo rápido perto do para-choque frontal/traseiro do carro para pegar. Caminhe até a posição e segure frente no analógico para empurrar. Toque duplo novamente para soltar.
   - **Car Flip**: Stand near an overturned car (wheels up) and hold the interact position. Character will perform flip effort animation. Car rights itself via physics.
     / Fique perto de um carro virado (rodas para cima) e segure a posição de interação. Personagem fará animação de esforço. O carro se vira sozinho pela física.

---

## Configuration / Configuração

Edit `configs/VehFlow+.ini` (bilingual EN/PT). All values have ranges and are validated at runtime.

### Main / Principal
| Key | Default | Range | Description |
|-----|---------|-------|-------------|
| `Enabled` | 1 | 0/1 | Master switch / Chave geral |
| `EnableCustomVehicles` | 1 | 0/1 | Allow custom vehicles with BikePush points / Permite veículos customizados |
| `EnableQuadbike` | 1 | 0/1 | Allow pushing quad bikes / Permite empurrar quadriciclos |
| `EnableLogs` | 1 | 0/1 | Write detailed log file / Grava log detalhado |
| `LogToFile` | 1 | 0/1 | Save `VehFlowPlus.log` / Salva `VehFlowPlus.log` |

### BikePush (Stage 1)
| Key | Default | Range | Description |
|-----|---------|-------|-------------|
| `Enabled` | 1 | 0/1 | Enable bike push / Ativa empurrar moto |
| `ReleaseAnimationMs` | 350 | 0-1500 | Release animation duration / Duração animação de soltar |
| `StartAnimationSpeed` | 0.6 | 0.3-1.5 | Grab animation speed / Velocidade animação de pegar |
| `PedForwardFromSeat` | -0.15 | -0.5 to 0.8 | Ped position offset / Offset posição do ped |
| `HandlebarDirection` | 1 | -1/1 | Handlebar turn direction / Direção do guidão |
| `IgnoreBikeWeight` | 0 | 0/1 | Ignore bike weight / Ignora peso da moto |
| `IgnoreGravity` | 1 | 0/1 | Ignore gravity on slopes / Ignora gravidade em subidas |
| `WorkWithEngineOff` | 1 | 0/1 | Wake parked bikes / Acorda motos estacionadas |

### Physics / Física (Bike)
| Key | Default | Range | Description |
|-----|---------|-------|-------------|
| `ForwardSpeedMultiplier` | 1.0 | 0.5-1.5 | Forward push speed / Velocidade empurrar frente |
| `ReverseSpeedMultiplier` | 1.0 | 0.5-1.5 | Reverse push speed / Velocidade empurrar trás |
| `WeightInfluence` | 1.4 | 0-2 | Weight/slope influence / Influência peso/subidas |
| `UphillResistance` | 1.0 | 0-2 | Uphill resistance / Resistência subida |
| `DownhillAssistance` | 1.0 | 0-2 | Downhill help / Ajuda descida |
| `SteeringSensitivity` | 1.0 | 0.5-1.5 | Steering speed / Velocidade de virar |

### Animation / Animação (Bike)
| Key | Default | Range | Description |
|-----|---------|-------|-------------|
| `EnableHandIK` | 1 | 0/1 | Hands follow handlebars / Mãos seguem guidão |
| `FixShoulders` | 1 | 0/1 | Fix shoulder bending / Corrige ombros |
| `FixPedShadow` | 1 | 0/1 | Fix shadow while pushing / Corrige sombra |

### Controls / Controles
| Key | Default | Range | Description |
|-----|---------|-------|-------------|
| `AnalogDeadzone` | 0.20 | 0.05-0.45 | Stick dead zone / Zona morta analógico |

### CarPush (Stage 2)
| Key | Default | Range | Description |
|-----|---------|-------|-------------|
| `EnableCarPush` | 1 | 0/1 | Enable car push / Ativa empurrar carro |
| `MaxFrontDistance` | 5.0 | 0.5-6.0 | Max grab distance front / Distância máx. frente |
| `MaxRearDistance` | 5.0 | 0.5-6.0 | Max grab distance rear / Distância máx. trás |
| `IgnoreCarWeight` | 1 | 0/1 | Ignore car weight / Ignora peso do carro |
| `CarSpeedMultiplier` | 1.0 | 0.5-1.5 | Push speed multiplier / Multiplicador velocidade |
| `ApproachSpeedMultiplier` | 0.6 | 0.6-1.5 | Walk to car speed / Velocidade caminhada |
| `DoubleTapWindowMs` | 450 | 250-750 | Double-tap window / Janela toque duplo |
| `MaxPushMass` | 0 | 0-50000 | Max car mass (0=unlimited) / Massa máx. (0=sem limite) |
| `ReleaseCooldownMs` | 350 | 150-1000 | Release cooldown / Cooldown soltar |
| `ApproachTimeoutSeconds` | 18 | 5-40 | Max walk time / Tempo máx. caminhada |
| `PushWarmupMs` | 650 | 0-1500 | Delay before force starts / Atraso antes da força |

### CarFlip (Stage 3)
| Key | Default | Range | Description |
|-----|---------|-------|-------------|
| `EnableCarFlip` | 1 | 0/1 | Enable car flip / Ativa desvirar carro |
| `IgnoreFlipWeight` | 1 | 0/1 | Ignore weight for flip / Ignora peso no desvirar |
| `FlipDurationSeconds` | 0 | 0-8 | Flip effort time (0=auto) / Tempo esforço (0=auto) |
| `FlipSpeedMultiplier` | 1.0 | 0.75-1.5 | Flip animation speed / Velocidade animação |

---

## Build / Compilar

### GitHub Actions (Recommended)
Push to GitHub with the `.github/workflows/build.yml` - it builds `libVehFlowPlus64.so` for **arm64-v8a** automatically on every push/tag.

**Artifacts**: Download `libVehFlowPlus64.so` from Actions artifacts or Releases.

### Local Build (Linux/macOS with NDK)
```bash
cd VehFlow
# Requires Android NDK r25+
ndk-build NDK_PROJECT_PATH=. APP_BUILD_SCRIPT=./Android.mk \
  NDK_APPLICATION_MK=./Application.mk \
  APP_ABI=arm64-v8a \
  APP_PLATFORM=android-24 \
  -j$(nproc)
# Output: libs/arm64-v8a/libVehFlowPlus64.so
```

### Build Package
Download `VehFlow_build_package.zip` - contains all source files ready for GitHub Actions or local build.

---

## Requirements / Requisitos

- **GTA SA 2.10** (64-bit / arm64-v8a) - `com.rockstargames.gtasa`
- **AML** (Auto Mod Loader) installed in game
- **Fastman92 Limit Adjuster** (recommended) - provides `com.fastman92.main_activity_launcher.MainActivity`
- **Android 7.0+** (API 24+)
- **KernelSU / Magisk** (for test system, not for mod itself)

---

## Logs

Mod writes detailed log to `VehFlowPlus.log` in (priority order):
1. `/storage/emulated/0/Android_unprotected/data/com.rockstargames.gtasa/configs/VehFlowPlus.log`
2. `/storage/emulated/0/Android/data/com.rockstargames.gtasa/files/VehFlowPlus.log`
3. `/sdcard/VehFlowPlus.log`

Send this file when reporting issues.

---

## License

MIT License - see `LICENSE` file.

---

## Credits

- Original **BikePush** by unknown author (ARM32 source)
- **VehFlow+** 0.64 reverse engineered behavior
- **AML** by RusJ (mod loader)
- **inicpp** / **stb_sprintf** / **scopeguard** (third-party headers)