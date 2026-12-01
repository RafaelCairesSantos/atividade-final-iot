import { defineConfig, loadEnv } from "vite";
import react from "@vitejs/plugin-react";

export default defineConfig(({ mode }) => {
  // Carrega as credenciais apenas no processo do Vite
  const env = loadEnv(mode, process.cwd(), "");

  return {
    plugins: [react()],
    server: {
      // O navegador consulta /adafruit no servidor local
      proxy: {
        "/adafruit": {
          target: "https://io.adafruit.com",
          changeOrigin: true,
          // Encaminha para a API do Adafruit IO
          rewrite: (path) => path.replace(
            /^\/adafruit/,
            `/api/v2/${encodeURIComponent(env.ADAFRUIT_USER)}/feeds`
          ),
          headers: {
            "X-AIO-Key": env.ADAFRUIT_KEY,
          },
        },
      },
    },
  };
});