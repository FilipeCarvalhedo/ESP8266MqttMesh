# Monitoramento e Integração - ESP8266MeshTanquinho

Este documento descreve como monitorar e integrar o ESP8266MeshTanquinho com sistemas de automação residencial.

## 📊 Status MQTT

O sistema publica automaticamente status via MQTT no tópico `<prefix>/status`.

### Formato do Status

```json
{
  "Millis": 123456,
  "Stage": 2,
  "Mode": 5,
  "Water": 2,
  "Cap": 3
}
```

### Campos

| Campo | Tipo | Descrição | Valores |
|-------|------|-----------|---------|
| `Millis` | integer | Tempo desde boot em ms | 0 - 4294967295 |
| `Stage` | integer | Estado atual do sistema | 0=INIT, 1=WATER_IN, 2=WASH, 3=WATER_OUT, 4=NEXT, 5=OFF |
| `Mode` | integer | Modo de lavagem selecionado | 0-9 |
| `Water` | integer | Nível de água desejado | 0-3 |
| `Cap` | integer | Capacidade/nível atual | 0-4 |

## 🎮 Comandos MQTT

### Heartbeat
Configura intervalo de publicação de status.

```
Tópico: <prefix>/heartbeat
Payload: número em milissegundos
Exemplo: mosquitto_pub -t "tanquinho/heartbeat" -m "5000"
```

### State
Liga ou desliga o sistema.

```
Tópico: <prefix>/state
Payload: 0 (desligar) ou 1 (ligar)
Exemplo: mosquitto_pub -t "tanquinho/state" -m "1"
```

## 🏠 Integração com Home Assistant

### Configuração YAML

Adicione ao seu `configuration.yaml`:

```yaml
# Sensor para estado do tanquinho
mqtt:
  sensor:
    - name: "Tanquinho Estado"
      state_topic: "tanquinho/status"
      value_template: >
        {% set states = {
          '0': 'Inicializando',
          '1': 'Enchendo',
          '2': 'Lavando',
          '3': 'Drenando',
          '4': 'Próximo Ciclo',
          '5': 'Desligado'
        } %}
        {{ states[value_json.Stage|string] | default('Desconhecido') }}
      icon: mdi:washing-machine
      
    - name: "Tanquinho Modo"
      state_topic: "tanquinho/status"
      value_template: "{{ value_json.Mode }}"
      icon: mdi:cog
      
    - name: "Tanquinho Nivel Agua"
      state_topic: "tanquinho/status"
      value_template: "{{ value_json.Cap }}"
      icon: mdi:water-percent
      unit_of_measurement: "nivel"
      
    - name: "Tanquinho Uptime"
      state_topic: "tanquinho/status"
      value_template: "{{ (value_json.Millis / 1000 / 60) | round(1) }}"
      unit_of_measurement: "min"
      icon: mdi:timer

  # Switch para ligar/desligar
  switch:
    - name: "Tanquinho Power"
      state_topic: "tanquinho/status"
      value_template: "{{ 'ON' if value_json.Stage != '5' else 'OFF' }}"
      command_topic: "tanquinho/state"
      payload_on: "1"
      payload_off: "0"
      icon: mdi:power

  # Binary sensor para alertas
  binary_sensor:
    - name: "Tanquinho Ativo"
      state_topic: "tanquinho/status"
      value_template: "{{ 'ON' if value_json.Stage in ['1','2','3'] else 'OFF' }}"
      device_class: running
      
    - name: "Tanquinho Enchendo"
      state_topic: "tanquinho/status"
      value_template: "{{ 'ON' if value_json.Stage == '1' else 'OFF' }}"
      device_class: moisture
```

### Card Lovelace

```yaml
type: entities
title: Tanquinho
entities:
  - entity: sensor.tanquinho_estado
    name: Estado
  - entity: sensor.tanquinho_modo
    name: Modo de Lavagem
  - entity: sensor.tanquinho_nivel_agua
    name: Nível de Água
  - entity: sensor.tanquinho_uptime
    name: Tempo Ligado
  - entity: switch.tanquinho_power
    name: Ligar/Desligar
  - entity: binary_sensor.tanquinho_ativo
    name: Em Operação
  - entity: binary_sensor.tanquinho_enchendo
    name: Enchendo Água
```

### Automações

#### Notificação quando ciclo completa

