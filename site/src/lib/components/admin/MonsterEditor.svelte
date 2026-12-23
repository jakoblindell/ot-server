<script lang="ts">
	import type { MonsterDoc, MonsterNode } from '$lib/monster';
	import { enhance } from '$app/forms';
	import { saveForm } from '$lib/saveform';
	import Sprite from '$lib/components/Sprite.svelte';
	import { ARMOR, attrOf, ELEMENTS, FLAGS, GENERAL, HEALTH, IMMUNITIES, ITEM_LOOK, LOOK, MELEE, setAttr, TARGET_CHANGE, TARGET_STRATEGY, type Field } from '$lib/monsterfields';
	import FieldGrid from './FieldGrid.svelte';
	import FlagGrid from './FlagGrid.svelte';
	import LootList from './LootList.svelte';
	import NodeEditor from './NodeEditor.svelte';
	import RemoveButton from './RemoveButton.svelte';
	import RowList from './RowList.svelte';
	import SaveBar from './SaveBar.svelte';
	import SpellList from './SpellList.svelte';

	let { doc, path, names }: { doc: MonsterDoc; path: string; names: Map<number, string> } = $props();

	// Edited in place and sent as JSON; the server writes the XML. The page
	// creates a new editor per monster, so the first value is the one wanted.
	// svelte-ignore state_referenced_locally
	let root = $state(structuredClone(doc.root));
	const original = $derived(JSON.stringify(doc.root));
	const json = $derived(JSON.stringify(root));
	const dirty = $derived(json !== original);

	// (a field is taken over when it is left; the bar shows from the first key)
	let touched = $state(false);

	const node = (attrs: [string, string][], tag: string, children: MonsterNode[] = []): MonsterNode => ({ tag, attrs, children });
	const SECTIONS: Record<string, { title: string; hint?: string }> = {
		health: { title: 'Health' },
		look: { title: 'Look', hint: 'Colours are the numbers of the outfit window (0 to 132); monsters with a fixed look ignore them.' },
		targetchange: { title: 'Changing target' },
		targetstrategy: { title: 'Who it picks as target', hint: 'Together 100 %.' },
		flags: { title: 'Behaviour' },
		attacks: { title: 'Attacks', hint: 'Attack and skill are the strength of its normal hits. The list is what it can do besides them.' },
		defenses: { title: 'Defense and healing' },
		immunities: { title: 'Immune to' },
		elements: { title: 'Resistances', hint: 'How much less damage it takes. Below 0: it takes more.' },
		summons: { title: 'Summons' },
		voices: { title: 'What it says' },
		loot: { title: 'Loot', hint: 'Chances are before the loot rate. Players never see the numbers, only the word in “Players see”.' },
		script: { title: 'Scripts' }
	};
	const PLAIN: Record<string, Field[]> = { health: HEALTH, look: LOOK, targetchange: TARGET_CHANGE, targetstrategy: TARGET_STRATEGY, attacks: MELEE, defenses: ARMOR, summons: [{ key: 'maxSummons', label: 'At most at once', always: true }] };
	const OPTIONAL = ['immunities', 'elements', 'summons', 'voices', 'loot'];
	const OPTIONAL_ATTRS: Record<string, [string, string][]> = {
		summons: [['maxSummons', '1']],
		voices: [['interval', '5000'], ['chance', '10']]
	};
	const sections = $derived(root.children.map((child, index) => ({ child, index })).filter(({ child }) => child.tag !== '#comment'));
	const missing = $derived(OPTIONAL.filter((tag) => !root.children.some((child) => child.tag === tag)));
	const addSection = (tag: string) => {
		// before <script>, where the files keep them
		const at = root.children.findIndex((child) => child.tag === 'script');
		const section = node(OPTIONAL_ATTRS[tag] ?? [], tag);
		if (at < 0) root.children.push(section);
		else root.children.splice(at, 0, section);
	};

	const look = $derived(root.children.find((child) => child.tag === 'look'));
	const lookValue = (key: string) => Number(attrOf(look, key) ?? 0) || 0;
	const preview = $derived(
		lookValue('typeex')
			? `/item/${lookValue('typeex')}.png`
			: lookValue('type')
				? `/outfit/${['type', 'head', 'body', 'legs', 'feet'].map(lookValue).join('-')}.png`
				: null
	);
	const title = $derived(attrOf(root, 'name') ?? path);
	const stats = $derived(`${attrOf(root.children.find((child) => child.tag === 'health'), 'max') ?? '?'} health · ${attrOf(root, 'experience') ?? '0'} experience`);
</script>

