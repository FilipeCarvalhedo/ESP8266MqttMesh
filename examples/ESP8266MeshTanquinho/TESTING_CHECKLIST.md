# Checklist de Testes - ESP8266MeshTanquinho

Use este checklist para validar todas as melhorias de estabilidade implementadas.

## ✅ Pré-requisitos

- [ ] Hardware montado e conectado
- [ ] Credenciais configuradas em `credentials.h`
- [ ] Cabo serial conectado para monitoramento
- [ ] Monitor serial aberto (115200 baud)

## 1️⃣ Teste de Boot Normal

### Procedimento
1. Faça upload do código
2. Abra o monitor serial
3. Pressione reset no ESP8266

### Validação
- [ ] Mensagem "=== ESP8266 Tanquinho Starting ===" aparece
- [ ] "Reset reason" é mostrado
- [ ] "Free heap" é mostrado
- [ ] "Chip ID" é mostrado
- [ ] "Setup completed successfully" aparece
- [ ] Sistema não reinicia sozinho

### Resultado Esperado
```
=== ESP8266 Tanquinho Starting ===
Reset reason: Power on
Free heap: 45120 bytes
Chip ID: 12345678
Setup completed successfully
```

## 2️⃣ Teste de Health Check

### Procedimento
1. Deixe o sistema rodando normalmente
2. Observe o monitor serial por 20 segundos

### Validação
- [ ] Mensagem "Health check" aparece a cada ~10 segundos
- [ ] "Free heap" é mostrado e não diminui drasticamente
- [ ] "Uptime" incrementa corretamente

### Resultado Esperado
```
Health check - Free heap: 44856, Uptime: 10 s
Health check - Free heap: 44832, Uptime: 20 s
```

## 3️⃣ Teste de Watchdog (OPCIONAL - Sistema vai reiniciar!)

### ⚠️ ATENÇÃO: Este teste causa reinicialização proposital!

### Procedimento
1. Adicione temporariamente `while(1);` no final da função `loop()`
2. Compile e faça upload
3. Observe o monitor serial

### Validação
- [ ] Sistema trava conforme esperado
- [ ] Após ~8 segundos, sistema reinicia automaticamente
- [ ] Mensagem de boot aparece novamente
- [ ] "Reset reason" mostra "Software Watchdog"

### Limpeza
- [ ] Remova o `while(1);` adicionado
- [ ] Refaça upload do código normal

## 4️⃣ Teste de Operação Normal

### Procedimento
1. Pressione botão 1 (Power) para ligar o sistema
2. Observe transição de estados no monitor serial

### Validação
- [ ] Estado muda de OFF para INIT
- [ ] Leituras analógicas aparecem (Mode e Water)
- [ ] Estado muda para WATER_IN
- [ ] LEDs indicadores funcionam corretamente
- [ ] Nenhum warning de loop lento aparece

### Resultado Esperado
```
State: 0
AnalogReadMode: 115
AnalogReadWater: 560
Water: 2
Mode: 8
Cap: 0
State: 1
```

## 5️⃣ Teste de Timeout de Água

### ⚠️ ATENÇÃO: Requer configuração especial

### Preparação
1. Temporariamente reduza `SAFETY_TIMEOUT_WATER_IN` para 30000 (30 segundos)
2. Compile e faça upload

### Procedimento
1. Ligue o sistema
2. Aguarde até estado WATER_IN
3. Simule falha de sensor (não preencha água ou desconecte sensores)
4. Aguarde 30 segundos

### Validação
- [ ] Após 30 segundos, mensagem "SAFETY: Water in timeout!" aparece
- [ ] Relé de água é desligado (POS_SR_RELAY_1 = HIGH)
- [ ] Sistema vai para estado OFF
- [ ] Sistema NÃO reinicia

### Limpeza
- [ ] Restaure `SAFETY_TIMEOUT_WATER_IN` para 600000
- [ ] Refaça upload

## 6️⃣ Teste de Timeout de Motor

### ⚠️ ATENÇÃO: Requer configuração especial e tempo

### Preparação
1. Temporariamente reduza `SAFETY_TIMEOUT_MOTOR` para 60000 (1 minuto)
2. Compile e faça upload

### Procedimento
1. Ligue o sistema e complete enchimento de água
2. Aguarde entrar em estado WASH
3. Aguarde 1 minuto

### Validação
- [ ] Após 1 minuto, mensagem "SAFETY: Motor timeout!" aparece
- [ ] "EMERGENCY SHUTDOWN!" aparece
- [ ] Todos os relés são desligados
- [ ] Sistema vai para estado OFF
- [ ] Sistema NÃO reinicia

### Limpeza
- [ ] Restaure `SAFETY_TIMEOUT_MOTOR` para 3600000
- [ ] Refaça upload

## 7️⃣ Teste de Performance de Leitura Analógica

### Procedimento
1. Adicione temporariamente no início de `tanquinhoAnalogRead()`:
   ```cpp
   uint32_t start = millis();
   ```
