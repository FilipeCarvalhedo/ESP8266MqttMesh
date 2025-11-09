#include "tanquinho.h"
#include "Arduino.h"
#include "stdint.h"

#include <Button.h>

// Sistema de segurança e timeouts
#define SAFETY_TIMEOUT_WATER_IN 600000  // 10 minutos máximo com água ligada
#define SAFETY_TIMEOUT_MOTOR 3600000    // 1 hora máximo com motor ligado
uint32_t safety_water_in_start = 0;
uint32_t safety_motor_start = 0;
bool safety_water_in_active = false;
bool safety_motor_active = false;

#define PIN_BUTTON_1 0
#define PIN_BUTTON_2 2

#define PIN_SR_SRCLK 15
#define PIN_SR_RCLK 5
#define PIN_SR_SER 4

#define PIN_LEVEL_1 13
#define PIN_LEVEL_2 12
#define PIN_LEVEL_3 14
#define PIN_LEVEL_4 16

#define POS_SR_LED_PWR 7
#define POS_SR_LED_0 6
#define POS_SR_LED_1 5
#define POS_SR_LED_2 4
#define POS_SR_RELAY_1 3
#define POS_SR_RELAY_2 1
#define POS_SR_RELAY_3 2
#define POS_SR_ANL_SEL 0

#define TIME_DEFAULT_MOTOR_ON 150000
#define TIME_DEFAULT_MOTOR_OFF 300000
#define TIME_DEFAULT_WATER_OUT_DELAY 300000
#define TIME_DEFAULT_WATER_OUT_FORCE_DELAY 500000
#define TIME_DEFAULT_WATER_IN_TIMEOUT 500000

static uint32_t time_motor_on = TIME_DEFAULT_MOTOR_ON;
static uint32_t time_motor_off = TIME_DEFAULT_MOTOR_OFF;
static uint32_t time_water_out_delay = TIME_DEFAULT_WATER_OUT_DELAY;
static uint32_t time_water_out_force_delay = TIME_DEFAULT_WATER_OUT_FORCE_DELAY;
static uint32_t time_water_in_timeout = 0;

#define TIME_MOTOR_ON time_motor_on
#define TIME_MOTOR_OFF time_motor_off
#define TIME_WATER_OUT_DELAY time_water_out_delay
#define TIME_WATER_OUT_FORCE_DELAY time_water_out_force_delay

static uint16_t analog_water[] = {7, 15, 560, 1000};
static uint16_t analog_mode[] = {0, 5, 13, 15, 16, 25, 28, 36, 58, 115, 588};
static uint8_t pins_map[] = {PIN_BUTTON_1, PIN_BUTTON_2};
static uint8_t pins_sr[] = {PIN_SR_SRCLK, PIN_SR_RCLK, PIN_SR_SER};
static uint8_t sr_value = 0;

Button button1(PIN_BUTTON_1); // Connect your button between pin 2 and GND
Button button2(PIN_BUTTON_2); // Connect your button between pin 2 and GND

typedef enum
{
	TANQUINHO_STATE_INIT = 0,
	TANQUINHO_STATE_WATER_IN,
	TANQUINHO_STATE_WASH,
	TANQUINHO_STATE_WATER_OUT,
	TANQUINHO_STATE_NEXT,
	TANQUINHO_STATE_OFF,
	TANQUINHO_STATE_MAX,
} tanquinho_state_e;

typedef enum
{
	TANQUINHO_STATE_MODE_1 = 0,
	TANQUINHO_STATE_MODE_2,
	TANQUINHO_STATE_MODE_WAIT_1,
	TANQUINHO_STATE_MODE_3,
	TANQUINHO_STATE_MODE_4,
	TANQUINHO_STATE_MODE_WAIT_2,
	TANQUINHO_STATE_MODE_5,
	TANQUINHO_STATE_MODE_6,
	TANQUINHO_STATE_MODE_7,
	TANQUINHO_STATE_MODE_8,
	TANQUINHO_STATE_MODE_9,
	TANQUINHO_STATE_MODE_10,
	TANQUINHO_STATE_MODE_EXIT,
	TANQUINHO_STATE_MODE_MAX,
} tanquinho_state_mode_e;

static tanquinho_state_e tanquinho_state = TANQUINHO_STATE_OFF;
static tanquinho_state_e tanquinho_state_last = TANQUINHO_STATE_MAX;
static uint32_t last_millis = 0;

