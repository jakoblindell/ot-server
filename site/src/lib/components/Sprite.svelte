<script lang="ts">
	// A picture of an item or creature in a square box. The files are cropped
	// to the drawing (a coin is 13 pixels, a dragon 67), so a picture is shown
	// at its own size, times `scale`, in the middle of the box: a coin stays
	// smaller than an armor. Only one that is larger than the box shrinks.
	let { src, size = 40, scale = 1, alt = '' }: { src: string | null | undefined; size?: number; scale?: number; alt?: string } = $props();

	const fit = (image: HTMLImageElement) => {
		const apply = () => {
			if (!image.naturalWidth) return;
			const largest = Math.max(image.naturalWidth, image.naturalHeight) * scale;
			const factor = largest > size ? size / Math.max(image.naturalWidth, image.naturalHeight) : scale;
			image.style.width = `${image.naturalWidth * factor}px`;
			image.style.height = `${image.naturalHeight * factor}px`;
			// whole steps stay crisp; a shrunken picture is smoothed
			image.style.imageRendering = Number.isInteger(factor) ? 'pixelated' : 'auto';
		};
		image.addEventListener('load', apply);
		if (image.complete) apply();
		return { destroy: () => image.removeEventListener('load', apply) };
	};
</script>

<span class="sprite" style:width="{size}px" style:height="{size}px">
	{#if src}{#key src}<img {src} {alt} loading="lazy" use:fit />{/key}{/if}
</span>

<style>
	.sprite {
		display: inline-flex;
		align-items: center;
		justify-content: center;
		flex: none;
		vertical-align: middle;
	}
	img {
		display: block;
		max-width: 100%;
		max-height: 100%;
	}
</style>
