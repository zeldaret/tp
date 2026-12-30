import { useEffect, useState } from "react";
import type { TZone } from "@/types/focus";
import { EMenuKey } from "@/types/input";
import { EAfterReport, ECrashZone, EReportField, EReportPhase } from "@/types/report";
import type { TCrashCheck, TCrashLink, TReportButton } from "@/types/report";
import { useMenuKeys, useUiScale, useUiSound } from "@/hooks";
import { useZoneFocus } from "@/hooks/input/useZoneFocus";
import { useReport } from "@/hooks/report/useReport";
import { useReportText } from "@/hooks/report/useReportText";
import { CrashDetails } from "@/parts/crash/CrashDetails";
import { CrashFields } from "@/parts/crash/CrashFields";
import { CrashHeadline } from "@/parts/crash/CrashHeadline";
import { CrashIncluded } from "@/parts/crash/CrashIncluded";
import { CrashLinks } from "@/parts/crash/CrashLinks";
import { EmberField } from "@/parts/crash/EmberField";
import { crashLayout } from "@/parts/crash/crashLayout";
import { crashModNote } from "@/parts/crash/crashModNote";
import { crashModQuestion } from "@/parts/crash/crashModQuestion";
import { crashQuestions, includedNote, modIncludedNote } from "@/parts/crash/crashText";
import { ReportButtons } from "@/parts/report/ReportButtons";
import { ReportKeyboard } from "@/parts/report/ReportKeyboard";
import { keptNote } from "@/parts/report/keptNote";
import { reportFieldRules } from "@/parts/report/reportFieldRules";
import { formatFileSize } from "@/utils/format/formatFileSize";
import { crashTime } from "@/utils/report/crashTime";
import { isMobileSystem } from "@/utils/report/isMobileSystem";
import { joinFacts } from "@/utils/report/joinFacts";
import { typingLift } from "@/utils/report/typingLift";
import "./crash.css";

const thankYouMS = 2400;

