import React, { useEffect, useRef, useState } from "react";
import { Text, Button, StyleSheet } from "react-native";
import { SafeAreaView } from "react-native-safe-area-context";
import api from "./Axios";

const HomeScreen = () => {
  const [stateLED, setStateLED] = useState({ value: null });
  const [luminosidade, setLuminosidade] = useState(null);
  const [mensagem, setMensagem] = useState("Sincronizando...");
  const [enviando, setEnviando] = useState(false);
  const ocupado = useRef(false);

  // Consulta os dois feeds sem sobrepor requisições
  async function atualizarDados() {
    if (ocupado.current) return;
    ocupado.current = true;

    try {
      const [respostaLED, respostaLDR] = await Promise.all([
        api.getLED(),
        api.getLuminosidade(),
      ]);
      const valorLED = String(respostaLED.data.value).trim().toLowerCase();
      const valorLDR = Number(respostaLDR.data.value);

      if (valorLED === "true" || valorLED === "false") {
        setStateLED({ value: valorLED === "true" });
      }
      if (Number.isFinite(valorLDR) && valorLDR >= 0 && valorLDR <= 100) {
        setLuminosidade(valorLDR);
      }
      setMensagem("Dados sincronizados");
    } catch (error) {
      setMensagem("Não foi possível consultar os feeds.");
    } finally {
      ocupado.current = false;
    }
  }

  // Consulta imediatamente e depois a cada 3 segundos
  useEffect(() => {
    atualizarDados();
    const intervalo = setInterval(atualizarDados, 3000);
    return () => clearInterval(intervalo);
  }, []);

  // Publica um novo comando apenas quando o usuário toca no botão
  async function ledToggle() {
    if (ocupado.current || stateLED.value === null) return;
    ocupado.current = true;
    setEnviando(true);
    const novoEstado = !stateLED.value;

    try {
      await api.toggleLED({ value: String(novoEstado) });
      setStateLED({ value: novoEstado });
      setMensagem("Comando enviado");
    } catch (error) {
      setMensagem("Não foi possível enviar o comando.");
    } finally {
      ocupado.current = false;
      setEnviando(false);
    }
  }

  return (
    <SafeAreaView style={styles.container}>
      <Text style={styles.titulo}>Controle de iluminação IoT</Text>
      <Text style={styles.texto}>
        LED: {stateLED.value === null ? "Aguardando leitura" : stateLED.value ? "Ligado" : "Desligado"}
      </Text>
      <Text style={styles.texto}>
        Luminosidade: {luminosidade === null ? "Aguardando leitura" : `${luminosidade}%`}
      </Text>
      <Button
        title={stateLED.value ? "Desligar LED" : "Ligar LED"}
        onPress={ledToggle}
        disabled={enviando || stateLED.value === null}
        color="#164E82"
      />
      <Text style={styles.mensagem}>{mensagem}</Text>
    </SafeAreaView>
  );
};

const styles = StyleSheet.create({
  container: { flex: 1, justifyContent: "center", padding: 24, gap: 16, backgroundColor: "#F4F6F9" },
  titulo: { fontSize: 24, fontWeight: "bold", color: "#172B40" },
  texto: { fontSize: 18, color: "#172B40" },
  mensagem: { fontSize: 16, color: "#334155" },
});

export default HomeScreen;