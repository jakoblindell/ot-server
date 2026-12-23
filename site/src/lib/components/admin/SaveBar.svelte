<script lang="ts">
	// The two ways to save a file, at the bottom of the window while something
	// is unsaved. `restart`: the server reads the file only when it starts.
	let { dirty, note = '', restart = false, history = true }: { dirty: boolean; note?: string; restart?: boolean; history?: boolean } = $props();
</script>

{#if dirty}
	<div class="save-bar">
		{#if history}<input name="message" maxlength="200" autocomplete="off" placeholder="What changed? (optional, for the history)" aria-label="What changed? (optional, for the history)" />{:else}<span class="grow">You have changes that are not saved.</span>{/if}
		<div class="buttons">
			{#if !restart}<button class="btn primary" name="when" value="now">Save and use now</button>{/if}
			<button class="btn" class:primary={restart} name="when" value="later">Save for the next restart</button>
		</div>
		{#if note}<p class="muted">{note}</p>{/if}
	</div>
{/if}

<style>
	.save-bar {
		position: sticky;
		bottom: 12px;
		z-index: 2;
		display: flex;
		flex-wrap: wrap;
		gap: 10px 12px;
		padding: 12px 16px;
		background: var(--a-raised);
		border: 1px solid var(--a-blue);
		border-radius: 8px;
		box-shadow: 0 6px 24px rgba(0, 0, 0, 0.5);
	}
	.grow {
		flex: 1 1 200px;
		align-self: center;
	}
	.save-bar input {
		flex: 1 1 260px;
		min-width: 0;
	}
	.buttons {
		display: flex;
		flex-wrap: wrap;
		gap: 8px;
	}
	p {
		flex: 1 0 100%;
		margin: 0;
		font-size: 13px;
	}
	@media (max-width: 600px) {
		.save-bar {
			padding: 10px;
			gap: 8px;
		}
		.buttons {
			flex: 1 0 100%;
			flex-wrap: nowrap;
		}
		.buttons .btn {
			flex: 1 1 0;
			padding: 4px 8px;
			font-size: 14px;
			line-height: 1.25;
		}
		p {
			font-size: 12px;
		}
	}
</style>