```yaml
automation:
  - alias: "Tanquinho - Ciclo Completo"
    trigger:
      - platform: state
        entity_id: sensor.tanquinho_estado
        to: "Desligado"
        from: "Drenando"
    action:
      - service: notify.mobile_app
        data:
          title: "Tanquinho"
          message: "Ciclo de lavagem completo!"
          data:
            tag: "tanquinho"
            icon: "mdi:washing-machine"
```

#### Alerta se água ficar ligada muito tempo

```yaml
automation:
  - alias: "Tanquinho - Alerta Água"
    trigger:
      - platform: state
        entity_id: binary_sensor.tanquinho_enchendo
        to: "on"
        for:
          minutes: 5
    action:
      - service: notify.mobile_app
        data:
          title: "⚠️ Tanquinho - Alerta"
          message: "Água ligada por mais de 5 minutos!"
          data:
            tag: "tanquinho-alert"
            priority: high
```

#### Desligar automaticamente à noite

```yaml
automation:
  - alias: "Tanquinho - Desligar Noite"
    trigger:
      - platform: time
        at: "22:00:00"
    condition:
      - condition: state
        entity_id: sensor.tanquinho_estado
        state: "Desligado"
    action:
      - service: switch.turn_off
        entity_id: switch.tanquinho_power
```

## 📱 Monitoramento via MQTT Explorer

### Instalação

**Windows/Mac/Linux:**
```bash
# Download de: http://mqtt-explorer.com/
```

### Configuração

1. Abra MQTT Explorer
2. Adicione nova conexão
3. Configure:
   - Host: [seu servidor MQTT]
   - Port: 1883
   - Username/Password: [suas credenciais]
4. Conecte e navegue até o tópico `tanquinho/`

### O que monitorar

- `tanquinho/status` - Status em tempo real
- `tanquinho/mesh_announce` - Informações da mesh
- `tanquinho/check` - Health checks

## 🖥️ Monitoramento via Linha de Comando

### Usando mosquitto_sub

**Monitorar status:**
```bash
mosquitto_sub -h localhost -t "tanquinho/status" -v
```

**Monitorar todos os tópicos:**
```bash
mosquitto_sub -h localhost -t "tanquinho/#" -v
```

**Monitorar com timestamp:**
```bash
mosquitto_sub -h localhost -t "tanquinho/status" -v | while read line; do echo "$(date '+%Y-%m-%d %H:%M:%S') $line"; done
```

**Salvar logs:**
```bash
mosquitto_sub -h localhost -t "tanquinho/#" -v >> tanquinho_logs.txt
```

### Usando mosquitto_pub

**Ligar:**
```bash
mosquitto_pub -h localhost -t "tanquinho/state" -m "1"
```

**Desligar:**
```bash
mosquitto_pub -h localhost -t "tanquinho/state" -m "0"
```

**Ajustar heartbeat:**
```bash
mosquitto_pub -h localhost -t "tanquinho/heartbeat" -m "3000"
```

## 📈 Monitoramento de Saúde

### Indicadores de Saúde

1. **Uptime Consistente**
   - Verifique `Millis` incrementando normalmente
   - Quedas indicam reinicializações

2. **Transições de Estado Normais**
   - Sequência esperada: 0→1→2→3→4→5
   - Saltos ou loops indicam problemas

3. **Heartbeat Regular**
   - Status deve chegar no intervalo configurado
   - Atrasos indicam problemas de rede ou processamento

### Alertas Recomendados

#### Alerta de Reinicialização Frequente

```python
# Pseudo-código para detecção
if uptime < 60000 and count > 5:
    alert("Sistema reiniciando frequentemente!")
```

#### Alerta de Estado Preso

```python
# Pseudo-código
if estado == WATER_IN and tempo > 600000:
    alert("Sistema preso enchendo água!")
```

## 🔍 Diagnóstico Remoto

### Via MQTT

Você pode adicionar comandos MQTT customizados para diagnóstico:

```cpp
// Adicione em callback()
else if (0 == strcmp(topic, "debug")) {
    if (0 == strcmp(msg, "heap")) {
        String heap = String(ESP.getFreeHeap());
        mesh.publish("debug/response", heap.c_str());
    }
    else if (0 == strcmp(msg, "uptime")) {
        String up = String(millis() / 1000);
        mesh.publish("debug/response", up.c_str());
    }
    else if (0 == strcmp(msg, "restart")) {
        ESP.restart();
    }
}
```

