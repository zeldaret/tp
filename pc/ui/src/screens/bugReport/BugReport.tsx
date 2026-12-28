import { useState } from "react";
import type { TZone } from "@/types/focus";
import { EMenuKey } from "@/types/input";
import type { TLegendEntry } from "@/types/input";
import { EBugCategory, EBugZone, EReportField, EReportPhase } from "@/types/report";
import type { TReportButton } from "@/types/report";
import { ERoute } from "@/types/router";
import { EToastTone } from "@/types/toast";
import { useMenuKeys, useToast, useUiScale, useUiSound } from "@/hooks";
import { useZoneFocus } from "@/hooks/input/useZoneFocus";
import { useReport } from "@/hooks/report/useReport";
import { useReportFacts } from "@/hooks/report/useReportFacts";
import { useReportText } from "@/hooks/report/useReportText";
import { OverlayLayout } from "@/layouts/overlay/OverlayLayout";
import { useRouter } from "@/router/routerContext";
import { FrameButton } from "@/components/buttons/FrameButton";
import { PageFrame } from "@/components/page/PageFrame";
import { Dialog } from "@/components/panels/Dialog";
import { Toast } from "@/components/panels/Toast";
import { BugExtras } from "@/parts/bugReport/BugExtras";
import { BugFields } from "@/parts/bugReport/BugFields";
import { BugStatus } from "@/parts/bugReport/BugStatus";
import { CategoryTabs } from "@/parts/bugReport/CategoryTabs";
import { bugCategories } from "@/parts/bugReport/bugCategories";
import { bugReportLayout } from "@/parts/bugReport/bugReportLayout";
import { ReportKeyboard } from "@/parts/report/ReportKeyboard";
import { reportFieldRules } from "@/parts/report/reportFieldRules";
import { clamp } from "@/utils/math/clamp";
import { typingLift } from "@/utils/report/typingLift";
import "./bugReport.css";

const legend: readonly TLegendEntry[] = [
  { key: EMenuKey.Confirm, label: "Select" },
  { key: EMenuKey.Back, label: "Back" },
];

