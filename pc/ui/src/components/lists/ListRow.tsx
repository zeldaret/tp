import type {CrElement} from "@getcreact/creact";
import {useUiScale} from "@/hooks";
import {useScrollIntoView} from "@/hooks/lists/useScrollIntoView";
import {listRowLabelClass} from "@/utils/lists/listRowLabelClass";
import {GoldSlab} from "@/components/buttons/GoldSlab";
import "./list.css";

export interface IListRowProps {
  width: number;
  height: number;
  font: number;
  label: string;
  selected: boolean;
  view: CrElement | null;
  sub?: string;
  detail?: string;
  danger?: boolean;
  onHover: () => void;
  onPress: () => void;
}

export function ListRow({
                          width,
                          height,
                          font,
                          label,
                          selected,
                          view,
                          sub,
                          detail,
                          danger = false,
                          onHover,
                          onPress
                        }: IListRowProps) {
  const {px} = useUiScale();
  const pad = px(22);
  const scrollRef = useScrollIntoView(selected, view);

  return (
    <box className="listRow" ref={scrollRef}>
      <GoldSlab
        width={width}
        height={height}
        selected={selected}
        pressed={false}
        delay={0}
        danger={danger}
        frameScale={0.8}
        onHover={onHover}
        onPress={onPress}
      >
        <box className="listRowBody" style={{width, height, paddingLeft: pad, paddingRight: pad}}>
          <box className="listRowText">
            <text className={listRowLabelClass(selected, danger)} style={{fontSize: font}}>
              {label}
            </text>
            {sub && (
              <text className="listRowSub" style={{fontSize: Math.round(font * 0.64), marginTop: px(3)}}>
                {sub}
              </text>
            )}
          </box>
          {detail && (
            <text className="listRowDetail" style={{fontSize: Math.round(font * 0.7), marginLeft: px(12)}}>
              {detail}
            </text>
          )}
        </box>
      </GoldSlab>
    </box>
  );
}
