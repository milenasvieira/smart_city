# Smart City – Monitoramento Ambiental com ESP32 e MQTT

> Protótipo de IoT para Smart Cities desenvolvido como parte do **Artigo A4** da disciplina **Orquestração de Internet das Coisas** da Faculdade de Computação e Informática da **Universidade Presbiteriana Mackenzie**.

**Autora:** Milena Soares Vieira
**Orientador:** Prof. Dr. Leandro Carlos Fernandes
**Instituição:** Universidade Presbiteriana Mackenzie – FCI
**Ano:** 2026

---

## 📋 Sumário

- [1. Descrição](#1-descrição)
- [2. Arquitetura](#2-arquitetura)
- [3. Hardware](#3-hardware)
- [4. Software](#4-software)
- [5. Protocolos e Comunicação](#5-protocolos-e-comunicação)
- [6. Como Reproduzir](#6-como-reproduzir)
- [7. Estrutura do Repositório](#7-estrutura-do-repositório)
- [8. Resultados](#8-resultados)
- [9. Licença](#9-licença)

---

## 1. Descrição

Este projeto implementa um **sistema de monitoramento ambiental urbano** baseado em IoT, com foco em **interoperabilidade** e **orquestração de dados heterogêneos** em Smart Cities. O sistema coleta dados de temperatura, umidade e qualidade do ar (CO₂), aciona automaticamente um sistema de ventilação quando os níveis de poluição ultrapassam um limiar, e publica todas as observações em um broker MQTT no formato JSON inspirado no padrão **OGC SensorThings API**.

A proposta central é demonstrar como dados de sensores urbanos podem ser padronizados e disponibilizados para a governança da cidade através de protocolos abertos, alinhando-se ao **ODS 11 (Cidades e Comunidades Sustentáveis)** da Agenda 2030 da ONU.

### Funcionalidades

- 📊 Leitura periódica de temperatura, umidade e nível de CO₂
- 📡 Publicação dos dados em tópicos MQTT estruturados hierarquicamente
- ⚙️ Acionamento automático de atuador (relé) com base em limiar configurável
- 🔁 Lógica de histerese para evitar oscilações no acionamento do relé
- 🌐 Conectividade Wi-Fi nativa via ESP32
- 📦 Empacotamento de dados no formato JSON compatível com OGC SensorThings API

---

## 2. Arquitetura

O sistema é estruturado em **quatro camadas**:

```
┌─────────────────────────────────────────────────────┐
│  4. Visualização (Dashboard / Cliente MQTT)          │
│     Ex.: HiveMQ Websocket Client, Ubidots, etc.      │
└──────────────────────▲──────────────────────────────┘
                       │
┌──────────────────────┴──────────────────────────────┐
│  3. Orquestração (Node-RED) – opcional              │
│     Tradução semântica para padrão OGC SensorThings │
└──────────────────────▲──────────────────────────────┘
                       │ MQTT (subscribe)
┌──────────────────────┴──────────────────────────────┐
│  2. Transmissão (Broker MQTT)                        │
│     broker.hivemq.com:1883                           │
└──────────────────────▲──────────────────────────────┘
                       │ MQTT (publish)
┌──────────────────────┴──────────────────────────────┐
│  1. Aquisição (ESP32 + Sensores)                     │
│     DHT22, MQ-135, Módulo Relé                       │
└─────────────────────────────────────────────────────┘
```

### Fluxograma de Operação

```
[Início]
   ↓
[Configurar Hardware + Conexões Wi-Fi/MQTT]
   ↓
[Ler Sensores: DHT22 e MQ-135]
   ↓
[Poluição > Limite?] ──Sim──→ [Ligar Relé/Ventilação]
        │                              │
       Não                              ↓
        │                       [Formatar JSON + Publicar via MQTT]
        ↓                              │
[Desligar Relé]                        │
        │                              │
        └──────────────┬───────────────┘
                       ↓
              [Aguardar Intervalo (5s)]
                       ↓
                  (Volta ao topo)
```

---

## 3. Hardware

### Componentes utilizados

| Componente | Função | Pino do ESP32 |
|---|---|---|
| **ESP32 DevKit V1** | Microcontrolador com Wi-Fi/Bluetooth integrado | — |
| **Sensor DHT22** | Temperatura (-40 °C a +80 °C) e umidade (0 a 100%) | GPIO 4 |
| **Potenciômetro** | Simula o sensor MQ-135 no ambiente Wokwi (saída analógica) | GPIO 34 (ADC) |
| **Módulo Relé SSR** | Atuador para controle de ventilação/purificação | GPIO 26 |
| **LED Vermelho** | Representação visual do sistema de ventilação acionado | Saída do relé |
| **Resistor 10 kΩ** | Pull-up para a linha de dados do DHT22 | Entre VCC e GPIO 4 |
| **Resistor 220 Ω** | Limitador de corrente do LED | Em série com o LED |

### Esquema de conexões

```
ESP32 DevKit V1
├── 3.3V ─────────┬─→ VCC do DHT22
│                 ├─→ VCC do Módulo Relé
│                 └─→ Pull-up (10 kΩ) para GPIO 4
├── 5V/VIN ──────→ VCC do MQ-135 (potenciômetro)
├── GND ──────────┬─→ GND comum (todos os módulos)
├── GPIO 4  ─────→ DATA do DHT22
├── GPIO 34 ─────→ Saída analógica do MQ-135
└── GPIO 26 ─────→ IN1 do Módulo Relé
```

### Plataforma de simulação

O hardware é simulado no **[Wokwi](https://wokwi.com)**, um simulador online de eletrônica que suporta o ESP32 e dispensa o uso de hardware físico para a fase de prototipagem. O diagrama completo está disponível no arquivo `diagram.json` deste repositório.

### Custo estimado para montagem física (Brasil, 2026)

| Item | Preço aprox. (R$) |
|---|---|
| ESP32 DevKit V1 | 35 – 55 |
| Sensor DHT22 | 20 – 35 |
| Sensor MQ-135 | 15 – 25 |
| Módulo Relé 1 canal (SSR ou eletromecânico) | 10 – 20 |
| Protoboard + jumpers | 25 – 40 |
| Cabo USB para o ESP32 | 10 – 20 |
| **Total estimado** | **R$ 115 – 195** |

---

## 4. Software

### Tecnologias

| Tecnologia | Versão / Tipo | Função |
|---|---|---|
| **Arduino IDE** | 2.x | Desenvolvimento e upload do firmware |
| **Wokwi** | Web | Simulação do hardware |
| **C++ (Arduino framework)** | — | Linguagem do firmware |
| **Node-RED** | 4.x (opcional) | Orquestração e tradução para OGC SensorThings |

### Bibliotecas Arduino utilizadas

| Biblioteca | Autor | Função |
|---|---|---|
| `WiFi.h` | Nativa do ESP32 | Conexão com a rede Wi-Fi |
| `PubSubClient` | Nick O'Leary | Cliente MQTT |
| `DHT sensor library` | Adafruit | Leitura do DHT22 |
| `Adafruit Unified Sensor` | Adafruit | Dependência da DHT |
| `ArduinoJson` | Benoît Blanchon | Serialização de payloads JSON |

### Estrutura do firmware (`sketch.ino`)

O firmware está organizado em blocos lógicos bem definidos:

#### 1. Configurações globais
- Credenciais Wi-Fi (rede simulada `Wokwi-GUEST` no ambiente de simulação)
- Endereço e porta do broker MQTT
- Definição de tópicos hierárquicos
- Mapeamento de pinos GPIO
- Limiares de acionamento do relé com **histerese** (1000 ppm para ligar / 900 ppm para desligar)
- Intervalo entre ciclos de leitura

#### 2. Funções de conexão
- `conectarWiFi()` — conecta o ESP32 à rede Wi-Fi com timeout de 10 segundos
- `conectarMQTT()` — estabelece conexão com o broker MQTT, com até 5 tentativas e ClientID único baseado no MAC do chip

#### 3. Funções auxiliares
- `adcParaPpm(int valorAdc)` — converte a leitura ADC (0–4095) em ppm simulada (0–2000)
- `publicarObservacao(topico, valor, unidade)` — empacota dados em JSON e publica no broker MQTT
- `controlarRele(co2Ppm)` — implementa a lógica de histerese para acionamento do atuador

#### 4. Ciclo principal
- `setup()` — inicializa hardware, conexões e gera ClientID único
- `loop()` — ciclo contínuo: lê sensores → publica via MQTT → avalia e aciona o relé → aguarda próximo ciclo

### Trecho de código – formato JSON publicado

Cada observação é publicada no seguinte formato, inspirado no padrão **OGC SensorThings API**:

```json
{
  "phenomenonTime": 152340,
  "result": 24.5,
  "unitOfMeasurement": "C"
}
```

E a mensagem de mudança de estado do atuador:

```json
{
  "rele": "LIGADO",
  "motivo": "CO2 alto",
  "co2_ppm": 1150.0
}
```

---

## 5. Protocolos e Comunicação

### Comunicação via Internet (TCP/IP)

O ESP32 utiliza seu rádio Wi-Fi integrado (operando em 2,4 GHz, padrão 802.11 b/g/n) para se conectar à rede da Smart City. A pilha TCP/IP nativa do ESP-IDF é usada para estabelecer uma conexão **TCP** persistente com o broker MQTT na porta 1883.

### Protocolo MQTT (Message Queuing Telemetry Transport)

O **MQTT v3.1.1** é o protocolo de mensagens escolhido por ser:
- **Leve** — ideal para dispositivos embarcados com recursos limitados
- **Baseado em publish/subscribe** — desacopla produtores e consumidores de dados
- **Aberto e padronizado** — não há vendor lock-in (especificação OASIS Standard)

#### Broker utilizado

- **Endereço:** `broker.hivemq.com`
- **Porta TCP:** `1883` (sem TLS, para fins de demonstração)
- **Porta WebSocket:** `8884` (com TLS, para clientes web)

#### Tópicos publicados

| Tópico | Conteúdo | Frequência |
|---|---|---|
| `milena/smartcity/status` | Status de presença do dispositivo (retained) | Na conexão |
| `milena/smartcity/sensor/temperatura` | Temperatura em °C | A cada 5 s |
| `milena/smartcity/sensor/umidade` | Umidade relativa em % | A cada 5 s |
| `milena/smartcity/sensor/co2_ppm` | Concentração de CO₂ em ppm | A cada 5 s |
| `milena/smartcity/atuador/rele` | Estado do relé (LIGADO/DESLIGADO) | Em mudanças de estado |

> **Nota sobre nomenclatura:** o prefixo `milena/smartcity/` foi escolhido para evitar colisão com mensagens de outros usuários do broker público, ilustrando uma boa prática de organização de tópicos MQTT.

#### ClientID

O ClientID do ESP32 é gerado dinamicamente combinando um prefixo base com o MAC do chip:

```cpp
mqttClientId = "esp32_smartcity_milena_" + MAC_em_HEX;
```

Isso garante unicidade no broker mesmo quando múltiplos dispositivos com o mesmo firmware estão conectados.

#### Qualidade de serviço (QoS)

As publicações são feitas com **QoS 0** (entrega no máximo uma vez), adequado para dados de telemetria periódicos onde a perda eventual de uma amostra não compromete o sistema.

---

## 6. Como Reproduzir

### Opção A — Simulação no Wokwi (sem hardware físico)

1. **Crie uma conta gratuita no Wokwi** em https://wokwi.com
2. **Crie um novo projeto** baseado em ESP32
3. Copie o conteúdo dos arquivos:
   - `sketch.ino` → para o editor de código
   - `diagram.json` → para a aba "diagram.json"
   - `libraries.txt` → para a aba "libraries.txt" (lista de bibliotecas)
4. **Inicie a simulação** (botão verde de "Play")
5. Aguarde a conexão Wi-Fi e MQTT no Serial Monitor
6. **Gire o potenciômetro** para simular variações de CO₂ e observar o acionamento do relé

### Opção B — Monitoramento das mensagens MQTT

Para observar as mensagens publicadas pelo ESP32, utilize um cliente MQTT:

#### Usando o HiveMQ Websocket Client (sem instalação)

1. Acesse https://www.hivemq.com/demos/websocket-client/
2. Configure a conexão:

   | Campo | Valor |
   |---|---|
   | Host | `broker.hivemq.com` |
   | Port | `8884` |
   | ClientID | qualquer valor único, ex.: `observador_2026` |
   | SSL | ✅ marcado |
   | Clean Session | ✅ marcado |

3. Clique em **Connect** e aguarde ficar verde
4. Em **Subscriptions**, adicione o tópico: `milena/smartcity/#`
5. As mensagens aparecerão na seção **Messages** em tempo real

#### Usando MQTT Explorer (desktop)

1. Baixe em http://mqtt-explorer.com (Windows/macOS/Linux)
2. Configure:
   - Host: `broker.hivemq.com`
   - Port: `1883`
   - Encryption: Off
3. Conecte e inscreva-se em `milena/smartcity/#`

### Opção C — Montagem com hardware físico

1. Adquira os componentes listados na seção [Hardware](#3-hardware)
2. Monte o circuito conforme o esquema de conexões
3. Instale a Arduino IDE e o pacote de placas do ESP32
4. Instale as bibliotecas listadas na seção [Software](#4-software)
5. Edite o `sketch.ino` com as credenciais da sua rede Wi-Fi:
   ```cpp
   const char* WIFI_SSID     = "SUA_REDE";
   const char* WIFI_PASSWORD = "SUA_SENHA";
   ```
6. Faça o upload para o ESP32 e monitore via Serial Monitor

---

## 7. Estrutura do Repositório

```
.
├── README.md              ← Este arquivo
├── sketch.ino             ← Firmware do ESP32
├── diagram.json           ← Esquema do circuito (Wokwi)
├── libraries.txt          ← Lista de bibliotecas Arduino
├── docs/
│   ├── artigo.pdf         ← Artigo acadêmico completo
│   └── fluxograma.png     ← Diagrama de operação
└── LICENSE                ← Licença do projeto
```

---

## 8. Resultados

### Medições de latência

Foram realizadas quatro rodadas de medições para cada componente, conforme apresentado no artigo:

| Componente | Latência média (ms) |
|---|---|
| DHT22 (leitura → publicação MQTT) | **10,00** |
| MQ-135 (leitura → publicação MQTT) | **3,25** |
| Relé (detecção → acionamento) | **2,75** |

Os tempos obtidos confirmam que a arquitetura é **compatível com requisitos de tempo real** para gestão de infraestrutura urbana.

### Vídeo de demonstração

🎥 Disponível em: *[link a inserir]*

### Artigo acadêmico

📄 O artigo completo descrevendo a fundamentação teórica, metodologia e resultados está disponível em `docs/artigo.pdf`.

---

## 9. Licença

Este projeto é distribuído sob a licença MIT — veja o arquivo `LICENSE` para mais detalhes.

---

## 📧 Contato

**Milena Soares Vieira**
Faculdade de Computação e Informática – Universidade Presbiteriana Mackenzie
📧 milena.vieira@mackenzista.com.br

---

## 🙏 Agradecimentos

Ao **Prof. Dr. Leandro Carlos Fernandes** pela orientação, e à comunidade open-source pelas ferramentas que tornaram este projeto possível: Wokwi, HiveMQ, Arduino e os mantenedores das bibliotecas utilizadas.