export function BugReport() {
  const ui = useUiScale();
  const router = useRouter();
  const sound = useUiSound();
  const { state, actions } = useReport();
  const facts = useReportFacts();
  const text = useReportText();
  const [category, setCategory] = useState(EBugCategory.Graphics);
  const [includeScreenshot, setIncludeScreenshot] = useState(true);
  const [includeLog, setIncludeLog] = useState(true);
  const [discarding, setDiscarding] = useState(false);
  const [action, setAction] = useState(0);
  const [toast, showToast] = useToast();

  const hasScreenshot = Boolean(facts?.screenshot);
  const layout = bugReportLayout(ui, hasScreenshot);
  const report = state && state.phase !== EReportPhase.Idle ? state : null;
  const sideZone = hasScreenshot ? EBugZone.Screenshot : EBugZone.Log;

  const zones: TZone<EBugZone>[] = [
    { id: EBugZone.Category, count: bugCategories.length, down: EBugZone.Title },
    { id: EBugZone.Title, count: 1, up: EBugZone.Category, down: EBugZone.Description, right: sideZone },
    { id: EBugZone.Description, count: 1, up: EBugZone.Title, down: EBugZone.Contact, right: sideZone },
    { id: EBugZone.Contact, count: 1, up: EBugZone.Description, down: EBugZone.Send, right: EBugZone.Send },
    ...(hasScreenshot ? [{ id: EBugZone.Screenshot, count: 1, up: EBugZone.Category, down: EBugZone.Log, left: EBugZone.Description }] : []),
    { id: EBugZone.Log, count: 1, up: hasScreenshot ? EBugZone.Screenshot : EBugZone.Category, down: EBugZone.Send, left: EBugZone.Description },
    { id: EBugZone.Send, count: 1, up: EBugZone.Log, left: EBugZone.Contact },
  ];
  const focus = useZoneFocus(zones, EBugZone.Category);

  const leave = (): void => {
    if (report && report.phase !== EReportPhase.Sending) actions.reset();
    router.replace(ERoute.Pause);
  };

  const back = (): void => {
    sound.click();
    const written = Object.values(text.texts).some((value) => value.trim().length > 0);
    if (!report && written) setDiscarding(true);
    else leave();
  };

  const submit = (): void => {
    sound.click();
    text.stop();
    const title = text.texts[EReportField.Title].trim();
    if (title.length === 0) {
      showToast("Add a title first", EToastTone.Warn);
      focus.focus(EBugZone.Title);
      return;
    }

    setAction(0);
    actions.sendBug({
      category,
      title,
      description: text.texts[EReportField.Description].trim(),
      contact: text.texts[EReportField.Contact].trim(),
      includeScreenshot: includeScreenshot && hasScreenshot,
      includeLog,
    });
  };

  const retry = (): void => {
    sound.click();
    actions.retry();
  };

  const pickCategory = (next: EBugCategory): void => {
    sound.click();
    setCategory(next);
  };

  const toggleScreenshot = (): void => {
    sound.click();
    setIncludeScreenshot(!includeScreenshot);
  };

  const toggleLog = (): void => {
    sound.click();
    setIncludeLog(!includeLog);
  };

  const backButton: TReportButton = { label: "Back to the Menu", onPress: back };
  const buttons = report?.phase === EReportPhase.Failed ? [{ label: "Try Again", onPress: retry }, backButton] : [backButton];
  const focusedAction = clamp(action, 0, buttons.length - 1);

  const focusAction = (next: number): void => {
    if (next === focusedAction) return;

    sound.hover();
    setAction(next);
  };

  const confirmField = (): void => {
    if (focus.zone === EBugZone.Category) pickCategory(bugCategories[focus.index]?.key ?? category);
    else if (focus.zone === EBugZone.Title) text.write(EReportField.Title);
    else if (focus.zone === EBugZone.Description) text.write(EReportField.Description);
    else if (focus.zone === EBugZone.Contact) text.write(EReportField.Contact);
    else if (focus.zone === EBugZone.Screenshot) toggleScreenshot();
    else if (focus.zone === EBugZone.Log) toggleLog();
    else submit();
  };

  useMenuKeys(true, (key) => {
    if (key === EMenuKey.Back) back();
    else if (!report && key === EMenuKey.Confirm) confirmField();
    else if (!report) focus.move(key);
    else if (key === EMenuKey.Confirm) buttons[focusedAction]?.onPress();
    else if (key === EMenuKey.Left) focusAction(clamp(focusedAction - 1, 0, buttons.length - 1));
    else if (key === EMenuKey.Right) focusAction(clamp(focusedAction + 1, 0, buttons.length - 1));
  });

  const { send } = layout;
  const lift = typingLift(ui, text.typing ? layout[text.typing].top : null);

  return (
    <OverlayLayout>
      <box className="bugReport bugReportShade" />
      <box className="bugReport bugReportPage" style={{ transform: `translateY(${-lift}px)` }}>
        <PageFrame title="Report a Bug" legend={legend}>
          {report ? (
            <BugStatus layout={layout} state={report} buttons={buttons} focus={focusedAction} onFocus={focusAction} />
          ) : (
            <>
              <CategoryTabs
                box={layout.categories}
                font={layout.font}
                picked={category}
                focus={focus.zone === EBugZone.Category ? focus.index : null}
                onHover={(index) => focus.focus(EBugZone.Category, index)}
                onPick={pickCategory}
              />
              <BugFields layout={layout} text={text} zone={focus.zone} onZone={focus.focus} />
              <BugExtras
                layout={layout}
                facts={facts}
                includeScreenshot={includeScreenshot}
                includeLog={includeLog}
                zone={focus.zone}
                onZone={focus.focus}
                onToggleScreenshot={toggleScreenshot}
                onToggleLog={toggleLog}
              />
              <box className="bugReportSend" style={send}>
                <FrameButton
                  width={send.width}
                  height={send.height}
                  font={layout.buttonFont}
                  label="Send Report"
                  selected={focus.zone === EBugZone.Send}
                  onHover={() => focus.focus(EBugZone.Send)}
                  onPress={submit}
                />
              </box>
            </>
          )}
          <Toast toast={toast} />
        </PageFrame>
      </box>
      {text.keyboard && (
        <ReportKeyboard
          title={reportFieldRules[text.keyboard].title}
          value={text.texts[text.keyboard]}
          limit={reportFieldRules[text.keyboard].limit}
          capital={reportFieldRules[text.keyboard].capital}
          onChange={(value) => text.keyboard && text.change(text.keyboard, value)}
          onDone={text.stop}
        />
      )}
      {discarding && (
        <Dialog
          title="Discard this report?"
          body="What you wrote will be lost."
          confirmLabel="Discard"
          cancelLabel="Keep Writing"
          danger
          onConfirm={leave}
          onCancel={() => setDiscarding(false)}
        />
      )}
    </OverlayLayout>
  );
}
