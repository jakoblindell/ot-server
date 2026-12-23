<script lang="ts">
	import type { MonsterNode } from '$lib/monster';
	import type { Field } from '$lib/monsterfields';
	import FieldGrid from './FieldGrid.svelte';

	// Elements whose children hold one attribute each: <flags> (<flag
	// summonable="1" />), <immunities>, <elements>. With `ticks`, every field
	// is a box to tick and unticked ones are left out of the file.
	let { node = $bindable(), entryTag, fields, ticks = false }: { node: MonsterNode; entryTag: string; fields: Field[]; ticks?: boolean } = $props();

	const entry = (key: string) => node.children.find((child) => child.tag === entryTag && child.attrs[0]?.[0] === key);
	const get = (key: string) => entry(key)?.attrs[0][1];
	const set = (key: string, value: string | null) => {
		const found = entry(key);
		if (value === null) {
			if (found) node.children.splice(node.children.indexOf(found), 1);
		} else if (found) found.attrs[0][1] = value;
		else node.children.push({ tag: entryTag, attrs: [[key, value]], children: [] });
	};
	const keys = $derived(node.children.filter((child) => child.tag === entryTag && child.attrs.length).map((child) => child.attrs[0][0]));
</script>

{#if ticks}
	<FieldGrid fields={[...fields.filter((field) => field.key !== 'earth' || get(field.key) !== undefined), ...keys.filter((key) => !fields.some((field) => field.key === key)).map((key) => ({ key, label: key }))].map((field) => ({ ...field, kind: 'yesno', always: true }))} {get} set={(key, value) => set(key, value === '0' ? null : value)} />
{:else}
	<FieldGrid {fields} {get} {set} {keys} />
{/if}
