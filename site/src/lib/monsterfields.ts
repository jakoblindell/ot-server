import type { MonsterNode } from './monster';

// What the monster files' attributes mean, for the forms of the monster
// editor: plain names, units and choices (see src/monsters.cpp for how the
// server reads them)

export type Field = {
	key: string;
	label: string;
	hint?: string;
	/**
	 * number (default), text, yesno; seconds: milliseconds in the file; amount:
	 * damage, negative in the file; turns: the file has one less (chance="6" is
	 * one turn in 7)
	 */
	kind?: 'number' | 'text' | 'yesno' | 'seconds' | 'amount' | 'monster' | 'turns';
	choices?: { value: string; label: string }[];
	/** always shown; the others only when the file has them or staff add them */
	always?: boolean;
	unit?: string;
};

const pick = (names: Record<string, string>) => Object.entries(names).map(([value, label]) => ({ value, label }));

export const GENERAL: Field[] = [
	{ key: 'name', label: 'Name', kind: 'text', always: true },
	{ key: 'nameDescription', label: 'Text when looked at (after “You see”)', kind: 'text', always: true },
	{ key: 'experience', label: 'Experience', always: true, hint: 'Before the experience rate' },
	{ key: 'speed', label: 'Speed', always: true },
	{ key: 'race', label: 'Blood', always: true, choices: pick({ blood: 'Red blood', venom: 'Green slime', undead: 'Undead (none)', fire: 'Fire', energy: 'Energy' }) },
	{ key: 'manacost', label: 'Mana to summon', always: true },
	{ key: 'skull', label: 'Skull', choices: pick({ none: 'None', yellow: 'Yellow', green: 'Green', white: 'White', red: 'Red' }) }
];

export const HEALTH: Field[] = [
	{ key: 'max', label: 'Health', always: true },
	{ key: 'now', label: 'Health when it appears', always: true }
];

const CORPSE: Field = { key: 'corpse', label: 'Corpse (item id)', always: true };
export const LOOK: Field[] = [
	{ key: 'type', label: 'Outfit number', always: true },
	{ key: 'head', label: 'Head colour', always: true },
	{ key: 'body', label: 'Body colour', always: true },
	{ key: 'legs', label: 'Legs colour', always: true },
	{ key: 'feet', label: 'Feet colour', always: true },
	CORPSE,
	{ key: 'addons', label: 'Addons' }
];
/** a monster that looks like an item */
export const ITEM_LOOK: Field[] = [{ key: 'typeex', label: 'Looks like item (id)', always: true }, CORPSE];

export const TARGET_CHANGE: Field[] = [
	{ key: 'interval', label: 'Looks for a new target every', kind: 'seconds', always: true, unit: 's' },
	{ key: 'chance', label: 'Chance to switch', always: true, unit: '%' }
];

export const TARGET_STRATEGY: Field[] = [
	{ key: 'nearest', label: 'The nearest', always: true, unit: '%' },
	{ key: 'weakest', label: 'The weakest', always: true, unit: '%' },
	{ key: 'mostdamage', label: 'Who hurt it most', always: true, unit: '%' },
	{ key: 'random', label: 'Anyone', always: true, unit: '%' }
];

export const MELEE: Field[] = [
	{ key: 'attack', label: 'Attack', always: true },
	{ key: 'skill', label: 'Skill', always: true },
	{ key: 'poison', label: 'Poison on hit', hint: 'Total damage of the poison' }
];

export const ARMOR: Field[] = [
	{ key: 'armor', label: 'Armor', always: true },
	{ key: 'defense', label: 'Defense', always: true }
];

export const FLAGS: Field[] = [
	{ key: 'attackable', label: 'Can be attacked', kind: 'yesno', always: true },
	{ key: 'hostile', label: 'Attacks players', kind: 'yesno', always: true },
	{ key: 'summonable', label: 'Can be summoned', kind: 'yesno', always: true },
	{ key: 'convinceable', label: 'Can be convinced', kind: 'yesno', always: true },
	{ key: 'illusionable', label: 'Players can take its look', kind: 'yesno', always: true },
	{ key: 'pushable', label: 'Can be pushed', kind: 'yesno', always: true },
	{ key: 'canpushitems', label: 'Pushes items away', kind: 'yesno', always: true },
	{ key: 'canpushcreatures', label: 'Pushes creatures away', kind: 'yesno', always: true },
	{ key: 'hidehealth', label: 'Health bar is hidden', kind: 'yesno' },
	{ key: 'targetdistance', label: 'Keeps a distance of', unit: 'squares', always: true, hint: '1: fights close up' },
	{ key: 'runonhealth', label: 'Flees below', unit: 'health', always: true, hint: '0: never' },
	{ key: 'staticattack', label: 'Stands still while attacking', unit: '%' },
	{ key: 'lightlevel', label: 'Light strength' },
	{ key: 'lightcolor', label: 'Light colour' }
];

