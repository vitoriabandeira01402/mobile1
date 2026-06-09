# Projeto P2 – IoT + Mobile

## Tópicos MQTT Documentados

| Tópico | Direção | Descrição |
|--------|---------|-----------|
| `aluno/nome` | App → ESP32 | Nome do aluno (exibido no LCD) |
| `aluno/angulo` | App → ESP32 | Ângulo do servomotor (0-180) |
| `aluno/ler` | App → ESP32 | Solicita leitura dos sensores |
| `aluno/temperatura` | ESP32 → App | Temperatura lida pelo DHT22 |
| `aluno/umidade` | ESP32 → App | Umidade lida pelo DHT22 |

## Broker MQTT
- **Broker:** broker.hivemq.com (público para testes)
- **Porta:** 1883 (sem TLS)

## Estrutura do Projeto

```
mobile1/
├── app/                          # Aplicativo Android
│   ├── build.gradle
│   ├── google-services.json      # ⚠️ Substituir pelo seu Firebase
│   └── src/main/
│       ├── AndroidManifest.xml
│       ├── java/com/aluno/iotmobile/
│       │   ├── MainActivity.kt   # Tela principal
│       │   └── MqttHandler.kt    # Gerenciador MQTT
│       └── res/
│           ├── layout/activity_main.xml
│           └── values/
├── esp32/                         # Código do ESP32 (Wokwi)
│   ├── sketch.ino                # Código principal
│   ├── diagram.json              # Diagrama Wokwi
│   └── platformio.ini            # Dependências
├── build.gradle                   # Gradle projeto
├── settings.gradle
└── README.md
```

## Configuração do Firebase

1. Crie um projeto no [Firebase Console](https://console.firebase.google.com/)
2. Adicione um app Android com package `com.aluno.iotmobile`
3. Baixe o `google-services.json` e substitua o arquivo em `app/`
4. Ative o **Realtime Database** no console Firebase
5. Configure as regras do banco para permitir leitura/escrita

### Regras do Firebase (para desenvolvimento):
```json
{
  "rules": {
    ".read": true,
    ".write": true
  }
}
```

## Dados salvos no Firebase

Cada registro contém:
- `data_hora`: Data e hora do registro
- `nome`: Nome do aluno
- `grau`: Ângulo do servomotor
- `temperatura`: Temperatura lida
- `umidade`: Umidade lida

## Como executar

### ESP32 (Wokwi)
1. Acesse [wokwi.com](https://wokwi.com)
2. Crie um novo projeto ESP32
3. Cole o código de `esp32/sketch.ino`
4. Configure o diagrama conforme `esp32/diagram.json`
5. Execute a simulação

### App Android
1. Abra a pasta raiz no Android Studio
2. Substitua `google-services.json` pelo arquivo do seu projeto Firebase
3. Sincronize o Gradle
4. Execute no emulador ou dispositivo físico
