"""Keep historical puzzle generators from replacing maintained native data."""
import argparse
from pathlib import Path

NATIVE = Path(__file__).resolve().parents[1] / "native"


class HeaderOutput:
    def __init__(self, staging, argv=None):
        parser = argparse.ArgumentParser(description=__doc__)
        parser.add_argument("--output-dir", type=Path,
                            help="Directory for generated headers and include files (defaults to the evidence staging directory)")
        parser.add_argument("--overwrite-maintained", action="store_true",
                            help="Explicitly allow writing native source files (selects the native directory unless --output-dir is set)")
        args = parser.parse_args(argv)
        default = NATIVE if args.overwrite_maintained else staging
        self.directory = args.output_dir if args.output_dir is not None else default
        self.overwrite = args.overwrite_maintained
        self.pending = {}

    def add(self, name, content):
        self.pending[name] = content

    def commit(self):
        # Check the complete output set before writing any one of its files.
        changed = []
        native = NATIVE.resolve()
        for name, content in self.pending.items():
            target = (self.directory / name).resolve()
            if target.exists() and target.read_text(encoding="utf8") == content:
                continue
            if (target.is_relative_to(native) or target == (NATIVE / name).resolve()) and not self.overwrite:
                raise SystemExit(
                    f"Refusing to write maintained native file {target}. "
                    "Use --output-dir elsewhere or explicitly pass --overwrite-maintained."
                )
            changed.append((target, content))
        for target, content in changed:
            target.parent.mkdir(parents=True, exist_ok=True)
            target.write_text(content, encoding="utf8")
