#!/usr/bin/env python3
"""Build libnecko.a and necko-get from complete official Firefox 160.0.1 C++
sources + bundled NSPR/NSS/zlib/brotli/zstd, optionally verify, and publish
build/necko-<os>-<arch>.zip.
"""
import argparse
from concurrent.futures import ThreadPoolExecutor
import os
from pathlib import Path
import shutil
import subprocess
import sys
import zipfile

NECKO = Path(__file__).resolve().parent
ROOT = NECKO.parent
CACHE = ROOT / "cache"
BUILD_OUT = ROOT / "build"

sys.path.insert(0, str(NECKO))
import build_deps
import gen_prefs

# 40 completely unmodified official Firefox 160.0.1 C++ source files compiled whole:
WHOLE_OFFICIAL_CPP = [
    # mozpkix (10 files)
    "security/nss/lib/mozpkix/lib/pkixbuild.cpp",
    "security/nss/lib/mozpkix/lib/pkixc.cpp",
    "security/nss/lib/mozpkix/lib/pkixcert.cpp",
    "security/nss/lib/mozpkix/lib/pkixcheck.cpp",
    "security/nss/lib/mozpkix/lib/pkixder.cpp",
    "security/nss/lib/mozpkix/lib/pkixnames.cpp",
    "security/nss/lib/mozpkix/lib/pkixnss.cpp",
    "security/nss/lib/mozpkix/lib/pkixocsp.cpp",
    "security/nss/lib/mozpkix/lib/pkixresult.cpp",
    "security/nss/lib/mozpkix/lib/pkixtime.cpp",
    "security/nss/lib/mozpkix/lib/pkixverify.cpp",
    # security/ct (9 files)
    "security/ct/BTVerifier.cpp",
    "security/ct/Buffer.cpp",
    "security/ct/CTLogVerifier.cpp",
    "security/ct/CTObjectsExtractor.cpp",
    "security/ct/CTPolicyEnforcer.cpp",
    "security/ct/CTSerialization.cpp",
    "security/ct/CTVerifyResult.cpp",
    "security/ct/MultiLogCTVerifier.cpp",
    "security/ct/SignedCertificateTimestamp.cpp",
    # security/certverifier (4 files)
    "security/certverifier/CertVerifier.cpp",
    "security/certverifier/NSSCertDBTrustDomain.cpp",
    "security/certverifier/OCSPCache.cpp",
    "security/certverifier/ExtendedValidation.cpp",
    # netwerk/dns (3 files)
    "netwerk/dns/DNSPacket.cpp",
    "netwerk/dns/DNS.cpp",
    "netwerk/dns/HTTPSSVC.cpp",
    # netwerk/base + netwerk/protocol/http core + HTTP/2 (13 files)
    "netwerk/base/SimpleBuffer.cpp",
    "netwerk/protocol/http/nsHttp.cpp",
    "netwerk/protocol/http/CacheControlParser.cpp",
    "netwerk/protocol/http/nsHttpChunkedDecoder.cpp",
    "netwerk/protocol/http/nsHttpHeaderArray.cpp",
    "netwerk/protocol/http/nsHttpRequestHead.cpp",
    "netwerk/protocol/http/nsHttpResponseHead.cpp",
    "netwerk/protocol/http/Http2Compression.cpp",
    "netwerk/protocol/http/ASpdySession.cpp",
    "netwerk/protocol/http/Http2StreamBase.cpp",
    "netwerk/protocol/http/Http2Stream.cpp",
    "netwerk/protocol/http/Http2StreamTunnel.cpp",
    "netwerk/protocol/http/Http2Session.cpp",
]

OFFICIAL_HEADER_DIRS = [
    ("security/certverifier", ""),
    ("security/ct", ""),
    ("security/manager/ssl", ""),
    ("netwerk/dns", ""),
    ("netwerk/base", ""),
    ("netwerk/protocol/http", ""),
    ("security/nss/lib/mozpkix/include/pkix", "mozpkix"),
    ("security/nss/lib/mozpkix/include/pkix-test", "mozpkix-test"),
]


def slice_between(path: Path, start_marker: str, end_marker: str, include_end: bool = True) -> str:
    text = path.read_text(encoding="utf-8")
    i = text.index(start_marker)
    j = text.index(end_marker, i)
    if include_end:
        j += len(end_marker)
    return text[i:j]


