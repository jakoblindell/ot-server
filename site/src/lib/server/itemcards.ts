import { getCatalog } from './itemcatalog';
import { getSettings, setSetting } from './settings';

// Which items say in the game's item card who buys, sells and drops them
// (Admin > Library): whole kinds of items, and single items that differ from
// their kind. The website's library always says it.

const SETTING = 'itemCards';

/** Until staff choose: what players wear, fight with and loot */
const DEFAULT_KINDS = [
	'helmets', 'armors', 'legs', 'boots', 'shields', 'spellbooks',
	'axes', 'clubs', 'swords', 'bows', 'crossbows', 'throwables', 'wands', 'rods',
	'amulets', 'rings', 'valuables', 'creature-products'
];

// (nearly every creature drops coins: gold, platinum, crystal)
const DEFAULT_ITEMS: [number, boolean][] = [[3031, false], [3035, false], [3043, false]];

export type ItemCards = {
	kinds: Set<string>;
	/** item id -> shown or not, whatever its kind says */
	items: Map<number, boolean>;
};

export async function getItemCards(): Promise<ItemCards> {
	try {
		const saved = JSON.parse((await getSettings())[SETTING] ?? 'null');
		if (saved && Array.isArray(saved.kinds)) {
			return {
				kinds: new Set(saved.kinds.map(String)),
				items: new Map(Object.entries(saved.items ?? {}).map(([id, shown]) => [Number(id), shown === true]))
			};
		}
	} catch {
		// (not our JSON: the defaults)
	}
	return { kinds: new Set(DEFAULT_KINDS), items: new Map(DEFAULT_ITEMS) };
}

export async function setItemCards(cards: ItemCards) {
	await setSetting(SETTING, JSON.stringify({ kinds: [...cards.kinds].sort(), items: Object.fromEntries(cards.items) }));
}

/** Says for an item id whether its card shows the trade and drop lines */
export async function itemCardShown(): Promise<(id: number) => boolean> {
	const { kinds, items } = await getItemCards();
	const { categoryOf } = await getCatalog();
	return (id) => items.get(id) ?? kinds.has(categoryOf.get(id) ?? '');
}
