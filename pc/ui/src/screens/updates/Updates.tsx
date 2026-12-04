import { useEffect, useState } from "react";
import { EMenuKey } from "@/types/input";
import type { TLegendEntry } from "@/types/input";
import { ERoute } from "@/types/router";
import { EUpdateAction } from "@/types/updates";
import { useMenuKeys, useUiScale, useUiSound } from "@/hooks";
import { useMenuMusic } from "@/hooks/mainMenu";
import { useUpdater } from "@/hooks/updates/useUpdater";
import { MenuLayout } from "@/layouts/menu/MenuLayout";
import { OverlayLayout } from "@/layouts/overlay/OverlayLayout";
import { useRouter } from "@/router/routerContext";
import { PageFrame } from "@/components/page/PageFrame";
import { UpdateChangelog } from "@/parts/updates/UpdateChangelog";
import { UpdateStatus } from "@/parts/updates/UpdateStatus";
import { updatesLayout } from "@/parts/updates/updatesLayout";
import { visibleUpdateButtons } from "@/utils/updates/visibleUpdateButtons";

const legend: readonly TLegendEntry[] = [
  { key: EMenuKey.Confirm, label: "Select" },
  { key: EMenuKey.Back, label: "Back" },
];

export function Updates() {
  const router = useRouter();
  const sound = useUiSound();
  const layout = updatesLayout(useUiScale());
  const { state, actions } = useUpdater();
  const buttons = visibleUpdateButtons(state);
  const [focus, setFocus] = useState(0);
  const focused = Math.max(0, Math.min(focus, buttons.length - 1));
  const fromPause = router.from === ERoute.Pause;

  useMenuMusic(false, !fromPause);

  useEffect(() => {
    actions.check();
  }, []);

  const exit = (): void => {
    sound.click();
    if (state?.updated) actions.acknowledge();
    router.replace(fromPause ? ERoute.Pause : ERoute.MainMenu);
  };

  const moveFocus = (next: number): void => {
    if (next === focused || next < 0 || next >= buttons.length) return;

    sound.hover();
    setFocus(next);
  };

  const press = (index: number): void => {
    const button = buttons[index];
    if (!button) return;

    sound.click();
    if (button.action === EUpdateAction.Install) actions.install();
    else if (button.action === EUpdateAction.Restart) actions.restart();
    else if (button.action === EUpdateAction.Check) actions.check();
    else if (state?.latest) actions.openPage(state.latest.pageUrl);
  };

  useMenuKeys(true, (key) => {
    if (key === EMenuKey.Back) exit();
    else if (key === EMenuKey.Left) moveFocus(focused - 1);
    else if (key === EMenuKey.Right) moveFocus(focused + 1);
    else if (key === EMenuKey.Confirm) press(focused);
  });

  const body = (
    <PageFrame title="Updates" legend={legend}>
      <UpdateStatus box={layout.status} layout={layout} state={state} buttons={buttons} focus={focused} onFocus={moveFocus} onPress={press} />
      <UpdateChangelog box={layout.changelog} layout={layout} state={state} />
    </PageFrame>
  );

  if (fromPause) return <OverlayLayout>{body}</OverlayLayout>;

  return <MenuLayout intro={false}>{body}</MenuLayout>;
}