export const IMMUNITIES: Field[] = [
	{ key: 'physical', label: 'Physical' },
	{ key: 'fire', label: 'Fire' },
	{ key: 'energy', label: 'Energy' },
	{ key: 'poison', label: 'Poison' },
	{ key: 'earth', label: 'Poison (earth)' },
	{ key: 'lifedrain', label: 'Life drain' },
	{ key: 'manadrain', label: 'Mana drain' },
	{ key: 'drown', label: 'Drowning' },
	{ key: 'paralyze', label: 'Paralysis' },
	{ key: 'outfit', label: 'Outfit changes' },
	{ key: 'drunk', label: 'Drunkenness' },
	{ key: 'invisible', label: 'Sees invisible' }
];

export const ELEMENTS: Field[] = [
	{ key: 'physicalPercent', label: 'Physical', unit: '%' },
	{ key: 'firePercent', label: 'Fire', unit: '%' },
	{ key: 'energyPercent', label: 'Energy', unit: '%' },
	{ key: 'poisonPercent', label: 'Poison', unit: '%' },
	{ key: 'earthPercent', label: 'Poison (earth)', unit: '%' },
	{ key: 'lifedrainPercent', label: 'Life drain', unit: '%' },
	{ key: 'manadrainPercent', label: 'Mana drain', unit: '%' }
];

// Attacks and defenses: which fields each kind of spell uses
const AREA = ['radius', 'target', 'length', 'spread'];
type Spell = { label: string; fields: string[]; heals?: boolean };
export const SPELLS: Record<string, Spell> = {
	physical: { label: 'Physical hit', fields: ['min', 'max', 'range', ...AREA] },
	fire: { label: 'Fire', fields: ['min', 'max', 'range', ...AREA] },
	energy: { label: 'Energy', fields: ['min', 'max', 'range', ...AREA] },
	poison: { label: 'Poison', fields: ['min', 'max', 'range', ...AREA] },
	lifedrain: { label: 'Life drain', fields: ['min', 'max', 'range', ...AREA] },
	manadrain: { label: 'Mana drain', fields: ['min', 'max', 'range', ...AREA] },
	drown: { label: 'Drowning', fields: ['min', 'max', 'range', ...AREA] },
	bleed: { label: 'Bleeding (ignores armor)', fields: ['min', 'max', 'range', ...AREA] },
	firecondition: { label: 'Sets on fire', fields: ['count', 'range', ...AREA] },
	poisoncondition: { label: 'Poisons', fields: ['count', 'range', ...AREA] },
	energycondition: { label: 'Electrifies', fields: ['count', 'range', ...AREA] },
	firefield: { label: 'Fire field on the ground', fields: ['range', ...AREA] },
	poisonfield: { label: 'Poison field on the ground', fields: ['range', ...AREA] },
	energyfield: { label: 'Energy field on the ground', fields: ['range', ...AREA] },
	speed: { label: 'Changes speed', fields: ['speedchange', 'variation', 'duration', 'range', ...AREA] },
	outfit: { label: 'Changes outfit', fields: ['monster', 'item', 'duration', 'range', ...AREA] },
	drunk: { label: 'Makes drunk', fields: ['duration', 'range', ...AREA] },
	healing: { label: 'Heals itself', fields: ['min', 'max'], heals: true },
	invisible: { label: 'Turns invisible', fields: ['duration'] }
};

