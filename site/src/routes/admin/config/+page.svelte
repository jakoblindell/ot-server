<script lang="ts">
	import { enhance } from '$app/forms';
	import SaveBar from '$lib/components/admin/SaveBar.svelte';
	import { SPEAKERS } from '$lib/chatchannels';
	import { trackDirty } from '$lib/dirty';
	import { saveForm } from '$lib/saveform';

	let { data, form } = $props();

	type Field = { key: string; label: string; kind: string; choices?: readonly string[]; hint?: string; unit?: string; restart?: boolean };
	const shown = (value: string) => (value === 'true' ? 'on' : value === 'false' ? 'off' : value || '(empty)');
	const CHOICES: Record<string, string> = {
		pvp: 'PvP',
		'no-pvp': 'No PvP',
		'pvp-enforced': 'PvP enforced',
		daily: 'Every day',
		weekly: 'Every week',
		monthly: 'Every month',
		yearly: 'Every year',
		never: 'Never',
		'1/2': 'Half (1/2)',
		'2/3': 'Two thirds (2/3)',
		'3/4': 'Three quarters (3/4)',
		'0/1': 'Any levels'
	};
	const GROUPS = [
		{ title: 'Server', keys: ['motd', 'maxPlayers', 'kickIdlePlayerAfterMinutes', 'freePremium', 'showFullMap'] },
		{ title: 'Experience and skills', keys: ['experienceStages', 'rateExp', 'rateSkill', 'rateMagic'] },
		{ title: 'Parties', keys: ['partyShareLevelSpan', 'partyShareRange', 'partyShareActiveMinutes', 'partyShareBonus', 'partyShareBonusMax'] },
		{ title: 'Monsters and loot', keys: ['rateLoot', 'rateSpawn', 'autoStackCumulatives', 'corpseOwnerEnabled', 'corpseOwnerTime'] },
		{ title: 'Fighting and dying', keys: ['worldType', 'protectionLevel', 'deathLosePercent', 'killsDayRedSkull', 'killsWeekRedSkull', 'killsMonthRedSkull'] },
		{ title: 'Houses', keys: ['houseRentPeriod'] }
	];
	const groups = $derived.by(() => {
		const fields: readonly Field[] = data.available ? data.fields : [];
		const grouped = new Set(GROUPS.flatMap(({ keys }) => keys));
		return [
			...GROUPS.map(({ title, keys }) => ({ title, fields: keys.flatMap((key) => fields.find((field) => field.key === key) ?? []) })),
			{ title: 'Other', fields: fields.filter((field) => !grouped.has(field.key)) }
		].filter((group) => group.fields.length);
	});

	let dirty = $state(false);
	let siteDirty = $state(false);
	let chatDirty = $state(false);
</script>

