<<<<<<< HEAD
import argparse
import os
import platform
import shlex
import shutil
import subprocess
import sys
from pathlib import Path
# python build.py run --ovmf "C:\Program Files\qemu\share\edk2-x86_64-code.fd"
ROOT = Path(__file__).resolve().parent
SRC = ROOT / "arch" / "x64" / "boot" / "boot.c"
BUILD_DIR = ROOT / "build"
OUT = BUILD_DIR / "BOOTX64.EFI"
KERNEL_SRC = ROOT / "kernel" / "main.c"
KERNEL_LD = ROOT / "kernel" / "linker.ld"
KERNEL_OBJ = BUILD_DIR / "kernel.o"
KERNEL_ELF = BUILD_DIR / "KERNEL.ELF"
KERNEL_BIN = BUILD_DIR / "KERNEL.BIN"

OVMF_ENV_VARS = ("OVMF_PATH", "OVMF_FIRMWARE")
DEFAULT_OVMF_DIRS = (
    Path("/usr/share/OVMF"),
    Path("/usr/share/edk2/x64"),
    Path("/usr/share/edk2-ovmf/x64"),
    Path("/usr/share/qemu"),
)


def run(cmd):
    args = [str(x) for x in cmd]
    if platform.system() == "Windows":
        print("+", subprocess.list2cmdline(args))
    else:
        print("+", shlex.join(args))
    subprocess.run(args, check=True)


def ensure_build_dir():
    if not SRC.exists():
        sys.exit(f"Error: source file '{SRC}' not found.")
    BUILD_DIR.mkdir(parents=True, exist_ok=True)


def tool_search_dirs():
    if platform.system() != "Windows":
        return ()
    dirs = []
    for base in (os.environ.get("ProgramFiles"), os.environ.get("ProgramFiles(x86)")):
        if base:
            dirs.extend((Path(base) / "LLVM" / "bin", Path(base) / "qemu"))
    return tuple(dirs)


def find_tool(name):
    path = shutil.which(name)
    if path is not None:
        return path
    exe = name + ".exe" if platform.system() == "Windows" else name
    for directory in tool_search_dirs():
        candidate = directory / exe
        if candidate.is_file():
            return str(candidate)
    return None


def require_tool(name):
    path = find_tool(name)
    if path is None:
        sys.exit(f"Error: required tool '{name}' was not found in PATH or standard install locations.")
    return path


def build_windows():
    ensure_build_dir()
    clang = require_tool("clang")
    obj = BUILD_DIR / "boot.obj"
    run([
        clang,
        "--target=x86_64-pc-windows-msvc",
        "-ffreestanding",
        "-fno-builtin",
        "-fno-stack-protector",
        "-fno-stack-check",
        "-mno-red-zone",
        "-c",
        SRC,
        "-o",
        obj,
    ])
    linker = find_tool("lld-link") or find_tool("link")
    if linker is None:
        sys.exit("Error: no linker found. Install LLVM (lld-link) or MSVC Build Tools (link.exe).")
    run([
        linker,
        "/subsystem:efi_application",
        "/entry:efi_main",
        "/nodefaultlib",
        f"/out:{OUT}",
        obj,
    ])
    print(f"Built {OUT}")


def build_linux():
    ensure_build_dir()
    gcc = shutil.which("x86_64-w64-mingw32-gcc")
    if gcc is None:
        sys.exit(
            "Error: cross-compiler 'x86_64-w64-mingw32-gcc' was not found. "
            "Install mingw-w64 (e.g. 'apt install gcc-mingw-w64-x86-64' on Debian/Ubuntu)."
        )
    obj = BUILD_DIR / "boot.o"
    run([
        gcc,
        "-ffreestanding",
        "-fno-builtin",
        "-fno-stack-protector",
        "-fno-stack-check",
        "-mno-red-zone",
        "-c",
        SRC,
        "-o",
        obj,
    ])
    run([
        gcc,
        "-nostdlib",
        "-Wl,--subsystem,10",
        "-Wl,-e,efi_main",
        "-Wl,--nxcompat",
        "-Wl,--no-insert-timestamp",
        obj,
        "-o",
        OUT,
    ])
    print(f"Built {OUT}")