### Comandos de Debug

```bash
# Verificar memória livre
mosquitto_pub -h localhost -t "tanquinho/debug" -m "heap"
mosquitto_sub -h localhost -t "tanquinho/debug/response" -C 1

# Verificar uptime
mosquitto_pub -h localhost -t "tanquinho/debug" -m "uptime"
mosquitto_sub -h localhost -t "tanquinho/debug/response" -C 1

# Forçar restart remoto (use com cuidado!)
mosquitto_pub -h localhost -t "tanquinho/debug" -m "restart"
```

## 📊 Grafana Dashboard

### InfluxDB + Telegraf

**telegraf.conf:**
```toml
[[inputs.mqtt_consumer]]
  servers = ["tcp://localhost:1883"]
  topics = ["tanquinho/status"]
  data_format = "json"
  json_string_fields = ["Stage"]
  tag_keys = ["Stage"]
```

### Queries Úteis

**Uptime:**
```sql
SELECT mean("Millis") / 1000 / 60 / 60 
FROM "mqtt_consumer" 
WHERE time > now() - 24h 
GROUP BY time(1h)
```

**Tempo em cada estado:**
```sql
SELECT count("Stage") 
FROM "mqtt_consumer" 
WHERE time > now() - 24h 
GROUP BY "Stage"
```

## 🎯 Métricas Importantes

### KPIs Operacionais

1. **Disponibilidade:** % de uptime
2. **Ciclos Completos:** Número de ciclos OFF→INIT→...→OFF
3. **Tempo Médio de Ciclo:** Duração típica de um ciclo
4. **Taxa de Reinicialização:** Reinicializações por dia
5. **Uso de Água:** Tempo em estado WATER_IN

### Como Calcular

```python
# Exemplo em Python
import paho.mqtt.client as mqtt
import json
from datetime import datetime

class TanquinhoMonitor:
    def __init__(self):
        self.last_millis = 0
        self.restart_count = 0
        self.cycle_count = 0
        
    def on_message(self, client, userdata, msg):
        data = json.loads(msg.payload)
        
        # Detecta reinicialização
        if data['Millis'] < self.last_millis:
            self.restart_count += 1
            print(f"Restart detected! Total: {self.restart_count}")
        
        # Detecta ciclo completo
        if data['Stage'] == 5 and self.last_stage != 5:
            self.cycle_count += 1
            print(f"Cycle completed! Total: {self.cycle_count}")
        
        self.last_millis = data['Millis']
        self.last_stage = data['Stage']

# Uso
client = mqtt.Client()
monitor = TanquinhoMonitor()
client.on_message = monitor.on_message
client.connect("localhost", 1883)
client.subscribe("tanquinho/status")
client.loop_forever()
```

## 🛠️ Ferramentas Recomendadas

1. **MQTT Explorer** - Visualização gráfica
2. **mosquitto_sub/pub** - CLI simples
3. **Node-RED** - Automações visuais
4. **Home Assistant** - Integração completa
5. **Grafana** - Dashboards avançados
6. **Telegraf** - Coleta de métricas

## 📝 Boas Práticas

1. **Sempre monitore logs seriais** nas primeiras horas após deploy
2. **Configure alertas** para condições anormais
3. **Mantenha histórico** de reinicializações e erros
4. **Teste automações** antes de confiar nelas
5. **Documente problemas** e soluções encontradas
6. **Faça backup** das configurações MQTT

## 🔐 Segurança

### MQTT com TLS

```cpp
// Em credentials.h
#define MQTT_SERVER "mqtts://servidor:8883"
```

### Autenticação

```cpp
// Adicione usuário e senha
const char* mqtt_user = "tanquinho";
const char* mqtt_pass = "senha_segura";
```

### ACLs Recomendadas

```
# mosquitto.acl
user tanquinho
topic write tanquinho/status
topic write tanquinho/debug/response
topic read tanquinho/state
topic read tanquinho/heartbeat
topic read tanquinho/debug
```

## 🆘 Suporte

Se você configurou monitoramento e detectou problemas:

1. Capture logs seriais
2. Exporte histórico MQTT
3. Documente sequência de eventos
4. Reporte no GitHub Issues

---

**Atualizado:** 2025-11-09  
**Versão do Documento:** 1.0

