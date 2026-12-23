<script lang="ts">
	import Sprite from '$lib/components/Sprite.svelte';
	import MonsterEditor from '$lib/components/admin/MonsterEditor.svelte';

	let { data, form } = $props();

	let filter = $state('');
	const shown = $derived(
		data.available ? data.monsters.filter((monster) => !filter || monster.name.toLowerCase().includes(filter.toLowerCase())) : []
	);
	const names = $derived(new Map(data.available ? data.items : []));
</script>

<svelte:head>
	<title>Monsters · Admin · {data.serverName}</title>
</svelte:head>

<div class="page-head">
	<div>
		<h1>Monsters</h1>
		<p>
			Health, attacks, behaviour and loot of every monster. Each change is kept in the history of its file.
		</p>
	</div>
</div>

{#if form?.warning}<p class="flash warning" role="status">{form.warning}</p>{/if}
{#if form?.message}<p class="flash" role="status">{form.message}</p>{/if}
{#if form?.error}<p class="flash error" role="alert">{form.error}</p>{/if}

{#if !data.available}
	<p class="flash error">The game files are not set up yet: the server creates them on its first start.</p>
{:else}
	<datalist id="item-names">
		{#each data.items as [id, name] (id)}<option value={name}>{id}</option>{/each}
	</datalist>
	<datalist id="monster-names">
		{#each data.monsters as monster (monster.path + monster.name)}<option value={monster.name}></option>{/each}
	</datalist>
	{#if data.editor}<a class="back" href="/admin/monsters">‹ All monsters</a>{/if}
	<div class="split" class:chosen={data.editor}>
		<section class="panel list">
			<div class="panel-head"><input type="search" placeholder="Find a monster…" bind:value={filter} aria-label="Find a monster" /></div>
			<ul>
				{#each shown as monster (monster.path + monster.name)}
					<li>
						<a href="?file={encodeURIComponent(monster.path)}" aria-current={data.editor?.path === monster.path ? 'true' : undefined}>
							<Sprite src={monster.look} size={48} />
							<span class="text">
								<span class="name">{monster.name}</span>
								<span class="meta">{monster.health.toLocaleString('en-GB')} health · {monster.experience.toLocaleString('en-GB')} exp</span>
							</span>
							{#if monster.pending}<span class="pill warn">waiting</span>{/if}
						</a>
					</li>
				{/each}
			</ul>
		</section>
		<div>
			{#if data.editor?.doc}
				{#key data.editor.path + JSON.stringify(data.editor.doc)}
					<MonsterEditor doc={data.editor.doc} path={data.editor.path} {names} />
				{/key}
			{:else if data.editor}
				<p class="flash error">This file could not be read as a monster: {data.editor.error}. <a href="/admin/files?file={encodeURIComponent(data.editor.path)}">Edit the XML</a>.</p>
			{:else}
				<section class="panel"><div class="panel-body muted">Pick one of the {data.monsters.length} monsters in the list.</div></section>
			{/if}
		</div>
	</div>
{/if}

<style>
	.split {
		display: grid;
		grid-template-columns: 300px minmax(0, 1fr);
		gap: 16px;
		align-items: start;
	}
	.list {
		position: sticky;
		top: 16px;
	}
	.list input {
		width: 100%;
	}
	.list ul {
		list-style: none;
		margin: 0;
		padding: 6px;
		max-height: calc(100vh - 110px);
		overflow: auto;
	}
	.list a {
		display: flex;
		align-items: center;
		gap: 12px;
		padding: 4px 10px;
		border-radius: 6px;
		color: var(--a-text);
		text-decoration: none;
	}
	.list a:hover {
		background: var(--a-raised);
	}
	.list a[aria-current='true'] {
		background: var(--a-hover);
	}
	.text {
		flex: 1;
		min-width: 0;
		display: flex;
		flex-direction: column;
		line-height: 1.35;
	}
	.name::first-letter {
		text-transform: uppercase;
	}
	.name {
		display: block;
	}
	.meta {
		font-size: 12px;
		color: var(--a-muted);
	}
	.back {
		display: none;
	}
	/* Phones: the list, or the monster picked from it */
	@media (max-width: 900px) {
		.split {
			grid-template-columns: minmax(0, 1fr);
		}
		.list {
			position: static;
		}
		.chosen .list {
			display: none;
		}
		.back {
			display: block;
		}
	}
</style>