{#snippet setting(field: Field, value: string | undefined, uses: string | undefined = undefined)}
	<label class="setting" class:on-off={field.kind === 'boolean'} class:tall={field.key === 'motd'} title={field.key}>
		<span>
			<span class="setting-name">{field.label}</span>
			{#if field.hint}<small>{field.hint}</small>{/if}
			{#if field.key === 'experienceStages'}<small><a href="/admin/levels">Change the stages</a></small>{/if}
			{#if uses !== undefined}
				<small class="waiting">The server still uses {shown(uses)}{field.restart ? ' until it restarts' : ''}</small>
			{:else if field.restart}
				<small>Changes when the server restarts</small>
			{/if}
		</span>
		<span class="control">
			{#if field.kind === 'choice'}
				<select name={field.key} {value}>
					{#each field.choices ?? [] as choice (choice)}<option value={choice}>{CHOICES[choice] ?? choice.replace(/^./, (first) => first.toUpperCase())}</option>{/each}
				</select>
			{:else if field.kind === 'boolean'}
				<input type="checkbox" name={field.key} checked={value === 'true'} class="toggle" role="switch" />
			{:else if field.key === 'motd'}
				<textarea name={field.key} rows="3" maxlength="250" value={value ?? ''}></textarea>
			{:else}
				<input name={field.key} value={value ?? ''} inputmode={field.kind === 'number' ? 'decimal' : undefined} />
				{#if field.unit}<span class="unit">{field.unit}</span>{/if}
			{/if}
		</span>
	</label>
{/snippet}

<svelte:head>
	<title>Config & rates · Admin · {data.serverName}</title>
</svelte:head>

<div class="page-head">
	<div>
		<h1>Config &amp; rates</h1>
		<p>How the game and the website behave. <a href="/admin/files?file=config.lua">Edit the game's settings as a file</a></p>
	</div>
</div>

{#if form?.warning}<p class="flash warning" role="status">{form.warning}</p>{/if}
{#if form?.message}<p class="flash" role="status">{form.message}</p>{/if}
{#if form?.error}<p class="flash error" role="alert">{form.error}</p>{/if}

{#if !data.available}
	<p class="flash error">The game files are not set up yet: the server creates them on its first start.</p>
{:else}
	{#key JSON.stringify(data.values)}
	<form method="POST" action="?/game" class="stacked" use:trackDirty={(now) => (dirty = now)} use:enhance={saveForm()}>
		{#each groups as group (group.title)}
			<section class="panel">
				<div class="panel-head"><h2>{group.title}</h2></div>
				<div>
					{#each group.fields as field (field.key)}
						{@render setting(field, data.values[field.key], data.waiting.includes(field.key) ? data.uses[field.key] : undefined)}
					{/each}
				</div>
			</section>
		{/each}
		<SaveBar {dirty} history={false} />
	</form>
	{/key}

	{#key JSON.stringify(data.channels)}
	<form method="POST" action="?/chat" class="stacked" use:trackDirty={(now) => (chatDirty = now)} use:enhance={saveForm()}>
		<section class="panel">
			<div class="panel-head"><h2>Chat channels</h2><a href="/admin/files?file=data%2Fchatchannels%2Fchatchannels.xml">Edit as a file</a></div>
			<p class="muted chat-hint">Game masters can always write. In Help, so can tutors; they mute someone for an hour with “!mute Name” and undo it with “!unmute Name”.</p>
			{#each data.channels as channel (channel.id)}
				<fieldset class="channel">
					<legend>{channel.name}</legend>
					<label><span>Lowest level to write</span><input name="{channel.id}.level" inputmode="numeric" value={channel.level} /></label>
					<label><span>Seconds between messages</span><input name="{channel.id}.seconds" inputmode="numeric" value={channel.seconds} /></label>
					<label
						><span>Who may write</span>
						<select name="{channel.id}.speak" value={channel.speak}>
							{#each SPEAKERS as { value, label } (value)}<option {value}>{label}</option>{/each}
						</select></label
					>
				</fieldset>
			{/each}
		</section>
		<SaveBar dirty={chatDirty} history={false} />
	</form>
	{/key}
{/if}

{#key JSON.stringify(data.siteValues)}
<form method="POST" action="?/site" class="stacked" use:trackDirty={(now) => (siteDirty = now)} use:enhance={saveForm()}>
	<section class="panel">
		<div class="panel-head"><h2>Website</h2></div>
		<div>
			{#each data.siteFields as field (field.key)}{@render setting(field, data.siteValues[field.key])}{/each}
		</div>
		<div class="panel-body bar">
			<span class="muted">Changes here are live at once.</span>
			<button class="btn primary" type="submit" disabled={!siteDirty}>Save</button>
		</div>
	</section>
</form>
{/key}

<style>
	.stacked {
		display: grid;
		gap: 16px;
		max-width: 920px;
	}
	.chat-hint {
		margin: 0;
		padding: 12px 16px;
		font-size: 13px;
	}
	.channel {
		display: grid;
		grid-template-columns: repeat(auto-fit, minmax(170px, 1fr));
		gap: 8px 16px;
		margin: 0;
		padding: 10px 16px 14px;
		border: 0;
		border-top: 1px solid var(--a-line-soft);
	}
	.channel legend {
		float: left;
		grid-column: 1 / -1;
		padding: 0;
		font-weight: 600;
	}
	.channel label {
		display: grid;
		gap: 4px;
		min-width: 0;
		font-size: 13px;
	}
	.channel :is(input, select) {
		width: 100%;
		min-width: 0;
	}
	.setting .waiting {
		color: var(--a-warn-soft);
	}
	.bar {
		display: flex;
		align-items: center;
		justify-content: space-between;
		gap: 12px;
		border-top: 1px solid var(--a-line);
	}
</style>
