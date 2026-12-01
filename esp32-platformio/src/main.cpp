#include <Arduino.h>
#include "AdafruitIO_WiFi.h"
#include "secrets.h"

// Pinos do circuito
const int LED_PIN = 14;
const int BOTAO_PIN = 27;
const int LDR_PIN = 34;

// Conexão com o Adafruit IO
AdafruitIO_WiFi io(IO_USERNAME, IO_KEY, WIFI_SSID, WIFI_PASS);
AdafruitIO_Feed *feedEstadoLed = io.feed("estadoled");
AdafruitIO_Feed *feedLuminosidade = io.feed("luminosidade");

// Desafio final: feeds do modo automático
AdafruitIO_Feed *feedModoAutomatico = io.feed("modoautomatico");
AdafruitIO_Feed *feedLimiteLuz = io.feed("limiteluz");

// Estado compartilhado do LED
bool estadoLed = false;

// Desafio final: controle do modo automático
bool modoAutomatico = false;
int limiteLuz = 30;
const int HISTERESE = 3;          // margem para evitar oscilações perto do limite
bool corrigirEstadoLed = false;   // republica o estado real após comando ignorado

// Controle de debounce do botão
int ultimaLeituraBotao = HIGH;
int estadoBotaoEstavel = HIGH;
unsigned long ultimaMudancaBotao = 0;
const unsigned long TEMPO_DEBOUNCE = 50;

// Controle do envio periódico do LDR
unsigned long ultimoEnvioLdr = 0;
const unsigned long INTERVALO_LDR = 3000;
int luminosidadeAnterior = -1;

// Protótipos das funções
void handleEstadoLed(AdafruitIO_Data *data);
void atualizarLed();
void publicarEstadoLed();
void verificarBotao();
int lerLuminosidadePercentual();
void handleModoAutomatico(AdafruitIO_Data *data);
void handleLimiteLuz(AdafruitIO_Data *data);
void aplicarModoAutomatico(int luminosidade);

void setup()
{
    Serial.begin(115200);

    pinMode(LED_PIN, OUTPUT);
    digitalWrite(LED_PIN, LOW);
    pinMode(BOTAO_PIN, INPUT_PULLUP);

    // ADC de 12 bits: valores de 0 a 4095
    analogReadResolution(12);
    pinMode(LDR_PIN, INPUT);

    // Registra a callback que recebe comandos remotos
    feedEstadoLed->onMessage(handleEstadoLed);
    feedModoAutomatico->onMessage(handleModoAutomatico);
    feedLimiteLuz->onMessage(handleLimiteLuz);

    Serial.println("Conectando ao Adafruit IO...");
    io.connect();

    while (io.status() < AIO_CONNECTED)
    {
        Serial.print(".");
        delay(500);
    }

    Serial.println();
    Serial.println(io.statusText());

    // Recupera o último estado armazenado no feed
    feedEstadoLed->get();
    feedModoAutomatico->get();
    feedLimiteLuz->get();
}

void loop()
{
    // Mantém a comunicação ativa e processa mensagens
    io.run();
    verificarBotao();

    // Desafio final: devolve ao feed o estado real após um comando ignorado
    if (corrigirEstadoLed)
    {
        corrigirEstadoLed = false;
        publicarEstadoLed();
    }

    // Realiza uma nova leitura a cada 3 segundos
    if (millis() - ultimoEnvioLdr >= INTERVALO_LDR)
    {
        ultimoEnvioLdr = millis();
        int luminosidadeAtual = lerLuminosidadePercentual();

        Serial.print("Luminosidade: ");
        Serial.print(luminosidadeAtual);
        Serial.println("%");

        // Publica somente quando o valor se alterar
        if (luminosidadeAtual != luminosidadeAnterior)
        {
            if (feedLuminosidade->save(luminosidadeAtual))
            {
                luminosidadeAnterior = luminosidadeAtual;
            }
        }

        // Desafio final: controla o LED pela luminosidade
        if (modoAutomatico)
        {
            aplicarModoAutomatico(luminosidadeAtual);
        }
    }
}