2. Adicione no final:
   ```cpp
   Serial.printf("AnalogRead took: %lu ms\n", millis() - start);
   ```
3. Compile, faça upload e teste

### Validação
- [ ] Tempo de leitura < 500ms (deve ser ~200-300ms)
- [ ] Sistema não mostra warnings de loop lento
- [ ] WiFi permanece conectado durante leituras

### Limpeza
- [ ] Remova código de debug adicionado

## 8️⃣ Teste de Loop Lento (OPCIONAL)

### ⚠️ ATENÇÃO: Sistema pode reiniciar após 10 loops lentos!

### Preparação
1. Adicione no início de `mqtt_loop()`:
   ```cpp
   delay(6000); // Force slow loop
   ```
2. Compile e faça upload

### Procedimento
1. Observe o monitor serial

### Validação
- [ ] Mensagens "WARNING: Loop took too long" aparecem
- [ ] Contador de loops lentos incrementa
- [ ] Após 10 loops lentos, mensagem "CRITICAL: Too many slow loops, restarting..." aparece
- [ ] Sistema reinicia automaticamente

### Limpeza
- [ ] Remova o `delay(6000);` adicionado
- [ ] Refaça upload do código normal

## 9️⃣ Teste de Yield Calls

### Procedimento
1. Use um analisador lógico ou osciloscópio no pino TX (se disponível)
2. Ou simplesmente observe estabilidade do WiFi no log

### Validação
- [ ] Conexão WiFi permanece estável
- [ ] Nenhuma desconexão/reconexão durante operação
- [ ] Mensagens MQTT são enviadas/recebidas sem problemas
- [ ] Ping para o ESP8266 responde consistentemente

## 🔟 Teste de Ciclo Completo

### Procedimento
1. Execute um ciclo completo de lavagem
2. Monitore todos os estados

### Validação
- [ ] INIT → WATER_IN → WASH → WATER_OUT → NEXT → (repeat) → OFF
- [ ] Nenhum travamento ocorre
- [ ] Nenhum timeout de segurança é acionado
- [ ] Sistema completa ciclo normalmente
- [ ] Todos os relés operam corretamente
- [ ] LEDs indicam estados corretamente
- [ ] Health checks continuam aparecendo regularmente

## 1️⃣1️⃣ Teste de Stress (24 horas)

### ⚠️ Este é um teste de longa duração

### Procedimento
1. Deixe sistema ligado por 24 horas
2. Execute múltiplos ciclos de lavagem
3. Monitore logs periodicamente

### Validação
- [ ] Sistema não reinicia inesperadamente
- [ ] Memória (Free heap) permanece estável
- [ ] WiFi permanece conectado
- [ ] MQTT funciona consistentemente
- [ ] Nenhum timeout de segurança falso-positivo
- [ ] Uptime alcança 86400 segundos (24h) ou mais

## 📊 Resultados

### Resumo dos Testes
- Total de testes: 11
- Testes passados: ___/11
- Testes falhados: ___/11

### Observações

```
[Espaço para suas anotações]




```

### Problemas Encontrados

```
[Liste aqui quaisquer problemas encontrados durante os testes]




```

### Próximos Passos

- [ ] Corrigir problemas encontrados
- [ ] Ajustar timeouts conforme necessário
- [ ] Refazer testes que falharam
- [ ] Documentar mudanças feitas

## 🎯 Critérios de Aceitação

Para considerar o sistema pronto para produção:

- ✅ Boot normal funciona 100% das vezes
- ✅ Health checks aparecem regularmente
- ✅ Watchdog funciona quando necessário
- ✅ Timeouts de segurança funcionam corretamente
- ✅ Performance de leitura é adequada
- ✅ Ciclo completo funciona sem falhas
- ✅ Sistema é estável por 24+ horas
- ✅ Nenhum vazamento de memória detectado
- ✅ WiFi permanece estável
- ✅ MQTT funciona consistentemente

## 📝 Notas Adicionais

### Ferramentas Úteis

**Monitor Serial PlatformIO:**
```bash
pio device monitor
```

**Monitor Serial com filtro:**
```bash
pio device monitor | grep -E "(SAFETY|WARNING|CRITICAL|Health)"
```

**Ping contínuo (teste de conectividade):**
```bash
ping -t <IP_DO_ESP8266>  # Windows
ping <IP_DO_ESP8266>     # Linux/Mac
```

### Valores Normais de Referência

- **Free Heap:** ~44000-46000 bytes (ESP8266 NodeMCU)
- **Loop Time:** <100ms em operação normal
- **AnalogRead Time:** 200-300ms (após otimização)
- **Health Check Interval:** ~10 segundos

### Quando Re-testar

Re-execute este checklist após:
- Mudanças no código de controle
- Atualização de bibliotecas
- Mudanças de hardware
- Problemas relatados em produção
- Atualizações do firmware ESP8266

---

**Data do Teste:** ______________  
**Testador:** ______________  
**Versão do Firmware:** ______________  
**Hardware Revision:** ______________