tanquinho_state_mode_e state_mode;
tanquinho_state_mode_e state_mode_last;

void tanquinho_state_mode_update();

static uint8_t digitalRead_sr(uint8_t pos)
{
	return (sr_value >> pos) & 0x01;
}

////

static uint8_t capacity;

#define CAPACITY_TIME_UPDATE 10
#define CAPACITY_AMOSTRAS 100
#define CAPACITY_LIMIAR 30

static uint8_t capacity_pin[] =
		{
				PIN_LEVEL_1,
				PIN_LEVEL_2,
				PIN_LEVEL_3,
				PIN_LEVEL_4};

uint32_t last_capacity_time = 0;
uint8_t capacity_count = 0;

uint8_t capacity_vet[4] = {0};

void capacity_handler()
{
	{
		if (capacity >> 3 == 0x01)
		{
			capacity = 4;
		}
		else if (capacity >> 2 == 0x01)
		{
			capacity = 3;
		}
		else if (capacity >> 1 == 0x01)
		{
			capacity = 2;
		}
		else if (capacity >> 0 == 0x01)
		{
			capacity = 1;
		}
		else
		{
			capacity = 0;
		}
	}
}

void update_capacity()
{
	uint32_t current_time = millis();
	if (current_time > last_capacity_time + CAPACITY_TIME_UPDATE)
	{
		for (int i = 0; i < 4; i++)
		{
			if (digitalRead(capacity_pin[i]))
			{
				capacity_vet[i]++;
			}
		}

		if (capacity_count++ >= CAPACITY_AMOSTRAS)
		{
			capacity = 0;
			for (int i = 0; i < 4; i++)
			{
				if (capacity_vet[i] > CAPACITY_LIMIAR)
				{
					capacity |= 1 << i;
				}
				capacity_vet[i] = 0;
			}
			capacity_handler();
			capacity_count = 0;
			// capacity &= 0x0F;
		}

		last_capacity_time = current_time;
	}
}

////

static uint8_t digitalWrite_sr(uint8_t pos, uint8_t value)
{
	//  digitalWrite(PIN_SR_SRCLK, 0);
	//  digitalWrite(PIN_SR_RCLK, 0);
	//  Serial.print("Aqui: ");
	//  Serial.println(sr_value);

	if (value)
	{
		sr_value |= 1 << pos;
	}
	else
	{
		sr_value &= ~(1 << pos);
	}

	digitalWrite(PIN_SR_RCLK, 0);

	// clk
	for (int i = 0; i < 8; i++)
	{
		digitalWrite(PIN_SR_SRCLK, 0);
		digitalWrite(PIN_SR_SER, (sr_value >> i) & 0x01);
		digitalWrite(PIN_SR_SRCLK, 1);
	}
	digitalWrite(PIN_SR_SRCLK, 0);
	digitalWrite(PIN_SR_RCLK, 1);
}

static void tanquinhoAnalogRead(uint16_t *mode, uint16_t *water)
{
	digitalWrite_sr(POS_SR_ANL_SEL, 0);
	uint32_t data = 0;
	
	// Leitura otimizada: 100 amostras ao invés de 1000 para evitar bloqueio longo
	// Adiciona yields para manter o watchdog feliz
	for (int i = 0; i < 100; i++)
	{
		data += analogRead(A0);
		if (i % 20 == 0) yield(); // Yield a cada 20 leituras
	}
	data = data / 100;
	Serial.print("AnalogReadMode: ");
	Serial.println(data);
	uint16_t count = 0;

	if (mode != NULL)
	{
		*mode = sizeof(analog_mode) / sizeof(uint16_t) - 1;
	}

	for (uint8_t i = 1; i < sizeof(analog_mode) / sizeof(uint16_t); i++)
	{
		if (data < analog_mode[i])
		{
			if (mode != NULL)
			{
				*mode = i - 1;
				break;
			}
		}
	}

	digitalWrite_sr(POS_SR_ANL_SEL, 1);
	data = 0;
	
	// Leitura otimizada para water também
	for (int i = 0; i < 100; i++)
	{
		data += analogRead(A0);
		if (i % 20 == 0) yield(); // Yield a cada 20 leituras
	}
	data = data / 100;
	Serial.print("AnalogReadWater: ");
	Serial.println(data);
	if (water != NULL)
	{
		*water = 0;
	}
	for (uint8_t i = 1; i < sizeof(analog_water) / sizeof(uint16_t); i++)
	{
		if (data < analog_water[i])
		{
			if (water != NULL)
			{
				*water = 3 - i;
				break;
			}
		}
	}
}

