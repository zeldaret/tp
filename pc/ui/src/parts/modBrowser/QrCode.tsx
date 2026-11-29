import { useUiScale } from "@/hooks";
import { qrImagePath } from "@/utils/modBrowser/qrImagePath";
import "./qrCode.css";

export interface IQrCodeProps {
  text: string;
  size: number;
  caption: string;
}

export function QrCode({ text, size, caption }: IQrCodeProps) {
  const { px } = useUiScale();

  return (
    <box className="qrCode" style={{ marginTop: px(10) }}>
      <box className="qrCodeFrame" style={{ padding: px(6), borderRadius: px(6) }}>
        <image key={text} className="qrCodeImage" src={qrImagePath(text)} style={{ width: size, height: size }} />
      </box>
      <text className="qrCodeCaption" style={{ fontSize: px(14), marginTop: px(6) }}>
        {caption}
      </text>
    </box>
  );
}
