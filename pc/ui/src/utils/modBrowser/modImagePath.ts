export function modImagePath(mediaUrl: string, width: number): string {
  let hex = "";
  for (let index = 0; index < mediaUrl.length; index += 1) hex += mediaUrl.charCodeAt(index).toString(16).padStart(2, "0");

  return `modimages/${width}/${hex}.jpg`;
}
