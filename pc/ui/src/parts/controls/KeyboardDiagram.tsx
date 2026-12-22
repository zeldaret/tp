import "./controls.css";

export interface IKeyboardDiagramProps {
  scale: number;
  selected: string;
  bound: readonly string[];
}

type TKey = readonly [string, string, number];

const plain = (letters: string): TKey[] => [...letters].map((letter) => [letter, letter, 1]);

const rows: readonly (readonly TKey[])[] = [
  [["Esc", "Escape", 1], ...plain("1234567890-="), ["Bksp", "Backspace", 2]],
  [["Tab", "Tab", 1.5], ...plain("QWERTYUIOP[]"), ["\\", "\\", 1.5]],
  [["Caps", "CapsLock", 1.75], ...plain("ASDFGHJKL;'"), ["Enter", "Return", 2.25]],
  [["Shift", "Left Shift", 2.25], ...plain("ZXCVBNM,./"), ["Shift", "Right Shift", 2.75]],
  [["Ctrl", "Left Ctrl", 1.5], ["Alt", "Left Alt", 1.5], ["Space", "Space", 6], ["Alt", "Right Alt", 1.5], ["Ctrl", "Right Ctrl", 1.5]],
  [["\u2190", "Left", 1], ["\u2191", "Up", 1], ["\u2193", "Down", 1], ["\u2192", "Right", 1]],
];

const unit = 50;
const gap = 5;

export function KeyboardDiagram({ scale, selected, bound }: IKeyboardDiagramProps) {
  const same = (a: string, b: string): boolean => a.toLowerCase() === b.toLowerCase();

  return (
    <box className="controlsKeyboard" style={{ width: 760 * scale, height: 540 * scale }}>
      {rows.map((row, rowIndex) => (
        <box key={rowIndex} className="controlsKeyRow" style={{ marginBottom: gap * scale }}>
          {row.map(([cap, name, units]) => {
            const lit = same(name, selected);
            const used = bound.some((binding) => same(binding, name));

            return (
              <box
                key={name}
                className={lit ? "controlsKey controlsPartLit" : used ? "controlsKey controlsKeyUsed" : "controlsKey"}
                style={{ width: (units * unit - gap) * scale, height: (unit - gap) * scale, marginRight: gap * scale, borderRadius: 6 * scale }}
              >
                <text className={lit ? "controlsPartText controlsPartTextLit" : "controlsPartText"} style={{ fontSize: (cap.length > 1 ? 15 : 19) * scale }}>
                  {cap}
                </text>
              </box>
            );
          })}
        </box>
      ))}
    </box>
  );
}
