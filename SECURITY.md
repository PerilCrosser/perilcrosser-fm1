# Security

PERILCROSSER is community firmware for the M-VAVE FM-1.

**Flashing risk.** Installing any third-party firmware is at your own risk. The FM-1's
bootloader lives in ROM and the update loader in the package is kept, so the official M-VAVE
firmware can always be put back (see [INSTALL.md](INSTALL.md)). A failed flash recovers with the
Firmware Hub's rescue tool.

**Audio safety.** The metronome and the practice tone can be loud through headphones. Start
quiet.

**Bugs.** Report bugs through [GitHub Issues](https://github.com/perilcrosser/perilcrosser-fm1/issues)
with the bug-report template (which FM-1, which firmware you came from, what you did, what
happened). If you believe you have found a security-relevant flaw in the update path (anything
that could brick a device or survive a return-to-stock), open an issue with the word SECURITY in
the title so it is not surfaced before a fix exists.
