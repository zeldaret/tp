import { useState } from "react";
import { ETrack } from "@/types/bridge";
import { EMenuKey } from "@/types/input";
import { ERoute } from "@/types/router";
import { EUpdateAction } from "@/types/updates";
import { useMenuKeys, useMusic, useUiScale, useUiSound } from "@/hooks";
import { useUpdater } from "@/hooks/updates/useUpdater";
import { useRouter } from "@/router/routerContext";
import { Backdrop } from "@/components/backgrounds/Backdrop";
import { UpdatePromptPanel } from "@/parts/updatePrompt/UpdatePromptPanel";
import { updatePromptLayout } from "@/parts/updatePrompt/updatePromptLayout";
import { visiblePromptButtons } from "@/utils/updates/visiblePromptButtons";
import "./updatePrompt.css";

export function UpdatePrompt() {
  const router = useRouter();
  const sound = useUiSound();
  const ui = useUiScale();
  const layout = updatePromptLayout(ui);
  const { state, actions } = useUpdater();
  const buttons = visiblePromptButtons(state);
  const [focus, setFocus] = useState(0);
  const focused = Math.max(0, Math.min(focus, buttons.length - 1));

  useMusic(ETrack.Rain);
  useMusic(ETrack.Bells);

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
    else if (button.action === EUpdateAction.Skip) router.replace(ERoute.Title);
    else if (state?.latest) actions.openPage(state.latest.pageUrl);
  };

  useMenuKeys(true, (key) => {
    if (key === EMenuKey.Left) moveFocus(focused - 1);
    else if (key === EMenuKey.Right) moveFocus(focused + 1);
    else if (key === EMenuKey.Confirm) press(focused);
  });

  return (
    <box className="updatePrompt">
      <Backdrop screen={ui.screen} />
      <UpdatePromptPanel layout={layout} state={state} buttons={buttons} focus={focused} onFocus={moveFocus} onPress={press} />
    </box>
  );
}
