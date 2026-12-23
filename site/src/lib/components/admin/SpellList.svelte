<script lang="ts">
	import type { MonsterNode } from '$lib/monster';
	import { attrOf, describeSpell, EFFECTS, setAttr, SHOTS, SPELL_FIELDS, SPELLS } from '$lib/monsterfields';
	import FieldGrid from './FieldGrid.svelte';

	// The spells of <attacks> or <defenses>: a line each, opened to change it
	let { node = $bindable(), entryTag, template, noun }: { node: MonsterNode; entryTag: string; template: MonsterNode; noun: string } = $props();

	const entries = $derived(node.children.map((child, index) => ({ child, index })).filter(({ child }) => child.tag !== '#comment'));
	let open = $state<number | null>(null);

	const kind = (spell: MonsterNode) => (attrOf(spell, 'name') ?? '').toLowerCase();
	const label = (spell: MonsterNode) => SPELLS[kind(spell)]?.label ?? attrOf(spell, 'name') ?? attrOf(spell, 'script') ?? '?';
	const fields = (spell: MonsterNode) => {
		const usual = SPELLS[kind(spell)]?.fields ?? Object.keys(SPELL_FIELDS).filter((key) => key !== 'chance');
		// (and what else the file has)
		const spellFields = [...usual, ...Object.keys(SPELL_FIELDS).filter((key) => key !== 'chance' && !usual.includes(key) && attrOf(spell, key) !== undefined)];
		const first = new Set(['min', 'max', 'count', 'speedchange']);
		return [...spellFields.filter((key) => first.has(key)), 'chance', ...spellFields.filter((key) => !first.has(key))].map((key) => ({ ...SPELL_FIELDS[key], always: first.has(key) || key === 'chance' }));
	};
	const setKind = (spell: MonsterNode, name: string) => {
		setAttr(spell, 'name', name);
		// amounts that heal are above 0, damage below
		for (const key of ['min', 'max']) {
			const value = attrOf(spell, key);
			if (value) setAttr(spell, key, String((SPELLS[name]?.heals ? 1 : -1) * Math.abs(Number(value))).replace('-0', '0'));
		}
		if (SPELLS[name]?.fields.includes('count') && attrOf(spell, 'count') === undefined) setAttr(spell, 'count', '10');
	};
	const effect = (spell: MonsterNode, key: string) => spell.children.find((child) => child.tag === 'attribute' && attrOf(child, 'key')?.toLowerCase() === key.toLowerCase());
	const setEffect = (spell: MonsterNode, key: string, value: string) => {
		const found = effect(spell, key);
		if (!value) {
			if (found) spell.children.splice(spell.children.indexOf(found), 1);
		} else if (found) setAttr(found, 'value', value);
		else spell.children.push({ tag: 'attribute', attrs: [['key', key], ['value', value]], children: [] });
	};
	const remove = (index: number) => {
		// a comment right after the entry describes it
		node.children.splice(index, node.children[index + 1]?.tag === '#comment' ? 2 : 1);
		open = null;
	};
	const add = () => {
		node.children.push(structuredClone($state.snapshot(template)));
		open = node.children.length - 1;
	};
</script>

{#snippet effectSelect(spell: MonsterNode, key: string, title: string, choices: { value: string; label: string }[])}
	{@const found = effect(spell, key)}
	{@const value = (found && attrOf(found, 'value')?.toLowerCase()) ?? ''}
	<label class="effect">
		<span>{title}</span>
		<select {value} onchange={(event) => setEffect(spell, key, event.currentTarget.value)}>
			<option value="">None</option>
			{#if value && !choices.some((choice) => choice.value === value)}<option {value}>{value}</option>{/if}
			{#each choices as choice (choice.value)}<option value={choice.value}>{choice.label}</option>{/each}
		</select>
	</label>
{/snippet}

{#if entries.length}
	<ul class="spells">
		{#each entries as entry (entry.index)}
			{@const spell = node.children[entry.index]}
			<li class:open={open === entry.index}>
				<div class="line">
					<button type="button" class="toggle" aria-expanded={open === entry.index} onclick={() => (open = open === entry.index ? null : entry.index)}>
						<span class="arrow" aria-hidden="true">›</span>
						<strong>{label(spell)}</strong>
						<span class="muted">{describeSpell(spell)}</span>
					</button>
					<button type="button" class="icon-btn" title="Remove this {noun}" aria-label="Remove this {noun}" onclick={() => remove(entry.index)}>×</button>
				</div>
				{#if open === entry.index}
					<div class="details">
						<div class="effects">
							{#if attrOf(spell, 'script') === undefined}
								<label class="effect">
									<span>Kind</span>
									<select value={kind(spell)} onchange={(event) => setKind(spell, event.currentTarget.value)}>
										{#if !SPELLS[kind(spell)]}<option value={kind(spell)}>{label(spell)}</option>{/if}
										{#each Object.entries(SPELLS) as [name, info] (name)}<option value={name}>{info.label}</option>{/each}
									</select>
								</label>
							{/if}
							{@render effectSelect(spell, 'shootEffect', 'What flies to the target', SHOTS)}
							{@render effectSelect(spell, 'areaEffect', 'What shows where it hits', EFFECTS)}
						</div>
						<FieldGrid
							fields={fields(spell)}
							get={(key) => attrOf(spell, key)}
							set={(key, value) => setAttr(spell, key, value)}
							keys={spell.attrs.map(([key]) => key).filter((key) => key !== 'name')}
							negative={!SPELLS[kind(spell)]?.heals}
						/>
					</div>
				{/if}
			</li>
		{/each}
	</ul>
{/if}
<button type="button" class="btn small-btn" onclick={add}>Add {noun}</button>

<style>
	.spells {
		list-style: none;
		margin: 16px 0 12px;
		padding: 0;
		border: 1px solid var(--a-line);
		border-radius: 6px;
	}
	.spells li + li {
		border-top: 1px solid var(--a-line);
	}
	.line {
		display: flex;
		align-items: center;
		padding-right: 8px;
	}
	.toggle {
		flex: 1;
		min-width: 0;
		display: flex;
		flex-wrap: wrap;
		align-items: baseline;
		gap: 2px 10px;
		padding: 10px 12px;
		border: 0;
		background: none;
		color: inherit;
		font: inherit;
		text-align: left;
		cursor: pointer;
	}
	.toggle:hover {
		background: var(--a-raised);
	}
	.arrow {
		width: 10px;
		color: var(--a-muted);
	}
	.open .arrow {
		transform: rotate(90deg);
	}
	.details {
		padding: 4px 16px 16px 32px;
		display: grid;
		gap: 16px;
	}
	.effects {
		display: grid;
		grid-template-columns: repeat(auto-fill, minmax(200px, 1fr));
		gap: 14px 16px;
	}
	.effect span {
		display: block;
		margin-bottom: 4px;
		font-size: 13px;
		color: var(--a-muted);
	}
	.effect select {
		width: 100%;
	}
	@media (max-width: 600px) {
		.details {
			padding-left: 16px;
		}
	}
</style>
