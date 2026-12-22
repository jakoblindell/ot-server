<script lang="ts">
	import { cardLabels } from '$lib/cardlabels';
	import { staffBaseName, staffPrefix } from '$lib/staffname';
	import CharacterActions from '../CharacterActions.svelte';
	let { data, form } = $props();
	const day = (at: number) => new Date(at).toLocaleDateString('en-GB', { day: 'numeric', month: 'short', year: 'numeric' });
	let type = $state('4');
	let character = $state('');
	const prefix = $derived(staffPrefix(Number(type)));
	const base = $derived(staffBaseName(character));
</script>

<svelte:head>
	<title>Staff · Admin · {data.serverName}</title>
</svelte:head>

<div class="page-head">
	<div>
		<h1>Staff &amp; roles</h1>
		<p>Gamemasters look after players (notes, kicks, mutes, bans up to 30 days, namelocks, news). Gods can do everything.</p>
	</div>
</div>

{#if form?.message}<p class="flash" role="status">{form.message}</p>{/if}
{#if form?.error}<p class="flash error" role="alert">{form.error}</p>{/if}

<section class="panel">
	<div class="scroll">
		<table class="cards" use:cardLabels>
			<thead><tr><th>Account</th><th>Role</th><th>Characters</th><th>Two-step login</th></tr></thead>
			<tbody>
				{#each data.members as member (member.id)}
					<tr>
						<td class="mono">{member.name}</td>
						<td><span class="pill" class:warn={member.type >= 5}>{member.role}</span></td>
						<td>{member.characters ?? '–'}</td>
						<td>{#if member.totp}<span class="pill ok">on</span>{:else}<span class="pill bad">off</span>{/if}</td>
					</tr>
				{:else}
					<tr><td colspan="4" class="muted">No staff.</td></tr>
				{/each}
			</tbody>
		</table>
	</div>
</section>

<section class="panel">
	<div class="panel-head"><h2>Staff characters</h2></div>
	<div class="scroll">
		<table class="cards" use:cardLabels>
			<thead><tr><th>Character</th><th>Account</th><th>Powers</th><th>Actions</th></tr></thead>
			<tbody>
				{#each data.characters as staff (staff.name)}
					<tr>
						<td>{staff.name}{#if staff.online}&nbsp;<span class="pill ok">online</span>{/if}{#if staff.deletesAt}&nbsp;<span class="pill bad">removed on {day(staff.deletesAt)}</span>{/if}</td>
						<td class="mono">{staff.account}</td>
						<td>{staff.group >= 3 ? 'God' : staff.group === 2 ? 'Gamemaster' : 'none'}</td>
						<td>
							<CharacterActions {...staff} days={data.deletionDays} />
						</td>
					</tr>
				{:else}
					<tr><td colspan="4" class="muted">No staff characters.</td></tr>
				{/each}
			</tbody>
		</table>
	</div>
</section>

<section class="panel">
	<div class="panel-head"><h2>Change a role</h2></div>
	<form class="panel-body row" method="POST" action="?/setRole">
		<label class="stack">Account name <input name="account" required /></label>
		<label class="stack"
			>Role
			<select name="type" bind:value={type}>
				{#each Object.entries(data.types) as [type, label] (type)}<option value={type}>{label}</option>{/each}
			</select>
		</label>
		{#if prefix}
			<label class="stack">Staff character's name (optional) <input name="character" maxlength="26" autocomplete="off" bind:value={character} /></label>
		{/if}
		<button class="btn primary" type="submit">Set role</button>
	</form>
	{#if prefix}
		<p class="note" aria-live="polite">
			{#if base}Name will be <strong>{prefix} {base}</strong>{:else}Name will be <strong>{prefix}</strong> and the name of the account's main character{/if}
		</p>
	{/if}
	<p class="muted note">New staff need two-step login before the admin pages open for them. Gamemasters and gods get a "GM ..." or "God ..." character, named after their main character unless you give a name. Only that character has powers in the game.</p>
</section>

<style>
	.note {
		margin: 0;
		padding: 0 16px 16px;
		font-size: 13px;
	}
</style>
