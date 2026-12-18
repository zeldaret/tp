function hexOf(mediaUrl: string): string {
  let hex = "";
  for (let index = 0; index < mediaUrl.length; index += 1) hex += mediaUrl.charCodeAt(index).toString(16).padStart(2, "0");

  return hex;
}

export function modImagePath(mediaUrl: string, width: number): string {
  return `modimages/${width}/${hexOf(mediaUrl)}.jpg`;
}

export function roundedModImagePath(mediaUrl: string, width: number, radiusPermille: number, roundBottom: boolean): string {
  return `modimages/${width}/${hexOf(mediaUrl)}.r${radiusPermille}${roundBottom ? "b" : ""}.png`;
}
