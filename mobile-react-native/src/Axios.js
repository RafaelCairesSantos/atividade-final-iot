import axios from "axios";

const api = axios.create({
  baseURL: `https://io.adafruit.com/api/v2/${process.env.EXPO_PUBLIC_ADAFRUIT_USER}/feeds/`,
  timeout: 10000,
  headers: {
    accept: "application/json",
    "Content-Type": "application/json",
    "X-AIO-Key": process.env.EXPO_PUBLIC_ADAFRUIT_KEY,
  },
});

const adafruitApi = {
  // Publica o novo estado do LED
  toggleLED: (stateLED) => api.post("estadoled/data", stateLED),

  // Consulta o último estado do LED
  getLED: () => api.get("estadoled/data/last"),

  // Consulta a última leitura do LDR
  getLuminosidade: () => api.get("luminosidade/data/last"),

  // Consulta o último estado do modo automático
  getModoAutomatico: () => api.get("modoautomatico/data/last"),

  // Publica true ou false no feed modoautomatico
  setModoAutomatico: (modo) => api.post("modoautomatico/data", modo),
};

export default adafruitApi;
