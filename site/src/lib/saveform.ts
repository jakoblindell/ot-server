import type { SubmitFunction } from '@sveltejs/kit';

/**
 * For use:enhance on the admin's big forms: a refused save keeps what was
 * entered, and the answer at the top of the page is in view.
 */
export const saveForm =
	(saved?: () => void): SubmitFunction =>
	() =>
	async ({ result, update }) => {
		await update({ reset: false });
		if (result.type === 'success') saved?.();
		scrollTo({ top: 0 });
	};