uint32_t debaucing_pwr_button = 0;
uint32_t debaucing_act_button = 0;

uint8_t state_on_off = 0;

void tanquinho_pwr_button_handler()
{
	// uint32_t current_time = millis();
	// if(current_time - debaucing_pwr_button > 200)
	// {
	//     debaucing_pwr_button = current_time;
	// 	state_on_off = !state_on_off;
	// 	if(state_on_off)
	// 	{
	// 		tanquinho_state = TANQUINHO_STATE_INIT;
	// 	}
	// 	else{
	// 		tanquinho_state = TANQUINHO_STATE_OFF;
	// 	}
	// }
	state_on_off = !state_on_off;
	if (state_on_off)
	{
		tanquinho_state = TANQUINHO_STATE_INIT;
	}
	else
	{
		tanquinho_state = TANQUINHO_STATE_OFF;
	}
}

void tanquinho_inc_step();

void tanquinho_act_button_handler()
{
	// uint32_t current_time = millis();
	// if(current_time - debaucing_act_button > 200)
	// {
	//     digitalWrite_sr(POS_SR_LED_0, !digitalRead_sr(POS_SR_LED_0));
	//     debaucing_act_button = current_time;
	// }

	// digitalWrite_sr(POS_SR_LED_0, !digitalRead_sr(POS_SR_LED_0));
	tanquinho_inc_step();
}

void tanquinho_init()
{
	for (int i = 0; i < sizeof(pins_map); i++)
	{
		pinMode(pins_map[i], INPUT_PULLUP);
	}

	for (int i = 0; i < sizeof(pins_sr); i++)
	{
		pinMode(pins_sr[i], OUTPUT);
	}

	for (int i = 0; i < 8; i++)
	{
		digitalWrite_sr(i, 1);
	}

	button1.begin();
	button2.begin();

	// Debug Mode
	delay(2000);
	if (button1.read() == button1.PRESSED)
	{
		TIME_MOTOR_ON = 0;
		TIME_MOTOR_OFF = 0;
		TIME_WATER_OUT_DELAY = 200000;
		TIME_WATER_OUT_FORCE_DELAY = 300000;
	}
	if (button2.read() == button1.PRESSED)
	{
		TIME_MOTOR_ON = 5000;
		TIME_MOTOR_OFF = 5000;
	}

	// attachInterrupt(digitalPinToInterrupt(PIN_BUTTON_1), tanquinho_pwr_button_handler, FALLING);
	// attachInterrupt(digitalPinToInterrupt(PIN_BUTTON_2), tanquinho_act_button_handler, FALLING);
}

uint16_t mode, water;

uint16_t count_steps = 0;

void pos_led(uint16_t pos)
{
	if (pos == 1)
	{
		digitalWrite_sr(POS_SR_LED_0, 1);
		digitalWrite_sr(POS_SR_LED_1, 0);
		digitalWrite_sr(POS_SR_LED_2, 0);
	}
	else if (pos == 2)
	{
		digitalWrite_sr(POS_SR_LED_0, 1);
		digitalWrite_sr(POS_SR_LED_1, 1);
		digitalWrite_sr(POS_SR_LED_2, 0);
	}
	else if (pos == 3)
	{
		digitalWrite_sr(POS_SR_LED_0, 1);
		digitalWrite_sr(POS_SR_LED_1, 1);
		digitalWrite_sr(POS_SR_LED_2, 1);
	}
	else
	{
		digitalWrite_sr(POS_SR_LED_0, 0);
		digitalWrite_sr(POS_SR_LED_1, 0);
		digitalWrite_sr(POS_SR_LED_2, 0);
	}
}

void tanquinho_inc_step()
{
	count_steps++;
	if (count_steps > 3)
	{
		count_steps = 1;
	}
	pos_led(count_steps);
}

void tanquinho_dec_step()
{
	count_steps--;
	if (count_steps > 3)
	{
		count_steps = 1;
	}
	pos_led(count_steps);
}

void tanquinho_reset_step()
{
	count_steps = 0;
	pos_led(count_steps);
}

static uint8_t flag_finish_water_out = 0;
static uint32_t time_finish_water_out = 0;

static uint8_t flag_finish_water_out_force = 0;
static uint32_t time_finish_water_out_force = 0;

