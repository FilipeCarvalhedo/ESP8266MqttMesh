# Guia Rápido - ESP8266MeshTanquinho

Este guia ajudará você a começar rapidamente com o ESP8266MeshTanquinho otimizado para estabilidade.

## 🚀 Início Rápido (5 minutos)

### 1. Clone e Configure

```bash
cd examples/ESP8266MeshTanquinho
cp credentials.h.example credentials.h
nano credentials.h  # ou seu editor favorito
```

Edite `credentials.h` com suas credenciais:
```cpp
#define NETWORK_PASSWORD "sua_senha_wifi"
#define MESH_PASSWORD "senha_da_mesh"
#define MQTT_SERVER "192.168.1.100"
```

### 2. Compile e Upload

**Com PlatformIO:**
```bash
pio run -t upload
```

**Com Make:**
```bash
make upload
```

### 3. Monitore

```bash
pio device monitor
# ou
make monitor
```

### 4. Verifique

Você deve ver:
```
=== ESP8266 Tanquinho Starting ===
Reset reason: Power on
Free heap: 45120 bytes
Chip ID: 12345678
Setup completed successfully
```

✅ **Pronto!** Seu sistema está rodando com todas as proteções de segurança ativas.

## 📋 Checklist de Primeira Execução

- [ ] Código compilou sem erros
- [ ] ESP8266 conectou ao WiFi
- [ ] Mensagem de boot apareceu
- [ ] Health checks aparecem a cada 10s
- [ ] Botões funcionam (se hardware conectado)
- [ ] LEDs funcionam (se hardware conectado)

## ⚙️ Configuração Opcional

### Ajustar Timeouts

Edite `src/taquinho.cpp`:

```cpp
// Para testes rápidos (reduz tempos)
#define SAFETY_TIMEOUT_WATER_IN 30000    // 30 segundos
#define SAFETY_TIMEOUT_MOTOR 60000       // 1 minuto

// Para produção (tempos seguros)
#define SAFETY_TIMEOUT_WATER_IN 600000   // 10 minutos
#define SAFETY_TIMEOUT_MOTOR 3600000     // 1 hora
```

### Ajustar Heartbeat

```bash
# Via MQTT (exemplo: 5 segundos)
mosquitto_pub -h localhost -t "tanquinho/heartbeat" -m "5000"
```

## 🧪 Teste Básico

### 1. Ligar o Sistema

```bash
mosquitto_pub -h localhost -t "tanquinho/state" -m "1"
```

Ou pressione **Botão 1** no hardware.

### 2. Monitorar Status

```bash
mosquitto_sub -h localhost -t "tanquinho/status"
```

Você verá:
```json
{"Millis":10234,"Stage":0,"Mode":5,"Water":2,"Cap":0}
{"Millis":12453,"Stage":1,"Mode":5,"Water":2,"Cap":0}
{"Millis":15782,"Stage":2,"Mode":5,"Water":2,"Cap":3}
```

### 3. Desligar

```bash
mosquitto_pub -h localhost -t "tanquinho/state" -m "0"
```

## 🔧 Solução Rápida de Problemas

### Sistema não conecta ao WiFi

```cpp
// Verifique em credentials.h
const wifi_conn networks[] = {
    WIFI_CONN("SeuSSID", "SuaSenha", NULL, false),
    NULL
};
```

### MQTT não funciona

```bash
# Teste conexão MQTT
mosquitto_sub -h SEU_SERVIDOR -p 1883 -t "test" -v

# Verifique firewall
ping SEU_SERVIDOR
```

### Sistema reinicia constantemente

```bash
# Monitore serial para ver razão
pio device monitor

# Verifique:
# - Reset reason no boot
# - Warnings de loop lento
# - Mensagens de SAFETY
```

### Memória baixa

```bash
# Observe health checks
# Free heap deve ser > 30000 bytes

# Se estiver baixo:
# - Reduza heartbeat interval
# - Verifique vazamentos de memória
```

## 📚 Próximos Passos

### Iniciante
1. ✅ Execute este guia rápido
2. 📖 Leia [README.md](README.md) completo
3. 🧪 Execute [TESTING_CHECKLIST.md](TESTING_CHECKLIST.md)

### Intermediário
4. 📊 Configure [MONITORING.md](MONITORING.md)
5. 🏠 Integre com Home Assistant
6. 📈 Configure alertas MQTT

