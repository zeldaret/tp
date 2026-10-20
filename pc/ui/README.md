# creact UI

The React overlay Courage draws through creact. Built by the C++ build via
`cr_creact_ui_dist`, or by hand with `bun install && bun run build`.

`public/fonts/Default-Regular.ttf` is the default face. creact registers every
`.ttf` and `.otf` under `<assetsRoot>/fonts/` by filename stem and uses
`Default-Regular` (then `Default`) as the default family. Without either it
falls back to a system font, which differs per platform. Swap in any TTF you
like, the filename is what matters. The bundled face is Quicksand Regular (SIL
Open Font License 1.1).

`vite.config.ts` sets `assetsBase: "/ui"`, matching where the build stages the
bundle next to the executable (`Contents/Resources/ui` in the macOS app bundle).