// Função de emergência para desligar tudo
void emergency_shutdown()
{
	Serial.println("EMERGENCY SHUTDOWN!");
	digitalWrite_sr(POS_SR_RELAY_1, 1); // Desliga água
	digitalWrite_sr(POS_SR_RELAY_2, 1); // Desliga drenagem
	digitalWrite_sr(POS_SR_RELAY_3, 1); // Desliga motor
	safety_water_in_active = false;
	safety_motor_active = false;
	tanquinho_state = TANQUINHO_STATE_OFF;
}

void tanquinho_state_update()
{
	uint32_t current_millis = millis();

	if (tanquinho_state_last != tanquinho_state)
	{
		Serial.print("State: ");
		Serial.println(tanquinho_state);
	}

	update_capacity();

	// Sistema de segurança: desliga água se ficar ligada muito tempo
	if (safety_water_in_active)
	{
		if ((current_millis - safety_water_in_start) > SAFETY_TIMEOUT_WATER_IN)
		{
			Serial.println("SAFETY: Water in timeout! Forcing shutdown.");
			digitalWrite_sr(POS_SR_RELAY_1, 1); // Desliga água
			safety_water_in_active = false;
			tanquinho_state = TANQUINHO_STATE_OFF;
		}
	}

	// Sistema de segurança: desliga motor se ficar ligado muito tempo
	if (safety_motor_active)
	{
		if ((current_millis - safety_motor_start) > SAFETY_TIMEOUT_MOTOR)
		{
			Serial.println("SAFETY: Motor timeout! Forcing shutdown.");
			emergency_shutdown();
		}
	}

	switch (tanquinho_state)
	{
	case TANQUINHO_STATE_INIT:
		if (tanquinho_state_last != tanquinho_state)
		{
			last_millis = current_millis;
			tanquinho_state_last = tanquinho_state;
			digitalWrite_sr(POS_SR_LED_PWR, 1);

			tanquinhoAnalogRead(&mode, &water);

			Serial.print("Water: ");
			Serial.println(water);
			Serial.print("Mode: ");
			Serial.println(mode);

			// water = 0;
			// mode = 8;

			count_steps = 0;
			tanquinho_inc_step();
		}
		if ((current_millis - last_millis) > 2000)
		{
			Serial.print("Cap: ");
			Serial.println(capacity);
			Serial.print("Water: ");
			Serial.println(water);
			Serial.print("Mode: ");
			Serial.println(mode);

			tanquinho_state = TANQUINHO_STATE_WATER_IN;
		}
		break;
	case TANQUINHO_STATE_WATER_IN:
		if (tanquinho_state_last != tanquinho_state)
		{
			tanquinho_state_last = tanquinho_state;
			digitalWrite_sr(POS_SR_RELAY_1, 0);
			time_water_in_timeout = current_millis;
			
			// Ativa proteção de segurança para água
			safety_water_in_active = true;
			safety_water_in_start = current_millis;
		}

		if (capacity >= (2 + water))
		{
			digitalWrite_sr(POS_SR_RELAY_1, 1);
			safety_water_in_active = false; // Desativa proteção
			tanquinho_state = TANQUINHO_STATE_WASH;
		}

		break;

	case TANQUINHO_STATE_WASH:
		if (tanquinho_state_last != tanquinho_state)
		{
			tanquinho_state_last = tanquinho_state;
			state_mode = TANQUINHO_STATE_MODE_1;
			
			// Ativa proteção de segurança para motor
			safety_motor_active = true;
			safety_motor_start = current_millis;
		}
		tanquinho_state_mode_update();

		break;

	case TANQUINHO_STATE_WATER_OUT:
		if (tanquinho_state_last != tanquinho_state)
		{
			flag_finish_water_out = 1;
			flag_finish_water_out_force = 1;
			tanquinho_state_last = tanquinho_state;
			digitalWrite_sr(POS_SR_RELAY_2, 0);
		}

		if (capacity == 0)
		{
			if (flag_finish_water_out == 1)
			{
				time_finish_water_out = current_millis;
				flag_finish_water_out = 2;
			}
		}

		if (capacity == 1)
		{
			if (flag_finish_water_out_force == 1)
			{
				time_finish_water_out_force = current_millis;
				flag_finish_water_out_force = 2;
			}
		}

		if (flag_finish_water_out_force == 2)
		{
			if (((current_millis - time_finish_water_out_force) > TIME_WATER_OUT_FORCE_DELAY))
			{
				digitalWrite_sr(POS_SR_RELAY_2, 1);
				tanquinho_state = TANQUINHO_STATE_NEXT;
			}
		}

		if (flag_finish_water_out == 2)
		{
			if (((current_millis - time_finish_water_out) > TIME_WATER_OUT_DELAY))
			{
				digitalWrite_sr(POS_SR_RELAY_2, 1);
				tanquinho_state = TANQUINHO_STATE_NEXT;
			}
		}

		// if(capacity == 0)
		// {

		// }
		break;

	case TANQUINHO_STATE_NEXT:
		if (tanquinho_state_last != tanquinho_state)
		{
			tanquinho_state_last = tanquinho_state;
			tanquinho_dec_step();
			if (count_steps == 0)
			{
				tanquinho_state = TANQUINHO_STATE_OFF;
			}
			else
			{
				tanquinho_state = TANQUINHO_STATE_WATER_IN;
			}
		}
		break;

	case TANQUINHO_STATE_OFF:
		if (tanquinho_state_last != tanquinho_state)
		{
			tanquinho_state_last = tanquinho_state;
			digitalWrite_sr(POS_SR_RELAY_1, 1);
			digitalWrite_sr(POS_SR_RELAY_2, 1);
			digitalWrite_sr(POS_SR_RELAY_3, 1);
			digitalWrite_sr(POS_SR_LED_PWR, 0);
			tanquinho_reset_step();
			
			// Desativa todas as proteções de segurança
			safety_water_in_active = false;
			safety_motor_active = false;
		}

		break;
	}
}

