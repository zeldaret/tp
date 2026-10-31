import type { TPressStartLayout } from "@/types/pressStart";
import { useGameVersion, useInputMethod, useUiScale } from "@/hooks";
import { ButtonGlyph } from "@/components/buttons/ButtonGlyph";
import { CONFIRM_BACK_PROMPTS } from "@/components/buttons/prompts";
import { Wordmark } from "@/components/branding/Wordmark";
import { WORDMARK_ASPECT } from "@/components/branding/wordmarkGeometry";
import "./titleFooter.css";

export interface ITitleFooterProps {
  layout: TPressStartLayout;
  leaving: boolean;
  promptVisible: boolean;
}

export function TitleFooter({ layout, leaving, promptVisible }: ITitleFooterProps) {
  const version = useGameVersion();
  const method = useInputMethod();
  const { screen, px } = useUiScale();
  const confirm = CONFIRM_BACK_PROMPTS[method][0];

  const { promptFont, cornerFont } = layout;
  const spacing = promptFont * 0.5;
  const glyphGap = promptFont * 0.4;
  const markHeight = Math.round(cornerFont * 1.5);
  const prompt = { fontSize: promptFont, letterSpacing: spacing };

  return (
    <box className={leaving ? "titleFooter titleFooterOut" : "titleFooter titleFooterIn"}>
      {promptVisible && (
        <box className="titleFooterPromptWrap" style={{ top: layout.promptTop, width: screen.width }}>
          <box
            className={leaving ? "titleFooterPrompt titleFooterPromptFlash" : "titleFooterPrompt titleFooterPromptPulse"}
            style={{ paddingLeft: spacing }}
          >
            <text className="titleFooterPromptText" style={prompt}>
              PRESS
            </text>
            {confirm && (
              <box style={{ marginLeft: glyphGap, marginRight: glyphGap + spacing }}>
                <ButtonGlyph kind={confirm.kind} text={confirm.text} size={px(28)} />
              </box>
            )}
            <text className="titleFooterPromptText" style={prompt}>
              TO START
            </text>
          </box>
        </box>
      )}
      <box className="titleFooterCorner" style={{ left: layout.cornerInset, bottom: layout.cornerBottom }}>
        {/*<text className="titleFooterSmall" style={{ fontSize: cornerFont, marginRight: Math.round(cornerFont * 0.6) }}>*/}
          {/*{""}*/}
        {/*</text>*/}
        <box style={{ width: Math.round(markHeight * WORDMARK_ASPECT), height: markHeight }}>
          <Wordmark className="titleFooterWordmark" animate={false} />
        </box>
      </box>
      <box className="titleFooterCorner" style={{ right: layout.cornerInset, bottom: layout.cornerBottom }}>
        <text className="titleFooterSmall" style={{ fontSize: cornerFont }}>
          {version}
        </text>
      </box>
    </box>
  );
}
