/* Provide the mingw pseudo-reloc sentinel with the exact ELF/COFF symbol
 * name the kos32 linker requests: _pei386_runtime_relocator.
 * On mingw32, a C function named pei386_runtime_relocator is emitted as
 * _pei386_runtime_relocator.
 */
void pei386_runtime_relocator(void) {}
