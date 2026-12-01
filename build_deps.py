#!/usr/bin/env python3
"""Build Firefox 160.0.1's bundled NSPR 4.40, NSS 3.132, zlib, brotli, and zstd
into cache/necko-deps-<os>-<arch>/prefix/ for Linux or Windows MinGW-w64.
"""
from concurrent.futures import ThreadPoolExecutor
import hashlib
import json
import os
from pathlib import Path
import platform
import shutil
import subprocess
import sys
import tarfile

ROOT = Path(__file__).resolve().parent.parent
NECKO = Path(__file__).resolve().parent
CACHE = ROOT / "cache"
LOCK = json.loads((NECKO / "upstream.lock").read_text(encoding="utf-8"))

EXTRACT_PREFIXES = (
    "nsprpub/",
    "security/nss/",
    "security/ct/",
    "security/certverifier/",
    "security/manager/ssl/",
    "modules/zlib/",
    "modules/brotli/",
    "third_party/zstd/",
    "third_party/sqlite3/",
    "modules/libpref/init/",
    "mfbt/",
    "netwerk/protocol/http/",
    "netwerk/dns/",
    "netwerk/base/",
    "netwerk/cache2/",
    "xpcom/threads/nsISupportsPriority.idl",
    "LICENSE",
    "sourcestamp.txt",
    "browser/config/version.txt",
)


def host_platform() -> tuple[str, str]:
    os_name = "windows" if os.name == "nt" else ("darwin" if sys.platform == "darwin" else "linux")
    m = platform.machine().lower()
    arch = "arm64" if m in ("aarch64", "arm64") else "amd64"
    return os_name, arch


def find_release_archive() -> Path | None:
    candidates = [
        CACHE / "firefox-160.0.1.source.tar.xz",
        NECKO / "cache" / "firefox-160.0.1.source.tar.xz",
    ]
    for p in candidates:
        if p.is_file():
            return p
    return None


def verify_sha512(path: Path, expected: str):
    h = hashlib.sha512()
    with path.open("rb") as f:
        for chunk in iter(lambda: f.read(1024 * 1024), b""):
            h.update(chunk)
    got = h.hexdigest()
    if got != expected:
        raise RuntimeError(f"SHA-512 mismatch for {path}: got {got}, expected {expected}")


def ensure_firefox_tree() -> Path:
    tree = CACHE / "firefox-160.0.1"
    sentinel = tree / "security/nss/lib/ssl/ssl.h"
    if sentinel.is_file() and (tree / "nsprpub/lib/tests/Makefile.in").is_file():
        return tree

    archive = find_release_archive()
    if archive is None:
        raise RuntimeError(
            "Official Firefox 160.0.1 source tree not found in cache/firefox-160.0.1 "
            "and release archive not found in cache/firefox-160.0.1.source.tar.xz"
        )
    print(f"Verifying {archive} (SHA-512)...")
    verify_sha512(archive, LOCK["release_archive_sha512"])
    print(f"Extracting official Firefox 160.0.1 subtrees to {tree}...")
    tree.mkdir(parents=True, exist_ok=True)
    with tarfile.open(archive, "r:xz") as tf:
        for member in tf:
            parts = member.name.split("/", 1)
            if len(parts) < 2:
                continue
            rel = parts[1]
            if not any(rel == p or rel.startswith(p) for p in EXTRACT_PREFIXES):
                continue
            # Keep nsprpub/**/tests/Makefile.in and *.mk needed by nsprpub/configure,
            # skip heavy test fixtures elsewhere.
            if "/tests/" in rel or "/test/" in rel or "/gtest/" in rel:
                if not (rel.startswith("nsprpub/") and (rel.endswith("Makefile.in") or rel.endswith(".mk"))):
                    continue
            dest = tree / rel
            if member.isdir():
                dest.mkdir(parents=True, exist_ok=True)
            elif member.isfile():
                dest.parent.mkdir(parents=True, exist_ok=True)
                with tf.extractfile(member) as src_f, dest.open("wb") as dst_f:
                    shutil.copyfileobj(src_f, dst_f)
                if member.mode & 0o111:
                    try:
                        os.chmod(dest, member.mode & 0o777)
                    except OSError:
                        pass
    return tree


def run(cmd, cwd=None, env=None):
    print("+", " ".join(str(c) for c in cmd))
    subprocess.run(cmd, cwd=cwd, env=env, check=True)


def msys_path(path: Path) -> str:
    return subprocess.check_output(["cygpath", "-u", str(path)], text=True).strip()


def windows_build_env(ff: Path, deps_root: Path) -> dict[str, str]:
    env = os.environ.copy()
    msys_bin = Path(shutil.which("cygpath")).parent
    host_bin = deps_root / "host-bin"
    host_bin.mkdir(exist_ok=True)
    # Both upstream makefiles expect a POSIX nsinstall in PATH on Windows.
    installer = ff / "security" / "nss" / "coreconf" / "nsinstall"
    nsinstall = host_bin / "nsinstall.exe"
    if not nsinstall.is_file():
        source_dir = msys_path(installer)
        run([str(msys_bin / "gcc.exe"), "-O2", "-o", msys_path(nsinstall),
             f"{source_dir}/nsinstall.c", f"{source_dir}/pathsub.c"])
    env["PATH"] = str(host_bin) + os.pathsep + env["PATH"]
    return env


