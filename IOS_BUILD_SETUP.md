# iOS Build Setup Instructions

## Текущий статус

✅ Файлы созданы и закоммичены локально
✅ Git-репозиторий настроен с submodules
⏳ Нужно: push на GitHub + настройка секретов

---

## 1. Push в GitHub

### Вариант A: HTTPS (проще для начала)

```bash
cd ~/sst-ai

# Настроить GitHub credentials
git config --global user.name "Your Name"
git config --global user.email "your.email@example.com"

# Push (GitHub попросит ввести токен вместо пароля)
git push -u origin main --recurse-submodules=on-demand
```

**GitHub Personal Access Token:**
1. Зайди на https://github.com/settings/tokens
2. Generate new token (classic)
3. Права: `repo` (full control)
4. Копируй токен
5. При push вставь токен вместо пароля

### Вариант B: SSH (удобнее для постоянного использования)

```bash
# Сгенерировать SSH ключ (если нет)
ssh-keygen -t ed25519 -C "your.email@example.com"

# Скопировать публичный ключ
cat ~/.ssh/id_ed25519.pub

# Добавить на GitHub: Settings → SSH keys → New SSH key

# Изменить remote на SSH
cd ~/sst-ai
git remote set-url origin git@github.com:UnderWeek/sst-ai.git

# Push
git push -u origin main --recurse-submodules=on-demand
```

---

## 2. Настройка GitHub Secrets

После push зайди на https://github.com/UnderWeek/sst-ai/settings/secrets/actions

### Обязательные секреты:

| Секрет | Описание | Как получить |
|--------|----------|-------------|
| `BUILD_CERTIFICATE_BASE64` | Сертификат разработчика (.p12 в base64) | См. ниже ⬇️ |
| `P12_PASSWORD` | Пароль от .p12 файла | Придумал при экспорте |
| `BUILD_PROVISION_PROFILE_BASE64` | Provisioning profile (.mobileprovision в base64) | См. ниже ⬇️ |
| `KEYCHAIN_PASSWORD` | Любой пароль для CI keychain | Придумай любой |
| `TEAM_ID` | Apple Developer Team ID | developer.apple.com → Membership |
| `BUNDLE_ID` | Bundle Identifier приложения | Например: `com.underweek.sst-ai` |

### Как получить сертификат (.p12):

**На Mac:**
1. Открой **Keychain Access**
2. Найди сертификат "Apple Development: Your Name"
3. ПКМ → Export "Apple Development..."
4. Сохрани как .p12, задай пароль
5. Конвертируй в base64:
   ```bash
   base64 -i certificate.p12 | pbcopy
   ```
6. Вставь в GitHub Secret `BUILD_CERTIFICATE_BASE64`

**Без Mac (сложнее):**
- Используй https://developer.apple.com → Certificates
- Скачай сертификат (.cer), но для .p12 всё равно нужен Mac

### Как получить Provisioning Profile:

1. Зайди на https://developer.apple.com/account/resources/profiles/list
2. Создай новый profile:
   - Type: **iOS App Development**
   - App ID: `com.underweek.sst-ai` (или твой Bundle ID)
   - Certificates: Выбери свой Developer Certificate
   - Devices: Выбери свои тестовые устройства
3. Download → сохрани .mobileprovision
4. Конвертируй в base64:
   ```bash
   base64 -i profile.mobileprovision | pbcopy
   ```
5. Вставь в GitHub Secret `BUILD_PROVISION_PROFILE_BASE64`

---

## 3. Запуск сборки

### Автоматически:
После push в main (если меняешь файлы в `ios/` или workflow) → GitHub Actions запустится

### Вручную:
1. Зайди на https://github.com/UnderWeek/sst-ai/actions
2. Выбери workflow **Build iOS App**
3. Нажми **Run workflow** → **Run workflow**

### Время сборки:
- Сборка xcframework: ~8-12 минут
- Сборка приложения: ~2-3 минуты
- **Всего: ~10-15 минут**

---

## 4. Скачать .ipa

После успешной сборки:
1. Зайди на страницу workflow run
2. Внизу в разделе **Artifacts** найди `SST-AI-iOS`
3. Скачай .zip, распакуй → получишь .ipa

---

## 5. Установка .ipa на iPhone

### Вариант A: Apple Configurator (Mac)
1. Установи [Apple Configurator](https://apps.apple.com/app/apple-configurator/id1037126344)
2. Подключи iPhone по USB
3. Перетащи .ipa на устройство

### Вариант B: Xcode (Mac)
1. Открой Xcode → Window → Devices and Simulators
2. Выбери свой iPhone
3. Перетащи .ipa в раздел "Installed Apps"

### Вариант C: AirDrop (самый быстрый)
1. Отправь .ipa на iPhone через AirDrop
2. На iPhone откроется диалог установки
3. Нажми "Install"

**Доверие разработчику:**
После установки:
- Settings → General → VPN & Device Management
- Tap на профиль твоей команды → Trust

---

## 6. Проверка работы

На iPhone:
1. Запусти **SST-AI**
2. Выбери язык (Russian/English/Auto)
3. Нажми "Start Recording"
4. Разреши доступ к микрофону
5. Говори что-нибудь
6. Нажми "Stop Recording"
7. Подожди ~5-30 сек (зависит от длины записи и модели iPhone)
8. Текст появится в окне транскрипции

---

## Структура проекта (что где)

```
sst-ai/
├── ios/
│   ├── overlay/               # Наши кастомизации
│   │   ├── LibWhisper.swift   # Whisper C++ binding с поддержкой языков
│   │   ├── WhisperState.swift # Состояние приложения
│   │   └── ContentView.swift  # UI с language picker
│   └── ExportOptions.plist    # Конфигурация экспорта .ipa
│
├── .github/workflows/
│   └── ios.yml                # GitHub Actions workflow
│
└── third_party/whisper.cpp/
    └── examples/whisper.swiftui/  # Базовый проект (модифицируется в CI)
```

---

## Troubleshooting

### "Code signing failed"
- Проверь что все секреты добавлены правильно
- Убедись что Bundle ID в секрете совпадает с provisioning profile
- Проверь что сертификат и profile не истекли

### "Model not found"
- Модель скачивается автоматически в CI
- Если ошибка — проверь логи шага "Download Whisper base model"

### "Metal is not supported"
- На симуляторе используется CPU (медленно)
- На реальном iPhone — Metal (быстро)

### Приложение крашится при записи
- Проверь что microphone permission в Info.plist установлен (уже есть в whisper.swiftui)
- Разреши доступ к микрофону в Settings

---

## Контакты

Если что-то не работает — создай issue на GitHub:
https://github.com/UnderWeek/sst-ai/issues
