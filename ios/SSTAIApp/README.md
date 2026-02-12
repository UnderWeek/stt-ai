# SST-AI iOS App

iOS приложение для распознавания речи на базе Whisper AI с поддержкой русского и английского языков.

## Возможности

- 🎤 **Запись аудио** через микрофон
- 🤖 **Распознавание речи** через whisper.cpp
- 🌍 **Поддержка языков**: Русский, English, Auto-detect
- 📥 **Скачивание моделей** из HuggingFace
- 🎨 **Современный SwiftUI интерфейс**
- ⚡ **GPU ускорение** на устройствах (Metal)
- 💾 **Несколько моделей** - от tiny (31 MB) до large (2.9 GB)

## Требования

- **macOS** 13.0+ (для сборки)
- **Xcode** 15.0+
- **iOS** 16.1+ (для запуска)
- **CMake** 3.28.0+ (для сборки XCFramework)

## Инструкции по сборке

### 1. Клонировать репозиторий

```bash
git clone <your-repo>
cd sst-ai
git submodule update --init --recursive
```

### 2. Собрать XCFramework

Перед открытием Xcode проекта, необходимо собрать whisper.xcframework:

```bash
cd third_party/whisper.cpp
./build-xcframework.sh
```

Это займет ~20-30 минут. Результат будет в `third_party/whisper.cpp/build-apple/whisper.xcframework`.

### 3. Открыть проект в Xcode

```bash
open ios/SSTAIApp/SSTAIApp.xcodeproj
```

### 4. Настроить проект

В Xcode:

1. Выберите target **SSTAIApp**
2. Перейдите в **General** → **Frameworks, Libraries, and Embedded Content**
3. Нажмите **+** и добавьте `whisper.xcframework` из:
   ```
   ../../third_party/whisper.cpp/build-apple/whisper.xcframework
   ```
4. Установите **Embed & Sign**

### 5. Настроить Build Settings

1. В **Build Settings** найдите **Framework Search Paths**
2. Добавьте:
   ```
   $(PROJECT_DIR)/../../third_party/whisper.cpp/build-apple
   ```

### 6. Запустить приложение

1. Выберите симулятор (например, iPhone 15)
2. Нажмите **⌘R** (Product → Run)

## Использование

1. **Выбрать язык**: Russian / English / Auto
2. **Скачать модель**: Нажмите "View Models" и выберите модель (рекомендуется tiny-q5_1 или base)
3. **Записать аудио**: Нажмите "Start recording", говорите, затем "Stop recording"
4. **Транскрипция**: Приложение автоматически распознает речь после остановки записи

## Сборка для CI/CD

GitHub Actions автоматически собирает приложение при push в ветки `main` или `develop`.

Для локальной сборки через xcodebuild:

```bash
# Для симулятора
xcodebuild \
  -project ios/SSTAIApp/SSTAIApp.xcodeproj \
  -scheme SSTAIApp \
  -configuration Release \
  -sdk iphonesimulator \
  -destination 'platform=iOS Simulator,name=iPhone 15' \
  build

# Для устройства
xcodebuild \
  -project ios/SSTAIApp/SSTAIApp.xcodeproj \
  -scheme SSTAIApp \
  -configuration Release \
  -sdk iphoneos \
  -destination 'generic/platform=iOS' \
  CODE_SIGNING_ALLOWED=NO \
  CODE_SIGN_IDENTITY="" \
  build
```

## Модели

Приложение поддерживает загрузку моделей из HuggingFace. Рекомендуемые модели для iOS:

| Модель | Размер | Качество | Скорость |
|--------|--------|----------|----------|
| tiny-q5_1 | 31 MB | Базовое | Очень быстро |
| base | 142 MB | Хорошее | Быстро |
| base-q5_1 | 57 MB | Хорошее | Быстро |
| small-q5_1 | 181 MB | Отличное | Средне |

Для русского языка рекомендуется использовать **base** или **small** модели (не .en версии).

## Архитектура

```
SSTAIApp/
├── Bindings/
│   └── LibWhisper.swift       # Обёртка над whisper C++ API
├── Models/
│   ├── WhisperState.swift     # Состояние приложения
│   └── Model.swift            # Модель данных для скачивания
├── UI/
│   ├── ContentView.swift      # Главный экран
│   └── DownloadButton.swift   # Компонент скачивания моделей
└── Utils/
    ├── Recorder.swift         # Запись аудио
    └── RiffWaveUtils.swift    # Обработка WAV файлов
```

## Известные проблемы

### Ошибка "Framework not found whisper"

**Решение:** Убедитесь что:
1. XCFramework собран (`build-xcframework.sh` выполнен)
2. Framework добавлен в Xcode проект
3. Framework Search Paths настроен корректно

### Микрофон не работает в симуляторе

**Решение:** В симуляторе нужно разрешить доступ к микрофону:
- Simulator → IO → Microphone → выберите источник

### Медленная транскрипция в симуляторе

**Решение:** Симулятор использует CPU вместо GPU. Для лучшей производительности:
- Используйте маленькие модели (tiny, base)
- Тестируйте на реальном устройстве для GPU ускорения

### Ошибки code signing в CI

**Решение:** В CI используются флаги:
```bash
CODE_SIGNING_ALLOWED=NO CODE_SIGN_IDENTITY=""
```

Для установки на устройство требуется настройка code signing в Xcode.

## Производительность

### На симуляторе (CPU):
- tiny: ~0.5-1x realtime
- base: ~0.3-0.5x realtime
- small: ~0.1-0.2x realtime

### На устройстве (Metal GPU):
- tiny: ~2-4x realtime
- base: ~1-2x realtime
- small: ~0.5-1x realtime

*Время обработки зависит от устройства и длины аудио*

## Лицензия

Использует [whisper.cpp](https://github.com/ggerganov/whisper.cpp) под MIT лицензией.

## Поддержка

Для вопросов и багов создавайте issue в основном репозитории.
