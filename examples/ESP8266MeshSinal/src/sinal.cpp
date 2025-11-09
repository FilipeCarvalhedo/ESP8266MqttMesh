#include "sinal.h"
#include "Arduino.h"
#include "stdint.h"

#include <Button.h>

#define SINAL_MAIN_RED_PIN 4
#define SINAL_MAIN_GREEN_PIN 14
#define SINAL_MAIN_YELLOW_PIN 13
#define SINAL_AUX_RED_PIN 12
#define SINAL_AUX_GREEN_PIN 15
#define SINAL_BUTTON_PIN 5

#define SINAL_TEMPO_FECHADO 15000
#define SINAL_TEMPO_ABERTO 10000
#define SINAL_TEMPO_ATENCAO 5000
#define SINAL_TEMPO_MINIMO_BOTAO 10000


Button button1(SINAL_BUTTON_PIN, 10); // Connect your button between pin 2 and GND
// Button button2(PIN_BUTTON_2); // Connect your button between pin 2 and GND

typedef enum
{
	SINAL_STATE_CARRO_FECHADO = 0,
	SINAL_STATE_CARRO_ABERTO,
	SINAL_STATE_CARRO_ATENCAO,
	SINAL_STATE_CARRO_ABERTO_BOTAO_LIBERADO,
} sinal_state_mode_e;

static uint32_t last_millis = 0;

sinal_state_mode_e state_mode = SINAL_STATE_CARRO_ABERTO;
sinal_state_mode_e state_mode_last;

void sinal_state_mode_update();


uint32_t debaucing_sinal_button = 0;

uint8_t button_pressed = 0;


void sinal_button_handler()
{
	button_pressed = 1;
}

void sinal_carro_fechado()
{
	digitalWrite(SINAL_MAIN_RED_PIN, HIGH);
	digitalWrite(SINAL_MAIN_GREEN_PIN, LOW);
	digitalWrite(SINAL_MAIN_YELLOW_PIN, LOW);
	digitalWrite(SINAL_AUX_RED_PIN, LOW);
	digitalWrite(SINAL_AUX_GREEN_PIN, HIGH);
}

void sinal_carro_aberto()
{
	digitalWrite(SINAL_MAIN_RED_PIN, LOW);
	digitalWrite(SINAL_MAIN_GREEN_PIN, HIGH);
	digitalWrite(SINAL_MAIN_YELLOW_PIN, LOW);
	digitalWrite(SINAL_AUX_RED_PIN, HIGH);
	digitalWrite(SINAL_AUX_GREEN_PIN, LOW);
}

void sinal_carro_atencao()
{
	digitalWrite(SINAL_MAIN_RED_PIN, LOW);
	digitalWrite(SINAL_MAIN_GREEN_PIN, LOW);
	digitalWrite(SINAL_MAIN_YELLOW_PIN, HIGH);
	digitalWrite(SINAL_AUX_RED_PIN, HIGH);
	digitalWrite(SINAL_AUX_GREEN_PIN, LOW);
}

#include <ESP8266WiFi.h>
#include "c_types.h"

extern "C" 
{
  #include "user_interface.h"
}

void sinal_init()
{

	pinMode(SINAL_MAIN_RED_PIN, OUTPUT);
	pinMode(SINAL_MAIN_GREEN_PIN, OUTPUT);
	pinMode(SINAL_MAIN_YELLOW_PIN, OUTPUT);
	pinMode(SINAL_AUX_RED_PIN, OUTPUT);
	pinMode(SINAL_AUX_GREEN_PIN, OUTPUT);
	pinMode(SINAL_BUTTON_PIN, INPUT);

	// digitalWrite(SINAL_MAIN_RED_PIN, HIGH);
	// delay(1000);
	// digitalWrite(SINAL_MAIN_RED_PIN, LOW);
	// delay(1000);

	
	// digitalWrite(SINAL_MAIN_GREEN_PIN, HIGH);
	// delay(1000);
	// digitalWrite(SINAL_MAIN_GREEN_PIN, LOW);
	// delay(1000);

	
	// digitalWrite(SINAL_MAIN_YELLOW_PIN, HIGH);
	// delay(1000);
	// digitalWrite(SINAL_MAIN_YELLOW_PIN, LOW);
	// delay(1000);

	
	// digitalWrite(SINAL_AUX_RED_PIN, HIGH);
	// delay(1000);
	// digitalWrite(SINAL_AUX_RED_PIN, LOW);
	// delay(1000);

	
	// digitalWrite(SINAL_AUX_GREEN_PIN, HIGH);
	// delay(1000);
	// digitalWrite(SINAL_AUX_GREEN_PIN, LOW);
	// delay(1000);

	button1.begin();

	attachInterrupt(digitalPinToInterrupt(SINAL_BUTTON_PIN), sinal_button_handler, RISING);
	// attachInterrupt(digitalPinToInterrupt(PIN_BUTTON_2), tanquinho_act_button_handler, FALLING);

	wifi_set_sleep_type(LIGHT_SLEEP_T);
}



