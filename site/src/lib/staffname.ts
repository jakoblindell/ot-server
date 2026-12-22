/** What the role's staff character is called: "God ...", "GM ..." or none */
export function staffPrefix(type: number) {
	return type >= 5 ? 'God' : type === 4 ? 'GM' : null;
}

/** The typed name without a "GM" or "God" of its own, however it is written */
export function staffBaseName(name: string) {
	return name.trim().replace(/\s+/g, ' ').replace(/^((gm|god)( |$))+/i, '');
}

export function staffBaseNameError(base: string) {
	return /^[A-Za-z]+( [A-Za-z]+)*$/.test(base) && base.length <= 20
		? null
		: "The staff character's name may have at most 20 letters, with single spaces. Give another.";
}

/** The "GM" or "God" a staff character is called now, null for others */
export function currentPrefix(name: string) {
	return name.startsWith('GM ') ? 'GM' : name.startsWith('God ') ? 'God' : null;
}

/** What a character gets called when it is renamed: staff keep their prefix */
export function newCharacterName(name: string, typed: string) {
	const prefix = currentPrefix(name);
	if (!prefix) return typed.trim().replace(/\s+/g, ' ');
	const base = staffBaseName(typed);
	return base && `${prefix} ${base}`;
}
