# creact UI

The React overlay Courage draws through creact. Built by the C++ build via
`cr_creact_ui_dist`, or by hand with `bun install && bun run build`.

`public/fonts/Default-Regular.ttf` is mandatory. creact registers every `.ttf`
under `<assetsRoot>/fonts/` by filename stem and treats the stem
`Default-Regular` as the default family, so without that file nothing renders
at all: no fallback face, no tofu boxes, no warning. Swap in any TTF you like,
the filename is what matters. The bundled face is Quicksand Regular (SIL Open
Font License 1.1).

`vite.config.ts` sets `assetsBase: "/ui"`, matching where the build stages the
bundle next to the executable.
