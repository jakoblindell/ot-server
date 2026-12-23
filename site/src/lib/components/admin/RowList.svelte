<script lang="ts">
	import RemoveButton from './RemoveButton.svelte';
	import type { MonsterNode } from '$lib/monster';
	import { attrOf, setAttr } from '$lib/monsterfields';

	// Simple entries as rows of a table: summons, voices, script events
	type Column = { key: string; title: string; kind?: 'text' | 'number' | 'yesno' | 'monster' | 'turns'; fallback?: string };
	let { node = $bindable(), entryTag, columns, template, noun }: { node: MonsterNode; entryTag: string; columns: Column[]; template: MonsterNode; noun: string } = $props();

	const entries = $derived(node.children.map((child, index) => ({ child, index })).filter(({ child }) => child.tag === entryTag));
</script>

{#if entries.length}
	<div class="rows" style:--columns={columns.map((column) => (column.kind === 'text' || column.kind === 'monster' ? 'minmax(0, 1fr)' : 'minmax(48px, 110px)')).join(' ')}>
		<div class="row-line head">{#each columns as column (column.key)}<span>{column.title}</span>{/each}<span></span></div>
		{#each entries as entry (entry.index)}
			{@const item = node.children[entry.index]}
			<div class="row-line">
				{#each columns as column (column.key)}
					{@const value = attrOf(item, column.key)}
					<label>
						<span class="visually-hidden">{column.title}</span>
						{#if column.kind === 'yesno'}
							<input type="checkbox" checked={value === '1'} onchange={(event) => setAttr(item, column.key, event.currentTarget.checked ? '1' : null)} />
						{:else if column.kind === 'turns'}
							<input inputmode="numeric" value={value === undefined ? '' : Number(value) + 1} onchange={(event) => setAttr(item, column.key, String(Math.max(1, Math.round(Number(event.currentTarget.value) || 2) - 1)))} />
						{:else}
							<input
								value={value ?? column.fallback ?? ''}
								inputmode={column.kind === 'number' ? 'numeric' : undefined}
								list={column.kind === 'monster' ? 'monster-names' : undefined}
								oninput={(event) => setAttr(item, column.key, event.currentTarget.value)}
							/>
						{/if}
					</label>
				{/each}
				<RemoveButton
					what="the {noun} “{attrOf(item, columns[0].key) ?? ''}”"
					onremove={() => node.children.splice(entry.index, node.children[entry.index + 1]?.tag === '#comment' ? 2 : 1)}
				/>
			</div>
		{/each}
	</div>
{/if}
<button type="button" class="btn small-btn" onclick={() => node.children.push(structuredClone($state.snapshot(template)))}>Add {noun}</button>

<style>
	.rows {
		display: grid;
		gap: 8px;
		margin-bottom: 12px;
	}
	.row-line {
		display: grid;
		grid-template-columns: var(--columns) 78px;
		gap: 12px;
		align-items: center;
	}
	.head {
		font-size: 13px;
		color: var(--a-muted);
	}
	.row-line label {
		display: flex;
	}
	.row-line input:not([type='checkbox']) {
		width: 100%;
	}
	@media (max-width: 700px) {
		.row-line {
			gap: 8px;
			grid-template-columns: var(--columns) 32px;
		}
	}
</style>
