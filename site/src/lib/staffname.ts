/** What the role's staff character is called: "God ...", "GM ..." or none */
export function staffPrefix(type: number) {
	return type >= 5 ? 'God' : type === 4 ? 'GM' : null;
}

/** The typed name without a "GM" or "God" of its own, however it is written */
export function staffBaseName(name: string) {
	return name.trim().replace(/\s+/g, ' ').replace(/^((gm|god)( |$))+/i, '');
}
