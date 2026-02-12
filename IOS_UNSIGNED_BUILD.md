# iOS Unsigned Build — Подпись через esign

## Быстрый старт

1. **Push в GitHub**
2. **Скачать unsigned .ipa** из GitHub Actions
3. **Подписать через esign**
4. **Установить на iPhone**

---

## 1. Push в GitHub

### Вариант A: HTTPS

```bash
cd ~/sst-ai
git push -u origin main --recurse-submodules=on-demand
```

При запросе пароля используй **Personal Access Token**:
- https://github.com/settings/tokens → Generate new token
- Права: `repo`

### Вариант B: SSH (рекомендуется)

```bash
# Сгенерировать SSH ключ (если нет)
ssh-keygen -t ed25519 -C "твой-email@example.com"

# Добавить на GitHub
cat ~/.ssh/id_ed25519.pub
# Скопируй и добавь: Settings → SSH and GPG keys → New SSH key

# Поменять remote на SSH
git remote set-url origin git@github.com:UnderWeek/sst-ai.git

# Push
git push -u origin main --recurse-submodules=on-demand
```

---

## 2. Запуск сборки на GitHub

### Автоматически:
После push → GitHub Actions запустится автоматически

### Вручную:
1. https://github.com/UnderWeek/sst-ai/actions
2. **Build iOS App** → **Run workflow**

**Время сборки:** ~10-15 минут

---

## 3. Скачать unsigned .ipa

1. Зайди в успешный workflow run
2. Artifacts → **SST-AI-iOS-unsigned**
3. Скачай .zip → распакуй → получишь `SST-AI-unsigned.ipa`

---

## 4. Подписать через esign

### На Mac:

1. Открой **esign** (или **ESign** GUI)
2. Drag & drop `SST-AI-unsigned.ipa`
3. Выбери сертификат (можно бесплатный Apple ID сертификат)
4. Sign → получишь `SST-AI-signed.ipa`

### На Windows/Linux (esign CLI):

```bash
# Пример (зависит от версии esign)
esign sign -i SST-AI-unsigned.ipa -o SST-AI-signed.ipa -c "твой-сертификат.p12" -p "пароль"
```

### Альтернативы esign:

- **Sideloadly** (Win/Mac): https://sideloadly.io
- **AltStore** (требует AltServer на компе)
- **iOS App Signer** (Mac): https://github.com/DanTheMan827/ios-app-signer

---

## 5. Установка на iPhone

### Вариант A: Sideloadly (самый простой)

1. Установи Sideloadly: https://sideloadly.io
2. Подключи iPhone по USB
3. Перетащи `SST-AI-signed.ipa`
4. Введи Apple ID → Install
5. На iPhone: Settings → General → VPN & Device Management → Trust

### Вариант B: AltStore

1. Установи AltServer на комп + AltStore на iPhone
2. В AltStore на iPhone: Apps → "+" → Select .ipa
3. Install

### Вариант C: Xcode (если есть Mac)

1. Xcode → Window → Devices and Simulators
2. Выбери iPhone
3. Перетащи .ipa в Installed Apps

### Вариант D: Apple Configurator (Mac)

1. Установи Apple Configurator из App Store
2. Подключи iPhone
3. Drag & drop .ipa на устройство

---

## 6. Проверка работы

1. Открой **SST-AI** на iPhone
2. Разреши микрофон (при первом запуске)
3. Выбери язык: **Russian** / **English** / **Auto**
4. Нажми **Start Recording**
5. Говори (русский или английский)
6. Нажми **Stop Recording**
7. Подожди 5-30 сек
8. Текст появится внизу

---

## Секретов НЕ нужно

✅ Сборка работает без GitHub Secrets
✅ Не нужен Apple Developer аккаунт ($99/год)
✅ Не нужны сертификаты в CI
✅ Подпись делается локально через esign

---

## Структура файлов

```
sst-ai/
├── ios/overlay/                 # Кастомизированные Swift файлы
│   ├── LibWhisper.swift         # Whisper binding (ru/en/auto)
│   ├── WhisperState.swift       # State с выбором языка
│   └── ContentView.swift        # UI с language picker
│
└── .github/workflows/ios.yml    # Unsigned build (без подписи)
```

---

## Логи сборки

Если сборка упала — посмотри логи:
1. GitHub Actions → Failed workflow run
2. Кликни на failed step
3. Разверни логи

Частые проблемы:
- **Xcode version not found** → обнови `XCODE_VERSION` в workflow
- **Model download failed** → проверь интернет в runner
- **xcframework build failed** → проверь whisper.cpp submodule

---

## Обновление приложения

При изменении Swift-файлов в `ios/overlay/`:

```bash
git add ios/overlay/
git commit -m "Update iOS UI"
git push
```

GitHub Actions автоматически пересоберёт .ipa

---

## Troubleshooting

### esign не подписывает
- Убедись что .ipa действительно unsigned
- Попробуй Sideloadly или iOS App Signer

### Приложение крашится на iPhone
- Проверь архитектуру: должна быть arm64 (не x86_64)
- В логах GitHub Actions найди строку "Build for iphoneos" (не iphonesimulator)

### Модель не загружается
- Модель (142MB) уже включена в .ipa
- Если ошибка — проверь размер .ipa (должен быть ~150-200 MB)

### Metal ошибки
- Metal работает только на реальном устройстве
- На симуляторе будет использоваться CPU (медленно)

---

## Контакты

Issues: https://github.com/UnderWeek/sst-ai/issues
