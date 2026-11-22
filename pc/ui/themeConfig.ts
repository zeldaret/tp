import { existsSync, readdirSync, readFileSync, statSync } from "node:fs";
import path from "node:path";
import { fileURLToPath } from "node:url";
import { normalizePath } from "vite";
import type { Plugin, UserConfig } from "vite";
import creact from "vite-plugin-creact";

const uiRoot = fileURLToPath(new URL("./", import.meta.url));
const baseSource = path.join(uiRoot, "src");
const basePublic = path.join(uiRoot, "public");
const themedPrefix = "@/";
const basePrefix = "@base/";
const moduleSuffixes = ["", ".tsx", ".ts", "/index.tsx", "/index.ts"];

function isFile(candidate: string): boolean {
  return existsSync(candidate) && statSync(candidate).isFile();
}

function existingModule(root: string, request: string): string | null {
  for (const suffix of moduleSuffixes) {
    const candidate = path.join(root, request + suffix);
    if (isFile(candidate)) return normalizePath(candidate);
  }

  return null;
}

function filesUnder(root: string, relative = ""): string[] {
  const directory = path.join(root, relative);
  if (!existsSync(directory)) return [];

  return readdirSync(directory, { withFileTypes: true }).flatMap((entry) => {
    const entryPath = relative ? `${relative}/${entry.name}` : entry.name;

    return entry.isDirectory() ? filesUnder(root, entryPath) : [entryPath];
  });
}

function baseRelativeRequest(source: string, importer: string | undefined): string | null {
  if (!importer || !source.startsWith(".")) return null;

  const importerPath = importer.split("?")[0] ?? importer;
  const request = path.relative(baseSource, path.resolve(path.dirname(importerPath), source));

  return request.startsWith("..") || path.isAbsolute(request) ? null : request;
}

function overlayResolver(themeSource: string): Plugin {
  return {
    name: "courage-theme-overlay",
    enforce: "pre",
    resolveId(source, importer) {
      if (source.startsWith(basePrefix)) return existingModule(baseSource, source.slice(basePrefix.length));
      if (source.startsWith(themedPrefix)) {
        const request = source.slice(themedPrefix.length);

        return existingModule(themeSource, request) ?? existingModule(baseSource, request);
      }

      const baseRequest = baseRelativeRequest(source, importer);

      return baseRequest === null ? null : existingModule(themeSource, baseRequest);
    },
  };
}

function basePublicFallback(themePublic: string): Plugin {
  return {
    name: "courage-theme-public",
    apply: "build",
    generateBundle() {
      for (const file of filesUnder(basePublic)) {
        if (isFile(path.join(themePublic, file))) continue;

        this.emitFile({ type: "asset", fileName: file, source: readFileSync(path.join(basePublic, file)) });
      }
    },
  };
}

export function themeConfig(themeConfigUrl: string): UserConfig {
  const themeRoot = fileURLToPath(new URL("./", themeConfigUrl));
  const themeSource = path.join(themeRoot, "src");
  const themePublic = path.join(themeRoot, "public");

  return {
    root: uiRoot,
    publicDir: themePublic,
    plugins: [
      overlayResolver(themeSource),
      creact({
        target: "es2020",
        assetsBase: "/ui",
      }),
      basePublicFallback(themePublic),
    ],
    build: {
      target: "es2020",
      outDir: path.join(themeRoot, "dist"),
      emptyOutDir: true,
      minify: "esbuild",
      sourcemap: false,
      rollupOptions: {
        input: path.join(themeSource, "main.ts"),
      },
    },
  };
}
