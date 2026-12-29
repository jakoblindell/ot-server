import { VOCATION_TABLES, type Stage, type Vocation } from '$lib/progress';

// data/XML/stages.xml and vocations.xml as tables. Values are written in
// place, so the rest of the file stays as it is.

export const STAGES_FILE = 'data/XML/stages.xml';
export const VOCATIONS_FILE = 'data/XML/vocations.xml';

export const attr = (tag: string, name: string) => tag.match(new RegExp(`\\s${name}\\s*=\\s*"([^"]*)"`, 'i'))?.[1];
export const withAttr = (tag: string, name: string, value: string) =>
	attr(tag, name) === undefined ? tag.replace(/\s*\/?>$/, (end) => ` ${name}="${value}"${end.trimStart()}`) : tag.replace(new RegExp(`(\\s${name}\\s*=\\s*")[^"]*(")`, 'i'), (_, start, end) => start + value + end);

/** Levels the file leaves out get 1x, as on the server */
export function readStages(content: string): Stage[] {
	const entries = [...content.replace(/<!--[\s\S]*?-->/g, '').matchAll(/<stage\s[^>]*>/gi)]
		.map(([tag]) => ({ from: Number(attr(tag, 'minlevel') ?? 1), to: attr(tag, 'maxlevel') === undefined ? Infinity : Number(attr(tag, 'maxlevel')), rate: Number(attr(tag, 'multiplier') ?? 1) }))
		.sort((a, b) => a.from - b.from);
	const stages: Stage[] = [];
	let next = 1;
	for (const { from, to, rate } of entries) {
		if (from > next) stages.push({ from: next, rate: 1 });
		stages.push({ from, rate });
		next = to + 1;
	}
	if (next !== Infinity) stages.push({ from: next, rate: 1 });
	return stages;
}

export function writeStages(content: string, stages: Stage[]): string {
	if (!stages.length || stages[0].from !== 1) throw new Error('The first stage starts at level 1');
	for (const [index, { from, rate }] of stages.entries()) {
		if (!Number.isInteger(from) || from < 1 || from > 65535) throw new Error(`Stage ${index + 1}: enter a whole level from 1`);
		if (index && from <= stages[index - 1].from) throw new Error(`Stage ${index + 1} must start at a higher level than the one before it`);
		// (the server drops decimals)
		if (!Number.isInteger(rate) || rate < 0 || rate > 100000) throw new Error(`Level ${from}: enter a whole number for the experience`);
	}
	const lines = stages.map(({ from, rate }, index) => `<stage minlevel="${from}"${index + 1 < stages.length ? ` maxlevel="${stages[index + 1].from - 1}"` : ''} multiplier="${rate}" />`);
	const eol = content.includes('\r\n') ? '\r\n' : '\n';
	const all = [...content.matchAll(/<stage\s[^>]*>/gi)];
	let start: number, end: number;
	if (all.length) [start, end] = [all[0].index, all.at(-1)!.index + all.at(-1)![0].length];
	else start = end = content.search(/<\/stages>/i);
	if (start < 0) throw new Error('The file has no <stages>');
	return (content.slice(0, start) + lines.join(`${eol}\t`) + (all.length ? '' : eol) + content.slice(end)).replace(/<config\s[^>]*>/i, (tag) => withAttr(tag, 'enabled', '1'));
}

const BLOCK = /<vocation\s[^>]*>[\s\S]*?<\/vocation>/gi;
const columns = VOCATION_TABLES.flatMap((table) => table.columns);

export function readVocations(content: string): Vocation[] {
	return [...content.matchAll(BLOCK)].map(([block]) => {
		const head = block.match(/^<vocation\s[^>]*>/i)![0];
		const values: Record<string, string> = {};
		for (const { key, milliseconds } of columns) {
			const skill = key.match(/^skill(\d)$/)?.[1];
			const tag = skill === undefined ? head : [...block.matchAll(/<skill\s[^>]*>/gi)].map(([entry]) => entry).find((entry) => attr(entry, 'id') === skill);
			const value = tag && attr(tag, skill === undefined ? key : 'multiplier');
			if (value !== undefined && value !== '') values[key] = milliseconds ? String(Number(value) / 1000) : value;
		}
		return { id: attr(head, 'id') ?? '', name: attr(head, 'name') ?? '?', values };
	});
}

/** `get` gives what staff entered, null for a field that was not sent */
export function writeVocations(content: string, get: (id: string, key: string) => string | null): string {
	const before = new Map(readVocations(content).map((vocation) => [vocation.id, vocation]));
	return content.replace(BLOCK, (block) => {
		const id = attr(block.match(/^<vocation\s[^>]*>/i)![0], 'id') ?? '';
		const vocation = before.get(id)!;
		for (const { key, label, name, unit, decimals, milliseconds, least = 0 } of columns) {
			const value = get(id, key)?.trim().replace(',', '.');
			if (value === undefined || value === (vocation.values[key] ?? '')) continue;
			const number = Number(value);
			const what = `${vocation.name === 'None' ? 'No vocation' : vocation.name}, ${name ?? label + (unit ? ` (${unit})` : '')}`;
			if (value === '' || !Number.isFinite(number) || (!decimals && !Number.isInteger(number))) throw new Error(`${what}: enter a ${decimals ? '' : 'whole '}number`);
			if (number < least || number > 65535) throw new Error(`${what}: enter ${least} or more`);
			const text = milliseconds ? String(Math.round(number * 1000)) : String(number);
			const skill = key.match(/^skill(\d)$/)?.[1];
			if (skill === undefined) block = block.replace(/^<vocation\s[^>]*>/i, (tag) => withAttr(tag, key, text));
			else {
				let found = false;
				block = block.replace(/<skill\s[^>]*>/gi, (tag) => (attr(tag, 'id') === skill ? ((found = true), withAttr(tag, 'multiplier', text)) : tag));
				if (!found) block = block.replace(/(\s*)<\/vocation>$/i, (end, space) => `${space}\t<skill id="${skill}" multiplier="${text}"/>${end}`);
			}
		}
		return block;
	});
}