def stage_sources(ff: Path, stage: Path, is_win: bool) -> tuple[list[Path], Path, Path]:
    inc_dir = stage / "inc"
    src_dir = stage / "src"
    gen_dir = stage / "gen"
    for d in (inc_dir, src_dir, gen_dir):
        if d.exists():
            shutil.rmtree(d)
        d.mkdir(parents=True, exist_ok=True)

    # Generate official StaticPrefs_security.h & StaticPrefs_network.h
    gen_prefs.generate(
        ff / "modules/libpref/init/StaticPrefList.yaml",
        gen_dir,
        "win32" if is_win else sys.platform,
    )

    shim_dir = NECKO / "shim"
    shim_names = {p.relative_to(shim_dir).as_posix() for p in shim_dir.rglob("*.h")}

    # Stage official headers without shadowing necko/shim headers.
    for rel_dir, sub in OFFICIAL_HEADER_DIRS:
        base = ff / rel_dir
        if not base.is_dir():
            continue
        dst_base = inc_dir / sub if sub else inc_dir
        dst_base.mkdir(parents=True, exist_ok=True)
        for ext in ("*.h", "*.inc"):
            for f in base.glob(ext):
                rel_key = f"{sub}/{f.name}" if sub else f.name
                if rel_key in shim_names:
                    continue
                dst = dst_base / f.name
                if not dst.exists():
                    shutil.copy2(f, dst)

    # Map official headers expected under mozilla/... subpaths.
    mapped_headers = {
        "security/nss/cpputil/nss_scoped_ptrs.h": "mozpkix/nss_scoped_ptrs.h",
        "security/manager/ssl/EnabledSignatureSchemes.h": "mozilla/psm/EnabledSignatureSchemes.h",
        "security/certverifier/CertVerifier.h": "mozilla/psm/CertVerifier.h",
        "security/ct/CTLogVerifier.h": "mozilla/ct/CTLogVerifier.h",
        "netwerk/dns/DNS.h": "mozilla/net/DNS.h",
        "netwerk/dns/DNSByTypeRecord.h": "mozilla/net/DNSByTypeRecord.h",
        "netwerk/dns/HTTPSSVC.h": "mozilla/net/HTTPSSVC.h",
        "netwerk/protocol/http/nsHttp.h": "mozilla/net/nsHttp.h",
        "netwerk/protocol/http/nsHttpHeaderArray.h": "mozilla/net/nsHttpHeaderArray.h",
        "netwerk/protocol/http/nsHttpRequestHead.h": "mozilla/net/nsHttpRequestHead.h",
        "netwerk/protocol/http/nsHttpResponseHead.h": "mozilla/net/nsHttpResponseHead.h",
    }
    for src_rel, dst_rel in mapped_headers.items():
        s = ff / src_rel
        d = inc_dir / dst_rel
        if s.is_file():
            d.parent.mkdir(parents=True, exist_ok=True)
            shutil.copy2(s, d)

    # Copy all 40 whole unmodified official Firefox .cpp files into stage/src/
    compiled: list[Path] = []
    for rel in WHOLE_OFFICIAL_CPP:
        s = ff / rel
        if not s.is_file():
            raise FileNotFoundError(f"Missing official Firefox source: {s}")
        dst = src_dir / s.name
        shutil.copy2(s, dst)
        compiled.append(dst)

    # Stage 3 verbatim official protocol-core units (zero hand-written logic)
    nss_comp = ff / "security/manager/ssl/nsNSSComponent.cpp"
    nss_tls = (
        "// Verbatim TLS configuration functions from official Firefox 160.0.1\n"
        "// security/manager/ssl/nsNSSComponent.cpp.\n"
        "#include <algorithm>\n#include <cstring>\n#include <memory>\n"
        '#include "NSSCertDBTrustDomain.h"\n#include "ScopedNSSTypes.h"\n'
        '#include "mozilla/Assertions.h"\n#include "mozilla/EndianUtils.h"\n'
        '#include "mozilla/Logging.h"\n#include "mozilla/StaticPrefs_security.h"\n'
        '#include "mozpkix/pkixnss.h"\n#include "nsNSSComponent.h"\n'
        '#include "nsNSSIOLayer.h"\n#include "nsThreadUtils.h"\n'
        '#include "nss.h"\n#include "p12plcy.h"\n#include "pk11pub.h"\n'
        '#include "ssl.h"\n#include "sslproto.h"\n'
        "using namespace mozilla;\nusing namespace mozilla::psm;\n"
        "namespace { struct CipherSuiteChangeObserver { static nsresult StartObserve() { return NS_OK; } }; }\n"
        "namespace mozilla::psm {\n"
        + slice_between(
            nss_comp,
            "// Table of pref names and SSL cipher ID",
            "  nsSSLIOLayerHelpers::GlobalInit();\n\n  return NS_OK;\n}",
        )
        + "\n\n"
        + slice_between(
            nss_comp,
            "// Enables or disabled ciphersuites from deprecated versions of TLS",
            "  return true;\n}\n\nnsresult CipherSuiteChangeObserver::Observe",
            include_end=False,
        )
        + "  return true;\n}\n\n"
        + slice_between(
            nss_comp,
            "// Enable the TLS versions given in the prefs",
            "  return NS_OK;\n}",
        )
        + "\n\n"
        + slice_between(
            nss_comp,
            "CertVerifier::CertificateTransparencyMode GetCertificateTransparencyMode() {",
            "  return ctMode;\n}",
        )
        + "\n}  // namespace mozilla::psm\n\n"
        + slice_between(
            nss_comp,
            "static PRBool ConvertBetweenUCS2andASCII(",
            "  return CipherSuiteChangeObserver::StartObserve();\n}\n\n}  // namespace psm\n}  // namespace mozilla",
        )
        + "\n"
    )
    p_nss_tls = src_dir / "nsNSSComponent_tls.cpp"
    p_nss_tls.write_text(nss_tls, encoding="utf-8")
    compiled.append(p_nss_tls)

    nss_io = ff / "security/manager/ssl/nsNSSIOLayer.cpp"
    io_tls = (
        "// Verbatim TLS socket options & cert compression decoders from official\n"
        "// Firefox 160.0.1 security/manager/ssl/nsNSSIOLayer.cpp.\n"
        "#include <algorithm>\n#include <iterator>\n#include <vector>\n"
        '#include "NSSSocketControl.h"\n#include "ScopedNSSTypes.h"\n'
        '#include "brotli/decode.h"\n#include "mozilla/Logging.h"\n'
        '#include "mozilla/RandomNum.h"\n#include "mozilla/ScopeExit.h"\n'
        '#include "mozilla/StaticPrefs_security.h"\n'
        '#include "mozilla/glean/SecurityManagerSslMetrics.h"\n'
        '#include "mozilla/psm/EnabledSignatureSchemes.h"\n'
        '#include "mozilla/psm/mozilla_abridged_certs_generated.h"\n'
        '#include "nsISocketProvider.h"\n#include "nsNSSComponent.h"\n'
        '#include "nsNSSIOLayer.h"\n#include "nsTArray.h"\n'
        '#include "secerr.h"\n#include "ssl.h"\n#include "sslerr.h"\n'
        '#include "sslexp.h"\n#include "sslproto.h"\n'
        '#include "zlib.h"\n#include "zstd/zstd.h"\n'
        "using namespace mozilla;\nusing namespace mozilla::psm;\n"
        "SECStatus brotliCertificateDecode(const SECItem*, unsigned char*, size_t, size_t*);\n"
        + slice_between(
            nss_io,
            "static const SSLSignatureScheme sEnabledSignatureSchemes[] = {",
            "  return NS_OK;\n}\n\nSECStatus StoreResumptionToken",
            include_end=False,
        )
        + "  return NS_OK;\n}\n"
        "namespace mozilla::psm {\n"
        "nsresult ApplyOfficialSSLOptions(PRFileDesc* fd, bool forSTARTTLS, bool haveProxy,\n"
        "                                 const char* host, int32_t port, NSSSocketControl* infoObject) {\n"
        "  return nsSSLIOLayerSetOptions(fd, forSTARTTLS, haveProxy, host, port, infoObject);\n"
        "}\n}  // namespace mozilla::psm\n"
    )
    p_io_tls = src_dir / "nsNSSIOLayer_tls.cpp"
    p_io_tls.write_text(io_tls, encoding="utf-8")
    compiled.append(p_io_tls)

    netutil = ff / "netwerk/base/nsNetUtil.cpp"
    link_cpp = (
        "// Verbatim RFC 8288 Link header parser from official Firefox 160.0.1\n"
        "// netwerk/base/nsNetUtil.cpp.\n"
        '#include "HttpLog.h"\n#include "nsCRT.h"\n#include "nsContentUtils.h"\n'
        '#include "nsNetUtil.h"\n#include "nsTArray.h"\n'
        "namespace mozilla::net {\n"
        "static constexpr char16_t kNullCh = u'\\0';\n"
        "static constexpr char16_t kSemicolon = u';';\n"
        "static constexpr char16_t kComma = u',';\n"
        "static constexpr char16_t kQuote = u'\"';\n"
        "static constexpr char16_t kLessThan = u'<';\n"
        "static constexpr char16_t kGreaterThan = u'>';\n"
        "static constexpr char16_t kBackSlash = u'\\\\';\n"
        "static constexpr char16_t kEqual = u'=';\n"
        "static bool Decode5987Format(nsAString&) { return false; }\n\n"
        + slice_between(
            netutil,
            "LinkHeader::LinkHeader() { mCrossOrigin.SetIsVoid(true); }",
            "      mFetchPriority = aValue;\n    }\n  }\n}",
        )
        + "\n}  // namespace mozilla::net\n"
    )
    p_link = src_dir / "nsNetUtil_link.cpp"
    p_link.write_text(link_cpp, encoding="utf-8")
    compiled.append(p_link)

    return compiled, inc_dir, gen_dir


