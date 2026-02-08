#include <stdio.h>
#include <string.h>
#include "pico/stdlib.h"
#include "hardware/i2c.h"
#include "hardware/gpio.h"
#include "headers/sensors.h"
#include "headers/aht10.h"
#include "headers/bh1750.h"
#include "headers/ssd1306.h"
#include "headers/tinyml.h"

// 👉 proteção contra dupla inicialização
static bool sensors_initialized = false;

#define I2C_PORT i2c0
#define SDA_PIN 0
#define SCL_PIN 1

#define BUZZER_PIN 21

const uint I2C_SDA = 14;
const uint I2C_SCL = 15;

const char* classe_to_string(ambiente_t c)
{
    switch (c) {
        case DIA_QUENTE_SECO:  return "Dia quente seco";
        case DIA_QUENTE_UMIDO: return "Dia quente umido";
        case DIA_AMENO:        return "Dia ameno";
        case NOITE_FRIA_SECA:  return "Noite fria seca";
        case NOITE_FRIA_UMIDA: return "Noite fria umida";
        case NOITE_QUENTE:     return "Noite quente";
        default:               return "Desconhecido";
    }
}

void inicializa_display(){
    // Inicialização do i2c
    i2c_init(i2c1, ssd1306_i2c_clock * 1000);
    gpio_set_function(I2C_SDA, GPIO_FUNC_I2C);
    gpio_set_function(I2C_SCL, GPIO_FUNC_I2C);
    gpio_pull_up(I2C_SDA);
    gpio_pull_up(I2C_SCL);

    // Processo de inicialização completo do OLED SSD1306
    printf("[Sensors] Inicializando SSD1306...\n");
    ssd1306_init();
}

void inicializa_pinos(){
    i2c_init(I2C_PORT, 100 * 1000);
    gpio_set_function(SDA_PIN, GPIO_FUNC_I2C);
    gpio_set_function(SCL_PIN, GPIO_FUNC_I2C);
    //gpio_pull_up(SDA_PIN);
    //gpio_pull_up(SCL_PIN);
}

void mostra_mensagem_display(const char *msg, float temperature, float humidity, float lux) {
    struct render_area frame_area = {
        .start_column = 0,
        .end_column = ssd1306_width - 1,
        .start_page = 0,
        .end_page = ssd1306_n_pages - 1
    };

    calculate_render_area_buffer_length(&frame_area);

    // Limpar o buffer do display
    uint8_t ssd[ssd1306_buffer_length];
    memset(ssd, 0, ssd1306_buffer_length);

    // Montar texto para exibição
    char linha1[22];  // buffer para primeira linha
    char linha2[22];  // buffer para segunda linha
    char linha3[22];  // buffer para terceira linha
    char linha4[22];  // buffer para quarta linha

    /*if (msg != NULL) {
        strncpy(linha1, "  Mensagem:", sizeof(linha1));
        linha1[sizeof(linha1) - 1] = '\0'; // Garantir null-termination
        strncpy(linha2, msg, sizeof(linha2));
        linha2[sizeof(linha2) - 1] = '\0';
        strncpy(linha3, msg, sizeof(linha3));
        linha3[sizeof(linha3) - 1] = '\0';
    } else {*/
        snprintf(linha1, sizeof(linha1), "%s", msg);
        snprintf(linha2, sizeof(linha1), "Temp: %.2f C", temperature);
        snprintf(linha3, sizeof(linha2), "Umid: %.2f %%", humidity);
        snprintf(linha4, sizeof(linha3), "Lux: %.2f", lux);
    //}

    // Escrever no display
    ssd1306_draw_string(ssd, 0, 0, linha1);
    ssd1306_draw_string(ssd, 0, 10, linha2);
    ssd1306_draw_string(ssd, 0, 20, linha3);
    ssd1306_draw_string(ssd, 0, 30, linha4);

    render_on_display(ssd, &frame_area);
}

void inicializa_buzzer(){
    gpio_init(BUZZER_PIN);
    gpio_set_dir(BUZZER_PIN, GPIO_OUT);
    gpio_put(BUZZER_PIN, 0);
}

// Função para gerar tons no buzzer
void tone(uint buzzer, uint frequencia, uint duracao) {
    uint32_t periodo = 1000000 / frequencia; 
    uint32_t meio_periodo = periodo / 2;    
    uint32_t ciclos = frequencia * duracao / 1000;

    for (uint32_t i = 0; i < ciclos; i++) {
        gpio_put(buzzer, 1); 
        sleep_us(meio_periodo);
        gpio_put(buzzer, 0); 
        sleep_us(meio_periodo);
    }
}

bool sensors_init(void) {
    if (sensors_initialized) {
        printf("[Sensors] Já inicializado, pulando...\n");
        return true;
    }

    printf("[Sensors] Inicializando display...\n");
    inicializa_display();
    printf("[Sensors] Inicializando pinos...\n");
    inicializa_pinos();

    sleep_ms(1000);

    //printf("[Sensors] Inicializando AHT10...\n");
    if (!aht10_init(I2C_PORT)) {
        printf("Erro ao iniciar o AHT10\n");
        return 1;
    }
    sleep_ms(200);

    printf("[Sensors] Inicializando BH1750...\n");
    //bh1750_init(I2C_PORT, SDA_PIN, SCL_PIN);
    bh1750_init(I2C_PORT);

    printf("[Sensors] Inicializando Buzzer...\n");
    inicializa_buzzer();

    sensors_initialized = true;
    printf("[Sensors] Inicialização concluída ✅\n");

    return true;
}

bool sensors_read(sensors_data_t* data) {
    if (!data) return false;

    float lux, temperature, humidity;

    if (!aht10_read(&temperature, &humidity)) {
        temperature = 0.0f;
        humidity = 0.0f;
    }

    lux = bh1750_read_lux();

    //tocar o buzzer
    //tone(BUZZER_PIN, 200, 500); 
    //sleep_ms(2000);  
    //gpio_put(BUZZER_PIN, 0);

    data->aht_temperature = temperature;
    data->aht_humidity    = humidity;
    //data->bme_temperature = NULL;
    //data->bme_pressure    = NULL;
    data->lux             = lux;

    //printf("[Sensors] AHT10: %.1fC %.1f%%\n", data->aht_temperature, data->aht_humidity);
    //printf("[Sensors] BME280: %.1fC %.0fPa\n", NULL, NULL);
    //printf("[Sensors] BH1750: %.0f lux\n", data->lux);

    //printf("Luminosidade: %.2f °C | Temperatura: %.2f °C | Umidade: %.2f %%\n", lux, temperature, humidity);
    //mostra_mensagem_display(NULL, data->aht_temperature, data->aht_humidity, data->lux);
    tinyml_input_t in;
    ambiente_t classe;

    in.temperatura  = data->aht_temperature;
    in.umidade      = data->aht_humidity;
    in.luminosidade = data->lux;

    classe = tinyml_predict(&in);

    const char *classe_str = classe_to_string(classe);

    //printf("[TinyML] Classe = %s (%d)\n", classe_str, classe);

    mostra_mensagem_display(classe_str, in.temperatura, in.umidade, in.luminosidade);

    return true;
}

/*void sensors_buzzer(uint16_t duration) {
    gpio_put(BUZZER_PIN, 1);
    sleep_ms(duration);
    gpio_put(BUZZER_PIN, 0);
}*/