export const SPELL_FIELDS: Record<string, Field> = Object.fromEntries(
	(
		[
			{ key: 'min', label: 'From', kind: 'amount' },
			{ key: 'max', label: 'To', kind: 'amount' },
			{ key: 'count', label: 'Total damage', kind: 'amount' },
			{ key: 'chance', label: 'Used one turn in', kind: 'turns', hint: 'Higher: less often' },
			{ key: 'range', label: 'Reach', unit: 'squares' },
			{ key: 'radius', label: 'Area around the hit', unit: 'squares' },
			{ key: 'target', label: 'The area is around', choices: [{ value: '1', label: 'The target' }, { value: '0', label: 'The monster' }] },
			{ key: 'length', label: 'Wave length', unit: 'squares' },
			{ key: 'spread', label: 'Wave widens every', unit: 'squares', hint: '0: a straight beam' },
			{ key: 'speedchange', label: 'Speed change', hint: 'Below 0: slower' },
			{ key: 'variation', label: 'Varies by' },
			{ key: 'duration', label: 'Lasts', kind: 'seconds', unit: 's' },
			{ key: 'monster', label: 'Turns into monster', kind: 'monster' },
			{ key: 'item', label: 'Turns into item (id)' },
			{ key: 'interval', label: 'Interval', hint: 'The server does not use it' }
		] as Field[]
	).map((field) => [field.key, field])
);

export const SHOTS = pick({
	fire: 'Fire', energy: 'Energy', poison: 'Poison', death: 'Death', arrow: 'Arrow', poisonarrow: 'Poison arrow', burstarrow: 'Burst arrow', bolt: 'Bolt', powerbolt: 'Power bolt', infernalbolt: 'Infernal bolt',
	spear: 'Spear', throwingstar: 'Throwing star', throwingknife: 'Throwing knife', smallstone: 'Small stone', largerock: 'Large rock', snowball: 'Snowball'
});

export const EFFECTS = pick({
	redspark: 'Red spark', bluebubble: 'Blue bubbles', poff: 'Puff of smoke', yellowspark: 'Yellow spark', explosionarea: 'Explosion (area)', explosion: 'Explosion', firearea: 'Fire (area)', yellowbubble: 'Yellow rings',
	greenbubble: 'Green rings', blackspark: 'Black spark', teleport: 'Teleport', energy: 'Energy', blueshimmer: 'Blue shimmer', redshimmer: 'Red shimmer', greenshimmer: 'Green shimmer', fire: 'Fire', greenspark: 'Green spark',
	mortarea: 'Death (area)', greennote: 'Green notes', rednote: 'Red notes', poison: 'Poison (area)', yellownote: 'Yellow notes', purplenote: 'Purple notes', bluenote: 'Blue notes', whitenote: 'White notes', bubbles: 'Bubbles',
	dice: 'Dice', giftwraps: 'Gift wraps', yellowfirework: 'Yellow firework', redfirework: 'Red firework', bluefirework: 'Blue firework'
});

export const attrOf = (node: MonsterNode | undefined, key: string) => node?.attrs.find(([name]) => name === key)?.[1];
export const setAttr = (node: MonsterNode, key: string, value: string | null) => {
	const pair = node.attrs.find(([name]) => name === key);
	if (value === null) {
		if (pair) node.attrs.splice(node.attrs.indexOf(pair), 1);
	} else if (pair) pair[1] = value;
	else node.attrs.push([key, value]);
};

/** One line about an attack, for its closed row */
export function describeSpell(node: MonsterNode): string {
	const value = (key: string) => attrOf(node, key);
	const amount = (key: string) => Math.abs(Number(value(key) ?? 0));
	const parts: string[] = [];
	const name = (value('name') ?? '').toLowerCase();
	if (value('max') !== undefined) parts.push(`${amount('min') === amount('max') ? '' : `${amount('min')}–`}${amount('max')} ${SPELLS[name]?.heals ? 'health' : 'damage'}`);
	if (value('count') !== undefined) parts.push(`${amount('count')} damage in total`);
	if (value('speedchange') !== undefined) parts.push(`speed ${Number(value('speedchange')) > 0 ? '+' : ''}${value('speedchange')}`);
	if (value('monster')) parts.push(`into ${value('monster')}`);
	if (value('duration') !== undefined) parts.push(`${Number(value('duration')) / 1000} s`);
	if (value('length') !== undefined) parts.push(`wave, ${value('length')} squares`);
	else if (value('radius') !== undefined) parts.push(`area of ${value('radius')}`);
	if (value('chance') !== undefined) parts.push(`one turn in ${Number(value('chance')) + 1}`);
	return parts.join(' · ');
}
