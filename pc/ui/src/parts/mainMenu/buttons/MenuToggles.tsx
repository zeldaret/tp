import type { ComponentType } from "react";
import { EMenuItem, EMenuZone } from "@/types/mainMenu";
import type { TMenuEntry, TMenuTogglesLayout } from "@/types/mainMenu";
import type { IToggleIconProps } from "@/types/icons";
import { useUiScale } from "@/hooks";
import { useMenu } from "@/hooks/mainMenu/useMenu";
import { menuTogglesLayout } from "@/parts/mainMenu/layout/menuTogglesLayout";
import { toggleIconColor } from "@/utils/mainMenu/toggleIconColor";
import { MusicIcon } from "@/components/icons/MusicIcon";
import { PictureIcon } from "@/components/icons/PictureIcon";
import "./menuToggles.css";

const musicEntry: TMenuEntry = { key: EMenuItem.Music, label: "Menu Music", hint: "Turn the menu music on or off" };
const backdropEntry: TMenuEntry = { key: EMenuItem.Backdrop, label: "Screenshot Background", hint: "Show your screenshots behind the menu" };

export const CORNER_ITEMS: readonly TMenuEntry[] = [musicEntry, backdropEntry];

interface IMenuToggleProps {
  entry: TMenuEntry;
  index: number;
  on: boolean;
  icon: ComponentType<IToggleIconProps>;
  layout: TMenuTogglesLayout;
}

function MenuToggle({ entry, index, on, icon: Icon, layout }: IMenuToggleProps) {
  const { isFocused, hover, activate } = useMenu();
  const focused = isFocused(EMenuZone.Corner, index);

  return (
    <box
      className={focused ? "menuToggle menuToggleFocused" : "menuToggle"}
      style={{ width: layout.button, height: layout.button, borderRadius: layout.button, marginLeft: index === 0 ? 0 : layout.gap }}
      onPointerEnter={() => hover({ zone: EMenuZone.Corner, index })}
      onClick={(event) => {
        event.stopPropagation();
        activate(entry);
      }}
    >
      <Icon size={layout.icon} color={toggleIconColor(focused, on)} off={!on} />
    </box>
  );
}

export function MenuToggles() {
  const { preferences } = useMenu();
  const layout = menuTogglesLayout(useUiScale());

  return (
    <box className="menuToggles" style={{ marginRight: layout.gap * 2 }}>
      <MenuToggle entry={musicEntry} index={0} on={!preferences.musicMuted} icon={MusicIcon} layout={layout} />
      <MenuToggle entry={backdropEntry} index={1} on={preferences.screenshotsShown} icon={PictureIcon} layout={layout} />
    </box>
  );
}