bool  wifi_sleeping = false;

void callback() 
{
  Serial.print("Wake Up millis = ");
  Serial.println(millis());
  Serial.flush();
}

void light_sleep(){
	wifi_station_disconnect();
	wifi_set_opmode_current(NULL_MODE);
	wifi_fpm_set_sleep_type(LIGHT_SLEEP_T); // set sleep type, the above    posters wifi_set_sleep_type() didnt seem to work for me although it did let me compile and upload with no errors 
	wifi_fpm_open(); // Enables force sleep
	gpio_pin_wakeup_enable(GPIO_ID_PIN(2), GPIO_PIN_INTR_LOLEVEL); // GPIO_ID_PIN(2) corresponds to GPIO2 on ESP8266-01 , GPIO_PIN_INTR_LOLEVEL for a logic low, can also do other interrupts, see gpio.h above
	wifi_fpm_do_sleep(0xFFFFFFF); // Sleep for longest possible time
  }

void sinal_state_update()
{
	uint32_t current_millis = millis();

	if (state_mode_last != state_mode)
	{
		Serial.print("State Mode: ");
		Serial.println(state_mode);
	}

	switch (state_mode)
	{
	case SINAL_STATE_CARRO_ABERTO:
		if (state_mode_last != state_mode)
		{
			last_millis = current_millis;
			state_mode_last = state_mode;

			button_pressed = 0;

			sinal_carro_aberto();
		}

		// delay(SINAL_TEMPO_ABERTO * 1000);
		// state_mode = SINAL_STATE_CARRO_ATENCAO;

		if (current_millis - last_millis > SINAL_TEMPO_ABERTO && button_pressed)
		{
			state_mode = SINAL_STATE_CARRO_ATENCAO;
		}
		break;

	case SINAL_STATE_CARRO_FECHADO:
		if (state_mode_last != state_mode)
		{
			last_millis = current_millis;
			state_mode_last = state_mode;

			sinal_carro_fechado();
		}

		// delay(SINAL_TEMPO_FECHADO * 1000);
		// state_mode = SINAL_STATE_CARRO_ABERTO;

		if (current_millis - last_millis > SINAL_TEMPO_FECHADO)
		{
			state_mode = SINAL_STATE_CARRO_ABERTO;
		}
		break;

	case SINAL_STATE_CARRO_ATENCAO:
		if (state_mode_last != state_mode)
		{
			last_millis = current_millis;
			state_mode_last = state_mode;

			sinal_carro_atencao();
		}
		// delay(SINAL_TEMPO_ATENCAO * 1000);
		// state_mode = SINAL_STATE_CARRO_FECHADO;

		if (current_millis - last_millis > SINAL_TEMPO_ATENCAO)
		{
			state_mode = SINAL_STATE_CARRO_FECHADO;
		}
		break;

	case SINAL_STATE_CARRO_ABERTO_BOTAO_LIBERADO:
		if (state_mode_last != state_mode)
		{
			last_millis = current_millis;
			state_mode_last = state_mode;
		}
		if (current_millis - last_millis > SINAL_TEMPO_MINIMO_BOTAO)
		{
			state_mode = SINAL_STATE_CARRO_FECHADO;
		}
		break;
	}
}

void sinal_update()
{
	sinal_state_update();

	// Serial.print("Debug: ");
	// Serial.println(digitalRead(SINAL_BUTTON_PIN));

	if (button1.pressed())
	{
		sinal_button_handler();
	}
}

uint8_t sinal_get_state()
{
	return (uint8_t)state_mode;
}
