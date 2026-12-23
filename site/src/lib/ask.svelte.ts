// "Are you sure?" on the admin pages, instead of the browser's own popup.
// The admin layout shows it (components/admin/AskDialog.svelte).

export type Question = { title: string; text?: string; button: string };

export const asking = $state<{ question: Question | null }>({ question: null });
let settle: ((yes: boolean) => void) | undefined;

export function ask(question: Question): Promise<boolean> {
	settle?.(false);
	asking.question = question;
	return new Promise((resolve) => (settle = resolve));
}

export function answer(yes: boolean) {
	asking.question = null;
	settle?.(yes);
	settle = undefined;
}

/** For a <form>: it is sent only after a yes */
export function askFirst(form: HTMLFormElement, question: Question) {
	let current = question;
	let agreed = false;
	const submit = async (event: SubmitEvent) => {
		if (agreed) {
			agreed = false;
			return;
		}
		event.preventDefault();
		const { submitter } = event;
		if (!(await ask(current))) return;
		agreed = true;
		form.requestSubmit(submitter);
	};
	form.addEventListener('submit', submit);
	return {
		update: (next: Question) => (current = next),
		destroy: () => form.removeEventListener('submit', submit)
	};
}
