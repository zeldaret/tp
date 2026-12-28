import { useUiScale } from "@/hooks";
import { crashEmbers } from "./crashEmbers";
import "./emberField.css";

export function EmberField() {
  const { screen, px } = useUiScale();

  return (
    <box className="emberField">
      {crashEmbers.map((ember) => {
        const size = Math.max(2, px(ember.size));

        return (
          <box
            key={ember.left}
            className="emberFieldEmber"
            style={{
              left: Math.round(ember.left * screen.width),
              top: Math.round(ember.top * screen.height),
              width: size,
              height: size,
              borderRadius: size,
              animationDuration: `${ember.durationMS}ms`,
              animationDelay: `${ember.delayMS}ms`,
            }}
          />
        );
      })}
    </box>
  );
}