def find_lld_command():
    ld_lld = find_tool("ld.lld")
    if ld_lld is not None:
        return [ld_lld]
    lld = find_tool("lld")
    if lld is not None:
        return [lld, "-flavor", "gnu"]
    sys.exit("Error: no LLVM linker found. Install LLVM (ld.lld or lld).")


def build_kernel():
    ensure_build_dir()
    if not KERNEL_LD.exists():
        sys.exit(f"Error: linker script '{KERNEL_LD}' not found.")
    clang = require_tool("clang")
    run([
        clang,
        "--target=x86_64-unknown-none-elf",
        "-ffreestanding",
        "-fno-builtin",
        "-fno-stack-protector",
        "-fno-stack-check",
        "-fno-pic",
        "-fno-pie",
        "-mno-red-zone",
        "-std=c11",
        "-O2",
        "-Wall",
        "-Wextra",
        "-c",
        KERNEL_SRC,
        "-o",
        KERNEL_OBJ,
    ])
    run([
        *find_lld_command(),
        "-T",
        KERNEL_LD,
        "-nostdlib",
        "-static",
        "--build-id=none",
        "-o",
        KERNEL_ELF,
        KERNEL_OBJ,
    ])
    shutil.copy2(KERNEL_ELF, KERNEL_BIN)
    print(f"Built {KERNEL_BIN}")


def build(args):
    if platform.system() == "Windows":
        build_windows()
    else:
        build_linux()
    build_kernel()


def find_ovmf_code(directory):
    for name in ("OVMF_CODE.fd", "edk2-x86_64-code.fd", "OVMF.fd"):
        candidate = directory / name
        if candidate.exists():
            return candidate
    return None


def resolve_ovmf(args, qemu):
    path = args.ovmf
    if not path:
        for var in OVMF_ENV_VARS:
            value = os.environ.get(var)
            if value:
                path = value
                break
    if not path:
        dirs = [Path(qemu).parent / "share", *DEFAULT_OVMF_DIRS]
        for directory in dirs:
            code = find_ovmf_code(directory)
            if code is not None:
                return code
        sys.exit("Error: OVMF firmware path not provided. Use --ovmf PATH or set OVMF_PATH.")
    p = Path(path).expanduser()
    if not p.exists():
        sys.exit(f"Error: OVMF path '{p}' does not exist.")
    if p.is_dir():
        code = find_ovmf_code(p)
        if code is None:
            sys.exit(f"Error: no OVMF firmware image found in directory '{p}'.")
        return code
    return p


def ovmf_vars_path(code):
    for old, new in (("_CODE.fd", "_VARS.fd"), ("_code.fd", "_vars.fd")):
        if old in code.name:
            return code.with_name(code.name.replace(old, new))
    return None


def add_ovmf_drive(cmd, code):
    # Modern OVMF images are pflash firmware volumes, not -bios ROMs.
    vars_fd = ovmf_vars_path(code)
    if vars_fd is not None and vars_fd.exists():
        cmd += ["-drive", f"if=pflash,format=raw,unit=0,readonly=on,file={code}"]
        vars_copy = BUILD_DIR / "OVMF_VARS.fd"
        shutil.copy2(vars_fd, vars_copy)
        cmd += ["-drive", f"if=pflash,format=raw,unit=1,file={vars_copy}"]
    elif "code" in code.name.lower():
        cmd += ["-drive", f"if=pflash,format=raw,unit=0,readonly=on,file={code}"]
        # Some QEMU packages ship only the code half of a 4 MiB OVMF split.
        # A zero-filled variable store lets OVMF initialize NVRAM and boot
        # automatically instead of stopping at the boot-device menu.
        vars_size = (4 * 1024 * 1024) - code.stat().st_size
        if 0 < vars_size <= (4 * 1024 * 1024):
            vars_copy = BUILD_DIR / "OVMF_VARS.fd"
            if not vars_copy.exists() or vars_copy.stat().st_size != vars_size:
                vars_copy.write_bytes(b"\x00" * vars_size)
                print(f"Created blank OVMF variable store: {vars_copy}")
            cmd += ["-drive", f"if=pflash,format=raw,unit=1,file={vars_copy}"]
    else:
        # Combined OVMF.fd holds the varstore too; use a copy so NVRAM writes stay in build/.
        fw_copy = BUILD_DIR / code.name
        shutil.copy2(code, fw_copy)
        cmd += ["-drive", f"if=pflash,format=raw,unit=0,file={fw_copy}"]


