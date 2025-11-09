# ESP8266MeshTanquinho

Controlador inteligente para tanquinho de lavar roupa usando ESP8266 com MQTT Mesh.

## ⚠️ Melhorias de Estabilidade

Este projeto foi otimizado para máxima estabilidade e confiabilidade. Para detalhes completos, veja [STABILITY_IMPROVEMENTS.md](STABILITY_IMPROVEMENTS.md).

### Recursos de Segurança
- ✅ **Watchdog Timer** - Reinicialização automática em caso de travamento
- ✅ **Timeout de Água** - Desliga água automaticamente após 10 minutos
- ✅ **Timeout de Motor** - Desliga motor automaticamente após 1 hora
- ✅ **Desligamento de Emergência** - Desliga todos os relés em caso de falha crítica
- ✅ **Monitoramento de Performance** - Detecta loops lentos e reinicia automaticamente
- ✅ **Leituras Otimizadas** - Redução de operações bloqueantes

## Hardware

### Componentes
- ESP8266 (NodeMCU v2)
- 3x Relés (água, drenagem, motor)
- 2x Botões (power, ação)
- 4x Sensores de nível de água
- Shift Register 74HC595 para controle de LEDs e relés
- LEDs indicadores

### Pinagem
```
PIN_BUTTON_1: 0        // Botão Power
PIN_BUTTON_2: 2        // Botão Ação

PIN_SR_SRCLK: 15       // Shift Register Clock
PIN_SR_RCLK:  5        // Shift Register Latch
PIN_SR_SER:   4        // Shift Register Data

PIN_LEVEL_1:  13       // Sensor nível 1
PIN_LEVEL_2:  12       // Sensor nível 2
PIN_LEVEL_3:  14       // Sensor nível 3
PIN_LEVEL_4:  16       // Sensor nível 4
```

## Bibliotecas Necessárias

As seguintes bibliotecas são necessárias para compilar:
* ESP8266MQTTMesh
* Button (https://github.com/madleech/Button)
* HLW8012 (opcional, se usar sensor de potência)
* OneWire (opcional, se usar DS18B20)
* DallasTemperature (opcional, se usar DS18B20)

## Compilação

### Passos de Configuração
1. Copie `credentials.h.example` para `credentials.h`
2. Atualize as credenciais WiFi e MQTT em `credentials.h`
3. Ajuste os pinos em `taquinho.cpp` se necessário
4. Configure os timeouts de segurança conforme necessário
5. Compile e faça upload

### Usando PlatformIO
```bash
pio run -t upload
pio device monitor
```

### Usando Make
```bash
make upload
make monitor
```

## Estados de Operação

O tanquinho opera em uma máquina de estados:

1. **INIT** - Inicialização e leitura de configurações
2. **WATER_IN** - Enchimento do tanque (com timeout de 10 min)
3. **WASH** - Ciclo de lavagem com motor (com timeout de 1 hora)
4. **WATER_OUT** - Drenagem da água
5. **NEXT** - Transição para próximo ciclo
6. **OFF** - Desligado (estado seguro)

### Modos de Lavagem

Existem 10 modos de lavagem configuráveis (0-9), cada um com diferentes durações e ciclos de agitação.

## MQTT Commands

| Topic               | Message     | Description |
|---------------------|-------------|-------------|
| \<prefix>/heartbeat | \<number>   | Intervalo de envio de status em ms (padrão: 2000) |
| \<prefix>/state     | 0 ou 1      | Liga/Desliga o sistema |

## Status MQTT

O sistema publica status em `<prefix>/status` contendo:
```json
{
  "Millis": 123456,
  "Stage": 2,
  "Mode": 5,
  "Water": 2,
  "Cap": 3
}
```

Onde:
- **Millis**: Tempo desde boot
- **Stage**: Estado atual (0-5)
- **Mode**: Modo de lavagem selecionado (0-9)
- **Water**: Nível de água desejado (0-3)
- **Cap**: Capacidade/nível atual (0-4)

## Debugging

### Modo Debug
Pressione **Botão 1** durante inicialização (2s após boot) para ativar modo debug:
- Desabilita temporização de motor
- Útil para testes

### Modo de Teste Rápido
Pressione **Botão 2** durante inicialização para:
- Reduz tempo de motor para 5 segundos
- Facilita testes rápidos

### Logs Seriais
O sistema envia informações detalhadas via serial (115200 baud):
- Razão de reset na inicialização
- Mudanças de estado
- Leituras de sensores
- Avisos de segurança
- Health checks a cada 10 segundos

## Segurança e Confiabilidade

### Proteções Implementadas

#### 1. Watchdog Timer
- Reseta automaticamente após 8 segundos sem resposta
- Previne travamentos permanentes

#### 2. Timeout de Água
- Desliga válvula após **10 minutos**
- Previne inundações
- Pode ser ajustado em `SAFETY_TIMEOUT_WATER_IN`

#### 3. Timeout de Motor
- Desliga motor após **1 hora**
- Previne superaquecimento
- Pode ser ajustado em `SAFETY_TIMEOUT_MOTOR`

#### 4. Monitoramento de Loop
- Detecta loops lentos (>5 segundos)
- Reinicia após 10 loops lentos consecutivos
- Logs de diagnóstico

#### 5. Desligamento de Emergência
- Desliga todos os relés em caso de falha crítica
- Retorna para estado seguro (OFF)

### Ajustando Timeouts

Edite em `taquinho.cpp`:
```cpp
#define SAFETY_TIMEOUT_WATER_IN 600000    // 10 minutos (em ms)
#define SAFETY_TIMEOUT_MOTOR 3600000      // 1 hora (em ms)
#define MAX_LOOP_TIME 5000                // 5 segundos (em ms)
```

## Solução de Problemas

### Sistema reinicia frequentemente
- Verifique logs seriais para razão do reset
- Pode ser: watchdog timeout, loop lento, ou falha de memória
- Consulte `STABILITY_IMPROVEMENTS.md` para diagnóstico

### Água não desliga
- Sistema desliga automaticamente após 10 minutos (segurança)
- Verifique sensores de nível de água
- Verifique relé de água

### Motor não funciona
- Verifique estado no log serial
- Confirme que está no estado WASH
- Verifique relé do motor

### WiFi instável
- Yields adicionados para manter WiFi estável
- Verifique potência do sinal
- Considere aproximar do roteador

## Estrutura de Arquivos

```
ESP8266MeshTanquinho/
├── src/
│   ├── ESP8266MeshSensor.ino    # Código principal e MQTT
│   ├── taquinho.cpp             # Lógica de controle do tanquinho
│   ├── tanquinho.h              # Header do tanquinho
│   └── capabilities.h           # Configuração de recursos
├── credentials.h.example        # Template de credenciais
├── platformio.ini               # Configuração PlatformIO
├── config.mk                    # Configuração Makefile
├── Makefile                     # Build alternativo
├── README.md                    # Este arquivo
└── STABILITY_IMPROVEMENTS.md    # Documentação de melhorias
```

## Contribuindo

Ao adicionar novas funcionalidades:
1. Mantenha yields regulares em loops longos
2. Adicione timeouts para operações críticas
3. Implemente tratamento de erro robusto
4. Teste cenários de falha
5. Documente mudanças

## Licença

GPL v3 - Veja LICENSE para detalhes

## Autores

- PhracturedBlue (código base ESP8266MQTTMesh)
- Filipe (implementação Tanquinho e melhorias de estabilidade)
