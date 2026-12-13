import { EMenuKey } from "@/types/input";
import type { TBox } from "@/types/layout";
import { EParchmentTone } from "@/types/panels";
import type { TTheme } from "@/types/themes";
import { Parchment } from "@/components/panels/Parchment";

export interface IThemeDetailProps {
  box: TBox;
  theme: TTheme;
  showHints?: boolean;
}

export function ThemeDetail({ box, theme, showHints = true }: IThemeDetailProps) {
  const status = theme.active ? "Active" : theme.selected ? "Active after restart" : "Installed";
  const source = theme.builtIn ? "Built in" : theme.packed ? "Theme pack (.crt)" : "Theme folder";

  return (
    <Parchment box={box} title={theme.name} fadeKey={theme.id}>
      <Parchment.Row label="AUTHOR">{theme.author}</Parchment.Row>
      <Parchment.Row label="VERSION" tone={EParchmentTone.Mono}>
        {theme.version}
      </Parchment.Row>
      <Parchment.Row label="STATUS" tone={theme.active ? EParchmentTone.Good : EParchmentTone.Plain}>
        {status}
      </Parchment.Row>
      <Parchment.Row label="SOURCE">{source}</Parchment.Row>
      <Parchment.Divider />
      <Parchment.Text>{theme.description}</Parchment.Text>
      {showHints && !theme.active && (
        <Parchment.Footer>
          <Parchment.Hint action={EMenuKey.Confirm} label="USE THEME" />
        </Parchment.Footer>
      )}
    </Parchment>
  );
}