def run_qemu(args):
    if not OUT.exists():
        sys.exit(f"Error: {OUT} not found. Run 'build' first.")
    if not KERNEL_BIN.exists():
        sys.exit(f"Error: {KERNEL_BIN} not found. Run 'build' first.")

    qemu = require_tool("qemu-system-x86_64")
    ovmf = resolve_ovmf(args, qemu)

    esp_root = BUILD_DIR / "esp"
    boot_dir = esp_root / "EFI" / "BOOT"
    boot_dir.mkdir(parents=True, exist_ok=True)
    shutil.copy2(OUT, boot_dir / "BOOTX64.EFI")
    kernel_dir = esp_root / "EFI" / "CORBITA"
    kernel_dir.mkdir(parents=True, exist_ok=True)
    shutil.copy2(KERNEL_BIN, kernel_dir / "KERNEL.BIN")

    cmd = [qemu, "-m", "512", "-net", "none"]
    add_ovmf_drive(cmd, ovmf)

    esp_drive = "fat:rw:" + str(esp_root).replace("\\", "/")
    cmd += ["-drive", f"file={esp_drive},format=raw,media=disk"]

    run(cmd)


def clean(args):
    if BUILD_DIR.exists():
        shutil.rmtree(BUILD_DIR)
    print(f"Removed {BUILD_DIR}")


def main():
    parser = argparse.ArgumentParser(description="Build and run CorbitaOS (UEFI loader + kernel).")
    sub = parser.add_subparsers(dest="command", required=True)

    sub.add_parser("build", help="Compile and link BOOTX64.EFI and KERNEL.BIN.")

    run_parser = sub.add_parser("run", help="Run CorbitaOS in QEMU with OVMF.")
    run_parser.add_argument(
        "--ovmf",
        help="Path to an OVMF firmware image or a directory with OVMF_CODE.fd/OVMF_VARS.fd.",
    )

    sub.add_parser("clean", help="Remove build artifacts.")

    args = parser.parse_args()

    commands = {
        "build": build,
        "run": run_qemu,
        "clean": clean,
    }
    commands[args.command](args)


if __name__ == "__main__":
=======
import argparse
import os
import platform
import shlex
import shutil
import subprocess
import sys
from pathlib import Path
# python build.py run --ovmf "C:\Program Files\qemu\share\edk2-x86_64-code.fd"
ROOT = Path(__file__).resolve().parent
SRC = ROOT / "arch" / "x64" / "boot" / "boot.c"
BUILD_DIR = ROOT / "build"
OUT = BUILD_DIR / "BOOTX64.EFI"
KERNEL_DIR = ROOT / "kernel"
KERNEL_SRCS = sorted(KERNEL_DIR.glob("*.c"))
KERNEL_ASMS = sorted(KERNEL_DIR.glob("*.S"))
KERNEL_LD = KERNEL_DIR / "linker.ld"
KERNEL_OBJ_DIR = BUILD_DIR / "kernel"
KERNEL_ELF = BUILD_DIR / "KERNEL.ELF"
KERNEL_BIN = BUILD_DIR / "KERNEL.BIN"

USERSPACE_DIR = ROOT / "userspace"
USER_SRCS = sorted((USERSPACE_DIR / "lib").glob("*.c")) + \
            sorted((USERSPACE_DIR / "shell").glob("*.c")) + \
            sorted((USERSPACE_DIR / "cmd").glob("*.c"))
USER_INCLUDE_DIRS = (
    USERSPACE_DIR,
    USERSPACE_DIR / "lib",
    USERSPACE_DIR / "shell",
    USERSPACE_DIR / "cmd",
)
USER_LD = USERSPACE_DIR / "user.ld"
USER_OBJ_DIR = BUILD_DIR / "userspace"
SHELL_ELF = BUILD_DIR / "SHELL.ELF"
SHELL_BIN = BUILD_DIR / "SHELL.BIN"