<form method="POST" action="?file={encodeURIComponent(path)}&/save" class="editor" oninput={() => (touched = true)} use:enhance={saveForm()}>
	<input type="hidden" name="file" value={path} />
	<input type="hidden" name="root" value={json} />

	<section class="panel">
		<div class="panel-body summary">
			<div class="figure"><Sprite src={preview} size={96} /></div>
			<div class="title">
				<h2>{title}</h2>
				<p class="muted">{stats}</p>
			</div>
			<a href="/admin/files?file={encodeURIComponent(path)}">Edit as a file</a>
		</div>
		<div class="panel-body line">
			<FieldGrid fields={GENERAL} get={(key) => attrOf(root, key)} set={(key, value) => setAttr(root, key, value)} keys={root.attrs.map(([key]) => key)} />
		</div>
	</section>

	{#each sections as section (section.index)}
		{@const tag = section.child.tag}
		{@const info = SECTIONS[tag] ?? { title: tag }}
		{@const element = root.children[section.index]}
		<section class="panel">
			<div class="panel-head">
				<h2>{info.title}</h2>
				{#if OPTIONAL.includes(tag)}
					<RemoveButton what="“{info.title}” from {title}" onremove={() => root.children.splice(section.index, 1)} />
				{/if}
			</div>
			<div class="panel-body">
				{#if info.hint}<p class="muted hint">{info.hint}</p>{/if}
				{#if tag in PLAIN}
					<FieldGrid fields={tag === 'look' && attrOf(element, 'typeex') !== undefined ? ITEM_LOOK : PLAIN[tag]} get={(key) => attrOf(element, key)} set={(key, value) => setAttr(element, key, value)} keys={element.attrs.map(([key]) => key)} />
				{/if}
				{#if tag === 'flags'}
					<FlagGrid bind:node={root.children[section.index]} entryTag="flag" fields={FLAGS} />
				{:else if tag === 'immunities'}
					<FlagGrid bind:node={root.children[section.index]} entryTag="immunity" fields={IMMUNITIES} ticks />
				{:else if tag === 'elements'}
					<FlagGrid bind:node={root.children[section.index]} entryTag="element" fields={ELEMENTS} />
				{:else if tag === 'loot'}
					<LootList bind:node={root.children[section.index]} {names} />
				{:else if tag === 'attacks'}
					<SpellList bind:node={root.children[section.index]} entryTag="attack" noun="attack" template={node([['name', 'physical'], ['min', '-10'], ['max', '-20'], ['chance', '5']], 'attack')} />
				{:else if tag === 'defenses'}
					<SpellList bind:node={root.children[section.index]} entryTag="defense" noun="defense" template={node([['name', 'healing'], ['min', '10'], ['max', '30'], ['chance', '5']], 'defense', [node([['key', 'areaEffect'], ['value', 'blueshimmer']], 'attribute')])} />
				{:else if tag === 'summons'}
					<div class="after">
						<RowList
							bind:node={root.children[section.index]}
							entryTag="summon"
							noun="summon"
							columns={[{ key: 'name', title: 'Monster', kind: 'monster' }, { key: 'max', title: 'At most', kind: 'number' }, { key: 'chance', title: 'How rarely', kind: 'number' }]}
							template={node([['name', ''], ['chance', '10'], ['max', '1']], 'summon')}
						/>
					</div>
				{:else if tag === 'voices'}
					<RowList bind:node={root.children[section.index]} entryTag="voice" noun="sentence" columns={[{ key: 'sentence', title: 'Sentence', kind: 'text' }, { key: 'yell', title: 'Yells it', kind: 'yesno' }]} template={node([['sentence', '']], 'voice')} />
				{:else if tag === 'script'}
					<RowList bind:node={root.children[section.index]} entryTag="event" noun="script" columns={[{ key: 'name', title: 'Name in data/creaturescripts', kind: 'text' }]} template={node([['name', '']], 'event')} />
				{:else if !(tag in PLAIN)}
					<NodeEditor bind:node={root.children[section.index]} />
				{/if}
			</div>
		</section>
	{/each}

	{#if missing.length}
		<p class="row add-sections">
			{#each missing as tag (tag)}<button type="button" class="btn small-btn" onclick={() => addSection(tag)}>Add “{SECTIONS[tag].title}”</button>{/each}
		</p>
	{/if}

	<SaveBar dirty={dirty || touched} note="Monsters already on the map keep their old values until they respawn." />
</form>

<style>
	.editor {
		display: grid;
		gap: 16px;
	}
	.summary {
		display: flex;
		align-items: center;
		flex-wrap: wrap;
		gap: 12px 16px;
	}
	.summary h2 {
		font-size: 20px;
	}
	.title {
		flex: 1 1 150px;
		min-width: 0;
	}
	.title h2::first-letter {
		text-transform: uppercase;
	}
	.title p {
		margin: 2px 0 0;
	}
	.line {
		border-top: 1px solid var(--a-line);
	}
	.figure {
		display: flex;
		padding: 4px;
		background: var(--a-bg);
		border: 1px solid var(--a-line);
		border-radius: 8px;
	}
	.hint {
		margin: 0 0 14px;
		font-size: 13px;
	}
	.after {
		margin-top: 16px;
	}
	.add-sections {
		margin: 0;
	}
</style>
