Import("env")

import os
import subprocess
from pathlib import Path

project_dir = Path(env.subst("$PROJECT_DIR"))
stabilization_dir = Path(
    os.environ.get("FLYBRIX_STABILIZATION_DIR", project_dir.parent / "flybrix-stabilization")
).resolve()

tool_root = Path(os.environ.get("FLYBRIX_TOOL_DIR", project_dir.parent / ".tools" / "flybrix"))
build_env = os.environ.copy()
build_env["CARGO_HOME"] = os.environ.get("FLYBRIX_CARGO_HOME", str(tool_root / "cargo"))
build_env["RUSTUP_HOME"] = os.environ.get("FLYBRIX_RUSTUP_HOME", str(tool_root / "rustup"))
cargo = Path(build_env["CARGO_HOME"]) / "bin" / "cargo"

subprocess.run(
    [str(cargo), "build", "-p", "flybrix-core", "--release", "--target", "thumbv7em-none-eabi"],
    cwd=stabilization_dir,
    env=build_env,
    check=True,
)

archive_dir = stabilization_dir / "target" / "thumbv7em-none-eabi" / "release"
archive = archive_dir / "libflybrix_core.a"
if not archive.is_file():
    raise RuntimeError(f"Rust static library was not produced: {archive}")

env.Append(
    CPPPATH=[str(stabilization_dir / "include")],
    LIBPATH=[str(archive_dir)],
    LIBS=["flybrix_core"],
    LINKFLAGS=[f"-Wl,-Map,{env.subst('$BUILD_DIR')}/{env.subst('$PROGNAME')}.map"],
)
