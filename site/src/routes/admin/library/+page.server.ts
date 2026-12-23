import { fail } from '@sveltejs/kit';
import { getItemCards, setItemCards } from '$lib/server/itemcards';
import { getCatalog, getHiddenItems, setHiddenItems } from '$lib/server/itemcatalog';
import { CATEGORIES } from '$lib/server/itemcategories';
import { resetItemData } from '$lib/server/itemdata';
import { getLibrary } from '$lib/server/library';
import { RARITIES, lootShownUpTo, setLootShownUpTo } from '$lib/server/rarity';
import { audit, requireStaff } from '$lib/server/staff';
import type { Actions, PageServerLoad } from './$types';

// What players may see in the library and the client: items kept hidden
// for now, how rare a drop may be before it shows as "Unknown", and which
// items say in the game who trades and drops them
export const load: PageServerLoad = async (event) => {
	await requireStaff(event, 'files');
	const { items } = await getLibrary();
	const hidden = [...(await getHiddenItems())].map((id) => ({ id, name: items.get(id)?.name ?? `item ${id}` }));
	const cards = await getItemCards();
	const { byCategory, icons } = await getCatalog();
	return {
		hidden,
		kinds: CATEGORIES.filter((kind) => icons.has(kind.slug)).map(({ slug, name, group }) => ({
			slug,
			name,
			group,
			icon: icons.get(slug)!,
			count: byCategory.get(slug)?.length ?? 0,
			shown: cards.kinds.has(slug)
		})),
		exceptions: [...cards.items]
			.map(([id, shown]) => ({ id, shown, name: items.get(id)?.name ?? `item ${id}` }))
			.sort((a, b) => a.name.localeCompare(b.name)),
		lootShownUpTo: await lootShownUpTo(),
		rarities: [...RARITIES],
		items: [...items.values()].filter((item) => item.flags.includes('Take')).map((item) => [item.id, item.name] as [number, string])
	};
};

const bare = (name: string) => name.toLowerCase().replace(/^(a|an|the|some) /, '');

/** An item from what staff typed: its id or its name */
async function findItem(value: string) {
	const { items } = await getLibrary();
	if (/^\d+$/.test(value)) return items.get(Number(value));
	const { categoryOf } = await getCatalog();
	const named = [...items.values()].filter((item) => item.flags.includes('Take') && bare(item.name) === bare(value));
	return named.find((item) => categoryOf.has(item.id)) ?? named[0];
}

async function changed() {
	resetItemData();
}

export const actions: Actions = {
	hide: async (event) => {
		await requireStaff(event, 'files');
		const form = await event.request.formData();
		const value = String(form.get('item') ?? '').trim();
		const item = await findItem(value);
		if (!item) return fail(400, { error: `No item "${value}".` });
		const hidden = await getHiddenItems();
		hidden.add(item.id);
		await setHiddenItems(hidden);
		await changed();
		await audit(event, 'settings.library', `Hid ${item.name} (${item.id}) from players`);
		return { message: `${item.name} is hidden from players.` };
	},
	show: async (event) => {
		await requireStaff(event, 'files');
		const id = Number((await event.request.formData()).get('id'));
		const hidden = await getHiddenItems();
		if (!hidden.delete(id)) return fail(400, { error: 'That item was not hidden.' });
		await setHiddenItems(hidden);
		await changed();
		await audit(event, 'settings.library', `Showed item ${id} to players again`);
		return { message: 'Shown to players again.' };
	},
	cardKinds: async (event) => {
		await requireStaff(event, 'files');
		const chosen = new Set((await event.request.formData()).getAll('kind').map(String));
		const cards = await getItemCards();
		cards.kinds = new Set(CATEGORIES.map((kind) => kind.slug).filter((slug) => chosen.has(slug)));
		await setItemCards(cards);
		await changed();
		await audit(event, 'settings.itemcards', `Item cards list traders and drops for: ${[...cards.kinds].join(', ') || 'nothing'}`);
		return { message: 'Saved. Players get it at their next login.' };
	},
	cardItem: async (event) => {
		await requireStaff(event, 'files');
		const form = await event.request.formData();
		const value = String(form.get('item') ?? '').trim();
		const item = await findItem(value);
		if (!item) return fail(400, { error: `No item "${value}".` });
		const shown = form.get('shown') === 'yes';
		const cards = await getItemCards();
		cards.items.set(item.id, shown);
		await setItemCards(cards);
		await changed();
		await audit(event, 'settings.itemcards', `${shown ? 'Always' : 'Never'} list traders and drops on ${item.name} (${item.id})`);
		return { message: `${item.name}: ${shown ? 'always' : 'never'} shown. Players get it at their next login.` };
	},
	cardItemRemove: async (event) => {
		await requireStaff(event, 'files');
		const id = Number((await event.request.formData()).get('id'));
		const cards = await getItemCards();
		if (!cards.items.delete(id)) return fail(400, { error: 'That item is not on the list.' });
		await setItemCards(cards);
		await changed();
		await audit(event, 'settings.itemcards', `Item ${id} follows its kind again on item cards`);
		return { message: 'The item follows its kind again.' };
	},
	lootVisibility: async (event) => {
		await requireStaff(event, 'files');
		const tier = Number((await event.request.formData()).get('tier'));
		if (!Number.isInteger(tier) || tier < 0 || tier >= RARITIES.length) return fail(400, { error: 'Pick a rarity.' });
		await setLootShownUpTo(tier);
		await changed();
		await audit(event, 'settings.loot', `Players see loot up to ${RARITIES[tier]}`);
		return { message: tier === RARITIES.length - 1 ? 'Players see all loot (except drops marked hidden).' : `Drops rarer than ${RARITIES[tier]} show as Unknown.` };
	}
};