void tanquinho_state_mode_update()
{
	uint32_t current_millis = millis();

	if (state_mode_last != state_mode)
	{
		Serial.print("State Mode: ");
		Serial.println(state_mode);
	}

	switch (state_mode)
	{
	case TANQUINHO_STATE_MODE_1:
		if (state_mode_last != state_mode)
		{
			last_millis = current_millis;
			state_mode_last = state_mode;
			digitalWrite_sr(POS_SR_RELAY_3, 0);
		}
		if (current_millis - last_millis > TIME_MOTOR_ON)
		{
			state_mode = TANQUINHO_STATE_MODE_2;
			if (mode <= 0)
			{
				state_mode = TANQUINHO_STATE_MODE_EXIT;
			}
		}
		break;

	case TANQUINHO_STATE_MODE_2:
		if (state_mode_last != state_mode)
		{
			last_millis = current_millis;
			state_mode_last = state_mode;
			digitalWrite_sr(POS_SR_RELAY_3, 0);
		}
		if (current_millis - last_millis > TIME_MOTOR_ON)
		{
			state_mode = TANQUINHO_STATE_MODE_WAIT_1;
			if (mode <= 1)
			{
				state_mode = TANQUINHO_STATE_MODE_EXIT;
			}
		}
		break;

	case TANQUINHO_STATE_MODE_WAIT_1:
		if (state_mode_last != state_mode)
		{
			last_millis = current_millis;
			state_mode_last = state_mode;
			digitalWrite_sr(POS_SR_RELAY_3, 1);
		}
		if (current_millis - last_millis > TIME_MOTOR_OFF)
		{
			state_mode = TANQUINHO_STATE_MODE_3;
		}
		break;

	case TANQUINHO_STATE_MODE_3:
		if (state_mode_last != state_mode)
		{
			last_millis = current_millis;
			state_mode_last = state_mode;
			digitalWrite_sr(POS_SR_RELAY_3, 0);
		}
		if (current_millis - last_millis > TIME_MOTOR_ON)
		{
			state_mode = TANQUINHO_STATE_MODE_4;
			if (mode <= 2)
			{
				state_mode = TANQUINHO_STATE_MODE_EXIT;
			}
		}
		break;

	case TANQUINHO_STATE_MODE_4:
		if (state_mode_last != state_mode)
		{
			last_millis = current_millis;
			state_mode_last = state_mode;
			digitalWrite_sr(POS_SR_RELAY_3, 0);
		}
		if (current_millis - last_millis > TIME_MOTOR_ON)
		{
			state_mode = TANQUINHO_STATE_MODE_WAIT_2;
			if (mode <= 3)
			{
				state_mode = TANQUINHO_STATE_MODE_EXIT;
			}
		}
		break;

	case TANQUINHO_STATE_MODE_WAIT_2:
		if (state_mode_last != state_mode)
		{
			last_millis = current_millis;
			state_mode_last = state_mode;
			digitalWrite_sr(POS_SR_RELAY_3, 1);
		}
		if (current_millis - last_millis > TIME_MOTOR_OFF)
		{
			state_mode = TANQUINHO_STATE_MODE_5;
		}
		break;

	case TANQUINHO_STATE_MODE_5:
		if (state_mode_last != state_mode)
		{
			last_millis = current_millis;
			state_mode_last = state_mode;
			digitalWrite_sr(POS_SR_RELAY_3, 0);
		}
		if (current_millis - last_millis > TIME_MOTOR_ON)
		{
			state_mode = TANQUINHO_STATE_MODE_6;
			if (mode <= 4)
			{
				state_mode = TANQUINHO_STATE_MODE_EXIT;
			}
		}
		break;

	case TANQUINHO_STATE_MODE_6:
		if (state_mode_last != state_mode)
		{
			last_millis = current_millis;
			state_mode_last = state_mode;
			digitalWrite_sr(POS_SR_RELAY_3, 0);
		}
		if (current_millis - last_millis > TIME_MOTOR_ON)
		{
			state_mode = TANQUINHO_STATE_MODE_7;
			if (mode <= 5)
			{
				state_mode = TANQUINHO_STATE_MODE_EXIT;
			}
		}
		break;

	case TANQUINHO_STATE_MODE_7:
		if (state_mode_last != state_mode)
		{
			last_millis = current_millis;
			state_mode_last = state_mode;
			digitalWrite_sr(POS_SR_RELAY_3, 0);
		}
		if (current_millis - last_millis > TIME_MOTOR_ON)
		{
			state_mode = TANQUINHO_STATE_MODE_8;
			if (mode <= 6)
			{
				state_mode = TANQUINHO_STATE_MODE_EXIT;
			}
		}
		break;

	case TANQUINHO_STATE_MODE_8:
		if (state_mode_last != state_mode)
		{
			last_millis = current_millis;
			state_mode_last = state_mode;
			digitalWrite_sr(POS_SR_RELAY_3, 0);
		}
		if (current_millis - last_millis > TIME_MOTOR_ON)
		{
			state_mode = TANQUINHO_STATE_MODE_9;
			if (mode <= 7)
			{
				state_mode = TANQUINHO_STATE_MODE_EXIT;
			}
		}
		break;

	case TANQUINHO_STATE_MODE_9:
		if (state_mode_last != state_mode)
		{
			last_millis = current_millis;
			state_mode_last = state_mode;
			digitalWrite_sr(POS_SR_RELAY_3, 0);
		}
		if (current_millis - last_millis > TIME_MOTOR_ON)
		{
			state_mode = TANQUINHO_STATE_MODE_10;
			if (mode <= 8)
			{
				state_mode = TANQUINHO_STATE_MODE_EXIT;
			}
		}
		break;

	case TANQUINHO_STATE_MODE_10:
		if (state_mode_last != state_mode)
		{
			last_millis = current_millis;
			state_mode_last = state_mode;
			digitalWrite_sr(POS_SR_RELAY_3, 0);
		}
		if (current_millis - last_millis > TIME_MOTOR_ON)
		{
			state_mode = TANQUINHO_STATE_MODE_EXIT;
			if (mode <= 9)
			{
				state_mode = TANQUINHO_STATE_MODE_EXIT;
			}
		}
		break;

	case TANQUINHO_STATE_MODE_EXIT:
		tanquinho_state = TANQUINHO_STATE_WATER_OUT;
		digitalWrite_sr(POS_SR_RELAY_3, 1);
		
		// Desativa proteção do motor quando sai do modo wash
		safety_motor_active = false;
		break;
	}
}

void tanquinho_update()
{
	// Yield para manter o watchdog e WiFi felizes
	yield();
	
	tanquinho_state_update();

	if (button1.pressed())
	{
		tanquinho_pwr_button_handler();
	}

	if (button2.pressed())
	{
		tanquinho_act_button_handler();
	}
	
	// Yield adicional ao final
	yield();
}

uint8_t tanquinho_get_state()
{
	return (uint8_t)tanquinho_state;
}

uint8_t tanquinho_get_data(uint16_t *mode, uint16_t *water, uint8_t *cap)
{
	tanquinhoAnalogRead(mode, water);

	*cap = capacity;
	return 0;
}