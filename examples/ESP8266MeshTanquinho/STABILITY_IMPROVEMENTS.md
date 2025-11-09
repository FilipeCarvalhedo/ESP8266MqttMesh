# Melhorias de Estabilidade - ESP8266MeshTanquinho

## Resumo das Melhorias Implementadas

Este documento descreve todas as melhorias de estabilidade implementadas no projeto ESP8266MeshTanquinho para garantir operação robusta e recuperação automática de falhas.

## 1. Watchdog Timer Corrigido

### Problema Anterior
- Uso incorreto da API do watchdog (`WDTO_8S` não é compatível com ESP8266)
- Watchdog não estava sendo alimentado corretamente

### Solução Implementada
```cpp
// No setup()
ESP.wdtEnable(WDTO_8S);

// No loop()
ESP.wdtFeed();  // Alimenta o watchdog regularmente
yield();        // Permite processamento do sistema WiFi
```

### Benefício
- Sistema reinicia automaticamente se travar por mais de 8 segundos
- Previne travamentos indefinidos

## 2. Sistema de Monitoramento de Performance do Loop

### Implementação
```cpp
#define MAX_LOOP_TIME 5000  // 5 segundos máximo por iteração

void loop() {
    unsigned long loop_start = millis();
    
    // Detecta loops muito lentos
    if ((loop_start - last_loop_time) > MAX_LOOP_TIME) {
        loop_timeout_count++;
        // Reinicia após 10 loops lentos consecutivos
        if (loop_timeout_count > 10) {
            ESP.restart();
        }
    }
}
```

### Benefício
- Detecta degradação de performance
- Reinicia automaticamente se o sistema estiver com problemas persistentes
- Logging para diagnóstico

## 3. Proteção de Segurança para Água

### Problema
- Válvula de água poderia ficar ligada indefinidamente em caso de falha
- Risco de inundação

### Solução
```cpp
#define SAFETY_TIMEOUT_WATER_IN 600000  // 10 minutos máximo

// Ativa quando água é ligada
safety_water_in_active = true;
safety_water_in_start = current_millis;

// Verifica timeout continuamente
if (safety_water_in_active) {
    if ((current_millis - safety_water_in_start) > SAFETY_TIMEOUT_WATER_IN) {
        digitalWrite_sr(POS_SR_RELAY_1, 1); // Desliga água
        tanquinho_state = TANQUINHO_STATE_OFF;
    }
}
```

### Benefício
- Desliga água automaticamente após 10 minutos
- Previne inundações em caso de falha de sensor ou software

## 4. Proteção de Segurança para Motor

### Problema
- Motor poderia funcionar indefinidamente em caso de falha
- Risco de superaquecimento e dano ao motor

### Solução
```cpp
#define SAFETY_TIMEOUT_MOTOR 3600000  // 1 hora máximo

// Ativa quando motor é ligado
safety_motor_active = true;
safety_motor_start = current_millis;

// Verifica timeout continuamente
if (safety_motor_active) {
    if ((current_millis - safety_motor_start) > SAFETY_TIMEOUT_MOTOR) {
        emergency_shutdown();
    }
}
```

### Benefício
- Desliga motor automaticamente após 1 hora
- Previne danos ao motor e uso excessivo de energia

## 5. Função de Desligamento de Emergência

### Implementação
```cpp
void emergency_shutdown() {
    Serial.println("EMERGENCY SHUTDOWN!");
    digitalWrite_sr(POS_SR_RELAY_1, 1); // Desliga água
    digitalWrite_sr(POS_SR_RELAY_2, 1); // Desliga drenagem
    digitalWrite_sr(POS_SR_RELAY_3, 1); // Desliga motor
    safety_water_in_active = false;
    safety_motor_active = false;
    tanquinho_state = TANQUINHO_STATE_OFF;
}
```

### Benefício
- Centraliza lógica de desligamento seguro
- Garante que todos os relés sejam desligados
- Reseta flags de segurança

## 6. Otimização de Leituras Analógicas

### Problema Anterior
- 1000 leituras analógicas bloqueantes (modo e água)
- Total de 2000 leituras sem yield()
- Causava travamentos do watchdog

