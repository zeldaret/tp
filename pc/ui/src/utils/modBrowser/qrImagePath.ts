export function qrImagePath(text: string): string {
  const encoded = encodeURIComponent(text);
  let hex = "";
  for (let index = 0; index < encoded.length; index += 1) {
    if (encoded[index] === "%") {
      hex += encoded.slice(index + 1, index + 3).toLowerCase();
      index += 2;
    } else {
      hex += encoded.charCodeAt(index).toString(16).padStart(2, "0");
    }
  }

  return `qr/${hex}.png`;
}
