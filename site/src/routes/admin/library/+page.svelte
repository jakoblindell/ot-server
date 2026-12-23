<script lang="ts">
	import Sprite from '$lib/components/Sprite.svelte';
	import { cardLabels } from '$lib/cardlabels';
	let { data, form } = $props();

	const groups = $derived(['Equipment', 'Weapons', 'Others'].map((name) => ({ name, kinds: data.kinds.filter((kind) => kind.group === name) })));
</script>

<svelte:head>
	<title>Library · Admin · {data.serverName}</title>
</svelte:head>

<div class="page-head">
	<div>
		<h1>Library</h1>
		<p>What players may see on the website's library and in the client's item cards. Exact drop chances are never shown to players.</p>
	</div>
</div>

{#if form?.message}<p class="flash" role="status">{form.message}</p>{/if}
{#if form?.error}<p class="flash error" role="alert">{form.error}</p>{/if}

<section class="panel">
	<div class="panel-head"><h2>Rare loot</h2></div>
	<div class="panel-body">
		<form method="post" action="?/lootVisibility" class="row">
			<label class="stack">
				Players see loot up to
				<select name="tier">
					{#each data.rarities as name, tier (name)}
						<option value={tier} selected={tier === data.lootShownUpTo}>{tier === data.rarities.length - 1 ? `${name} (all)` : name}</option>
					{/each}
				</select>
			</label>
			<button class="btn primary">Save</button>
		</form>
		<p class="muted">Rarer drops show as “Unknown” on a creature's page. Single drops can be hidden in the <a href="/admin/monsters">monster editor</a> (“Players see”).</p>
	</div>
</section>

<section class="panel">
	<div class="panel-head"><h2>Item cards in the game</h2></div>
	<div class="panel-body">
		<p class="muted">Which items show “Sell to”, “Buy from” and “Dropped by” when a player points at them. The library on the website always shows it.</p>
		<form method="post" action="?/cardKinds" class="kinds-form">
			{#each groups as group (group.name)}
				<fieldset>
					<legend>{group.name}</legend>
					<div class="kinds">
						{#each group.kinds as kind (kind.slug)}
							<label class="kind">
								<input type="checkbox" name="kind" value={kind.slug} checked={kind.shown} />
								<Sprite src="/item/{kind.icon}.png" />
								<span>{kind.name} <small class="muted">{kind.count}</small></span>
							</label>
						{/each}
					</div>
				</fieldset>
			{/each}
			<div><button class="btn primary">Save</button></div>
		</form>
		<h3>Single items</h3>
		<p class="muted">Items that differ from their kind.</p>
		<form method="post" action="?/cardItem" class="row">
			<label class="stack">Item (name or id) <input name="item" list="all-items" required autocomplete="off" /></label>
			<label class="stack">
				Show the lines
				<select name="shown">
					<option value="yes">Always</option>
					<option value="no">Never</option>
				</select>
			</label>
			<button class="btn">Add</button>
		</form>
		{#if data.exceptions.length}
			<table class="cards" use:cardLabels>
				<tbody>
					{#each data.exceptions as item (item.id)}
						<tr>
							<td><Sprite src="/item/{item.id}.png" /></td>
							<td>{item.name}</td>
							<td class="muted">{item.shown ? 'Always' : 'Never'}</td>
							<td>
								<form method="post" action="?/cardItemRemove"><input type="hidden" name="id" value={item.id} /><button class="btn small-btn">Like its kind</button></form>
							</td>
						</tr>
					{/each}
				</tbody>
			</table>
		{/if}
	</div>
</section>

<section class="panel">
	<div class="panel-head"><h2>Hidden items</h2></div>
	<div class="panel-body">
		<p class="muted">Hidden items are not in the library or the client's item data, and show as “Unknown” in creatures' loot.</p>
		<datalist id="all-items">
			{#each data.items as [id, name] (id)}<option value={name}>{id}</option>{/each}
		</datalist>
		<form method="post" action="?/hide" class="row">
			<label class="stack">Item (name or id) <input name="item" list="all-items" required autocomplete="off" /></label>
			<button class="btn">Hide</button>
		</form>
		{#if data.hidden.length}
			<table class="cards" use:cardLabels>
				<tbody>
					{#each data.hidden as item (item.id)}
						<tr>
							<td><Sprite src="/item/{item.id}.png" /></td>
							<td>{item.name}</td>
							<td class="muted">{item.id}</td>
							<td>
								<form method="post" action="?/show"><input type="hidden" name="id" value={item.id} /><button class="btn small-btn">Show again</button></form>
							</td>
						</tr>
					{/each}
				</tbody>
			</table>
		{:else}
			<p class="muted">No item is hidden.</p>
		{/if}
	</div>
</section>

<style>
	.panel-body {
		display: grid;
		gap: 14px;
	}
	.panel-body > p {
		margin: 0;
	}
	.row input {
		width: 260px;
	}
	td {
		vertical-align: middle;
	}
	h3 {
		margin: 8px 0 0;
		font-size: 15px;
	}
	.kinds-form {
		display: grid;
		gap: 16px;
	}
	fieldset {
		min-width: 0;
		margin: 0;
		padding: 0;
		border: 0;
	}
	legend {
		margin-bottom: 6px;
		padding: 0;
		color: var(--a-muted);
		font-size: 13px;
	}
	.kinds {
		display: grid;
		grid-template-columns: repeat(auto-fill, minmax(215px, 1fr));
		gap: 2px 12px;
	}
	.kind {
		display: flex;
		align-items: center;
		gap: 8px;
		min-height: 40px;
		cursor: pointer;
	}
</style>
