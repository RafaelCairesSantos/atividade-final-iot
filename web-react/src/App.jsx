import { useEffect, useRef, useState } from "react";
import api from "./api/adafruitApi";
import "./App.css";

function interpretarBooleano(valor) {
  if (valor === null || valor === undefined) return null;
  const normalizado = String(valor).trim().toLowerCase();

  if (normalizado === "true" || normalizado === "1" || normalizado === "on") {
    return true;
  }
  if (normalizado === "false" || normalizado === "0" || normalizado === "off") {
    return false;
  }
  return null;
}

function interpretarPercentual(valor) {
  if (valor === null || valor === undefined) return null;
  const texto = String(valor).trim();
  if (texto === "") return null;

  const numero = Number(texto);
  if (!Number.isFinite(numero) || numero < 0 || numero > 100) {
    return null;
  }
  return numero;
}

function App() {
  const [estadoLed, setEstadoLed] = useState(null);
  const [luminosidade, setLuminosidade] = useState(null);
  const [mensagem, setMensagem] = useState("Sincronizando...");
  const [enviando, setEnviando] = useState(false);
  const ocupado = useRef(false);

  // Desafio final: modo automático e limite de luz
  const [modoAutomatico, setModoAutomatico] = useState(null);
  const [limiteLuz, setLimiteLuz] = useState(null);

  async function atualizarDados() {
    if (ocupado.current) return;
    ocupado.current = true;

    try {
      const [respostaLED, respostaLDR] = await Promise.all([
        api.getLED(),
        api.getLuminosidade(),
      ]);
      const valorLED = interpretarBooleano(respostaLED.data?.value);
      const valorLDR = interpretarPercentual(respostaLDR.data?.value);

      if (valorLED !== null) {
        setEstadoLed(valorLED);
      }
      if (valorLDR !== null) {
        setLuminosidade(valorLDR);
      }

      // Desafio final: consulta separada para não afetar LED e luminosidade
      const [resultadoModo, resultadoLimite] = await Promise.allSettled([
        api.getModo(),
        api.getLimite(),
      ]);

      if (resultadoModo.status === "fulfilled") {
        const valorModo = interpretarBooleano(resultadoModo.value.data?.value);
        if (valorModo !== null) {
          setModoAutomatico(valorModo);
        } else {
          setModoAutomatico((atual) => (atual === null ? false : atual));
        }
      } else {
        // Feed do desafio ainda sem dados: considera o modo manual
        setModoAutomatico((atual) => (atual === null ? false : atual));
      }

      if (resultadoLimite.status === "fulfilled") {
        const valorLimite = interpretarPercentual(resultadoLimite.value.data?.value);
        if (valorLimite !== null) {
          setLimiteLuz(valorLimite);
        }
      }

      setMensagem("Dados sincronizados");
    } catch (error) {
      setMensagem("Não foi possível consultar os feeds.");
    } finally {
      ocupado.current = false;
    }
  }

  useEffect(() => {
    atualizarDados();
    const intervalo = setInterval(atualizarDados, 3000);
    return () => clearInterval(intervalo);
  }, []);

  async function alternarLed() {
    if (ocupado.current || estadoLed === null || modoAutomatico) return;
    ocupado.current = true;
    setEnviando(true);
    const novoEstado = !estadoLed;

    try {
      await api.toggleLED({ value: String(novoEstado) });
      setEstadoLed(novoEstado);
      setMensagem("Comando enviado");
    } catch (error) {
      setMensagem("Não foi possível enviar o comando.");
    } finally {
      ocupado.current = false;
      setEnviando(false);
    }
  }

  // Desafio final: alterna entre modo automático e manual
  async function alternarModo() {
    if (ocupado.current || modoAutomatico === null) return;
    ocupado.current = true;
    setEnviando(true);
    const novoModo = !modoAutomatico;

    try {
      await api.toggleModo({ value: String(novoModo) });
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
    <>
      <a className="atalho" href="#conteudo">Ir para o conteúdo principal</a>

      <header className="topo">
        <h1>Controle de iluminação IoT</h1>
        <p>Controle do LED e monitoramento da luminosidade.</p>
      </header>

      <main id="conteudo" className="conteudo" tabIndex={-1}>
        <section className="card" aria-labelledby="secao-led">
          <h2 id="secao-led">Controle do LED</h2>

          {/* A mudança de estado pode ser anunciada pelo leitor de tela */}
          <p role="status" aria-live="polite">
            Estado atual: <strong>{estadoLed === null ? "Aguardando leitura" : estadoLed ? "Ligado" : "Desligado"}</strong>
          </p>

          {/* Rótulo fixo, com estado pressionado indicado pelo aria-pressed */}
          <button
            type="button"
            onClick={alternarLed}
            aria-pressed={estadoLed === true}
            disabled={enviando || estadoLed === null || modoAutomatico === true}
            className="botao-principal"
          >
            Alternar LED
          </button>
          <p>{modoAutomatico === true ? "Modo automático ativo: o controle manual do LED está indisponível." : estadoLed === null ? "Aguardando sincronização." : estadoLed ? "Pressione para desligar." : "Pressione para ligar."}</p>
        </section>

        {/* Desafio final: modo automático de iluminação */}
        <section className="card" aria-labelledby="secao-modo">
          <h2 id="secao-modo">Modo automático</h2>
          <p role="status" aria-live="polite">
            Modo atual: <strong>{modoAutomatico === null ? "Aguardando leitura" : modoAutomatico ? "Automático" : "Manual"}</strong>
          </p>
          <p>
            Limite de luz: <strong>{limiteLuz === null ? "Aguardando leitura" : `${limiteLuz}%`}</strong>
          </p>
          <button
            type="button"
            onClick={alternarModo}
            aria-pressed={modoAutomatico === true}
            disabled={enviando || modoAutomatico === null}
            className="botao-principal"
          >
            Modo automático
          </button>
          <p>{modoAutomatico === null ? "Aguardando sincronização." : modoAutomatico ? "Pressione para voltar ao modo manual." : "Pressione para ativar o modo automático."}</p>
        </section>

        <section className="card" aria-labelledby="secao-ldr">
          <h2 id="secao-ldr">Luminosidade</h2>
          <p>
            Valor atual: <strong>{luminosidade === null ? "Aguardando leitura" : `${luminosidade}%`}</strong>
          </p>
          <p>
            Ambiente: <strong>{luminosidade === null ? "Não identificado" : luminosidade < 30 ? "Escuro" : "Claro"}</strong>
          </p>
        </section>

        <p className="mensagem" role="status" aria-live="polite">{mensagem}</p>
      </main>
    </>
  );
}

export default App;