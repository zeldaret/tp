import { useState } from "react";
import { EMenuKey } from "@/types/input";
import type { TLegendEntry } from "@/types/input";
import type { TModsPacksTabProps } from "@/types/modsPacks";
import { useMenuKeys, useUiScale, useUiSound } from "@/hooks";
import { useThemes } from "@/hooks/themes/useThemes";
import { List } from "@/components/lists/List";
import { ListRow } from "@/components/lists/ListRow";
import { Panel } from "@/components/panels/Panel";
import { ModsPacksFrame } from "@/parts/modsPacks/ModsPacksFrame";
import { modsPacksLayout } from "@/parts/modsPacks/modsPacksLayout";
import { clamp } from "@/utils/math/clamp";
import { ThemeDetail } from "./ThemeDetail";
import { themesLayout } from "./themesLayout";
import "./themesTab.css";

const legend: readonly TLegendEntry[] = [
  { key: EMenuKey.Confirm, label: "Use" },
  { key: EMenuKey.Back, label: "Back" },
];

export function ThemesTab({ tab, onSelectTab, onSwitchTab, onExit }: TModsPacksTabProps) {
  const ui = useUiScale();
  const layout = themesLayout(ui, modsPacksLayout(ui).body);
  const sound = useUiSound();
  const { themes, select } = useThemes();
  const [chosenRow, setChosenRow] = useState(0);
  const list = themes ?? [];
  const row = clamp(chosenRow, 0, Math.max(0, list.length - 1));
  const focused = list[row];

  const focusRow = (index: number): void => {
    if (index === row) return;

    sound.hover();
    setChosenRow(index);
  };

  const use = (index: number): void => {
    const theme = list[index];
    if (!theme || theme.active) return;

    sound.click();
    setChosenRow(index);
    select(theme.id);
  };

  useMenuKeys(true, (key) => {
    if (key === EMenuKey.Prev) onSwitchTab(-1);
    else if (key === EMenuKey.Next) onSwitchTab(1);
    else if (key === EMenuKey.Back) onExit();
    else if (key === EMenuKey.Up && row > 0) focusRow(row - 1);
    else if (key === EMenuKey.Down && row < list.length - 1) focusRow(row + 1);
    else if (key === EMenuKey.Confirm) use(row);
  });

  return (
    <ModsPacksFrame tab={tab} legend={legend} onSelectTab={onSelectTab}>
      <Panel box={layout.list}>
        <List box={layout.listBody} gap={layout.rowGap}>
          {(rowWidth, view) =>
            list.map((theme, index) => (
              <ListRow
                key={theme.id}
                width={rowWidth}
                height={layout.rowHeight}
                font={layout.rowFont}
                label={theme.name}
                sub={`${theme.author} · ${theme.version}`}
                detail={theme.active ? "ACTIVE" : undefined}
                selected={index === row}
                view={view}
                onHover={() => focusRow(index)}
                onPress={() => use(index)}
              />
            ))
          }
        </List>
      </Panel>
      {focused?.previewUrl && (
        <box className="themesTabPreview" style={{ left: layout.preview.left, top: layout.preview.top, width: layout.preview.width, height: layout.preview.height }}>
          <image key={focused.id} className="themesTabPreviewImage" src={focused.previewUrl} style={{ width: layout.preview.width, height: layout.preview.height }} />
        </box>
      )}
      {focused && <ThemeDetail box={layout.detail} theme={focused} />}
    </ModsPacksFrame>
  );
}