### Avançado
7. 🔍 Leia [STABILITY_IMPROVEMENTS.md](STABILITY_IMPROVEMENTS.md)
8. 🔧 Ajuste timeouts para seu caso de uso
9. 🎯 Implemente métricas customizadas
10. 🔐 Configure segurança MQTT/TLS

## 🎯 Modos de Teste

### Modo Debug (Sem Temporização)

1. Segure **Botão 1** durante boot (2 segundos após ligar)
2. Tempos de motor são desabilitados
3. Útil para testar estados sem esperar

### Modo Teste Rápido

1. Segure **Botão 2** durante boot
2. Tempos de motor reduzidos para 5 segundos
3. Útil para testes rápidos de ciclo completo

## 📊 Dashboard Rápido

### Usando MQTT Explorer

1. Baixe: http://mqtt-explorer.com/
2. Configure conexão com seu broker
3. Navegue até `tanquinho/`
4. Visualize status em tempo real

### Usando Home Assistant

Adicione ao `configuration.yaml`:

```yaml
mqtt:
  sensor:
    - name: "Tanquinho"
      state_topic: "tanquinho/status"
      value_template: >
        {% set states = {'0':'Init','1':'Enchendo','2':'Lavando','3':'Drenando','4':'Next','5':'Off'} %}
        {{ states[value_json.Stage|string] }}
      icon: mdi:washing-machine
```

## 🆘 Comandos Úteis

### Compilação
```bash
pio run                    # Compilar
pio run -t upload         # Upload
pio run -t clean          # Limpar build
```

### Monitoramento
```bash
pio device monitor                              # Monitor serial
pio device monitor | grep -E "SAFETY|WARNING"  # Filtrar alertas
```

### MQTT
```bash
# Monitorar tudo
mosquitto_sub -h localhost -t "tanquinho/#" -v

# Enviar comando
mosquitto_pub -h localhost -t "tanquinho/state" -m "1"

# Ajustar heartbeat
mosquitto_pub -h localhost -t "tanquinho/heartbeat" -m "5000"
```

## 📝 Checklist de Produção

Antes de colocar em produção:

- [ ] Código testado em bancada por 24h+
- [ ] Timeouts ajustados para caso de uso
- [ ] Alertas MQTT configurados
- [ ] Backup da configuração feito
- [ ] Documentação atualizada
- [ ] Plano de rollback definido
- [ ] Monitoramento configurado

## 🎓 Recursos de Aprendizado

### Documentação
- **README.md** - Documentação completa
- **STABILITY_IMPROVEMENTS.md** - Detalhes técnicos
- **MONITORING.md** - Integração e monitoramento
- **TESTING_CHECKLIST.md** - Guia de testes

### Exemplos
- Ver outros exemplos em `examples/`
- Documentação ESP8266MQTTMesh
- Arduino ESP8266 Core docs

### Comunidade
- GitHub Issues
- Fórum ESP8266
- Home Assistant Community

## 💡 Dicas

### Performance
- Mantenha heartbeat entre 2-10 segundos
- Menos logging = mais memória disponível
- Yields são seus amigos

### Segurança
- Use timeouts generosos inicialmente
- Ajuste baseado em experiência real
- Monitore os primeiros dias intensamente

### Debugging
- Serial monitor é essencial
- MQTT logs são seu backup
- Health checks mostram tendências

## ⚠️ Avisos Importantes

1. **Primeira Execução:** Sistema pode levar até 30s para conectar
2. **Timeouts:** Não deixe água/motor ligados manualmente por muito tempo
3. **Watchdog:** Sistema reinicia após 8s de travamento (é esperado!)
4. **Memória:** Sempre monitore free heap nos primeiros dias

## 🎉 Conclusão

Você agora tem um sistema robusto e confiável! 

**Principais conquistas:**
- ✅ Watchdog ativo
- ✅ Proteções de segurança
- ✅ Monitoramento de saúde
- ✅ Recuperação automática
- ✅ Documentação completa

**Próximo passo:** Execute o [TESTING_CHECKLIST.md](TESTING_CHECKLIST.md) para validar tudo!

---

**Precisa de ajuda?**
- Consulte [README.md](README.md)
- Verifique logs seriais
- Abra um Issue no GitHub

**Tudo funcionando?**
- ⭐ Dê uma estrela no projeto
- 📝 Compartilhe sua experiência
- 🤝 Contribua com melhorias

---

**Versão:** 1.0  
**Atualizado:** 2025-11-09