OVMF_ENV_VARS = ("OVMF_PATH", "OVMF_FIRMWARE")
DEFAULT_OVMF_DIRS = (
    Path("/usr/share/OVMF"),
    Path("/usr/share/edk2/x64"),
    Path("/usr/share/edk2-ovmf/x64"),
    Path("/usr/share/qemu"),
)


def run(cmd):
    args = [str(x) for x in cmd]
    if platform.system() == "Windows":
        print("+", subprocess.list2cmdline(args))
    else:
        print("+", shlex.join(args))
    subprocess.run(args, check=True)


def ensure_build_dir():
    if not SRC.exists():
        sys.exit(f"Error: source file '{SRC}' not found.")
    BUILD_DIR.mkdir(parents=True, exist_ok=True)


def tool_search_dirs():
    if platform.system() != "Windows":
        return ()
    dirs = []
    for base in (os.environ.get("ProgramFiles"), os.environ.get("ProgramFiles(x86)")):
        if base:
            dirs.extend((Path(base) / "LLVM" / "bin", Path(base) / "qemu"))
    return tuple(dirs)


def find_tool(name):
    path = shutil.which(name)
    if path is not None:
        return path
    exe = name + ".exe" if platform.system() == "Windows" else name
    for directory in tool_search_dirs():
        candidate = directory / exe
        if candidate.is_file():
            return str(candidate)
    return None


def require_tool(name):
    path = find_tool(name)
    if path is None:
        sys.exit(f"Error: required tool '{name}' was not found in PATH or standard install locations.")
    return path


def build_windows():
    ensure_build_dir()
    clang = require_tool("clang")
    obj = BUILD_DIR / "boot.obj"
    run([
        clang,
        "--target=x86_64-pc-windows-msvc",
        "-ffreestanding",
        "-fno-builtin",
        "-fno-stack-protector",
        "-fno-stack-check",
        "-mno-red-zone",
        "-c",
        SRC,
        "-o",
        obj,
    ])
    linker = find_tool("lld-link") or find_tool("link")
    if linker is None:
        sys.exit("Error: no linker found. Install LLVM (lld-link) or MSVC Build Tools (link.exe).")
    run([
        linker,
        "/subsystem:efi_application",
        "/entry:efi_main",
        "/nodefaultlib",
        f"/out:{OUT}",
        obj,
    ])
    print(f"Built {OUT}")


def build_linux():
    ensure_build_dir()
    gcc = shutil.which("x86_64-w64-mingw32-gcc")
    if gcc is None:
        sys.exit(
            "Error: cross-compiler 'x86_64-w64-mingw32-gcc' was not found. "
            "Install mingw-w64 (e.g. 'apt install gcc-mingw-w64-x86-64' on Debian/Ubuntu)."
        )
    obj = BUILD_DIR / "boot.o"
    run([
        gcc,
        "-ffreestanding",
        "-fno-builtin",
        "-fno-stack-protector",
        "-fno-stack-check",
        "-mno-red-zone",
        "-c",
        SRC,
        "-o",
        obj,
    ])
    run([
        gcc,
        "-nostdlib",
        "-Wl,--subsystem,10",
        "-Wl,-e,efi_main",
        "-Wl,--nxcompat",
        "-Wl,--no-insert-timestamp",
        obj,
        "-o",
        OUT,
    ])
    print(f"Built {OUT}")


def find_lld_command():
    ld_lld = find_tool("ld.lld")
    if ld_lld is not None:
        return [ld_lld]
    lld = find_tool("lld")
    if lld is not None:
        return [lld, "-flavor", "gnu"]
    sys.exit("Error: no LLVM linker found. Install LLVM (ld.lld or lld).")


