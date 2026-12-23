// For a <form>: tells whether its fields differ from how the page showed
// them first
export function trackDirty(form: HTMLFormElement, tell: (dirty: boolean) => void) {
	const values = () => JSON.stringify([...new FormData(form)].filter(([name]) => name !== 'message'));
	const first = values();
	const check = () => tell(values() !== first);
	tell(false);
	form.addEventListener('input', check);
	form.addEventListener('change', check);
	return {
		destroy() {
			form.removeEventListener('input', check);
			form.removeEventListener('change', check);
		}
	};
}
