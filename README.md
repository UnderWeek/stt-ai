# SST-AI | Speech to Text

Кроссплатформенное приложение для распознавания речи на базе Whisper AI с поддержкой русского и английского языков.

## Платформы

### 🖥️ Desktop (Linux)

GUI приложение на C++ с использованием ImGui для визуального интерфейса.

**Возможности:**
- 🎤 Запись с микрофона (PortAudio)
- 🎨 Современный темный интерфейс (ImGui + SDL2 + OpenGL)
- 🔊 Визуализация уровня звука в реальном времени
- 🌍 Выбор языка: Русский, English, Auto-detect
- 📋 Копирование текста в буфер обмена
- 🔥 Быстрая работа на CPU/GPU

**Технологии:**
- whisper.cpp (распознавание речи)
- ImGui (GUI)
- SDL2 + OpenGL (рендеринг)
- PortAudio (запись аудио)
- CMake (сборка)

#### Сборка Desktop

```bash
# Клонировать репозиторий
git clone <your-repo>
cd sst-ai
git submodule update --init --recursive

# Создать build директорию
mkdir -p build && cd build

# Настроить CMake
cmake ..

# Собрать
make -j$(nproc)

# Запустить
./sst-ai
```

**Требования:**
- CMake 3.14+
- C++17 compiler (GCC, Clang)
- SDL2, PortAudio, OpenGL

---

### 📱 iOS

Нативное iOS приложение с SwiftUI интерфейсом.

**Возможности:**
- 🎤 Запись аудио через микрофон
- 🤖 Распознавание речи через whisper.cpp
- 🌍 Поддержка языков: Русский, English, Auto-detect
- 📥 Скачивание моделей из HuggingFace
- 🎨 Современный SwiftUI интерфейс
- ⚡ GPU ускорение (Metal)
- 💾 Несколько размеров моделей

**Технологии:**
- Swift + SwiftUI
- whisper.cpp (XCFramework)
- AVFoundation (аудио)
- Metal (GPU ускорение)

#### Быстрый старт iOS

```bash
# 1. Собрать XCFramework
cd third_party/whisper.cpp
./build-xcframework.sh

# 2. Открыть проект в Xcode
open ios/SSTAIApp/SSTAIApp.xcodeproj
```

**Подробная инструкция:** [ios/SSTAIApp/README.md](ios/SSTAIApp/README.md)

**Требования:**
- macOS 13.0+
- Xcode 15.0+
- iOS 16.1+ (для запуска)
- CMake 3.28.0+

---

## Архитектура

```
sst-ai/
├── src/                    # Desktop C++ код
│   └── main.cpp
├── ios/                    # iOS приложение
│   ├── overlay/            # Кастомные Swift обёртки
│   └── SSTAIApp/           # iOS Xcode проект
├── models/                 # Whisper модели (ggml-base.bin)
├── third_party/            # Зависимости
│   ├── whisper.cpp/        # Whisper C++ библиотека
│   └── imgui/              # ImGui библиотека
├── build/                  # Desktop сборка
├── CMakeLists.txt          # Desktop build config
└── .github/workflows/      # CI/CD
    └── ios-build.yml       # iOS GitHub Actions
```

---

## Модели

Приложение использует модели Whisper от OpenAI в формате GGML.

### Рекомендуемые модели

| Модель | Размер | Качество | Применение |
|--------|--------|----------|------------|
| tiny | 75 MB | Базовое | Быстрые тесты |
| tiny-q5_1 | 31 MB | Базовое | iOS, ограниченные ресурсы |
| base | 142 MB | Хорошее | Desktop, iOS |
| base-q5_1 | 57 MB | Хорошее | iOS с балансом размер/качество |
| small | 466 MB | Отличное | Desktop, высокое качество |
| small-q5_1 | 181 MB | Отличное | iOS, высокое качество |

**Важно для русского языка:** Используйте модели **без** `.en` суффикса (например, `base`, а не `base.en`).

### Скачивание моделей

**Desktop:**
```bash
# Скачать base модель в директорию models/
curl -L "https://huggingface.co/ggerganov/whisper.cpp/resolve/main/ggml-base.bin" \
  -o models/ggml-base.bin
```

**iOS:**
Используйте встроенный UI "View Models" в приложении для скачивания.

---

## GitHub Actions CI/CD

### iOS Build

Автоматическая сборка iOS приложения при push в `main` или `develop`:

```yaml
Workflow: .github/workflows/ios-build.yml

Jobs:
  1. build-xcframework   # Сборка whisper.xcframework (~30 мин)
  2. build-ios-app       # Сборка iOS приложения (Debug + Release)

Artifacts:
  - whisper-xcframework
  - SSTAIApp-iphoneos-Release.zip
  - SSTAIApp-simulator-Release.zip
```

Для ручного запуска:
- GitHub → Actions → iOS App Build → Run workflow

---

## Производительность

### Desktop (AMD Ryzen / Intel i5+)
- tiny: ~5-10x realtime
- base: ~2-5x realtime
- small: ~1-2x realtime

### iOS Simulator (CPU only)
- tiny: ~0.5-1x realtime
- base: ~0.3-0.5x realtime

### iOS Device (Metal GPU)
- tiny: ~2-4x realtime
- base: ~1-2x realtime
- small: ~0.5-1x realtime

---

## Языковая поддержка

- 🇷🇺 **Русский** - полная поддержка
- 🇬🇧 **Английский** - полная поддержка
- 🌐 **Auto-detect** - автоопределение языка
- 🌍 Другие языки поддерживаются через whisper.cpp (99+ языков)

---

## Разработка

### Структура проекта

**Desktop:**
- `src/main.cpp` - основной код
- `CMakeLists.txt` - конфигурация сборки

**iOS:**
- `ios/SSTAIApp/SSTAIApp/` - код приложения
  - `Bindings/LibWhisper.swift` - C++ обёртка
  - `Models/WhisperState.swift` - состояние приложения
  - `UI/ContentView.swift` - главный экран
  - `Utils/Recorder.swift` - запись аудио

### Зависимости

**Субмодули:**
- `third_party/whisper.cpp` - Whisper C++ библиотека
- `third_party/imgui` - Dear ImGui

**Системные (Desktop):**
- SDL2, PortAudio, OpenGL
- Устанавливаются через package manager (apt, brew, etc.)

**iOS:**
- Встроенные фреймворки (AVFoundation, Metal)

---

## Известные проблемы

### Desktop
- **Модель не найдена:** Убедитесь что `models/ggml-base.bin` существует
- **Нет звука:** Проверьте права доступа к микрофону

### iOS
- **Framework not found:** Запустите `build-xcframework.sh` перед открытием Xcode
- **Медленная транскрипция:** Используйте реальное устройство для GPU ускорения
- **Code signing:** В CI используется `CODE_SIGNING_ALLOWED=NO`

---

## Лицензия

Использует следующие библиотеки:
- [whisper.cpp](https://github.com/ggerganov/whisper.cpp) - MIT License
- [Dear ImGui](https://github.com/ocornut/imgui) - MIT License

---

## Поддержка

Для вопросов и багов создавайте [GitHub Issue](../../issues).

## Roadmap

- [ ] Android версия
- [ ] macOS нативное приложение
- [ ] Потоковая транскрипция
- [ ] Экспорт в различные форматы
- [ ] Поддержка больше языков

---

Made with ❤️ using Whisper AI