def build_kernel():
    ensure_build_dir()
    if not KERNEL_LD.exists():
        sys.exit(f"Error: linker script '{KERNEL_LD}' not found.")
    if not KERNEL_SRCS:
        sys.exit(f"Error: no kernel sources found in '{KERNEL_DIR}'.")
    clang = require_tool("clang")
    KERNEL_OBJ_DIR.mkdir(parents=True, exist_ok=True)
    objects = []
    for src in [*KERNEL_SRCS, *KERNEL_ASMS]:
        obj = KERNEL_OBJ_DIR / (src.stem + ".o")
        cmd = [
            clang,
            "--target=x86_64-unknown-none-elf",
            "-ffreestanding",
            "-fno-builtin",
            "-fno-stack-protector",
            "-fno-stack-check",
            "-fno-pic",
            "-fno-pie",
            "-mno-red-zone",
            "-I",
            KERNEL_DIR,
        ]
        if src.suffix == ".c":
            cmd += ["-std=c11", "-O2", "-Wall", "-Wextra"]
        cmd += ["-c", src, "-o", obj]
        run(cmd)
        objects.append(obj)
    run([
        *find_lld_command(),
        "-T",
        KERNEL_LD,
        "-nostdlib",
        "-static",
        "--build-id=none",
        "-o",
        KERNEL_ELF,
        *objects,
    ])
    shutil.copy2(KERNEL_ELF, KERNEL_BIN)
    print(f"Built {KERNEL_BIN}")


def build_userspace():
    ensure_build_dir()
    if not USER_SRCS:
        sys.exit(f"Error: no userspace sources found in '{USERSPACE_DIR}'.")
    if not USER_LD.exists():
        sys.exit(f"Error: linker script '{USER_LD}' not found.")
    clang = require_tool("clang")
    objcopy = require_tool("llvm-objcopy")
    USER_OBJ_DIR.mkdir(parents=True, exist_ok=True)
    objects = []
    includes = []
    for directory in USER_INCLUDE_DIRS:
        includes += ["-I", directory]
    for src in USER_SRCS:
        obj = USER_OBJ_DIR / (src.stem + ".o")
        run([
            clang,
            "--target=x86_64-unknown-none-elf",
            "-ffreestanding",
            "-fno-builtin",
            "-fno-stack-protector",
            "-fno-stack-check",
            "-fno-pic",
            "-fno-pie",
            "-mcmodel=large",
            "-mno-red-zone",
            "-fno-zero-initialized-in-bss",
            "-std=c11",
            "-O2",
            "-Wall",
            "-Wextra",
            *includes,
            "-c",
            src,
            "-o",
            obj,
        ])
        objects.append(obj)
    run([
        *find_lld_command(),
        "-T",
        USER_LD,
        "-nostdlib",
        "-static",
        "--build-id=none",
        "-o",
        SHELL_ELF,
        *objects,
    ])
    run([objcopy, "-O", "binary", SHELL_ELF, SHELL_BIN])
    print(f"Built {SHELL_BIN}")


def build(args):
    if platform.system() == "Windows":
        build_windows()
    else:
        build_linux()
    build_kernel()
    build_userspace()


def find_ovmf_code(directory):
    for name in ("OVMF_CODE.fd", "edk2-x86_64-code.fd", "OVMF.fd"):
        candidate = directory / name
        if candidate.exists():
            return candidate
    return None


def resolve_ovmf(args, qemu):
    path = args.ovmf
    if not path:
        for var in OVMF_ENV_VARS:
            value = os.environ.get(var)
            if value:
                path = value
                break
    if not path:
        dirs = [Path(qemu).parent / "share", *DEFAULT_OVMF_DIRS]
        for directory in dirs:
            code = find_ovmf_code(directory)
            if code is not None:
                return code
        sys.exit("Error: OVMF firmware path not provided. Use --ovmf PATH or set OVMF_PATH.")
    p = Path(path).expanduser()
    if not p.exists():
        sys.exit(f"Error: OVMF path '{p}' does not exist.")
    if p.is_dir():
        code = find_ovmf_code(p)
        if code is None:
            sys.exit(f"Error: no OVMF firmware image found in directory '{p}'.")
        return code
    return p


def ovmf_vars_path(code):
    for old, new in (("_CODE.fd", "_VARS.fd"), ("_code.fd", "_vars.fd")):
        if old in code.name:
            return code.with_name(code.name.replace(old, new))
    return None


