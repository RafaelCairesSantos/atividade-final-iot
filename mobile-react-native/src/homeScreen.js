import React, { useEffect, useRef, useState } from "react";
import { Text, Button, StyleSheet } from "react-native";
import { SafeAreaView } from "react-native-safe-area-context";
import api from "./Axios";

const HomeScreen = () => {
  const [stateLED, setStateLED] = useState({ value: null });
  const [luminosidade, setLuminosidade] = useState(null);
  const [modoAutomatico, setModoAutomatico] = useState(null);
  const [mensagem, setMensagem] = useState("Sincronizando...");
  const [enviando, setEnviando] = useState(false);
  const ocupado = useRef(false);

  // Consulta os feeds sem sobrepor requisições
  async function atualizarDados() {
    if (ocupado.current) return;
    ocupado.current = true;

    try {
      const [respostaLED, respostaLDR, respostaModo] = await Promise.all([
        api.getLED(),
        api.getLuminosidade(),
        api.getModoAutomatico(),
      ]);

      const valorLED = String(respostaLED.data.value).trim().toLowerCase();
      const valorLDR = Number(respostaLDR.data.value);
      const valorModo = String(respostaModo.data.value).trim().toLowerCase();

      if (valorLED === "true" || valorLED === "false") {
        setStateLED({ value: valorLED === "true" });
      }
      if (Number.isFinite(valorLDR) && valorLDR >= 0 && valorLDR <= 100) {
        setLuminosidade(valorLDR);
      }
      if (valorModo === "true" || valorModo === "false") {
        setModoAutomatico(valorModo === "true");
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

  // Publica o comando manual apenas quando o modo automático estiver desativado
  async function ledToggle() {
    if (modoAutomatico) {
      setMensagem("Controle manual bloqueado no modo automático.");
      return;
    }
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

  // Alterna entre modo automático e modo manual
  async function alternarModo() {
    if (ocupado.current) return;
    ocupado.current = true;
    setEnviando(true);
    const novoModo = !(modoAutomatico === true);

    try {
      await api.setModoAutomatico({ value: String(novoModo) });
      setModoAutomatico(novoModo);
      setMensagem(novoModo ? "Modo automático ativado" : "Modo manual ativado");
    } catch (error) {
      setMensagem("Não foi possível alterar o modo.");
    } finally {
      ocupado.current = false;
      setEnviando(false);
    }
  }

  return (
    <SafeAreaView style={styles.container}>
      <Text style={styles.titulo}>Controle de iluminação IoT</Text>
      <Text style={styles.texto}>
        LED:{" "}
        {stateLED.value === null
          ? "Aguardando leitura"
          : stateLED.value
            ? "Ligado"
            : "Desligado"}
      </Text>
      <Text style={styles.texto}>
        Luminosidade:{" "}
        {luminosidade === null ? "Aguardando leitura" : `${luminosidade}%`}
      </Text>
      <Text style={styles.texto}>
        Modo:{" "}
        {modoAutomatico === null
          ? "Aguardando leitura"
          : modoAutomatico
            ? "Automático"
            : "Manual"}
      </Text>
      <Button
        title={stateLED.value ? "Desligar LED" : "Ligar LED"}
        onPress={ledToggle}
        disabled={enviando || stateLED.value === null || modoAutomatico === true}
        color="#164E82"
      />
      <Button
        title={modoAutomatico ? "Voltar ao modo manual" : "Ativar modo automático"}
        onPress={alternarModo}
        disabled={enviando}
        color="#475569"
      />
      {modoAutomatico && (
        <Text style={styles.aviso}>
          Controle manual indisponível enquanto o modo automático estiver ativo.
        </Text>
      )}
      <Text style={styles.mensagem}>{mensagem}</Text>
    </SafeAreaView>
  );
};

const styles = StyleSheet.create({
  container: { flex: 1, justifyContent: "center", padding: 24, gap: 16, backgroundColor: "#F4F6F9" },
  titulo: { fontSize: 24, fontWeight: "bold", color: "#172B40" },
  texto: { fontSize: 18, color: "#172B40" },
  aviso: { fontSize: 15, color: "#B45309" },
  mensagem: { fontSize: 16, color: "#334155" },
});

export default HomeScreen;