export function Crash() {
  const ui = useUiScale();
  const sound = useUiSound();
  const { state, actions } = useReport();
  const text = useReportText();
  const [showDetails, setShowDetails] = useState(false);
  const [includeLog, setIncludeLog] = useState(true);
  const [includeDump, setIncludeDump] = useState(false);
  const [after, setAfter] = useState(EAfterReport.Restart);

  const crash = state?.crash ?? null;
  const crashMod = crash?.mod ?? null;
  const layout = crashLayout(ui);
  const logSize = crash?.logSize ?? 0;
  const dumpSize = crash?.dumpSize ?? 0;
  const phase = state?.phase ?? EReportPhase.Idle;
  const idle = phase === EReportPhase.Idle;
  const mobile = isMobileSystem(ui.formFactor, crash?.system ?? "");

  useEffect(() => {
    if (phase !== EReportPhase.Sent) return;

    const timer = setTimeout(after === EAfterReport.Close ? actions.close : actions.restart, thankYouMS);

    return () => clearTimeout(timer);
  }, [phase, after]);

  const pressed = (action: () => void) => (): void => {
    sound.click();
    action();
  };

  const send = (then: EAfterReport): void => {
    text.stop();
    setAfter(then);
    actions.sendCrash({
      description: text.texts[EReportField.Description].trim(),
      contact: text.texts[EReportField.Contact].trim(),
      includeLog: includeLog && logSize > 0,
      includeDump: includeDump && dumpSize > 0,
      then,
    });
  };

  const askButtons = (): TReportButton[] => {
    if (mobile) {
      return [
        { label: "Send and Continue", onPress: pressed(() => send(EAfterReport.Restart)) },
        { label: "Don't Send", onPress: pressed(actions.restart) },
      ];
    }

    return [
      { label: "Send and Restart", onPress: pressed(() => send(EAfterReport.Restart)) },
      { label: "Send and Close", onPress: pressed(() => send(EAfterReport.Close)) },
      { label: "Don't Send", onPress: pressed(actions.close) },
    ];
  };

  const failedButtons = (): TReportButton[] => [
    { label: "Try Again", onPress: pressed(actions.retry) },
    { label: mobile ? "Continue to the Game" : "Restart the Game", onPress: pressed(actions.restart) },
    { label: "Close", onPress: pressed(actions.close) },
  ];

  const buttons = idle ? askButtons() : phase === EReportPhase.Failed ? failedButtons() : [];
  const checks: TCrashCheck[] = [
    ...(logSize > 0 ? [{ label: "Game log", detail: formatFileSize(logSize), checked: includeLog, onToggle: pressed(() => setIncludeLog(!includeLog)) }] : []),
    ...(dumpSize > 0 ? [{ label: "Memory dump", detail: formatFileSize(dumpSize), checked: includeDump, onToggle: pressed(() => setIncludeDump(!includeDump)) }] : []),
  ];
  const modLinks: TCrashLink[] = crashMod?.canTurnOff
    ? [{ label: mobile ? "Turn off this mod and continue" : "Turn off this mod and restart", quiet: false, onPress: pressed(actions.turnOffMod) }]
    : [];
  const askLinks: TCrashLink[] = [...modLinks, { label: "Technical details", quiet: true, onPress: pressed(() => setShowDetails(true)) }];
  const folderLinks: TCrashLink[] = [...modLinks, ...(mobile ? [] : [{ label: "Open report folder", quiet: true, onPress: pressed(actions.openFolder) }])];
  const links = idle ? askLinks : phase === EReportPhase.Failed ? folderLinks : [];

  const hasChecks = idle && checks.length > 0;
  const zones: TZone<ECrashZone>[] = [
    ...(idle
      ? [
          { id: ECrashZone.Description, count: 1, down: ECrashZone.Contact },
          { id: ECrashZone.Contact, count: 1, up: ECrashZone.Description, down: hasChecks ? ECrashZone.Included : ECrashZone.Actions },
        ]
      : []),
    ...(hasChecks ? [{ id: ECrashZone.Included, count: checks.length, up: ECrashZone.Contact, down: ECrashZone.Actions }] : []),
    { id: ECrashZone.Actions, count: buttons.length, up: hasChecks ? ECrashZone.Included : ECrashZone.Contact, down: ECrashZone.Links },
    ...(links.length > 0 ? [{ id: ECrashZone.Links, count: links.length, up: ECrashZone.Actions }] : []),
  ];
  const focus = useZoneFocus(zones, ECrashZone.Actions);

  useMenuKeys(state !== null, (key) => {
    if (key !== EMenuKey.Confirm) focus.move(key);
    else if (focus.zone === ECrashZone.Description) text.write(EReportField.Description);
    else if (focus.zone === ECrashZone.Contact) text.write(EReportField.Contact);
    else if (focus.zone === ECrashZone.Included) checks[focus.index]?.onToggle();
    else if (focus.zone === ECrashZone.Actions) buttons[focus.index]?.onPress();
    else links[focus.index]?.onPress();
  });

  if (!state) return <box className="crash" />;

  const leavingNote = after === EAfterReport.Close ? "Courage Reborn is closing" : "Courage Reborn is starting";
  const question = idle && crashMod ? crashModQuestion(crashMod) : crashQuestions[phase];
  const crashFacts = joinFacts([crash?.place, crashTime(crash?.time ?? ""), crash?.version]);
  const notes: Readonly<Record<EReportPhase, string>> = {
    [EReportPhase.Idle]: crashMod ? crashModNote(crashMod) : crashFacts,
    [EReportPhase.Sending]: "",
    [EReportPhase.Sent]: joinFacts([leavingNote, state.reportId]),
    [EReportPhase.Failed]: joinFacts([state.error, keptNote]),
  };
  const headlineHeight = layout.crestSize + layout.titleGap * 2 + Math.round((layout.titleFont + layout.questionFont + layout.summaryFont) * 1.3);
  const descriptionTop = layout.column.top + headlineHeight + layout.sectionGap;
  const fieldTop = text.typing === null ? null : text.typing === EReportField.Contact ? descriptionTop + layout.descriptionHeight : descriptionTop;
  const shift = idle ? -typingLift(ui, fieldTop) : layout.statusDrop;

  return (
    <box className="crash">
      <EmberField />
      <box className="crashColumn" style={{ ...layout.column, transform: `translateY(${shift}px)` }}>
        <CrashHeadline layout={layout} phase={phase} progress={state.progress} question={question} note={notes[phase]} />
        {idle && <CrashFields layout={layout} text={text} zone={focus.zone} onZone={focus.focus} />}
        {idle && (
          <CrashIncluded
            layout={layout}
            note={crashMod ? modIncludedNote : includedNote}
            checks={checks}
            hasDump={dumpSize > 0}
            focus={focus.zone === ECrashZone.Included ? focus.index : null}
            onFocus={(index) => focus.focus(ECrashZone.Included, index)}
          />
        )}
        <box className="crashButtons" style={{ marginTop: idle ? layout.buttonGap : layout.sectionGap }}>
          <ReportButtons
            buttons={buttons}
            width={layout.buttonWidth}
            height={layout.buttonHeight}
            font={layout.buttonFont}
            focus={focus.zone === ECrashZone.Actions ? focus.index : null}
            onFocus={(index) => focus.focus(ECrashZone.Actions, index)}
          />
        </box>
        <CrashLinks layout={layout} links={links} focus={focus.zone === ECrashZone.Links ? focus.index : null} onFocus={(index) => focus.focus(ECrashZone.Links, index)} />
      </box>
      {showDetails && (
        <CrashDetails layout={layout} crash={crash} onOpenFolder={mobile ? null : pressed(actions.openFolder)} onClose={() => setShowDetails(false)} />
      )}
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
    </box>
  );
}