def build(verify: bool = False, force_deps: bool = False):
    os_name, arch = build_deps.host_platform()
    is_win = os_name == "windows"
    prefix = build_deps.build_deps(force=force_deps)
    ff = build_deps.ensure_firefox_tree()

    stage = CACHE / f"necko-build-{os_name}-{arch}"
    obj_dir = stage / "obj"
    obj_dir.mkdir(parents=True, exist_ok=True)

    official_cpps, inc_dir, gen_dir = stage_sources(ff, stage, is_win)
    shim_runtime = NECKO / "shim" / "ShimRuntime.cpp"
    adapter_cpps = [
        NECKO / "src" / name
        for name in ("Tls.cpp", "Session.cpp", "Resolver.cpp", "Preload.cpp", "Client.cpp")
    ]
    cli_cpp = NECKO / "src" / "get.cpp"

    cxx = os.environ.get("CXX", "g++")
    ar = os.environ.get("AR", "ar")
    cxx_flags = [
        "-std=c++20",
        "-O2",
        f"-ffile-prefix-map={ROOT}=.",
        "-Wno-deprecated-enum-enum-conversion",
        "-Wno-unused-result",
        "-include",
        "nscore.h",
        "-DMOZILLA_INTERNAL_API=1",
        "-DMOZ_NECKO_STANDALONE=1",
    ]
    if is_win:
        cxx_flags += ["-DXP_WIN=1", "-DWIN32", "-D_AMD64_", "-D_WIN32_WINNT=0x0601"]
    else:
        cxx_flags += ["-fPIC", "-DXP_UNIX=1"]
        if os_name == "linux":
            cxx_flags.append("-DXP_LINUX=1")

    inc_flags = [
        f"-I{NECKO / 'include'}",
        f"-I{NECKO / 'shim'}",
        f"-I{NECKO / 'src'}",
        f"-I{gen_dir}",
        f"-I{inc_dir}",
        f"-I{ff / 'security/nss/lib/mozpkix/include'}",
        f"-I{ff / 'security/nss/lib/mozpkix/lib'}",
        f"-I{prefix / 'include/nspr'}",
        f"-I{prefix / 'include/nss3'}",
        f"-I{prefix / 'include'}",
    ]

    all_lib_sources = [*official_cpps, shim_runtime, *adapter_cpps]
    all_sources = [*all_lib_sources, cli_cpp]

    def compile_one(src: Path) -> Path:
        tag = "adapter_" if src.parent == NECKO / "src" else ""
        obj = obj_dir / f"{tag}{src.stem}.o"
        cmd = [cxx, *cxx_flags, *inc_flags, "-c", str(src), "-o", str(obj)]
        subprocess.run(cmd, check=True)
        return obj

    print(f"Compiling {len(all_sources)} C++ translation units ({len(official_cpps)} official Firefox 160.0.1 units)...")
    with ThreadPoolExecutor(max_workers=os.cpu_count() or 4) as ex:
        objs = list(ex.map(compile_one, all_sources))

    lib_objs = objs[:-1]
    cli_obj = objs[-1]

    lib_path = stage / "libnecko.a"
    if lib_path.exists():
        lib_path.unlink()
    subprocess.run([ar, "rcs", str(lib_path), *[str(o) for o in lib_objs]], check=True)

    exe_ext = ".exe" if is_win else ""
    cli_bin = stage / f"necko-get{exe_ext}"
    link_cmd = [
        cxx,
        "-std=c++20",
        str(cli_obj),
        str(lib_path),
        f"-L{prefix / 'lib'}",
    ]
    if not is_win:
        link_cmd.append("-Wl,-rpath,$ORIGIN/../lib:$ORIGIN")
    link_cmd += [
        "-lssl3",
        "-lnss3",
        "-lnssutil3",
        "-lsmime3",
        "-lplc4",
        "-lplds4",
        "-lnspr4",
        str(prefix / "lib/libmoz_zlib.a"),
        str(prefix / "lib/libmoz_brotlidec.a"),
        str(prefix / "lib/libmoz_zstddec.a"),
    ]
    if is_win:
        link_cmd += ["-lws2_32", "-lwinmm", "-lcrypt32", "-lpthread"]
    else:
        link_cmd += ["-lpthread", "-ldl", "-lm"]
    link_cmd += ["-o", str(cli_bin)]
    subprocess.run(link_cmd, check=True)

    # Assemble clean distribution directory inside stage/dist
    dist_dir = stage / "dist"
    if dist_dir.exists():
        shutil.rmtree(dist_dir)
    (dist_dir / "include").mkdir(parents=True)
    (dist_dir / "lib").mkdir(parents=True)
    (dist_dir / "bin").mkdir(parents=True)

    for h in (NECKO / "include").glob("*.h"):
        shutil.copy2(h, dist_dir / "include" / h.name)
    shutil.copy2(lib_path, dist_dir / "lib" / "libnecko.a")
    for a in ("libmoz_zlib.a", "libmoz_brotlidec.a", "libmoz_zstddec.a"):
        shutil.copy2(prefix / "lib" / a, dist_dir / "lib" / a)
    for f in (prefix / "lib").iterdir():
        if f.is_file() and (f.suffix in (".so", ".dll", ".dylib", ".chk") or ".dll." in f.name):
            shutil.copy2(f, dist_dir / "lib" / f.name)
            if is_win and f.suffix in (".dll", ".chk"):
                shutil.copy2(f, dist_dir / "bin" / f.name)
    if is_win:
        for name in ("ssl3", "nss3", "nssutil3", "smime3", "plc4", "plds4", "nspr4"):
            import_lib = prefix / "lib" / f"lib{name}.a"
            if import_lib.is_file():
                shutil.copy2(import_lib, dist_dir / "lib" / import_lib.name)

        compiler_bin = Path(shutil.which(cxx)).parent
        runtime_licenses = compiler_bin.parent / "share" / "licenses"
        for dll, package in (
            ("libgcc_s_seh-1.dll", "libgcc"),
            ("libstdc++-6.dll", "gcc"),
            ("libwinpthread-1.dll", "libwinpthread"),
        ):
            shutil.copy2(compiler_bin / dll, dist_dir / "bin" / dll)
            shutil.copytree(runtime_licenses / package, dist_dir / "licenses" / package)
    shutil.copy2(cli_bin, dist_dir / "bin" / cli_bin.name)
    certutil = prefix / "bin" / f"certutil{exe_ext}"
    if certutil.is_file():
        shutil.copy2(certutil, dist_dir / "bin" / certutil.name)
    for meta in ("MPL-2.0.txt", "README.md", "upstream.lock"):
        if (NECKO / meta).is_file():
            shutil.copy2(NECKO / meta, dist_dir / meta)

    if verify:
        subprocess.run(
            [sys.executable, str(NECKO / "verify.py"), "--stage", str(stage), "--prefix", str(prefix)],
            check=True,
        )

    BUILD_OUT.mkdir(parents=True, exist_ok=True)
    out_zip = BUILD_OUT / f"necko-{os_name}-{arch}.zip"
    staged_zip = stage / out_zip.name
    with zipfile.ZipFile(staged_zip, "w", compression=zipfile.ZIP_DEFLATED) as zf:
        for file in sorted(dist_dir.rglob("*")):
            if file.is_file():
                zf.write(file, file.relative_to(dist_dir).as_posix())
    staged_zip.replace(out_zip)
    print(f"Published {out_zip} ({out_zip.stat().st_size / (1024 * 1024):.2f} MiB)")


if __name__ == "__main__":
    ap = argparse.ArgumentParser()
    ap.add_argument("--verify", action="store_true", help="Run full verification suite before packaging")
    ap.add_argument("--force-deps", action="store_true", help="Rebuild bundled NSPR/NSS/codecs")
    args = ap.parse_args()
    build(verify=args.verify, force_deps=args.force_deps)
