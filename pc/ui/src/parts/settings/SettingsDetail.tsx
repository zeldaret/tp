import { EMenuKey } from "@/types/input";
import type { TBox } from "@/types/layout";
import { EParchmentTone } from "@/types/panels";
import type { TSettingValue, TSettingsCategory, TValueItem } from "@/types/settings";
import { Parchment } from "@/components/panels/Parchment";
import { formatSetting } from "@/utils/settings/formatSetting";

export interface ISettingsDetailProps {
  box: TBox;
  category: TSettingsCategory;
  item: TValueItem | undefined;
  value: TSettingValue | undefined;
}

export function SettingsDetail({ box, category, item, value }: ISettingsDetailProps) {
  return (
    <Parchment box={box} title={item?.label ?? category.label}>
      <Parchment.Text>{item?.description ?? category.description}</Parchment.Text>
      {item && <Parchment.Row label="CURRENT">{formatSetting(item, value)}</Parchment.Row>}
      {item?.note && <Parchment.Text tone={EParchmentTone.Note}>{item.note}</Parchment.Text>}
      <Parchment.Footer>
        <Parchment.Hint action={[EMenuKey.Prev, EMenuKey.Next]} label="SWITCH CATEGORY" />
      </Parchment.Footer>
    </Parchment>
  );
}
