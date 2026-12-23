<script lang="ts">
	import { ask } from '$lib/ask.svelte';

	// Takes a row or section out of a form, after "Are you sure?"
	let { what, onremove }: { /** as in "Remove <what>?" */ what: string; onremove: () => void } = $props();

	const click = async () => {
		if (await ask({ title: `Remove ${what}?`, text: 'Are you sure? The server keeps it until you save.', button: 'Remove' })) onremove();
	};
</script>

<button type="button" class="btn small-btn danger remove" aria-label="Remove {what}" onclick={click}><span class="word">Remove</span><span class="cross" aria-hidden="true">×</span></button>

<style>
	.cross {
		display: none;
		font-size: 18px;
		line-height: 1;
	}
	/* Phones: a red × in rows (sections have room for the word) */
	@media (max-width: 700px) {
		:global(.panel-body) .remove {
			width: 32px;
			padding: 0;
		}
		:global(.panel-body) .word {
			display: none;
		}
		:global(.panel-body) .cross {
			display: inline;
		}
	}
</style>