// Callback: recebe um comando publicado no feed estadoled
void handleEstadoLed(AdafruitIO_Data *data)
{
    String valorRecebido = data->toString();
    valorRecebido.trim();
    valorRecebido.toLowerCase();

    bool novoEstado;
    if (valorRecebido == "true")
    {
        novoEstado = true;
    }
    else if (valorRecebido == "false")
    {
        novoEstado = false;
    }
    else
    {
        Serial.println("Valor recebido não reconhecido.");
        return;
    }

    // Desafio final: no modo automático, comandos manuais são ignorados
    if (modoAutomatico && novoEstado != estadoLed)
    {
        Serial.println("Modo automático ativo: comando manual ignorado.");
        corrigirEstadoLed = true;
        return;
    }

    estadoLed = novoEstado;

    // Atualiza o LED sem publicar novamente o comando recebido
    atualizarLed();
    Serial.print("Estado recebido: ");
    Serial.println(valorRecebido);
}

void atualizarLed()
{
    digitalWrite(LED_PIN, estadoLed ? HIGH : LOW);
}

void publicarEstadoLed()
{
    // String evita o warning de conversão de literal para char*
    String valor = estadoLed ? "true" : "false";

    if (feedEstadoLed->save(valor))
    {
        Serial.print("Estado enviado: ");
        Serial.println(valor);
    }
    else
    {
        Serial.println("Não foi possível publicar o estado.");
    }
}

void verificarBotao()
{
    int leituraAtual = digitalRead(BOTAO_PIN);

    // Registra o instante em que a leitura se alterou
    if (leituraAtual != ultimaLeituraBotao)
    {
        ultimaMudancaBotao = millis();
        ultimaLeituraBotao = leituraAtual;
    }

    // Aceita apenas alterações estáveis por 50 ms
    if (millis() - ultimaMudancaBotao >= TEMPO_DEBOUNCE)
    {
        if (leituraAtual != estadoBotaoEstavel)
        {
            estadoBotaoEstavel = leituraAtual;

            // INPUT_PULLUP: LOW indica pressionamento
            if (estadoBotaoEstavel == LOW)
            {
                // Desafio final: botão físico ignorado no modo automático
                if (modoAutomatico)
                {
                    Serial.println("Modo automático ativo: botão ignorado.");
                    return;
                }

                estadoLed = !estadoLed;
                atualizarLed();
                publicarEstadoLed();
            }
        }
    }
}

int lerLuminosidadePercentual()
{
    // Lê o sinal analógico do divisor de tensão
    int leitura = analogRead(LDR_PIN);

    // Converte a escala do ADC para 0 a 100
    int percentual = map(leitura, 0, 4095, 0, 100);
    return constrain(percentual, 0, 100);
}

// Desafio final: recebe true ou false do feed modoautomatico
void handleModoAutomatico(AdafruitIO_Data *data)
{
    String valorRecebido = data->toString();
    valorRecebido.trim();
    valorRecebido.toLowerCase();

    if (valorRecebido == "true")
    {
        modoAutomatico = true;
    }
    else if (valorRecebido == "false")
    {
        modoAutomatico = false;
    }
    else
    {
        Serial.println("Modo recebido não reconhecido.");
        return;
    }

    Serial.print("Modo automático: ");
    Serial.println(modoAutomatico ? "ativado" : "desativado");
}

// Desafio final: recebe um valor de 0 a 100 do feed limiteluz
void handleLimiteLuz(AdafruitIO_Data *data)
{
    int valorRecebido = data->toInt();

    if (valorRecebido < 0 || valorRecebido > 100)
    {
        Serial.println("Limite recebido fora da faixa de 0 a 100.");
        return;
    }

    limiteLuz = valorRecebido;
    Serial.print("Limite de luz: ");
    Serial.print(limiteLuz);
    Serial.println("%");
}

// Desafio final: liga abaixo do limite e desliga ao voltar acima dele
void aplicarModoAutomatico(int luminosidade)
{
    bool novoEstado = estadoLed;

    if (luminosidade < limiteLuz)
    {
        novoEstado = true;
    }
    else if (luminosidade >= limiteLuz + HISTERESE)
    {
        novoEstado = false;
    }

    // Publica em estadoled somente quando o estado mudar
    if (novoEstado != estadoLed)
    {
        estadoLed = novoEstado;
        atualizarLed();
        publicarEstadoLed();
    }
}