def add_ovmf_drive(cmd, code):
    # Modern OVMF images are pflash firmware volumes, not -bios ROMs.
    vars_fd = ovmf_vars_path(code)
    if vars_fd is not None and vars_fd.exists():
        cmd += ["-drive", f"if=pflash,format=raw,unit=0,readonly=on,file={code}"]
        vars_copy = BUILD_DIR / "OVMF_VARS.fd"
        shutil.copy2(vars_fd, vars_copy)
        cmd += ["-drive", f"if=pflash,format=raw,unit=1,file={vars_copy}"]
    elif "code" in code.name.lower():
        cmd += ["-drive", f"if=pflash,format=raw,unit=0,readonly=on,file={code}"]
        # Some QEMU packages ship only the code half of a 4 MiB OVMF split.
        # A zero-filled variable store lets OVMF initialize NVRAM and boot
        # automatically instead of stopping at the boot-device menu.
        vars_size = (4 * 1024 * 1024) - code.stat().st_size
        if 0 < vars_size <= (4 * 1024 * 1024):
            vars_copy = BUILD_DIR / "OVMF_VARS.fd"
            if not vars_copy.exists() or vars_copy.stat().st_size != vars_size:
                vars_copy.write_bytes(b"\x00" * vars_size)
                print(f"Created blank OVMF variable store: {vars_copy}")
            cmd += ["-drive", f"if=pflash,format=raw,unit=1,file={vars_copy}"]
    else:
        # Combined OVMF.fd holds the varstore too; use a copy so NVRAM writes stay in build/.
        fw_copy = BUILD_DIR / code.name
        shutil.copy2(code, fw_copy)
        cmd += ["-drive", f"if=pflash,format=raw,unit=0,file={fw_copy}"]


def run_qemu(args):
    if not OUT.exists():
        sys.exit(f"Error: {OUT} not found. Run 'build' first.")
    if not KERNEL_BIN.exists():
        sys.exit(f"Error: {KERNEL_BIN} not found. Run 'build' first.")
    if not SHELL_BIN.exists():
        sys.exit(f"Error: {SHELL_BIN} not found. Run 'build' first.")

    qemu = require_tool("qemu-system-x86_64")
    ovmf = resolve_ovmf(args, qemu)

    esp_root = BUILD_DIR / "esp"
    boot_dir = esp_root / "EFI" / "BOOT"
    boot_dir.mkdir(parents=True, exist_ok=True)
    shutil.copy2(OUT, boot_dir / "BOOTX64.EFI")
    kernel_dir = esp_root / "EFI" / "CORBITA"
    kernel_dir.mkdir(parents=True, exist_ok=True)
    shutil.copy2(KERNEL_BIN, kernel_dir / "KERNEL.BIN")
    shutil.copy2(SHELL_BIN, kernel_dir / "SHELL.BIN")

    cmd = [qemu, "-m", "512", "-net", "none"]
    add_ovmf_drive(cmd, ovmf)

    esp_drive = "fat:rw:" + str(esp_root).replace("\\", "/")
    cmd += ["-drive", f"file={esp_drive},format=raw,media=disk"]

    run(cmd)


def clean(args):
    if BUILD_DIR.exists():
        shutil.rmtree(BUILD_DIR)
    print(f"Removed {BUILD_DIR}")


def main():
    parser = argparse.ArgumentParser(description="Build and run CorbitaOS (UEFI loader + kernel).")
    sub = parser.add_subparsers(dest="command", required=True)

    sub.add_parser("build", help="Compile and link BOOTX64.EFI and KERNEL.BIN.")

    run_parser = sub.add_parser("run", help="Run CorbitaOS in QEMU with OVMF.")
    run_parser.add_argument(
        "--ovmf",
        help="Path to an OVMF firmware image or a directory with OVMF_CODE.fd/OVMF_VARS.fd.",
    )

    sub.add_parser("clean", help="Remove build artifacts.")

    args = parser.parse_args()

    commands = {
        "build": build,
        "run": run_qemu,
        "clean": clean,
    }
    commands[args.command](args)


if __name__ == "__main__":
>>>>>>> 17ed771 (добавил vmm, pmm, idt,gdt,ring0 и 3)
    main()