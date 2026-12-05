// lume. - comunicacao por inclinacao (ESP-IDF)
#include <stdio.h>
#include <math.h>
#include "driver/gpio.h"
#include "driver/i2c_master.h"
#include "driver/spi_master.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "esp_attr.h"
#include "imagens.h"

#define PIN_DC   4   // D2
#define PIN_RST  5   // D3
#define PIN_SCL  8   // D8
#define PIN_SDA  10  // D10
#define PIN_I2C_SDA 6  // D4
#define PIN_I2C_SCL 7  // D5

// ===================== AJUSTES =====================
// Leituras X, Y, Z de cada posicao. Para recalibrar, mudar so esta tabela.
enum { REPOUSO, ESQUERDA, DIREITA, CIMA_LEVE, CIMA_TOTAL, BAIXO_TOTAL, N_POS, NENHUMA = -1 };
static const float POSICOES[N_POS][3] = {
    {-0.05f, -1.02f, -0.18f},   // repouso
    {-0.09f, -0.75f, -0.79f},   // esquerda
    { 0.19f, -0.85f,  0.42f},   // direita
    { 0.46f, -0.92f, -0.16f},   // cima leve
    { 0.70f, -0.73f, -0.20f},   // cima total
    {-0.82f, -0.40f, -0.34f},   // baixo total
};
#define TOLERANCIA   25.0f   // graus de folga a volta de cada posicao
#define FEEDBACK_MS  300     // aparece o ponto laranja
#define CONFIRMA_MS  2000    // manter a posicao para confirmar
#define VOLTA_LOGO_MS  6000  // depois disto volta ao logotipo
#define MODO_FIXO_MS   5000  // ecra do modo fica fixo, ignora movimentos
// ===================================================
static const char *NOMES[N_POS] = {"repouso", "esquerda", "direita", "cima leve", "cima total", "baixo total"};

static spi_device_handle_t ecra;
DMA_ATTR static uint8_t linha[480];

static void enviar(const uint8_t *d, int n, int dado) {
    spi_transaction_t t = { .length = n * 8, .tx_buffer = d };
    gpio_set_level(PIN_DC, dado);
    ESP_ERROR_CHECK(spi_device_polling_transmit(ecra, &t));
}

static void cmd(uint8_t c)  { DMA_ATTR static uint8_t b; b = c; enviar(&b, 1, 0); }
static void dado(uint8_t v) { DMA_ATTR static uint8_t b; b = v; enviar(&b, 1, 1); }
static void espera(int ms)  { vTaskDelay(pdMS_TO_TICKS(ms)); }

static void janela(uint8_t c) {
    cmd(c); dado(0); dado(0); dado(0); dado(239);
}

static void mostrar(int n) {   // imagem 240x240, 2 pixels por byte
    janela(0x2A);
    janela(0x2B);
    cmd(0x2C);
    for (int y = 0; y < 240; y++) {
        for (int x = 0; x < 240; x += 2) {
            uint8_t b = IMAGENS[n][y * 120 + x / 2];
            uint16_t c1 = PALETA[b >> 4], c2 = PALETA[b & 0x0F];
            linha[x * 2] = c1 >> 8;     linha[x * 2 + 1] = c1 & 0xFF;
            linha[x * 2 + 2] = c2 >> 8; linha[x * 2 + 3] = c2 & 0xFF;
        }
        enviar(linha, 480, 1);
    }
}

static void ponto(void) {   // quadrado laranja no canto superior direito
    cmd(0x2A); dado(0); dado(212); dado(0); dado(227);
    cmd(0x2B); dado(0); dado(12);  dado(0); dado(27);
    cmd(0x2C);
    for (int i = 0; i < 32; i += 2) {
        linha[i] = PALETA[2] >> 8;
        linha[i + 1] = PALETA[2] & 0xFF;
    }
    for (int y = 0; y < 16; y++) enviar(linha, 32, 1);
}

// Devolve a posicao mais parecida (menor angulo), ou NENHUMA
static int detetar(const float a[3]) {
    int melhor = NENHUMA;
    float menor = TOLERANCIA;
    for (int p = 0; p < N_POS; p++) {
        const float *r = POSICOES[p];
        float prod = a[0] * r[0] + a[1] * r[1] + a[2] * r[2];
        float na = sqrtf(a[0] * a[0] + a[1] * a[1] + a[2] * a[2]);
        float nr = sqrtf(r[0] * r[0] + r[1] * r[1] + r[2] * r[2]);
        float c = prod / (na * nr + 0.0001f);
        if (c > 1.0f) c = 1.0f;
        if (c < -1.0f) c = -1.0f;
        float ang = acosf(c) * 57.2958f;
        if (ang < menor) { menor = ang; melhor = p; }
    }
    return melhor;
}

static void iniciarEcra(void) {
    gpio_set_level(PIN_RST, 1); espera(100);
    gpio_set_level(PIN_RST, 0); espera(100);
    gpio_set_level(PIN_RST, 1); espera(200);

    cmd(0x01); espera(150);
    cmd(0x11); espera(150);
    cmd(0x3A); dado(0x55);
    cmd(0x36); dado(0x00);
    cmd(0x21);
    cmd(0x29); espera(100);
}

