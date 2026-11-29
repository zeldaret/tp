export function urlHost(url: string): string {
  return url.replace(/^[a-z]+:\/\//i, "").split(/[/?#]/)[0] ?? url;
}
