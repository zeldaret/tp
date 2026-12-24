import { fileURLToPath } from "node:url";
import { defineConfig } from "vite";
import creact from "vite-plugin-creact";

const nativeEntry = fileURLToPath(new URL("./src/main.tsx", import.meta.url));
const sourceRoot = fileURLToPath(new URL("./src", import.meta.url));

export default defineConfig({
  plugins: [
    creact({
      target: "es2020",
      assetsBase: "/ui",
      browserLayout: false,
    }),
  ],
  resolve: {
    alias: {
      "@": sourceRoot,
    },
  },
  optimizeDeps: {
    include: ["@getcreact/creact/jsx-runtime", "@getcreact/creact/jsx-dev-runtime", "react", "react/jsx-dev-runtime"],
  },
  build: {
    target: "es2020",
    outDir: "dist",
    emptyOutDir: true,
    minify: "esbuild",
    sourcemap: false,
    rollupOptions: {
      input: nativeEntry,
    },
  },
});
