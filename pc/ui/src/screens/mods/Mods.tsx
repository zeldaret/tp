import { EMenuKey } from "@/types/input";
import { EModsZone } from "@/types/mods";
import { ERoute } from "@/types/router";
import { useMenuKeys, useModList, useToast, useUiScale, useUiSound } from "@/hooks";
import { useMenuMusic } from "@/hooks/mainMenu";
import { useModCommands } from "@/hooks/mods/useModCommands";
import { useModsFocus } from "@/hooks/mods/useModsFocus";
import { MenuLayout } from "@/layouts/menu/MenuLayout";
import { useRouter } from "@/router/routerContext";
import { ButtonRow } from "@/components/buttons/ButtonRow";
import { PageFrame } from "@/components/page/PageFrame";
import { Toast } from "@/components/panels/Toast";
import { InstalledList } from "@/parts/mods/list/InstalledList";
import { ModDetail } from "@/parts/mods/panels/ModDetail";
import { ModsAbout } from "@/parts/mods/panels/ModsAbout";
import { ModsHead } from "@/parts/mods/ModsHead";
import { modsLayout } from "@/parts/mods/modsLayout";
import { modsLegend } from "@/utils/mods/modsLegend";

export function Mods() {
  const router = useRouter();
  const sound = useUiSound();
  const source = useModList();
  const layout = modsLayout(useUiScale());
  const [toast, showToast] = useToast();
  const commands = useModCommands(showToast);
  const focus = useModsFocus(source, commands);
  const { mods, zone, index, mod, picked } = focus;

  useMenuMusic(false);

  useMenuKeys(true, (key) => {
    if (key === EMenuKey.Back && !picked && zone === EModsZone.List) {
      sound.click();
      router.replace(ERoute.Menu);
    } else {
      focus.handleKey(key);
    }
  });

  return (
    <MenuLayout intro={false}>
      <PageFrame title="Mods" legend={modsLegend(focus)}>
        <ModsHead
          layout={layout}
          mods={mods}
          focused={zone === EModsZone.Head}
          onHover={() => focus.focusZone(EModsZone.Head)}
          onOpenFolder={commands.openFolder}
        />
        {source && (
          <InstalledList
            layout={layout}
            mods={mods}
            focus={zone === EModsZone.List || picked ? index : -1}
            pickedId={picked?.id ?? null}
            onHover={focus.focusRow}
            onPress={focus.focusRow}
            onToggle={focus.toggle}
            onMove={focus.nudge}
            onOpenFolder={commands.openFolder}
          />
        )}
        {source && !mod && <ModsAbout layout={layout} />}
        {mod && <ModDetail layout={layout} mod={mod} order={index + 1} total={mods.length} picked={picked !== null} />}
        {mod && (
          <ButtonRow
            box={layout.actions}
            buttons={[{ label: picked ? "Place Here" : "Change Load Order", disabled: !focus.canMove }]}
            buttonWidth={layout.actions.width}
            height={layout.actions.height}
            gap={0}
            font={layout.buttonFont}
            focus={zone === EModsZone.Actions ? 0 : null}
            onFocus={() => focus.focusZone(EModsZone.Actions)}
            onPress={focus.pressAction}
          />
        )}
        <Toast toast={toast} />
      </PageFrame>
    </MenuLayout>
  );
}