void app_main(void) {
    gpio_set_direction(PIN_DC, GPIO_MODE_OUTPUT);
    gpio_set_direction(PIN_RST, GPIO_MODE_OUTPUT);

    spi_bus_config_t bus = {
        .mosi_io_num = PIN_SDA, .miso_io_num = -1, .sclk_io_num = PIN_SCL,
        .quadwp_io_num = -1, .quadhd_io_num = -1, .max_transfer_sz = 480
    };
    spi_device_interface_config_t cfg = {
        .clock_speed_hz = 8000000, .mode = 3, .spics_io_num = -1, .queue_size = 1
    };
    ESP_ERROR_CHECK(spi_bus_initialize(SPI2_HOST, &bus, SPI_DMA_CH_AUTO));
    ESP_ERROR_CHECK(spi_bus_add_device(SPI2_HOST, &cfg, &ecra));

    // sensor
    i2c_master_bus_config_t i2c_cfg = {
        .i2c_port = I2C_NUM_0, .sda_io_num = PIN_I2C_SDA, .scl_io_num = PIN_I2C_SCL,
        .clk_source = I2C_CLK_SRC_DEFAULT, .glitch_ignore_cnt = 7,
        .flags.enable_internal_pullup = true
    };
    i2c_device_config_t mpu_cfg = {
        .dev_addr_length = I2C_ADDR_BIT_LEN_7, .device_address = 0x68, .scl_speed_hz = 100000
    };
    i2c_master_bus_handle_t i2c;
    i2c_master_dev_handle_t mpu;
    ESP_ERROR_CHECK(i2c_new_master_bus(&i2c_cfg, &i2c));
    ESP_ERROR_CHECK(i2c_master_bus_add_device(i2c, &mpu_cfg, &mpu));
    const uint8_t acordar[2] = {0x6B, 0x00};
    const uint8_t registo = 0x3B;

    espera(2000);
    iniciarEcra();
    mostrar(0);          // logotipo
    espera(2000);
    int modo = 0;
    mostrar(1);          // modo 1
    i2c_master_transmit(mpu, acordar, 2, 100);
    espera(100);

    float acel[3] = {POSICOES[0][0], POSICOES[0][1], POSICOES[0][2]};
    int anterior = REPOUSO, tempo = 0, contador = 0;
    int bloqueado = 1, temPonto = 0, atual = 1;
    int baixoUsado = 0, modoFixo = 0;
    TickType_t mostradoEm = xTaskGetTickCount();   // quando apareceu a imagem
    TickType_t inicio = xTaskGetTickCount();

    while (1) {
        uint8_t d[6];
        espera(20);
        if (i2c_master_transmit_receive(mpu, &registo, 1, d, 6, 100) != ESP_OK) {
            printf("Sem MPU6050\n");
            i2c_master_transmit(mpu, acordar, 2, 100);
            espera(500);
            continue;
        }
        for (int i = 0; i < 3; i++) {
            float v = (int16_t)((d[2 * i] << 8) | d[2 * i + 1]) / 16384.0f;
            acel[i] = 0.85f * acel[i] + 0.15f * v;   // suaviza tremores
        }
        int pos = detetar(acel);

        if (++contador >= 25) {
            contador = 0;
            printf("X=%.2f Y=%.2f Z=%.2f -> %s\n", acel[0], acel[1], acel[2],
                   pos == NENHUMA ? "-" : NOMES[pos]);
        }

        int visivel = (xTaskGetTickCount() - mostradoEm) * portTICK_PERIOD_MS;

        if (modoFixo) {                 // ecra do modo: nada muda durante 5 s
            if (visivel < MODO_FIXO_MS) continue;
            modoFixo = 0;
            inicio = xTaskGetTickCount();   // contagem do gesto comeca de novo
            anterior = pos;
        }

        if (atual != 0 && visivel >= VOLTA_LOGO_MS) {   // volta ao logotipo
            atual = 0;
            mostrar(atual);
            temPonto = 0;
        }

        if (pos != NENHUMA && pos != BAIXO_TOTAL) baixoUsado = 0;

        if (pos != anterior) {          // mudou de posicao: recomeca a contagem
            anterior = pos;
            inicio = xTaskGetTickCount();
            if (temPonto) { mostrar(atual); temPonto = 0; }
        }
        tempo = (xTaskGetTickCount() - inicio) * portTICK_PERIOD_MS;

        if (pos == REPOUSO) {
            bloqueado = 0;              // pronto para novo gesto
        }

        // mudar de modo nao exige voltar ao repouso
        int pode = (pos == BAIXO_TOTAL) ? !baixoUsado : (pos != REPOUSO && !bloqueado);

        if (pos != NENHUMA && pode) {
            if (!temPonto && tempo >= FEEDBACK_MS) { ponto(); temPonto = 1; }
            if (tempo >= CONFIRMA_MS) {
                if (pos == BAIXO_TOTAL) {
                    modo = 1 - modo;
                    atual = 1 + modo;   // imagem do modo
                    baixoUsado = 1;
                    modoFixo = 1;
                } else {
                    atual = 3 + modo * 4 + (pos - ESQUERDA); // mensagem
                }
                mostrar(atual);
                mostradoEm = xTaskGetTickCount();
                temPonto = 0;
                bloqueado = 1;
            }
        }
    }
}
