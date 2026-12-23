<script lang="ts">
	import { answer, asking } from '$lib/ask.svelte';

	let dialog: HTMLDialogElement | undefined = $state();
	$effect(() => {
		if (asking.question) dialog?.showModal();
		else if (dialog?.open) dialog.close();
	});
</script>

<dialog bind:this={dialog} aria-labelledby="ask-title" oncancel={() => answer(false)} onclick={(event) => event.target === dialog && answer(false)}>
	{#if asking.question}
		<div class="inner">
			<h2 id="ask-title">{asking.question.title}</h2>
			{#if asking.question.text}<p>{asking.question.text}</p>{/if}
			<div class="buttons">
				<!-- (first, so that Enter does not remove anything by accident) -->
				<button type="button" class="btn" onclick={() => answer(false)}>Cancel</button>
				<button type="button" class="btn danger" onclick={() => answer(true)}>{asking.question.button}</button>
			</div>
		</div>
	{/if}
</dialog>

<style>
	dialog {
		width: min(420px, calc(100vw - 32px));
		margin: auto;
		padding: 0;
		border: 1px solid var(--a-line);
		border-radius: 10px;
		background: var(--a-panel);
		color: var(--a-text);
		box-shadow: 0 16px 48px rgba(0, 0, 0, 0.6);
	}
	dialog::backdrop {
		background: rgba(0, 0, 0, 0.6);
	}
	.inner {
		padding: 20px;
	}
	h2 {
		font-size: 17px;
		overflow-wrap: anywhere;
	}
	p {
		margin: 8px 0 0;
		color: var(--a-muted);
	}
	.buttons {
		display: flex;
		justify-content: flex-end;
		gap: 8px;
		margin-top: 20px;
	}
</style>
