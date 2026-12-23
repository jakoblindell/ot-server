<script lang="ts">
	import RemoveButton from './RemoveButton.svelte';
	import type { MonsterNode } from '$lib/monster';
	import Sprite from '$lib/components/Sprite.svelte';
	import LootList from './LootList.svelte';
	import { rarity } from '$lib/rarity';

	// <loot> (or a container's <inside>): one row per <item>, with its picture
	// and name. The comment after an item names it, as in the files; it is
	// rewritten when the item changes. Chances are out of 1000.
	let { node = $bindable(), names }: { node: MonsterNode; names: Map<number, string> } = $props();

	// typed: an id, or a name (the ids are what the file has)
	const ids = $derived(new Map([...names].map(([id, name]) => [name.toLowerCase(), id])));
	const setItem = (index: number, text: string) => {
		const id = /^\d+$/.test(text.trim()) ? text.trim() : ids.get(text.trim().toLowerCase());
		if (id !== undefined) set(node.children[index], 'id', String(id));
		nameComment(index);
	};

	const get = (item: MonsterNode, key: string) => item.attrs.find(([name]) => name === key)?.[1] ?? '';
	const set = (item: MonsterNode, key: string, value: string) => {
		const pair = item.attrs.find(([name]) => name === key);
		if (pair) pair[1] = value;
		else item.attrs.push([key, value]);
	};
	const rows = $derived(node.children.map((child, index) => ({ child, index })).filter(({ child }) => child.tag === 'item'));

	const nameComment = (index: number) => {
		const item = node.children[index];
		const name = names.get(Number(get(item, 'id')));
		const next = node.children[index + 1];
		if (next?.tag === '#comment') {
			if (name) next.text = ` ${name} `;
			else node.children.splice(index + 1, 1);
		} else if (name) {
			node.children.splice(index + 1, 0, { tag: '#comment', attrs: [], children: [], text: ` ${name} ` });
		}
	};
	const remove = (index: number) => node.children.splice(index, node.children[index + 1]?.tag === '#comment' ? 2 : 1);
	const add = () => node.children.push({ tag: 'item', attrs: [['id', ''], ['countmax', '1'], ['chance', '100']], children: [] });
	// (chances are out of 1000 in the file, percent here)
	const percent = (chance: string) => (chance !== '' && Number.isFinite(Number(chance)) ? String(Math.min(1000, Number(chance)) / 10) : chance);
	const setPercent = (item: MonsterNode, text: string) => {
		const value = Number(text.replace(',', '.'));
		if (Number.isFinite(value) && text.trim() !== '') set(item, 'chance', String(Math.min(1000, Math.max(1, Math.round(value * 10)))));
	};
	// what players see instead of the chance (before the loot rate)
	const tier = (chance: string) => (chance !== '' && Number.isFinite(Number(chance)) ? rarity(Math.min(100, Number(chance) / 10)) : '');
	// hidden="1": players see "Unknown" (the game server ignores the attribute)
	const setHidden = (item: MonsterNode, hidden: boolean) => {
		if (hidden) set(item, 'hidden', '1');
		else item.attrs = item.attrs.filter(([name]) => name !== 'hidden');
	};
</script>

{#if rows.length}
	<div class="loot">
		<div class="item head" aria-hidden="true"><span></span><span>Item</span><span>At most</span><span>Chance</span><span>Players see</span><span></span></div>
		{#each rows as row (row.index)}
			{@const item = node.children[row.index]}
			{@const id = get(item, 'id')}
			{@const inside = item.children.find((child) => child.tag === 'inside')}
			<div class="item">
				<Sprite src={id ? `/item/${id}.png` : null} />
				<label class="name">
					<span class="visually-hidden">Item</span>
					<input list="item-names" value={names.get(Number(id)) ?? id} placeholder="Name or id" onchange={(event) => (setItem(row.index, event.currentTarget.value), (event.currentTarget.value = names.get(Number(get(item, 'id'))) ?? get(item, 'id')))} />
				</label>
				<label class="count"><span class="small-label">At most</span><input inputmode="numeric" value={get(item, 'countmax')} oninput={(event) => set(item, 'countmax', event.currentTarget.value)} /></label>
				<label class="chance">
					<span class="small-label">Chance</span>
					<span class="with-unit"><input inputmode="decimal" value={percent(get(item, 'chance'))} onchange={(event) => (setPercent(item, event.currentTarget.value), (event.currentTarget.value = percent(get(item, 'chance'))))} /><span class="muted">%</span></span>
				</label>
				<label class="seen">
					<span class="small-label">Players see</span>
					<select value={get(item, 'hidden') === '1' ? 'hidden' : ''} onchange={(event) => setHidden(item, event.currentTarget.value === 'hidden')}>
						<option value="">{tier(get(item, 'chance')) || '–'}</option>
						<option value="hidden">Unknown</option>
					</select>
				</label>
				<span class="remove"><RemoveButton what="{names.get(Number(id)) ?? (id || 'this item')} from the loot" onremove={() => remove(row.index)} /></span>
			</div>
			{#if inside}
				<div class="inside">
					<p class="muted">Inside the {names.get(Number(id))?.replace(/^an? /, '') ?? 'container'}</p>
					<LootList bind:node={item.children[item.children.indexOf(inside)]} {names} />
				</div>
			{/if}
		{/each}
	</div>
{/if}
<button type="button" class="btn small-btn" onclick={add}>Add item</button>

<style>
	.loot {
		margin-bottom: 12px;
	}
	.item {
		display: grid;
		grid-template-columns: 40px minmax(0, 1fr) 84px 104px 150px 78px;
		gap: 12px;
		align-items: center;
		padding: 6px 0;
		border-bottom: 1px solid var(--a-line-soft);
	}
	.head {
		padding-top: 0;
		font-size: 13px;
		color: var(--a-muted);
	}
	.item input,
	.item select {
		width: 100%;
	}
	.with-unit {
		display: flex;
		align-items: center;
		gap: 6px;
	}
	.small-label {
		display: none;
		font-size: 12px;
		color: var(--a-muted);
	}
	.inside {
		margin: 8px 0 8px 20px;
		padding-left: 20px;
		border-left: 2px solid var(--a-line);
	}
	.inside p {
		margin: 0 0 6px;
		font-size: 13px;
	}
	/* Phones: the item on the first line, its numbers under it */
	@media (max-width: 700px) {
		.head {
			display: none;
		}
		.item {
			grid-template-columns: 40px 52px 76px 1fr 32px;
			gap: 6px 10px;
			padding: 10px 0;
		}
		.name {
			grid-column: 2 / 5;
		}
		.remove {
			grid-area: 1 / 5;
		}
		.count {
			grid-column: 2;
		}
		.seen select {
			padding: 0 24px 0 8px;
			background-position: right 8px center;
			font-size: 14px;
		}
		.seen {
			grid-column: 4 / 6;
		}
		.small-label {
			display: block;
		}
	}
</style>