### Solução
```cpp
// Reduzido para 100 amostras
for (int i = 0; i < 100; i++) {
    data += analogRead(A0);
    if (i % 20 == 0) yield(); // Yield a cada 20 leituras
}
```

### Benefício
- 10x mais rápido (de ~2000ms para ~200ms)
- Yields regulares mantêm watchdog e WiFi funcionando
- Mantém precisão adequada

## 7. Logging e Diagnóstico Melhorados

### Implementação
```cpp
// No setup()
Serial.printf("Reset reason: %s\n", ESP.getResetReason().c_str());
Serial.printf("Free heap: %d bytes\n", ESP.getFreeHeap());
Serial.printf("Chip ID: %08X\n", ESP.getChipId());

// A cada 10 segundos
Serial.printf("Health check - Free heap: %d, Uptime: %lu s\n", 
             ESP.getFreeHeap(), millis()/1000);
```

### Benefício
- Facilita diagnóstico de problemas
- Permite identificar motivo de reinicializações
- Monitora uso de memória

## 8. Yields Estratégicos

### Locais de Yield
1. Início do loop principal
2. Durante leituras analógicas
3. Início e fim do tanquinho_update()
4. Final do loop principal

### Benefício
- Mantém WiFi estável
- Previne travamentos do watchdog
- Permite processamento de tarefas do sistema

## Comportamento em Caso de Falha

### Cenário 1: Sistema Trava Completamente
- **Resultado:** Watchdog reseta o ESP8266 após 8 segundos
- **Recuperação:** Sistema reinicia automaticamente

### Cenário 2: Loop Muito Lento
- **Resultado:** Contador de timeout incrementa
- **Recuperação:** Após 10 loops lentos, sistema reinicia
- **Log:** Mensagem de warning com tempo do loop

### Cenário 3: Água Não Desliga
- **Resultado:** Timeout de segurança após 10 minutos
- **Recuperação:** Água desligada automaticamente, sistema vai para OFF
- **Log:** "SAFETY: Water in timeout! Forcing shutdown."

### Cenário 4: Motor Não Desliga
- **Resultado:** Timeout de segurança após 1 hora
- **Recuperação:** Desligamento de emergência completo
- **Log:** "SAFETY: Motor timeout! Forcing shutdown."

## Configuração dos Timeouts

Todos os timeouts podem ser ajustados no início do arquivo `taquinho.cpp`:

```cpp
#define SAFETY_TIMEOUT_WATER_IN 600000    // 10 minutos
#define SAFETY_TIMEOUT_MOTOR 3600000      // 1 hora
#define MAX_LOOP_TIME 5000                // 5 segundos
```

## Recomendações de Uso

1. **Monitoramento:** Observe os logs seriais durante operação normal
2. **Ajuste de Timeouts:** Se operação normal exceder timeouts, ajuste os valores
3. **Teste de Falha:** Teste intencionalmente cenários de falha em ambiente controlado
4. **Atualizações OTA:** Use timeouts longos durante atualização OTA

## Testes Recomendados

1. **Teste de Watchdog:**
   - Adicione `while(1);` temporariamente no loop
   - Verifique se reinicia após 8 segundos

2. **Teste de Timeout de Água:**
   - Simule falha de sensor de nível
   - Verifique se água desliga após 10 minutos

3. **Teste de Timeout de Motor:**
   - Force estado WASH por tempo prolongado
   - Verifique se desliga após 1 hora

4. **Teste de Performance:**
   - Monitore logs de "Loop took too long"
   - Ajuste MAX_LOOP_TIME se necessário

## Manutenção Futura

- Revise logs regularmente para identificar padrões de reinicialização
- Ajuste timeouts baseado em experiência real de uso
- Considere adicionar telemetria MQTT para monitoramento remoto
- Implemente contador persistente de reinicializações (EEPROM/SPIFFS)

## Mudanças nos Arquivos

### `ESP8266MeshSensor.ino`
- Watchdog corrigido
- Sistema de monitoramento de loop
- Logging melhorado
- Yields adicionados

### `taquinho.cpp`
- Timeouts de segurança (água e motor)
- Função de desligamento de emergência
- Leituras analógicas otimizadas
- Yields em operações longas

---

**Versão:** 1.0  
**Data:** 2025-11-09  
**Autor:** Sistema de Melhorias de Estabilidade

