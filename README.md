# [L.U.M.E]

> LUME é um dispositivo portátil de comunicação assistiva desenvolvido para pessoas não verbais ou com dificuldades na comunicação oral.

![LUME](media/1.png)

**Dupla:** Daniel Gonçalves · Mariana Ferretto  
**Turma:** TM  
**Design de Inovação · Exercício Final de Computação Física · ESELx 2026/27**

---

## a) Conceito / Motivação

A LUME transforma movimentos de inclinação em mensagens visuais, permitindo a pessoas com dificuldades temporárias ou permanentes de comunicação verbal expressar necessidades sem recorrer à fala.

O dispositivo destina-se a utilizadores que mantenham capacidade motora suficiente para controlar a orientação de um pequeno objeto portátil.

O projeto procura promover a autonomia na comunicação, permitindo que o utilizador tome a iniciativa de expressar necessidades básicas, físicas e emocionais, em vez de depender exclusivamente de perguntas realizadas por terceiros.

## a.1) Nota de implementação:
Embora o template de referência utilize Arduino Framework e o ficheiro main.cpp, a LUME foi desenvolvida com ESP-IDF, em linguagem C, através do PlatformIO. Esta adaptação deve-se à utilização da placa Seeed Studio XIAO ESP32-C3 e das respetivas bibliotecas e APIs. O código principal encontra-se em src/main.c, com inicialização através de app_main().

## b) Referências

Referências conceptuais e de design que sustentam o desenvolvimento do projeto:

- **[Veronica Vanti & Andrei Vince / Neevel](https://neevel.org/)** — Referência conceptual para a definição da motivação e da abordagem da LUME enquanto dispositivo de comunicação assistiva.
- **[Passakorn Kulkliang / PEBO](https://www.behance.net/gallery/255194709/PEBO)** — Referência formal para o desenvolvimento da linguagem visual da LUME, através de formas orgânicas, volumes arredondados e uma estética simples e discreta, adaptada à utilização portátil.

![Referência visual](media/referencia.png)

## c) Inputs / Outputs

### Componentes

| Componente | Quantidade | Função no projeto | Input / Output |
|------------|-----------:|-------------------|----------------|
| Seeed XIAO ESP32-C3 | 1 | Microcontrolador responsável pelo processamento e controlo do sistema | Processamento |
| MPU6050 | 1 | Sensor inercial que deteta a orientação e a inclinação do dispositivo | Input |
| Ecrã TFT ST7789VW 1.28" | 1 | Apresentação visual das mensagens selecionadas | Output |
| Bateria Li-Po 3.7V 500mAh | 1 | Alimentação portátil do dispositivo | — |
| Módulo de alimentação / extensão | 1 | Integração do sistema de alimentação | — |
| Protoboard de soldadura e fios | — | Interligação dos componentes eletrónicos | — |

**MPU6050** — sensor inercial com acelerómetro e giroscópio de três eixos, ligado ao microcontrolador através da interface I²C. O código atual utiliza os dados do acelerómetro para reconhecer as inclinações.

**Seeed XIAO ESP32-C3** — microcontrolador central responsável pela leitura do sensor, processamento dos movimentos e controlo do ecrã.

**Ecrã TFT ST7789VW** — ecrã de 1.28", com resolução de 240 × 240 píxeis, ligado através da interface SPI e utilizado para apresentar as mensagens visuais.

**Bateria Li-Po (3.7V)** — fonte de alimentação portátil do dispositivo.

**Módulo de alimentação / extensão** — componente integrado no percurso de alimentação do circuito.

### Esquema do circuito

O circuito utiliza a interface I²C para a comunicação com o sensor MPU6050 e a interface SPI para a comunicação com o ecrã TFT. Todos os componentes partilham a ligação de GND.

![Esquema do circuito](media/esquema.png)

| Pino da XIAO ESP32-C3 | Ligado a |
|----------------------|----------|
| 3V3 | VCC do ecrã e do MPU6050 |
| GND | GND do ecrã e do MPU6050 |
| D2 / GPIO4 | DC do ecrã |
| D3 / GPIO5 | RST do ecrã |
| D8 / GPIO8 | SCK do ecrã |
| D10 / GPIO10 | SDA / MOSI do ecrã |
| D4 / GPIO6 | SDA do MPU6050 |
| D5 / GPIO7 | SCL do MPU6050 |

## d) MCU + Algoritmo

### Como funciona

A LUME utiliza uma placa Seeed Studio XIAO ESP32-C3 como unidade central de processamento. O programa foi desenvolvido em linguagem C, utilizando o framework ESP-IDF.

Na inicialização, a função `app_main()` configura as interfaces SPI e I²C, inicializa o ecrã TFT e estabelece a comunicação com o sensor MPU6050.

Durante a execução, o microcontrolador lê continuamente os valores dos três eixos do acelerómetro, aplica uma filtragem aos dados e compara a orientação detetada com posições de referência previamente definidas.

Quando uma inclinação é mantida durante o tempo de confirmação, o gesto é reconhecido e a mensagem correspondente é apresentada no ecrã. Um gesto específico permite alternar entre as duas categorias de mensagens.

![Funcionamento da LUME](media/funcionamento.png)

```text
INICIALIZAÇÃO
    ↓
Configurar o ecrã e o sensor
    ↓
Ler os valores do acelerómetro
    ↓
Filtrar os valores dos eixos X, Y e Z
    ↓
Comparar a orientação com as posições de referência
    ↓
O gesto mantém-se durante o tempo de confirmação?
    ↓
SIM → Apresentar a mensagem correspondente
    ↓
NÃO → Continuar a leitura do sensor
```

### Calibração

Foram definidas seis posições de referência para o reconhecimento dos movimentos: repouso, esquerda, direita, inclinação superior ligeira, inclinação superior total e inclinação inferior total.

A identificação é realizada através da comparação angular entre os valores do acelerómetro e os vetores de referência definidos no código.

| Situação | Parâmetro configurado |
|----------|----------------------:|
| Tolerância angular | 25° |
| Feedback visual de seleção | 300 ms |
| Tempo de confirmação do gesto | 2000 ms |
| Regresso ao ecrã inicial | 6000 ms |
| Filtragem das leituras | 85% anterior / 15% atual |

### Código

O código está em [`src/main.c`](src/main.c) (projeto PlatformIO com framework ESP-IDF) e está comentado.

## e) Referências técnicas

- **[Seeed Studio / XIAO ESP32-C3](https://wiki.seeedstudio.com/XIAO_ESP32C3_Getting_Started/)** — Documentação da placa utilizada, incluindo características técnicas, alimentação e identificação dos pinos.
- **[ESP-IDF Programming Guide](https://docs.espressif.com/projects/esp-idf/en/stable/esp32c3/)** — Documentação utilizada como apoio à programação do microcontrolador e à configuração das interfaces de comunicação.
- **[TDK InvenSense / MPU-6050](https://invensense.tdk.com/products/motion-tracking/6-axis/mpu-6050/)** — Informação técnica sobre o sensor inercial e o funcionamento do acelerómetro e giroscópio.
- **[JOY-IT](https://joy-it.net/)** — Documentação técnica de apoio ao ecrã TFT e à sua interface de comunicação SPI.

## Registo do protótipo

![Protótipo em uso](media/prototipo.png)

**Vídeo:** [Demonstração da LUME](https://youtu.be/L7ln1FKAL98)

## Processo

O desenvolvimento da LUME envolveu a exploração do conceito, a seleção dos componentes eletrónicos, a programação do sistema e a integração dos elementos num dispositivo portátil.

- **Iteração 1:** Desenvolvimento inicial do conceito de comunicação assistiva através de movimentos de inclinação e definição das necessidades a representar.
- **Iteração 2:** Experimentação com o sensor MPU6050, configuração das ligações I²C e SPI e desenvolvimento do reconhecimento das posições.
- **Iteração 3:** Desenvolvimento do código em ESP-IDF e associação dos gestos às mensagens apresentadas no ecrã.
- **Iteração 4:** Integração dos componentes e desenvolvimento da linguagem formal do dispositivo, procurando uma solução portátil, orgânica e discreta.

## Uso de IA

Foi utilizado o ChatGPT como apoio à investigação, ao desenvolvimento geral do projeto, à compreensão dos componentes eletrónicos e à resolução de problemas técnicos.

Foi também utilizado o Claude como ferramenta de assistência ao desenvolvimento do código operacional final, incluindo a estruturação e implementação da lógica de reconhecimento dos movimentos, foi utilizado para converter as imagens, explicar e implementar funções que não conheciamos, realizar calculos necessários para a temporização de algumas funções.