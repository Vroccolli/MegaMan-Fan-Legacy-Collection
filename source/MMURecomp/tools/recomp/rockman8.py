"""Use the MMURecomp x86 lifter without any MMU-specific addresses."""
from pathlib import Path
import sys
import lift

if __name__ == '__main__':
    if len(sys.argv)<3 or Path(sys.argv[1]).name.lower()!='rockman8fc.exe':
        raise SystemExit('rockman8.py path/to/Rockman8FC.exe output-dir')
    lift.DLLS=[('pxtone.dll',0x58000000)]
    lift.PATCHES.clear()
    lift.HOOKS.clear()
    lift.SKIP_HOOKS.clear()
    lift.DLL_ALIASES.clear()
    lift.INTERPOSED.clear()
    # MSVC exit(status) ends multiple switch defaults before inline tables.
    lift.Lifter.exit_functions={0x67083c}
    # MSVC format parser indexes a state table without a local cmp guard.
    lift.Lifter.table_counts={
        0x678710:8,
        # Stage initialization and game dispatch tables in release 3.13b.
        0x415d60:12, 0x43f960:10, 0x47e2dc:14, 0x47e610:14,
    }
    lift.main(use_inventory=False)
