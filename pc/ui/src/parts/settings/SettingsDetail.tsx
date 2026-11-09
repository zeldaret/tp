import { EMenuKey } from "@/types/input";
import type { TBox } from "@/types/layout";
import type { TSettingValue, TSettingsCategory, TValueItem } from "@/types/settings";
import { useUiScale } from "@/hooks";
import { PromptGlyph } from "@/components/buttons/PromptGlyph";
import { Parchment } from "@/components/panels/Parchment";
import { formatSetting } from "@/utils/settings/formatSetting";
import "./settingsDetail.css";

export interface ISettingsDetailProps {
  box: TBox;
  category: TSettingsCategory;
  item: TValueItem | undefined;
  value: TSettingValue | undefined;
}

export function SettingsDetail({ box, category, item, value }: ISettingsDetailProps) {
  const { px } = useUiScale();
  const bodyFont = px(22);
  const smallFont = px(17);
  const glyphSize = px(26);
  const title = item?.label ?? category.label;

  return (
    <Parchment box={box} title={title} font={px(30)}>
      <text className="parchmentText" style={{ fontSize: bodyFont, width: box.width - px(88), lineHeight: `${Math.round(bodyFont * 1.45)}px` }}>
        {item?.description ?? category.description}
      </text>
      {item && (
        <box className="settingsDetailRow" style={{ marginTop: px(26) }}>
          <text className="parchmentKey" style={{ fontSize: smallFont, width: px(120) }}>
            CURRENT
          </text>
          <text className="parchmentText" style={{ fontSize: bodyFont }}>
            {formatSetting(item, value)}
          </text>
        </box>
      )}
      {item?.note && (
        <text className="parchmentNote" style={{ fontSize: smallFont, width: box.width - px(88), marginTop: px(24), lineHeight: `${Math.round(smallFont * 1.45)}px` }}>
          {item.note}
        </text>
      )}
      <box className="settingsDetailSpacer" />
      <box className="settingsDetailRow">
        <PromptGlyph action={EMenuKey.Prev} size={glyphSize} />
        <box className="settingsDetailGap" style={{ width: px(6) }} />
        <PromptGlyph action={EMenuKey.Next} size={glyphSize} />
        <text className="parchmentKey" style={{ fontSize: smallFont, marginLeft: px(12) }}>
          SWITCH CATEGORY
        </text>
      </box>
    </Parchment>
  );
}
