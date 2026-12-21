import type { CrElement } from "@getcreact/creact";
import type { TTheme } from "@/types/themes";
import { useUiScale } from "@/hooks";
import { useScrollIntoView } from "@/hooks/lists/useScrollIntoView";
import { GoldSlab } from "@/components/buttons/GoldSlab";
import { DetailsButton } from "@/parts/modsPacks/DetailsButton";
import "./themeRow.css";

export interface IThemeRowProps {
  theme: TTheme;
  width: number;
  height: number;
  font: number;
  detailsWidth: number;
  selected: boolean;
  view: CrElement | null;
  onHover: () => void;
  onPress: () => void;
  onDetails: () => void;
}

export function ThemeRow({ theme, width, height, font, detailsWidth, selected, view, onHover, onPress, onDetails }: IThemeRowProps) {
  const { px } = useUiScale();
  const scrollRef = useScrollIntoView(selected, view);
  const pad = px(22);
  const gap = px(12);
  const buttonHeight = Math.min(px(88), height - px(16));
  const activeFont = Math.round(font * 0.7);
  const activeWidth = theme.active ? Math.round(activeFont * 5) + gap : 0;
  const textWidth = Math.max(0, width - pad * 2 - detailsWidth - gap - activeWidth);

  return (
    <box className="themeRow" ref={scrollRef}>
      <GoldSlab width={width} height={height} selected={selected} pressed={false} delay={0} frameScale={0.8} onHover={onHover} onPress={onPress}>
        <box className="themeRowBody" style={{ width, height, paddingLeft: pad, paddingRight: pad }}>
          <box className="themeRowText" style={{ width: textWidth }}>
            <text className={selected ? "themeRowName themeRowNameOn" : "themeRowName"} style={{ fontSize: font, width: textWidth }}>
              {theme.name}
            </text>
            <text className="themeRowSub" style={{ fontSize: Math.round(font * 0.64), marginTop: px(3), width: textWidth }}>
              {`${theme.author} · ${theme.version}`}
            </text>
          </box>
          {theme.active && (
            <text className="themeRowActive" style={{ fontSize: activeFont, marginLeft: gap }}>
              ACTIVE
            </text>
          )}
        </box>
        <DetailsButton
          width={detailsWidth}
          height={buttonHeight}
          font={Math.round(font * 0.72)}
          top={Math.round((height - buttonHeight) / 2)}
          right={pad}
          selected={false}
          onHover={onHover}
          onPress={onDetails}
        />
      </GoldSlab>
    </box>
  );
}
