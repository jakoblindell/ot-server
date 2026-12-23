<script lang="ts">
	import { askFirst } from '$lib/ask.svelte';
	import { newCharacterName } from '$lib/staffname';

	// Rename, delete and restore a character (the actions are in
	// $lib/server/characteradmin.ts). `query` keeps the page's selection.
	type Props = { name: string; online: boolean; deletesAt: number; deletedByStaff: boolean; days: number; query?: string };
	let { name, online, deletesAt, deletedByStaff, days, query = '' }: Props = $props();
	let renaming = $state(false);
	let typed = $state('');
	const preview = $derived(newCharacterName(name, typed));
	const focus = (input: HTMLInputElement) => input.focus();
</script>

{#if renaming}
	<form class="actions" method="POST" action="?/renameCharacter">
		<input type="hidden" name="player" value={name} />
		<span class="new-name">
			<input name="newName" required maxlength="26" autocomplete="off" placeholder="New name" aria-label="New name for {name}" bind:value={typed} use:focus />
			<small class="muted" aria-live="polite">{#if preview}Name will be <strong>{preview}</strong>{:else}&nbsp;{/if}</small>
		</span>
		<button class="btn primary" type="submit" disabled={!preview}>Save</button>
		<button class="btn" type="button" onclick={() => (renaming = false)}>Cancel</button>
	</form>
{:else}
	<div class="actions">
		<button class="btn" type="button" disabled={online} title={online ? 'Log out or kick the character first' : undefined} onclick={() => ((typed = ''), (renaming = true))}>Rename</button>
		{#if deletesAt}
			<form method="POST" action="?/restoreCharacter{query}">
				<input type="hidden" name="player" value={name} />
				<button class="btn" type="submit">Restore</button>
			</form>
		{/if}
		{#if !deletedByStaff}
			<form
				method="POST"
				action="?/deleteCharacter{query}"
				use:askFirst={{ title: `Delete ${name}?`, text: `It can't log in any more and is removed in ${days} days. Until then you can restore it.`, button: 'Delete' }}
			>
				<input type="hidden" name="player" value={name} />
				<button class="btn danger" type="submit">Delete</button>
			</form>
		{/if}
	</div>
{/if}

<style>
	.actions {
		display: flex;
		flex-wrap: wrap;
		align-items: flex-start;
		gap: 8px;
	}

	.new-name {
		display: flex;
		flex-direction: column;
		gap: 2px;
	}
</style>