def build_static_c_lib(cc: str, ar: str, sources: list[Path], inc_dirs: list[Path],
                       defines: list[str], obj_dir: Path, out_lib: Path, is_win: bool):
    obj_dir.mkdir(parents=True, exist_ok=True)
    base_flags = ["-O2"]
    if not is_win:
        base_flags.append("-fPIC")
    for d in defines:
        base_flags.append(f"-D{d}")
    for inc in inc_dirs:
        base_flags.append(f"-I{inc}")

    objs = []
    tasks = []
    for idx, src in enumerate(sources):
        obj = obj_dir / f"{idx:03d}_{src.stem}.o"
        objs.append(obj)
        if not obj.is_file():
            tasks.append((src, obj))

    def compile_one(pair):
        src, obj = pair
        subprocess.run([cc, *base_flags, "-c", str(src), "-o", str(obj)], check=True)

    if tasks:
        with ThreadPoolExecutor(max_workers=os.cpu_count() or 4) as ex:
            list(ex.map(compile_one, tasks))

    out_lib.parent.mkdir(parents=True, exist_ok=True)
    if out_lib.exists():
        out_lib.unlink()
    run([ar, "rcs", str(out_lib), *[str(o) for o in objs]])


def build_deps(force: bool = False) -> Path:
    os_name, arch = host_platform()
    is_win = os_name == "windows"
    deps_root = CACHE / f"necko-deps-{os_name}-{arch}"
    prefix = deps_root / "prefix"
    lib_ext = ".dll" if is_win else (".dylib" if os_name == "darwin" else ".so")
    lib_prefix = "" if is_win else "lib"

    sentinel_ssl = prefix / "lib" / f"{lib_prefix}ssl3{lib_ext}"
    sentinel_zstd = prefix / "lib" / "libmoz_zstddec.a"
    if not force and sentinel_ssl.is_file() and sentinel_zstd.is_file():
        print(f"Using cached bundled Firefox 160.0.1 deps in {prefix}")
        return prefix

    ff = ensure_firefox_tree()
    jobs = str(os.cpu_count() or 4)
    cc = os.environ.get("CC", "gcc")
    ar = os.environ.get("AR", "ar")
    make = os.environ.get("MAKE", "make")

    (prefix / "lib").mkdir(parents=True, exist_ok=True)
    (prefix / "bin").mkdir(parents=True, exist_ok=True)
    (prefix / "include" / "nspr").mkdir(parents=True, exist_ok=True)
    (prefix / "include" / "nss3").mkdir(parents=True, exist_ok=True)

    # 1. Build bundled NSPR 4.40
    nspr_build = deps_root / "nspr-build"
    nspr_build.mkdir(parents=True, exist_ok=True)
    make_path = msys_path if is_win else str
    make_env = windows_build_env(ff, deps_root) if is_win else None
    nspr_cfg = [
        "sh",
        make_path(ff / "nsprpub" / "configure"),
        f"--prefix={make_path(prefix)}",
        "--enable-64bit",
        "--enable-optimize",
        "--disable-debug",
    ]
    if is_win:
        nspr_cfg.append("--enable-win32-target=WIN95")
    nspr_config = nspr_build / "config" / "autoconf.mk"
    if (force or not (nspr_build / "Makefile").is_file()
            or not nspr_config.is_file() or not nspr_config.stat().st_size):
        run(nspr_cfg, cwd=nspr_build, env=make_env)
    # NSPR's Windows C sources still use bool as an identifier.
    nspr_vars = ["XCFLAGS=-std=gnu17"] if is_win else []
    run([make, f"-j{jobs}", *nspr_vars], cwd=nspr_build, env=make_env)
    run([make, *nspr_vars, "install"], cwd=nspr_build, env=make_env)

    # 2. Build bundled NSS 3.132 (including nssckbi, softokn, freebl, certutil, shlibsign)
    nss_work = deps_root / "nss-src"
    if force and nss_work.exists():
        shutil.rmtree(nss_work)
    if not nss_work.exists():
        shutil.copytree(ff / "security" / "nss", nss_work)
        # Copy bundled sqlite3 so NSS builds against Firefox's sqlite3.
        sq_src = ff / "third_party" / "sqlite3" / "src"
        if sq_src.is_dir():
            shutil.copytree(sq_src, nss_work / "lib" / "sqlite", dirs_exist_ok=True)

    if is_win:
        # These bundled makefiles enable MSVC warning switches for every Windows compiler.
        for rel, rule in (
            ("lib/sqlite/Makefile", "OS_CFLAGS += -w44996"),
            ("lib/freebl/Makefile", "$(LIBCRUX_USERS): CFLAGS += -wd4146"),
        ):
            makefile = nss_work / rel
            original = makefile.read_text(encoding="utf-8")
            guarded = f"ifndef NS_USE_GCC\n{rule}\nendif"
            if guarded not in original:
                makefile.write_text(original.replace(rule, guarded), encoding="utf-8")

    nss_vars = [
        "USE_64=1",
        "BUILD_OPT=1",
        "NS_USE_GCC=1",
        "NSS_DISABLE_GTESTS=1",
        "NSS_DISABLE_NSPR_TESTS=1",
        "NSS_ENABLE_WERROR=0",
        "NSS_USE_SYSTEM_SQLITE=",
        f"NSPR_INCLUDE_DIR={make_path(prefix / 'include' / 'nspr')}",
        f"NSPR_LIB_DIR={make_path(prefix / 'lib')}",
    ]
    if is_win:
        nss_vars += ["OS_TARGET=WINNT", "CPU_ARCH=x86_64"]

    for target_dir, goal in [
        ("coreconf", "export"),
        ("lib", "export"),
        ("cmd/lib", "export"),
        ("lib", "libs"),
        ("cmd/lib", "libs"),
        ("cmd/shlibsign", "libs"),
        ("cmd/certutil", "libs"),
    ]:
        run([make, f"-j{jobs}", "-C", make_path(nss_work / target_dir), *nss_vars, goal], env=make_env)

    # Stage NSS headers, libs, and tools into prefix
    dist = nss_work.parent / "dist"
    pub_nss = dist / "public" / "nss"
    if pub_nss.is_dir():
        for h in pub_nss.glob("*.h"):
            shutil.copy2(h, prefix / "include" / "nss3" / h.name)

    obj_dirs = [p for p in dist.iterdir() if p.is_dir() and p.name.endswith("_OPT.OBJ")]
    if not obj_dirs:
        raise RuntimeError(f"NSS build output directory not found under {dist}")
    obj_dir = obj_dirs[0]
    for f in (obj_dir / "lib").iterdir():
        if f.is_file() and (f.suffix in (".so", ".dll", ".dylib", ".a", ".chk") or ".dll." in f.name):
            shutil.copy2(f, prefix / "lib" / f.name)
    for tool in ("certutil", "shlibsign"):
        exe = tool + (".exe" if is_win else "")
        p = obj_dir / "bin" / exe
        if p.is_file():
            shutil.copy2(p, prefix / "bin" / exe)

    # 3. Build bundled zlib (core inflate/deflate)
    zlib_src = ff / "modules" / "zlib" / "src"
    zlib_files = [
        zlib_src / name for name in (
            "adler32.c", "compress.c", "crc32.c", "deflate.c",
            "infback.c", "inffast.c", "inflate.c", "inftrees.c",
            "trees.c", "uncompr.c", "zutil.c",
        )
    ]
    zlib_defs = [] if is_win else ["HAVE_UNISTD_H=1"]
    build_static_c_lib(cc, ar, zlib_files, [zlib_src], zlib_defs,
                       deps_root / "obj-zlib", prefix / "lib" / "libmoz_zlib.a", is_win)
    for h in ("zlib.h", "zconf.h", "mozzconf.h"):
        if (zlib_src / h).is_file():
            shutil.copy2(zlib_src / h, prefix / "include" / h)

    # 4. Build bundled brotli decoder
    brotli_root = ff / "modules" / "brotli"
    brotli_files = sorted((brotli_root / "common").glob("*.c")) + sorted((brotli_root / "dec").glob("*.c"))
    build_static_c_lib(cc, ar, brotli_files, [brotli_root / "include"], [],
                       deps_root / "obj-brotli", prefix / "lib" / "libmoz_brotlidec.a", is_win)
    shutil.copytree(brotli_root / "include" / "brotli", prefix / "include" / "brotli", dirs_exist_ok=True)

    # 5. Build bundled zstd decoder
    zstd_lib = ff / "third_party" / "zstd" / "lib"
    zstd_files = sorted((zstd_lib / "common").glob("*.c")) + sorted((zstd_lib / "decompress").glob("*.c"))
    build_static_c_lib(cc, ar, zstd_files, [zstd_lib, zstd_lib / "common"], ["ZSTD_DISABLE_ASM=1"],
                       deps_root / "obj-zstd", prefix / "lib" / "libmoz_zstddec.a", is_win)
    (prefix / "include" / "zstd").mkdir(parents=True, exist_ok=True)
    shutil.copy2(zstd_lib / "zstd.h", prefix / "include" / "zstd.h")
    shutil.copy2(zstd_lib / "zstd.h", prefix / "include" / "zstd" / "zstd.h")
    if (zstd_lib / "zstd_errors.h").is_file():
        shutil.copy2(zstd_lib / "zstd_errors.h", prefix / "include" / "zstd" / "zstd_errors.h")

    print(f"Built all bundled Firefox 160.0.1 deps into {prefix}")
    return prefix


if __name__ == "__main__":
    build_deps(force="--force" in sys.argv)
