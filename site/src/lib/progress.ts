// The tables of Admin > Experience & vocations

/** from this level on, until the next stage */
export type Stage = { from: number; rate: number };

export type VocationColumn = { key: string; label: string; /** for messages, when the label needs its table */ name?: string; unit?: string; decimals?: boolean; milliseconds?: boolean; least?: number };
export type Vocation = { id: string; name: string; values: Record<string, string> };

export const VOCATION_TABLES: { title: string; hint: string; columns: VocationColumn[] }[] = [
	{
		title: 'Each new level gives',
		hint: '',
		columns: [
			{ key: 'gainhp', label: 'Health' },
			{ key: 'gainmana', label: 'Mana' },
			{ key: 'gaincap', label: 'Capacity' }
		]
	},
	{
		title: 'Recovers while fed',
		hint: 'For example 2 health every 6 seconds.',
		columns: [
			{ key: 'gainhpamount', label: 'Health' },
			{ key: 'gainhpticks', label: 'every', name: 'seconds per health', unit: 's', least: 1 },
			{ key: 'gainmanaamount', label: 'Mana' },
			{ key: 'gainmanaticks', label: 'every', name: 'seconds per mana', unit: 's', least: 1 }
		]
	},
	{
		title: 'How hard skills are',
		hint: 'How much more each skill level needs than the one before: 1.1 is easy, 2.0 is hard. The skill and magic rates come on top.',
		columns: [
			{ key: 'manamultiplier', label: 'Magic', decimals: true, least: 1 },
			{ key: 'skill0', label: 'Fist', decimals: true, least: 1 },
			{ key: 'skill1', label: 'Club', decimals: true, least: 1 },
			{ key: 'skill2', label: 'Sword', decimals: true, least: 1 },
			{ key: 'skill3', label: 'Axe', decimals: true, least: 1 },
			{ key: 'skill4', label: 'Distance', decimals: true, least: 1 },
			{ key: 'skill5', label: 'Shield', decimals: true, least: 1 },
			{ key: 'skill6', label: 'Fishing', decimals: true, least: 1 }
		]
	},
	{
		title: 'Speed and soul',
		hint: '',
		columns: [
			{ key: 'attackspeed', label: 'Attacks every', unit: 's', milliseconds: true, decimals: true, least: 0.1 },
			{ key: 'basespeed', label: 'Walking speed', least: 1 },
			{ key: 'soulmax', label: 'Most soul points' },
			{ key: 'gainsoulticks', label: 'A soul point every', unit: 's', least: 1 }
		]
	}
];
