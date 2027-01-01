# Phos2D

**[English](README.md) | [Русский](README.ru.md)**

[![License](https://img.shields.io/badge/License-MIT--0-blue.svg)](LICENSE)
[![Godot](https://img.shields.io/badge/Godot-4.8%2B-478cbf.svg)](https://godotengine.org/download/)
[![Vulkan](https://img.shields.io/badge/Vulkan-1.0%20Core%20%2F%20GLSL%20450-8a2be2.svg)](#)
[![C23](https://img.shields.io/badge/C23-unity%20build-555555.svg)](#сборка-из-исходников)
[![Release](https://img.shields.io/github/v/release/vovawees/Phos2D)](https://github.com/vovawees/Phos2D/releases)

**2D-свет в реальном времени для Godot 4.8: точные аналитические полярные
тени, витражное стекло по Беру–Ламберту и глобальное освещение Radiance
Cascades — в чистом C23 GDExtension (Vulkan 1.0+, ноль зависимостей).**

![Phos2D — демо подземелья](docs/media/hero_dungeon.png)

*Настоящий скриншот, Intel HD 530 iGPU: 11 hero-источников, вращающиеся
прожекторы, витражи, 48 крутящихся окклюдеров, 4 каскада GI.*

## Ключевые возможности

- **2048 точных аналитических полярных лучей** на hero-источник (до 64):
  примитивы круг / OBB / капсула проверяются аналитически — никакой
  «лесенки» SDF на теневом пути.
- **Витражное стекло по Беру–Ламберту**: точное пропускание по хорде
  `exp(-σ · chord)`, перекрывающиеся панели складываются корректно.
- **Мягкие тени с ужесточением у контакта**: доказуемо точная 1-fetch
  гауссова CDF Боулинга (2009, макс. ошибка `0.068 LSB`) + автоматический
  парный `textureGather` PCF-фолбэк на скользящих углах и тонких щелях.
- **GI Radiance Cascades**: 4 каскада, питание — до **2000 эмиссивных
  искр** (макс. 4096) почти бесплатно (см. бенчмарк `mode=1` ниже).
- **Тонмаппинг ACES / AgX Soft / Reinhard / Linear**, rim subsurface,
  сглаженный шов плитки, треугольный PDF-дизер.
- **Бюджет для мобильных**: `< 32 KB` shared memory в худшем шейдере
  (29 472 B), `mediump` в GI, только Vulkan 1.0 core / GLSL 450.

## Быстрый старт — drop-in установка (3 шага)

1. Скачайте zip из [последнего релиза](https://github.com/vovawees/Phos2D/releases).
2. Распакуйте и скопируйте папку **`addons/`** (при желании и `examples/`)
   в корень своего проекта Godot. Всё самодостаточно внутри
   `addons/phos2d/`: `.gdextension`, бинарник, `PhosView`, шейдер вида,
   `LICENSE`. Собирать ничего не нужно.
3. Добавьте узел **`PhosWorld2D`** и дочерний **`PhosView`** (его свойство
   `world` само найдёт соседний `PhosWorld2D`). Настройте в инспекторе —
   или управляйте из кода:

```gdscript
var world := $PhosWorld2D
world.clear_scene()
world.add_occluder(256, 6, 256, 6, PhosWorld2D.SHAPE_BOX, 0, 0, 0, 0, true)  # стена
world.add_glass_box(256, 144, 6, 28, 0.90, 0.45, 0.05, 1.0)                   # витраж
world.add_hero_light(110, 144, 260, 5.0, 1.8, 0.9, 0.35, 0.0, 0.0,
    PhosWorld2D.ANIM_FLICKER)                                                # факел
world.add_spark(110, 144, 3.5, 1.0, 0.5, 0.15, 0, 0, PhosWorld2D.ANIM_FLICKER)
world.tonemap_mode = PhosWorld2D.TONEMAP_AGX
```

Требования: **Godot 4.8, рендерер Forward+** (Vulkan 1.0+,
`RenderingDevice`). Откройте проект в редакторе один раз, чтобы import-скан
зарегистрировал `PhosWorld2D`/`PhosView` (только CLI:
`godot --headless --path . --import`).

![2000 искр, питающих GI](docs/media/sparks_2000.png)
![Отладочный вид SDF](docs/media/sdf_debug.png)

## Бенчмарки против ванильного Godot `PointLight2D`

Замерено 2027-01-01 скриптом `./tools/bench.sh` (медианы посекундных строк,
первая прогревочная отброшена): **Intel HD Graphics 530 (SKL GT2, 24 EU)**,
Mesa 26.3.3, Godot 4.8.stable, **окно 1920×1080, vsync выкл.**, световые
буферы Phos2D — 1280×720. Базовая линия: 11× `PointLight2D` PCF13 +
57 окклюдеров (`tests/vanilla_cmp/`) — без GI, стекла и subsurface.

| Сцена | FPS | GPU tot | sdf | gi | pol | dir | CPU pack |
|---|---:|---:|---:|---:|---:|---:|---:|
| Vanilla PointLight2D PCF13 | **22** | n/a | – | – | – | – | – |
| Phos2D mode=0 (11 hero + 48 dyn + 4 стекла + GI + subsurf) | **100** | 6.38 ms | 0.71 | 1.13 | 0.26 | 4.05 | 0.04 ms |
| Phos2D mode=1 (+2000 искр) | **98.5** | 6.68 ms | 0.73 | 1.13 | 0.22 | 4.29 | 0.12 ms |
| Phos2D max stress (64 hero + 256 dyn + 2000 искр) | **62** | 12.65 ms | 2.04 | 1.23 | 2.17 | 7.15 | 0.13 ms |
| Phos2D paused (простой) | 284 | **0.000 ms** | – | – | – | – | **0.001 ms** |

Матрица Vanilla vs Phos2D (тот же прогон; env-ручки в `tests/vanilla_cmp/`):

| Вариант | FPS | Комментарий |
|---|---:|---|
| Vanilla, тени **OFF**, 11 ламп, 57 окклюдеров | 79 | нижняя граница — всё равно медленнее Phos2D mode=0 со всем включённым |
| Vanilla PCF5, 11 ламп | 33 | 5-tap фильтр |
| Vanilla PCF13, 11 ламп | 22 | 13-tap фильтр |
| Vanilla PCF13, 32 лампы | 17 | масштабирование |
| Vanilla PCF13, 64 лампы | 16 | против stress-пресета Phos2D (64 hero): **62 FPS** |
| Phos2D mode=0, GI OFF (ablation) | 111 | RC GI стоит ≈1.2 ms |
| Phos2D mode=0, polar OFF (ablation) | 159 | аналитические тени + затенённый direct ≈4 ms |

### На Android (проверено на устройстве)

Samsung Galaxy SM-A165F (MediaTek MT6789 / Helio G99, **Mali-G57 MC2**,
Android 17, Vulkan 1.3.303, `SLM=32KB`, tier `BALANCED_IGPU`, все
storage-форматы поддерживаются), ландшафтный viewport 1560×720
(expand-stretch), световые буферы Phos2D — 1280×720. Один последовательный
прогон через `tests/bench_android/` (9 с на сценарий, сэмплы кадров
2–8 с, порядок от холодных к горячим; поздние сценарии уже могут
чувствовать троттлинг). Средний FPS ниже `1000/GPU`: мобильный
презентационный путь (композитор, пейсинг 90 Гц) стоит дороже сырых
GPU-таймстемпов.

| Сценарий | ср. FPS | p1% low | GPU tot | CPU pack |
|---|---:|---:|---:|---:|
| Vanilla PCF13, 11 ламп | 9.6 | 9.4 | n/a | – |
| Vanilla PCF5, 11 ламп | 13.5 | 13.5 | n/a | – |
| Vanilla PCF13, 64 лампы | 9.2 | 8.7 | n/a | – |
| Phos2D mode=0 (11 hero + GI + стекло) | **29.7** | 22.5 | 13.82 ms | 0.29 ms |
| Phos2D mode=1 (+2000 искр) | **30.0** | 30.0 | 13.10 ms | 0.48 ms |
| Phos2D stress (64 hero + 256 dyn + 2000 искр) | **22.6** | 22.0 | 31.71 ms | 2.38 ms |
| Phos2D paused | – | – | (stale) | **0.003 ms** |

![Phos2D mode=1 на Android (Mali-G57)](docs/media/android_phos_mode1.png)

Микро-разбивка прямого света (`PHOS_BENCH_FLAGS`, GPU `dir`, мс):
write-only **0.46** → flat без теней **1.25** → 1-tap hard **2.94** →
без стекла **3.64** → полная CDF Боулинга + PCF-фолбэк **4.49**.
Аналитическая мягкая тень стоит +1.55 ms против жёсткой 1-tap — и полностью
заменяет 13-tap PCF.

![Vanilla против Phos2D](docs/media/vanilla_vs_phos2d.png)
![Сравнение тонмаппингов](docs/media/tonemap_compare.png)

*История оптимизаций (тот же iGPU, прошлая серия в §7
[`AI_AGENT_BRIEF.md`](AI_AGENT_BRIEF.md)): база M14 ~80–86 FPS →
P6 116 FPS → P10 (2 прохода + CDF Боулинга) 132 FPS →
P11 (+SDF view pack, `mediump` GI) 128–133 FPS, mode=1 на 125–130 FPS.*

## Настройки инспектора и публичный API

Пайплайн: `view_mode` (0–9 отладочных видов), `paused`, `gi_enabled`,
`polar_enabled`, `direct_enabled`, `gi_interleave`, `auto_device_profile`
(на дискретных GPU GI-interleave отключается автоматически),
`cursor_follows_mouse`. Визуал: `tonemap_mode`, `exposure`, `gi_intensity`,
`emit_intensity`, `ao_strength`, `subsurf_strength`, `glass_tint_boost`,
`dither_strength`, `tile_size`, `vignette`, `wall_ambient`, `floor_color_a/b`.
Камера: `zoom_value`.

Константы: `SHAPE_CIRCLE=0`, `SHAPE_BOX=1`, `SHAPE_CAPSULE=2`;
`ANIM_NONE/FLICKER/PULSE/NEON/SWEEP=0..4`;
`TONEMAP_ACES/AGX/REINHARD/LINEAR=0..3`; лимиты `MAX_HERO_LIGHTS=64`,
`MAX_SPARKS=4096`, `MAX_OCCLUDERS=512`.

Методы: `clear_scene()`, `rebuild_demo(mode)`,
`add_hero_light(x,y,cutoff,emit_r,r,g,b,angle,cone_half,anim)`,
`set_hero_light(idx, ...)`,
`add_spark(x,y,emit_r,r,g,b,vx,vy,anim)`,
`add_occluder(x,y,sx,sy,shape,angle,spin,vx,vy,is_static)`,
`add_glass_box(x,y,sx,sy,absorb_r,absorb_g,absorb_b,alpha)`,
`set_camera(x,y,zoom)`, `set_cursor_world(x,y)`, `set_mode(m)`, `set_dbg_flags(f)`,
геттеры текстур (`get_direct_texture()`, `get_gi_texture()`, …) и телеметрия
(`get_gpu_prof_str()`, `get_cpu_pack_ms()`, `get_rc_skipped()`, …).
Единицы мира — пиксели фиксированного мира 512×288. Полный справочник:
[`AI_AGENT_BRIEF.md`](AI_AGENT_BRIEF.md) §5.

## Архитектура

```mermaid
flowchart LR
    subgraph A["Ветка A — SDF + Radiance Cascades GI"]
        A1["Штамповка SDF<br/>stat / glass / dyn"] --> A2["sdf_view_pack<br/>RG16 occ+glass"]
        E1["e_field_quads<br/>256×144 искры"] --> A3["sdf_gi_pack EDT"]
        A2 --> A3
        A3 --> A4["rc_trace_merge<br/>4 каскада k=3..0"]
        A4 --> A5["gi_resolve_smooth<br/>128×72"]
    end
    subgraph B["Ветка B — Аналитич. полярные тени + direct"]
        B1["polar_stat_bake<br/>(только статика)"] --> B2["polar_atlas_analytic<br/>2048 лучей × hero"]
        B3["динамич. окклюдеры"] --> B2
        B2 --> B4["Проход A: polar_half_classify<br/>640×360 + маска краёв"]
        B4 --> B5["Проход B: polar_resolve_edge<br/>CDF Боулинга / textureGather PCF"]
    end
    A2 --> V["Композит phos_m6_view<br/>ACES / AgX / Reinhard / Linear"]
    A5 --> V
    B5 --> V
```

Две независимые ветки RenderGraph (без ложных зависимостей — дискретный GPU
может выполнять их параллельно). Разбивка ветки B на два прохода делает
1-fetch CDF Боулинга дешёвой: внутренние пиксели тени не перепроверяют,
а краевые вычисляют аналитическую CDF ровно один раз.

## 🤖 Готовность к ИИ-агентам

Прикрепите **[`AI_AGENT_BRIEF.md`](AI_AGENT_BRIEF.md)** любому ИИ-агенту —
в этом одном файле вся архитектура, API, карта файлов, константы, карты
биндингов, проверенные бенчмарки и «кладбище» уже опровергнутых подходов
(§8): агент сразу понимает проект целиком.

## Сборка из исходников

```sh
export GODOT_BIN=/path/to/Godot_v4.8-stable_linux.x86_64
# Дамп ABI Godot 4.8 в third_party/ (один раз или после апгрейда Godot):
godot --headless --dump-extension-api && godot --headless --dump-gdextension-interface
cp extension_api.json gdextension_interface.h third_party/
python3 tools/gen_bindings.py        # → src/generated/phos_gd_gen.h
./build/build_linux.sh               # переносимый -march=x86-64-v2 (локально: PHOS_MARCH=x86-64-v3)
./tests/smoke_test.sh                # spirv-val + 0 предупреждений + загрузка + простой
./tools/bench.sh                     # таблица бенчмарков → dist/
```

Windows: `build/build_windows.sh` (кросс MinGW-w64) или
`build/build_win_clang.ps1` (LLVM-MinGW под Windows).
Android (arm64): `ANDROID_NDK_HOME=... ./build/build_android.sh`.
Релизный zip: `./tools/package_release.sh 0.1.0`. Подробнее: [CONTRIBUTING](CONTRIBUTING.md).

### Статус платформ (честно)

| Платформа | Статус |
|---|---|
| Linux x86_64 | **Собран и проверен** (эта машина, Godot 4.8, Intel HD 530) |
| Windows x86_64 | DLL в релизном zip, собран MinGW-w64 GCC, проверены линк и экспорты; **запуск на Windows-железе ещё не тестировался** |
| Android arm64 | **Собран и проверен на устройстве** (Galaxy SM-A165F / Mali-G57; бенч выше). Бинарник включён в релизный zip |

## Примеры и тесты

- `examples/dungeon_showcase/` — главное интерактивное демо (клавиши `1–0` —
  виды, `T` — тонмаппинг, `[ ]` — экспозиция, `F1–F6` — тумблеры,
  `SPACE` — пауза, `WASD` + колесо).
- `examples/custom_level_api/` — минимальный уровень целиком из GDScript.
- `examples/stress_test/` — пресеты на клавишах `1/2/3`: 11 hero,
  +2000 искр, max stress (64 hero + 256 dyn + 2000 искр).
- `tests/vanilla_cmp/` — базовая сцена ванильного `PointLight2D` PCF13.
- `tests/smoke_test.sh` / `tools/bench.sh` — смоук-тест и бенчмарк.

## Roadmap

API удаления по хэндлам + вспомогательные узлы `PhosLight2D`/`PhosOccluder2D`;
пайплайн альбедо спрайтов/TileMap (свет на произвольных текстурах,
опциональные нормали); фолбэки для древних мобильных GPU (`rgba8`-tiers,
варианты `<16 KB` SLM); opt-in tier `B10G11R11` для 4K/моб.; отделение
разрешения мира от камеры (любое соотношение сторон); PSO-кэш против
рывков первого кадра. См. бриф §9.

## Лицензия

[MIT-0](LICENSE) — используйте где угодно, указание авторства не требуется.
