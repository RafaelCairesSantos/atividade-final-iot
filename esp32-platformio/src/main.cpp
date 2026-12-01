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
bool atualizarAutomaticoAgora = false;

// Controle da sincronização inicial com os feeds do Adafruit IO
bool estadoLedSincronizado = false;
bool modoAutomaticoSincronizado = false;
bool limiteLuzSincronizado = false;
unsigned long inicioSincronizacao = 0;
const unsigned long TEMPO_SINCRONIZACAO_INICIAL = 5000;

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
bool interpretarBooleano(String valor, bool &resultado);
bool publicarBooleano(AdafruitIO_Feed *feed, bool valor, const char *rotulo);
bool publicarEstadoLed();
bool publicarModoAutomatico();
bool publicarLimiteLuz();
void verificarSincronizacaoInicial();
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
    inicioSincronizacao = millis();
}

void loop()
{
    // Mantém a comunicação ativa e processa mensagens
    io.run();
    verificarBotao();
    verificarSincronizacaoInicial();

    // Desafio final: devolve ao feed o estado real após um comando ignorado
    if (corrigirEstadoLed)
    {
        corrigirEstadoLed = false;
        publicarEstadoLed();
    }

    // Aplica imediatamente quando o modo automático ou limite forem atualizados
    if (atualizarAutomaticoAgora)
    {
        atualizarAutomaticoAgora = false;
        if (modoAutomatico)
        {
            aplicarModoAutomatico(lerLuminosidadePercentual());
        }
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
    bool novoEstado;
    if (!interpretarBooleano(valorRecebido, novoEstado))
    {
        Serial.println("Valor recebido não reconhecido.");
        return;
    }

    // Desafio final: no modo automático, comandos manuais são ignorados após a carga inicial
    if (estadoLedSincronizado && modoAutomatico && novoEstado != estadoLed)
    {
        Serial.println("Modo automático ativo: comando manual ignorado.");
        corrigirEstadoLed = true;
        return;
    }

    bool primeiraSincronizacao = !estadoLedSincronizado;
    estadoLed = novoEstado;
    estadoLedSincronizado = true;

    // Atualiza o LED sem publicar novamente o comando recebido
    atualizarLed();
    Serial.print("Estado recebido: ");
    Serial.println(novoEstado ? "true" : "false");

    if (primeiraSincronizacao && modoAutomatico)
    {
        atualizarAutomaticoAgora = true;
    }
}

void atualizarLed()
{
    digitalWrite(LED_PIN, estadoLed ? HIGH : LOW);
}

bool interpretarBooleano(String valor, bool &resultado)
{
    valor.trim();
    valor.toLowerCase();

    if (valor == "true" || valor == "1" || valor == "on")
    {
        resultado = true;
        return true;
    }

    if (valor == "false" || valor == "0" || valor == "off")
    {
        resultado = false;
        return true;
    }

    return false;
}

bool publicarBooleano(AdafruitIO_Feed *feed, bool valor, const char *rotulo)
{
    // String evita o warning de conversão de literal para char*
    String texto = valor ? "true" : "false";

    if (feed->save(texto))
    {
        Serial.print(rotulo);
        Serial.print(" enviado: ");
        Serial.println(texto);
        return true;
    }

    Serial.print("Não foi possível publicar ");
    Serial.println(rotulo);
    return false;
}

bool publicarEstadoLed()
{
    return publicarBooleano(feedEstadoLed, estadoLed, "Estado");
}

bool publicarModoAutomatico()
{
    return publicarBooleano(feedModoAutomatico, modoAutomatico, "Modo automático");
}

bool publicarLimiteLuz()
{
    if (feedLimiteLuz->save(limiteLuz))
    {
        Serial.print("Limite de luz enviado: ");
        Serial.print(limiteLuz);
        Serial.println("%");
        return true;
    }

    Serial.println("Não foi possível publicar Limite de luz");
    return false;
}

void verificarSincronizacaoInicial()
{
    if (estadoLedSincronizado && modoAutomaticoSincronizado && limiteLuzSincronizado)
    {
        return;
    }

    if (millis() - inicioSincronizacao < TEMPO_SINCRONIZACAO_INICIAL)
    {
        return;
    }

    // Se algum feed estava vazio no Adafruit IO, publica o valor inicial padrão
    if (!estadoLedSincronizado && publicarEstadoLed())
    {
        estadoLedSincronizado = true;
    }

    if (!modoAutomaticoSincronizado && publicarModoAutomatico())
    {
        modoAutomaticoSincronizado = true;
    }

    if (!limiteLuzSincronizado && publicarLimiteLuz())
    {
        limiteLuzSincronizado = true;
    }

    if (!estadoLedSincronizado || !modoAutomaticoSincronizado || !limiteLuzSincronizado)
    {
        inicioSincronizacao = millis();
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

// Desafio final: recebe true/false (ou 1/0, on/off) do feed modoautomatico
void handleModoAutomatico(AdafruitIO_Data *data)
{
    bool novoModo;
    if (!interpretarBooleano(data->toString(), novoModo))
    {
        Serial.println("Modo recebido não reconhecido.");
        return;
    }

    modoAutomatico = novoModo;
    modoAutomaticoSincronizado = true;

    Serial.print("Modo automático: ");
    Serial.println(modoAutomatico ? "ativado" : "desativado");

    if (modoAutomatico)
    {
        atualizarAutomaticoAgora = true;
    }
}

// Desafio final: recebe um valor de 0 a 100 do feed limiteluz
void handleLimiteLuz(AdafruitIO_Data *data)
{
    String valorTexto = data->toString();
    valorTexto.trim();

    char *fimNumero = nullptr;
    long valorRecebido = strtol(valorTexto.c_str(), &fimNumero, 10);

    if (valorTexto.length() == 0 || fimNumero == valorTexto.c_str() || (*fimNumero != '\0' && *fimNumero != '.'))
    {
        Serial.println("Limite recebido inválido.");
        return;
    }

    if (valorRecebido < 0 || valorRecebido > 100)
    {
        Serial.println("Limite recebido fora da faixa de 0 a 100.");
        return;
    }

    limiteLuz = static_cast<int>(valorRecebido);
    limiteLuzSincronizado = true;

    Serial.print("Limite de luz: ");
    Serial.print(limiteLuz);
    Serial.println("%");

    if (modoAutomatico)
    {
        atualizarAutomaticoAgora = true;
    }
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